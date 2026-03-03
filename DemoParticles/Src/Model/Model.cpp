#include "pch.h"
#include "Model.h"

namespace DemoParticles
{

ModelMesh& Model::addMesh()
{
    m_meshes.emplace_back(std::make_unique<ModelMesh>());
    return *m_meshes.back();
}

ModelSkeleton* Model::initSkeleton()
{
    m_skeleton = std::make_unique<ModelSkeleton>();
    return m_skeleton.get();
}

} // namespace DemoParticles
