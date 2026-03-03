#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <SimpleMath.h>

#include <assimp/anim.h>

namespace DemoParticles
{

struct Bone;

class Animation
{
    friend class ModelSkeleton;

public:
    explicit Animation(const aiAnimation* anim);

    // Returns the pre-cached bone-transform array for the given time (seconds).
    const std::vector<DirectX::SimpleMath::Matrix>& getTransforms(float timeSec) const;

    float              getDuration()        const { return m_duration; }
    float              getTicksPerSecond()  const { return m_ticksPerSecond; }
    const std::string& getName()            const { return m_name; }

private:
    struct Channel
    {
        std::string               name;
        std::vector<aiVectorKey>  positionKeys;
        std::vector<aiQuatKey>    rotationKeys;
        std::vector<aiVectorKey>  scalingKeys;
    };

    // Updates bonesByName local transforms for a given time (seconds).
    // Called by ModelSkeleton during pre-computation.
    void evaluate(float timeSec,
                  std::map<std::string, std::unique_ptr<Bone>>& bonesByName);

    int frameIndexAt(float timeSec) const;

    std::string              m_name;
    float                    m_ticksPerSecond = 1.0f;
    float                    m_duration       = 0.0f;
    std::vector<Channel>     m_channels;

    // Incremental search state (used during pre-computation)
    float                                    m_lastTime = 0.0f;
    std::vector<std::tuple<int, int, int>>   m_lastPositions;

    // Pre-evaluated: m_frames[frameIdx][boneIdx] = final bone matrix
    std::vector<std::vector<DirectX::SimpleMath::Matrix>> m_frames;
};

} // namespace DemoParticles
