#pragma once

#include "Common\StepTimer.h"
#include "Gfx/GfxDevice.h"

using json = nlohmann::json;

namespace DemoParticles
{
    class Camera;

    class IRenderable
    {
    public:

        IRenderable(GfxDevice* device);
        virtual ~IRenderable();

        virtual void createDeviceDependentResources() = 0;
        virtual void createWindowSizeDependentResources() = 0;
        virtual void releaseDeviceDependentResources() = 0;

        virtual void update(DX::StepTimer const& timer, Camera* camera = nullptr) = 0;
        virtual void render() = 0;
        virtual void RenderImGui(Camera* camera) { (void)camera; }
        virtual void save(json& file) { (void)file; }
        virtual void load(json& file) { (void)file; }

    protected:

        GfxDevice* m_gfxDevice;

    };
}
