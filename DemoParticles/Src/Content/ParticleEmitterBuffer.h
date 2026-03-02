#pragma once
#include "IParticleEmitter.h"

#include "ShaderStructures.h"
#include "Gfx/GfxShader.h"
#include "Gfx/GfxBuffer.h"

namespace DemoParticles
{
    class ParticleEmitterBuffer : public IParticleEmitter
    {
    public:
        ParticleEmitterBuffer(GfxDevice* device, std::string name);

        virtual void createDeviceDependentResources() override;

        virtual void update(DX::StepTimer const& timer) override;
        virtual void emit() override;
        virtual void RenderImGui(Camera* camera) override;
        virtual void reset() override;
        virtual void save(json& file) override;
        virtual void load(json& file) override;
        virtual std::string toString() override;

        void setBuffer(GfxBuffer* buffer) { m_buffer = buffer; }
        void setIndirectArgsBuffer(GfxBuffer* indirectArgsBuffer) { m_indirectArgsBuffer = indirectArgsBuffer; }

    private:

        std::unique_ptr<GfxComputeShader>                   m_emitFromBufferParticles;

        EmitterFromBufferConstantBuffer                     m_emitterConstantBufferData;
        std::unique_ptr<GfxBuffer>                          m_emitterConstantBuffer;

        // Non-owning pointers — owned by SceneMenger (baked buffer)
        GfxBuffer* m_buffer = nullptr;
        GfxBuffer* m_indirectArgsBuffer = nullptr;

        bool m_needEmit = false;
    };
}
