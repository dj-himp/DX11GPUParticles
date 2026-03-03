#include "pch.h"
#include "ModelLoader.h"

#include "Model.h"
#include "ModelMesh.h"
#include "ModelSkeleton.h"
#include "AssimpHelpers.h"
#include "Content/ShaderStructures.h"
#include "Gfx/GfxDevice.h"
#include "Gfx/GfxBuffer.h"
#include "Common/DebugUtils.h"

#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <cassert>

using namespace DirectX::SimpleMath;

namespace DemoParticles
{

// ---------------------------------------------------------------------------

ModelLoader::ModelLoader(GfxDevice* device)
    : m_gfxDevice(device)
{}

// ---------------------------------------------------------------------------

std::unique_ptr<Model> ModelLoader::load(const std::string& path, bool createSRV)
{
    const aiScene* scene = m_importer.ReadFile(path,
        aiProcessPreset_TargetRealtime_Quality);

    if (!scene)
    {
        DebugUtils::log("[ModelLoader] Failed to load '" + path + "': " +
                        m_importer.GetErrorString());
        assert(false);
        return nullptr;
    }

    auto model = std::make_unique<Model>();

    // Initialize shared skeleton (always created, may have no bones/anims).
    ModelSkeleton* skeleton = model->initSkeleton();
    if (scene->HasAnimations())
    {
        skeleton->init(scene);
        model->setAnimated(skeleton->hasBones());
    }

    // Fixed vertex layout — matches VertexObject in ShaderStructures.h
    std::vector<GfxInputElement> layout = {
        { "POSITION",    0, GfxFormat::R32G32B32_FLOAT,    UINT32_MAX },
        { "COLOR",       0, GfxFormat::R32G32B32A32_FLOAT, UINT32_MAX },
        { "NORMAL",      0, GfxFormat::R32G32B32_FLOAT,    UINT32_MAX },
        { "TANGENT",     0, GfxFormat::R32G32B32_FLOAT,    UINT32_MAX },
        { "BITANGENT",   0, GfxFormat::R32G32B32_FLOAT,    UINT32_MAX },
        { "TEXCOORD",    0, GfxFormat::R32G32_FLOAT,       UINT32_MAX },
        { "BLENDWEIGHT", 0, GfxFormat::R32G32B32A32_FLOAT, UINT32_MAX },
        { "BLENDINDICES",0, GfxFormat::R8G8B8A8_UINT,      UINT32_MAX },
    };
    model->setInputElements(layout);
    model->setVertexStride(sizeof(VertexObject));

    // Build one ModelMesh per aiMesh in the scene.
    for (unsigned int mi = 0; mi < scene->mNumMeshes; ++mi)
    {
        auto mesh = buildMesh(scene->mMeshes[mi], skeleton, createSRV);
        if (mesh)
            model->addMesh() = std::move(*mesh);
    }

    return model;
}

// ---------------------------------------------------------------------------

std::unique_ptr<ModelMesh> ModelLoader::buildMesh(const aiMesh*  mesh,
                                                   ModelSkeleton* skeleton,
                                                   bool           createSRV)
{
    // --- Bone weights: build per-vertex lookup ---
    struct BoneWeight { int boneIndex; float weight; };
    std::map<int, std::vector<BoneWeight>> vertToBoneWeight;

    for (unsigned int bi = 0; bi < mesh->mNumBones; ++bi)
    {
        const aiBone* bone = mesh->mBones[bi];
        int boneIndex = skeleton ? skeleton->getBoneIndex(bone->mName.C_Str()) : -1;
        for (unsigned int wi = 0; wi < bone->mNumWeights; ++wi)
        {
            const aiVertexWeight& w = bone->mWeights[wi];
            vertToBoneWeight[(int)w.mVertexId].push_back({ boneIndex, w.mWeight });
        }
    }

    // --- Build vertex array ---
    std::vector<VertexObject> vertices(mesh->mNumVertices);
    for (unsigned int i = 0; i < mesh->mNumVertices; ++i)
    {
        VertexObject& v = vertices[i];

        v.position = AssimpHelpers::FromVector(mesh->mVertices[i]);

        if (mesh->HasVertexColors(0))
            v.color = AssimpHelpers::FromColor(mesh->mColors[0][i]);

        if (mesh->HasNormals())
            v.normal = AssimpHelpers::FromVector(mesh->mNormals[i]);

        if (mesh->HasTangentsAndBitangents())
        {
            v.tangent   = AssimpHelpers::FromVector(mesh->mTangents[i]);
            v.bitangent = AssimpHelpers::FromVector(mesh->mBitangents[i]);
        }

        if (mesh->HasTextureCoords(0))
        {
            v.uv = Vector2(mesh->mTextureCoords[0][i].x,
                           1.0f - mesh->mTextureCoords[0][i].y);
        }

        if (mesh->HasBones())
        {
            v.blendWeight = Vector4(0.0f);
            const auto& bws = vertToBoneWeight[(int)i];
            int n = (int)std::min((size_t)4, bws.size());
            for (int j = 0; j < n; ++j)
            {
                reinterpret_cast<float*>(&v.blendWeight)[j] = bws[j].weight;
                v.boneIndices[j] = (uint8_t)std::max(0, bws[j].boneIndex);
            }
        }
    }

    // --- Build index array ---
    std::vector<uint32_t> indices;
    indices.reserve(mesh->mNumFaces * 3);
    for (unsigned int fi = 0; fi < mesh->mNumFaces; ++fi)
    {
        for (unsigned int k = 0; k < mesh->mFaces[fi].mNumIndices; ++k)
            indices.push_back(mesh->mFaces[fi].mIndices[k]);
    }

    // --- Create GfxBuffers ---
    auto result = std::make_unique<ModelMesh>();

    result->vertexBuffer = m_gfxDevice->CreateBuffer({
        (uint32_t)(sizeof(VertexObject) * vertices.size()),
        0,
        GfxBufferUsage::VertexBuffer,
        vertices.data()
    });

    result->indexBuffer = m_gfxDevice->CreateBuffer({
        (uint32_t)(sizeof(uint32_t) * indices.size()),
        0,
        GfxBufferUsage::IndexBuffer,
        indices.data()
    });

    result->vertexCount = (int)mesh->mNumVertices;
    result->indexCount  = (int)indices.size();

    // Topology
    switch (mesh->mPrimitiveTypes)
    {
    case aiPrimitiveType_POINT:    result->topology = GfxTopology::PointList;    break;
    case aiPrimitiveType_LINE:     result->topology = GfxTopology::LineList;     break;
    default:                       result->topology = GfxTopology::TriangleList; break;
    }

    // --- Optional SRV buffers for compute shader access ---
    if (createSRV)
    {
        result->vertexSRV = m_gfxDevice->CreateBuffer({
            (uint32_t)(sizeof(VertexObject) * vertices.size()),
            (uint32_t)sizeof(VertexObject),
            GfxBufferUsage::StructuredReadWrite,
            vertices.data()
        });

        result->indexSRV = m_gfxDevice->CreateBuffer({
            (uint32_t)(sizeof(uint32_t) * indices.size()),
            (uint32_t)sizeof(uint32_t),
            GfxBufferUsage::StructuredReadWrite,
            indices.data()
        });
    }

    return result;
}

} // namespace DemoParticles
