#pragma once

#include <vector>
#include <memory>
#include <SimpleMath.h>
#include "ModelMesh.h"
#include "ModelSkeleton.h"
#include "Gfx/GfxShader.h"   // GfxInputElement

namespace DemoParticles
{

class Model
{
public:
    Model() = default;

    // Mesh parts
    ModelMesh& addMesh();
    size_t     getMeshCount()  const { return m_meshes.size(); }
    ModelMesh& getMesh(size_t i)     { return *m_meshes[i]; }

    // Vertex layout (shared by all mesh parts)
    void setVertexStride(size_t s)                         { m_vertexStride = s; }
    size_t getVertexStride()                         const { return m_vertexStride; }
    void setInputElements(std::vector<GfxInputElement> e)  { m_inputElements = std::move(e); }
    const std::vector<GfxInputElement>& getInputElements() const { return m_inputElements; }

    // Animation
    bool           isAnimated()  const { return m_isAnimated; }
    void           setAnimated(bool a) { m_isAnimated = a; }
    ModelSkeleton* getSkeleton()       { return m_skeleton.get(); }
    ModelSkeleton* initSkeleton();     // creates + returns m_skeleton

    // Bounding box
    void setAabb(DirectX::SimpleMath::Vector3 mn, DirectX::SimpleMath::Vector3 mx)
    { m_aabbMin = mn; m_aabbMax = mx; }
    DirectX::SimpleMath::Vector3 getAabbMin() const { return m_aabbMin; }
    DirectX::SimpleMath::Vector3 getAabbMax() const { return m_aabbMax; }

private:
    std::vector<std::unique_ptr<ModelMesh>> m_meshes;
    std::unique_ptr<ModelSkeleton>          m_skeleton;
    std::vector<GfxInputElement>            m_inputElements;
    size_t                                  m_vertexStride = 0;
    bool                                    m_isAnimated   = false;
    DirectX::SimpleMath::Vector3            m_aabbMin;
    DirectX::SimpleMath::Vector3            m_aabbMax;
};

} // namespace DemoParticles
