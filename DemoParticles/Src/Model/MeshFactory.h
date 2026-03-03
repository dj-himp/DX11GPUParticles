#pragma once

#include "Gfx/GfxShader.h"  // GfxInputElement

namespace DemoParticles
{
    class GfxDevice;
    class Model;

    class MeshFactory
    {
    public:

        static MeshFactory& getInstance();

        void setGfxDevice(GfxDevice* device) { m_gfxDevice = device; }

        std::unique_ptr<Model> createAxis();
        std::unique_ptr<Model> createQuad();
        std::unique_ptr<Model> createFrustum(const std::vector<DirectX::SimpleMath::Vector3> corners);

        const std::vector<GfxInputElement>& getVertexElements() const { return m_vertexElements; }
        uint32_t getVertexStride() const { return m_vertexStride; }

    private:
        MeshFactory();

        GfxDevice* m_gfxDevice = nullptr;

        std::vector<GfxInputElement> m_vertexElements;
        uint32_t m_vertexStride = 0;
    };
}
