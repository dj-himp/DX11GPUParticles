#pragma once
#include "IRenderable.h"

#include "ShaderStructures.h"
#include "Gfx/GfxShader.h"
#include "Gfx/GfxBuffer.h"

namespace DemoParticles
{
    class GfxDevice;
    class Model;

    class DebugRenderer
    {
    public:

        static DebugRenderer& instance();

        void setGfxDevice(GfxDevice* device) { m_gfxDevice = device; }

        void release();

        void createDeviceDependentResources();
        void createWindowSizeDependentResources();

        void releaseDeviceDependentResources();

        void update(DX::StepTimer const& timer, Camera* camera = nullptr);

        void render();

        void pushBackModel(std::unique_ptr<Model> model, DirectX::SimpleMath::Matrix world = DirectX::SimpleMath::Matrix::Identity);

    private:

        GfxDevice* m_gfxDevice = nullptr;

        DebugRenderer();

        struct DebugModel
        {
            std::unique_ptr<Model> m_model;
            DirectX::SimpleMath::Matrix m_world;

            DebugModel(std::unique_ptr<Model> model, DirectX::SimpleMath::Matrix world)
            {
                m_model = std::move(model);
                m_world = world;
            }
        };

        void renderDebugModel(DebugModel& debugModel);

        std::vector<DebugModel> m_models;

        WorldConstantBuffer                  m_constantBufferData;
        std::unique_ptr<GfxBuffer>           m_constantBuffer;
        std::unique_ptr<GfxVertexShader>     m_debugVS;
        std::unique_ptr<GfxPixelShader>      m_debugPS;
    };
}
