#include "pch.h"
#include "ModelSkeleton.h"
#include "Bone.h"
#include "Animation.h"
#include "AssimpHelpers.h"

#include <assimp/scene.h>
#include <algorithm>

using namespace DirectX::SimpleMath;

namespace DemoParticles
{

ModelSkeleton::ModelSkeleton()  = default;
ModelSkeleton::~ModelSkeleton() = default;

// ---------------------------------------------------------------------------

bool ModelSkeleton::init(const aiScene* scene)
{
    if (!scene->HasAnimations())
        return false;

    // Build full bone tree from the scene node hierarchy.
    m_skeleton = buildTree(scene->mRootNode, nullptr);

    // For each mesh bone, record its offset matrix and assign an index.
    for (unsigned int mi = 0; mi < scene->mNumMeshes; ++mi)
    {
        const aiMesh* mesh = scene->mMeshes[mi];
        for (unsigned int bi = 0; bi < mesh->mNumBones; ++bi)
        {
            const aiBone* bone = mesh->mBones[bi];
            std::string boneName = bone->mName.C_Str();

            auto found = m_bonesByName.find(boneName);
            if (found == m_bonesByName.end())
                continue;

            // Already added?
            bool already = std::any_of(m_bones.begin(), m_bones.end(),
                [&](const Bone* b) { return b->name == boneName; });
            if (already)
                continue;

            // Assimp offset is column-major, needs transpose for DX row-major.
            aiMatrix4x4 offsetCopy = bone->mOffsetMatrix;
            found->second->offset = AssimpHelpers::FromMatrix(offsetCopy.Transpose());
            m_boneToIndex[boneName] = (int)m_bones.size();
            m_bones.push_back(found->second.get());
        }
    }

    // Extract animations and pre-compute frame cache.
    for (unsigned int ai = 0; ai < scene->mNumAnimations; ++ai)
        m_animations.emplace_back(std::make_unique<Animation>(scene->mAnimations[ai]));

    // Pre-compute at 30 fps per animation.
    const float timestep = 1.0f / 30.0f;
    for (int ai = 0; ai < (int)m_animations.size(); ++ai)
    {
        setAnimation(ai);
        Animation& anim = *m_animations[ai];

        // Reset last-position tracking for a fresh pre-computation pass.
        for (auto& lp : anim.m_lastPositions)
            lp = std::make_tuple(0, 0, 0);
        anim.m_lastTime = 0.0f;

        float dt = 0.0f;
        float ticksPerStep = anim.getTicksPerSecond() * timestep;
        for (float ticks = 0.0f; ticks < anim.getDuration(); ticks += ticksPerStep)
        {
            dt += timestep;
            anim.evaluate(dt, m_bonesByName);
            updateTransforms(m_skeleton);

            std::vector<Matrix> frame;
            frame.reserve(m_bones.size());
            for (Bone* b : m_bones)
                frame.push_back(b->offset * b->globalTransform);

            anim.m_frames.push_back(std::move(frame));
        }
    }

    m_currentAnim = 0;
    return true;
}

// ---------------------------------------------------------------------------

int ModelSkeleton::getBoneIndex(const std::string& name) const
{
    auto it = m_boneToIndex.find(name);
    return (it != m_boneToIndex.end()) ? it->second : -1;
}

void ModelSkeleton::setAnimation(int index)
{
    if (index >= 0 && index < (int)m_animations.size())
        m_currentAnim = index;
}

const std::vector<Matrix>& ModelSkeleton::getTransforms(float timeSec)
{
    static std::vector<Matrix> empty;
    if (m_animations.empty()) return empty;
    return m_animations[m_currentAnim]->getTransforms(timeSec);
}

// ---------------------------------------------------------------------------
// Private helpers

Bone* ModelSkeleton::buildTree(aiNode* node, Bone* parent)
{
    auto bone = std::make_unique<Bone>();
    bone->name   = node->mName.C_Str();
    bone->parent = parent;

    if (bone->name.empty())
        bone->name = "node_" + std::to_string(m_uniqueNodeId++);

    aiMatrix4x4 t = node->mTransformation;
    t.Transpose();
    bone->localTransform         = AssimpHelpers::FromMatrix(t);
    bone->originalLocalTransform = bone->localTransform;
    computeGlobal(bone.get());

    for (unsigned int i = 0; i < node->mNumChildren; ++i)
    {
        Bone* child = buildTree(node->mChildren[i], bone.get());
        bone->children.push_back(child);
    }

    Bone* raw = bone.get();
    m_bonesByName[bone->name] = std::move(bone);
    return raw;
}

void ModelSkeleton::computeGlobal(Bone* bone)
{
    bone->globalTransform = bone->localTransform;
    Bone* p = bone->parent;
    while (p)
    {
        bone->globalTransform *= p->localTransform;
        p = p->parent;
    }
}

void ModelSkeleton::updateTransforms(Bone* node)
{
    computeGlobal(node);
    for (Bone* child : node->children)
        updateTransforms(child);
}

} // namespace DemoParticles
