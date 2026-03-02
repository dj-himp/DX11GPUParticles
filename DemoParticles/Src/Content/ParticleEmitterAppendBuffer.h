#pragma once
#include "IParticleEmitter.h"

#include "ShaderStructures.h"
#include "Gfx/GfxShader.h"
#include "Gfx/GfxBuffer.h"
#include "Gfx/GfxTexture.h"

namespace DemoParticles
{
    class ParticleEmitterAppendBuffer : public IParticleEmitter
    {
    public:
        ParticleEmitterAppendBuffer(GfxDevice* device, std::string name);

        virtual void createDeviceDependentResources() override;

        virtual void update(DX::StepTimer const& timer) override;
        virtual void emit() override;
        virtual void RenderImGui(Camera* camera) override;
        virtual void reset() override;
        virtual void save(json& file) override;
        virtual void load(json& file) override;
        virtual std::string toString() override;

        void setAppendBuffer(GfxBuffer* buffer) { m_buffer = buffer; }
        void setIndirectArgsBuffer(GfxBuffer* indirectArgsBuffer) { m_indirectArgsBuffer = indirectArgsBuffer; }

    private:

        std::unique_ptr<GfxComputeShader>                   m_emitFromBufferParticles;

        EmitterFromBufferConstantBuffer                     m_emitterConstantBufferData;
        std::unique_ptr<GfxBuffer>                          m_emitterConstantBuffer;

        // Non-owning pointers — owned by RenderModelAndEmitBuffer
        GfxBuffer* m_buffer = nullptr;
        GfxBuffer* m_indirectArgsBuffer = nullptr;

        float m_emitDelay = 1.0f / 60.0f;
        float m_currentDelay = 0.0f;

        std::unique_ptr<GfxTexture2D>                       m_particleTexture1;
        int m_uvTileX = 0;
        int m_uvTileY = 0;
    };
}
