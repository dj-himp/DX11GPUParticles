#include "pch.h"
#include "MeshFactory.h"

#include "Content/ShaderStructures.h"
#include "Model.h"
#include "ModelMesh.h"
#include "Gfx/GfxDevice.h"

using namespace DirectX::SimpleMath;

namespace DemoParticles
{
    MeshFactory::MeshFactory()
    {
        // POSITION float4, COLOR float4, TEXCOORD float2
        m_vertexElements.push_back({ "POSITION", 0, GfxFormat::R32G32B32A32_FLOAT, UINT32_MAX });
        m_vertexElements.push_back({ "COLOR",    0, GfxFormat::R32G32B32A32_FLOAT, UINT32_MAX });
        m_vertexElements.push_back({ "TEXCOORD", 0, GfxFormat::R32G32_FLOAT,       UINT32_MAX });
        m_vertexStride = sizeof(VertexColorUV);
    }

    MeshFactory& MeshFactory::getInstance()
    {
        static MeshFactory instance = MeshFactory();
        return instance;
    }

    std::unique_ptr<Model> MeshFactory::createAxis()
    {
        assert(m_gfxDevice);

        Vector2 dummyUV(0.0f);
        static const VertexColorUV vertices[] =
        {
            { Vector4(0.0f, 0.0f, 0.0f, 1.0f), Color(1.0f, 0.0f, 0.0f), dummyUV },
            { Vector4(1.0f, 0.0f, 0.0f, 1.0f), Color(1.0f, 0.0f, 0.0f), dummyUV },
            { Vector4(0.0f, 0.0f, 0.0f, 1.0f), Color(0.0f, 1.0f, 0.0f), dummyUV },
            { Vector4(0.0f, 1.0f, 0.0f, 1.0f), Color(0.0f, 1.0f, 0.0f), dummyUV },
            { Vector4(0.0f, 0.0f, 0.0f, 1.0f), Color(0.0f, 0.0f, 1.0f), dummyUV },
            { Vector4(0.0f, 0.0f, 1.0f, 1.0f), Color(0.0f, 0.0f, 1.0f), dummyUV },
        };
        static const uint32_t indices[] = { 0,1, 2,3, 4,5 };

        auto model = std::make_unique<Model>();
        model->setInputElements(m_vertexElements);
        model->setVertexStride(m_vertexStride);

        ModelMesh& mesh = model->addMesh();
        mesh.vertexBuffer = m_gfxDevice->CreateBuffer({
            (uint32_t)sizeof(vertices), 0,
            GfxBufferUsage::VertexBuffer, vertices
        });
        mesh.indexBuffer = m_gfxDevice->CreateBuffer({
            (uint32_t)sizeof(indices), 0,
            GfxBufferUsage::IndexBuffer, indices
        });
        mesh.vertexCount = (int)ARRAYSIZE(vertices);
        mesh.indexCount  = (int)ARRAYSIZE(indices);
        mesh.topology    = GfxTopology::LineList;

        return model;
    }

    std::unique_ptr<Model> MeshFactory::createQuad()
    {
        assert(m_gfxDevice);

        static const VertexColorUV vertices[] =
        {
            { Vector4(-1.0f, +1.0f, 0.0f, 1.0f), Color(1,0,0), Vector2(0.0f, 0.0f) },
            { Vector4(+1.0f, +1.0f, 0.0f, 1.0f), Color(0,1,0), Vector2(1.0f, 0.0f) },
            { Vector4(-1.0f, -1.0f, 0.0f, 1.0f), Color(0,0,1), Vector2(0.0f, 1.0f) },
            { Vector4(+1.0f, -1.0f, 0.0f, 1.0f), Color(1,0,1), Vector2(1.0f, 1.0f) },
        };
        static const uint32_t indices[] = { 1,0,2, 2,3,1 };

        auto model = std::make_unique<Model>();
        model->setInputElements(m_vertexElements);
        model->setVertexStride(m_vertexStride);

        ModelMesh& mesh = model->addMesh();
        mesh.vertexBuffer = m_gfxDevice->CreateBuffer({
            (uint32_t)sizeof(vertices), 0,
            GfxBufferUsage::VertexBuffer, vertices
        });
        mesh.indexBuffer = m_gfxDevice->CreateBuffer({
            (uint32_t)sizeof(indices), 0,
            GfxBufferUsage::IndexBuffer, indices
        });
        mesh.vertexCount = (int)ARRAYSIZE(vertices);
        mesh.indexCount  = (int)ARRAYSIZE(indices);
        mesh.topology    = GfxTopology::TriangleList;

        return model;
    }

    std::unique_ptr<Model> MeshFactory::createFrustum(const std::vector<Vector3> corners)
    {
        assert(m_gfxDevice);

        Color color(1.0f, 0.0f, 0.0f);
        Vector2 dummyUV(0.0f);

        std::vector<VertexColorUV> vertices;
        for (auto& corner : corners)
            vertices.push_back({ DX::toVector4(corner), color, dummyUV });

        static const uint32_t indices[] =
        {
            0,1, 1,3, 3,2, 2,0,  // near
            4,5, 5,7, 7,6, 6,4,  // far
            0,4, 1,5, 2,6, 3,7   // sides
        };

        auto model = std::make_unique<Model>();
        model->setInputElements(m_vertexElements);
        model->setVertexStride(m_vertexStride);

        ModelMesh& mesh = model->addMesh();
        mesh.vertexBuffer = m_gfxDevice->CreateBuffer({
            (uint32_t)(sizeof(VertexColorUV) * vertices.size()), 0,
            GfxBufferUsage::VertexBuffer, vertices.data()
        });
        mesh.indexBuffer = m_gfxDevice->CreateBuffer({
            (uint32_t)sizeof(indices), 0,
            GfxBufferUsage::IndexBuffer, indices
        });
        mesh.vertexCount = (int)vertices.size();
        mesh.indexCount  = (int)ARRAYSIZE(indices);
        mesh.topology    = GfxTopology::LineList;

        return model;
    }

} // namespace DemoParticles
