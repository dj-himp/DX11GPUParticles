#include "pch.h"
#include "Animation.h"
#include "Bone.h"
#include "AssimpHelpers.h"

using namespace DirectX::SimpleMath;

namespace DemoParticles
{

Animation::Animation(const aiAnimation* anim)
{
    m_ticksPerSecond = anim->mTicksPerSecond > 0.0 ? (float)anim->mTicksPerSecond : 25.0f;
    m_duration       = (float)anim->mDuration;
    m_name           = anim->mName.C_Str();

    for (unsigned int i = 0; i < anim->mNumChannels; ++i)
    {
        const aiNodeAnim* ch = anim->mChannels[i];
        Channel c;
        c.name = ch->mNodeName.C_Str();

        c.positionKeys.assign(ch->mPositionKeys, ch->mPositionKeys + ch->mNumPositionKeys);
        c.rotationKeys.assign(ch->mRotationKeys, ch->mRotationKeys + ch->mNumRotationKeys);
        c.scalingKeys .assign(ch->mScalingKeys,  ch->mScalingKeys  + ch->mNumScalingKeys);

        m_channels.push_back(std::move(c));
    }

    m_lastPositions.resize(anim->mNumChannels);
}

// ---------------------------------------------------------------------------

void Animation::evaluate(float timeSec,
                         std::map<std::string, std::unique_ptr<Bone>>& bonesByName)
{
    float timeTicks = timeSec * m_ticksPerSecond;
    float time = (m_duration > 0.0f) ? fmodf(timeTicks, m_duration) : 0.0f;

    for (int i = 0; i < (int)m_channels.size(); ++i)
    {
        const Channel& ch = m_channels[i];
        auto it = bonesByName.find(ch.name);
        if (it == bonesByName.end())
            continue;

        // --- Position ---
        aiVector3D position = {};
        if (!ch.positionKeys.empty())
        {
            int frame = (time >= m_lastTime) ? std::get<0>(m_lastPositions[i]) : 0;
            while (frame < (int)ch.positionKeys.size() - 1 &&
                   time >= (float)ch.positionKeys[frame + 1].mTime)
                frame++;
            if (frame >= (int)ch.positionKeys.size()) frame = 0;
            int next = (frame + 1) % (int)ch.positionKeys.size();

            const aiVectorKey& k0 = ch.positionKeys[frame];
            const aiVectorKey& k1 = ch.positionKeys[next];
            float dt = (float)(k1.mTime - k0.mTime);
            if (dt < 0.0f) dt += m_duration;
            if (dt > 0.0f)
                position = k0.mValue + (k1.mValue - k0.mValue) * ((time - (float)k0.mTime) / dt);
            else
                position = k0.mValue;
            std::get<0>(m_lastPositions[i]) = frame;
        }

        // --- Rotation ---
        aiQuaternion rotation(1, 0, 0, 0);
        if (!ch.rotationKeys.empty())
        {
            int frame = (time >= m_lastTime) ? std::get<1>(m_lastPositions[i]) : 0;
            while (frame < (int)ch.rotationKeys.size() - 1 &&
                   time >= (float)ch.rotationKeys[frame + 1].mTime)
                frame++;
            if (frame >= (int)ch.rotationKeys.size()) frame = 0;
            int next = (frame + 1) % (int)ch.rotationKeys.size();

            aiQuatKey k0 = ch.rotationKeys[frame];
            aiQuatKey k1 = ch.rotationKeys[next];
            k0.mValue.Normalize();
            k1.mValue.Normalize();
            float dt = (float)(k1.mTime - k0.mTime);
            if (dt < 0.0f) dt += m_duration;
            if (dt > 0.0f)
                aiQuaternion::Interpolate(rotation, k0.mValue, k1.mValue,
                                          (time - (float)k0.mTime) / dt);
            else
                rotation = k0.mValue;
            std::get<1>(m_lastPositions[i]) = frame;
        }

        // --- Scale (uniform, tracked but not interpolated) ---
        aiVector3D scale(1, 1, 1);
        if (!ch.scalingKeys.empty())
        {
            int frame = (time >= m_lastTime) ? std::get<2>(m_lastPositions[i]) : 0;
            while (frame < (int)ch.scalingKeys.size() - 1 &&
                   time >= (float)ch.scalingKeys[frame + 1].mTime)
                frame++;
            if (frame >= (int)ch.scalingKeys.size()) frame = 0;
            scale = ch.scalingKeys[frame].mValue;
            std::get<2>(m_lastPositions[i]) = frame;
        }

        // Build combined matrix (row-major, DirectX convention)
        aiMatrix4x4 mat(rotation.GetMatrix());
        mat.a1 *= scale.x; mat.b1 *= scale.x; mat.c1 *= scale.x;
        mat.a2 *= scale.y; mat.b2 *= scale.y; mat.c2 *= scale.y;
        mat.a3 *= scale.z; mat.b3 *= scale.z; mat.c3 *= scale.z;
        mat.a4  = position.x;
        mat.b4  = position.y;
        mat.c4  = position.z;
        mat.Transpose();

        it->second->localTransform = AssimpHelpers::FromMatrix(mat);
    }

    m_lastTime = time;
}

// ---------------------------------------------------------------------------

int Animation::frameIndexAt(float timeSec) const
{
    if (m_frames.empty() || m_duration <= 0.0f) return 0;
    float timeTicks = timeSec * m_ticksPerSecond;
    float time = fmodf(timeTicks, m_duration);
    float pct = time / m_duration;
    int idx = (int)((float)m_frames.size() * pct);
    if (idx < 0) idx = 0;
    if (idx >= (int)m_frames.size()) idx = (int)m_frames.size() - 1;
    return idx;
}

const std::vector<Matrix>& Animation::getTransforms(float timeSec) const
{
    static std::vector<Matrix> empty;
    if (m_frames.empty()) return empty;
    return m_frames[frameIndexAt(timeSec)];
}

} // namespace DemoParticles
