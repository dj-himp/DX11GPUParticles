#pragma once

#include <string>
#include <vector>
#include <SimpleMath.h>

namespace DemoParticles
{

struct Bone
{
    std::string                        name;
    DirectX::SimpleMath::Matrix        offset;
    DirectX::SimpleMath::Matrix        localTransform;
    DirectX::SimpleMath::Matrix        globalTransform;
    DirectX::SimpleMath::Matrix        originalLocalTransform;
    Bone*                              parent   = nullptr;
    std::vector<Bone*>                 children;
};

} // namespace DemoParticles
