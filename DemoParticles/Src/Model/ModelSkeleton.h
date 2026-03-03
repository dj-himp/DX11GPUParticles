#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <SimpleMath.h>

struct aiScene;
struct aiNode;

namespace DemoParticles
{

struct Bone;
class Animation;

class ModelSkeleton
{
public:
    ModelSkeleton();
    ~ModelSkeleton();

    // Builds bone hierarchy and pre-computes all animation frames.
    // Must be called before getTransforms().
    bool init(const aiScene* scene);

    bool         hasBones()          const { return !m_bones.empty(); }
    size_t       getAnimationCount() const { return m_animations.size(); }
    void         setAnimation(int index);
    int          getBoneIndex(const std::string& name) const;

    // Returns the bone transforms for the given time (seconds), current animation.
    const std::vector<DirectX::SimpleMath::Matrix>& getTransforms(float timeSec);

private:
    Bone* buildTree(aiNode* node, Bone* parent);
    void  computeGlobal(Bone* bone);
    void  updateTransforms(Bone* node);

    Bone*                                         m_skeleton = nullptr;
    std::map<std::string, std::unique_ptr<Bone>>  m_bonesByName;
    std::map<std::string, int>                    m_boneToIndex;
    std::vector<Bone*>                            m_bones;       // ordered by index
    std::vector<std::unique_ptr<Animation>>       m_animations;
    int                                           m_currentAnim = 0;
    int                                           m_uniqueNodeId = 0;
};

} // namespace DemoParticles
