#pragma once

#include "IRenderable.h"
#include "IParticleEmitter.h"

#include "Content/ShaderStructures.h"
#include "Common/FGAParser.h"
#include "Gfx/GfxShader.h"
#include "Gfx/GfxBuffer.h"
#include "Gfx/GfxTexture.h"

using json = nlohmann::json;

namespace DemoParticles
{
    class IParticleEmitter;
    class RenderModelAndEmitBuffer;
    class ParticleAttractor;

    class RenderParticles : public IRenderable
    {
    public:
        RenderParticles(GfxDevice* device);

        virtual void createDeviceDependentResources() override;
        virtual void createWindowSizeDependentResources() override;
        virtual void releaseDeviceDependentResources() override;

        virtual void update(DX::StepTimer const& timer, Camera* camera = nullptr) override;
        virtual void render() override;
        virtual void RenderImGui(Camera* camera) override;
        virtual void save(json& file) override;
        virtual void load(json& file) override;

        // Bake render targets from SceneMenger
        void setBakeRenderTargets(GfxRenderTarget* positionRT, GfxRenderTarget* normalRT);
        void setBakedParticleBuffer(GfxBuffer* bakedParticleBuffer) { m_bakedParticlesBuffer = bakedParticleBuffer; }
        void setBakedIndirectArgs(GfxBuffer* bakedIndirectArgsBuffer) { m_bakedIndirectArgsBuffer = bakedIndirectArgsBuffer; }

        int getCurrentParticlesCount() { return m_currentParticlesCount; }
    private:

        void resetParticles();
        void emitParticles();
        void simulateParticles();
        void addEmitter(EmitterType type, std::string name);
        void addAttractor(std::string name);

        void initForceField();
        void initTextures();
        void updateForceField();
        void renderForceField();

        std::unique_ptr<GfxVertexShader>            m_renderParticleVS;
        std::unique_ptr<GfxGeometryShader>          m_renderParticleGS;
        std::unique_ptr<GfxPixelShader>             m_renderParticlePS;
        std::unique_ptr<GfxGeometryShader>          m_renderParticleLineGS;

        UINT                                        m_vertexStride = 0;

        WorldConstantBuffer                         m_worldConstantBufferData;
        std::unique_ptr<GfxBuffer>                  m_worldConstantBuffer;

        DirectX::SimpleMath::Matrix                 m_world;

        // Bake render targets — non-owning (owned by SceneMenger)
        GfxRenderTarget* m_positionRT = nullptr;
        GfxRenderTarget* m_normalRT   = nullptr;

        int m_nbParticles  = 0;
        int m_maxParticles = 2000 * 1024;

        std::unique_ptr<GfxBuffer>                  m_particleBuffer;
        std::unique_ptr<GfxBuffer>                  m_deadListBuffer;

        std::unique_ptr<GfxBuffer>                  m_aliveIndexBuffer[2];
        int                                         m_currentAliveBuffer = 0;

        std::unique_ptr<GfxBuffer>                  m_indirectDispatchArgsBuffer[2];

        std::unique_ptr<GfxComputeShader>           m_initDeadListShader;

        std::unique_ptr<GfxBuffer>                  m_deadListCountConstantBuffer;
        std::unique_ptr<GfxBuffer>                  m_aliveListCountConstantBuffer;

        std::unique_ptr<GfxBuffer>                  m_indirectDrawArgsBuffer;

        std::unique_ptr<GfxComputeShader>           m_simulateShader;
        std::unique_ptr<GfxComputeShader>           m_initSimulateDispatchArgsShader;

        std::unique_ptr<GfxBuffer>                  m_initSimulateDispatchArgsBuffer;
        InitIndirectComputeArgs1DConstantBuffer      m_initSimulateDispatchArgsData;

        // Non-owning — owned by SceneMenger (baking)
        GfxBuffer* m_bakedParticlesBuffer    = nullptr;
        GfxBuffer* m_bakedIndirectArgsBuffer = nullptr;

        ParticlesGlobalsConstantBuffer              m_particlesGlobalSettingsBufferData;
        std::unique_ptr<GfxBuffer>                  m_particlesGlobalSettingsBuffer;

        SimulateParticlesConstantBuffer             m_simulateParticlesBufferData;
        std::unique_ptr<GfxBuffer>                  m_simulateParticlesBuffer;

        std::vector<std::unique_ptr<ParticleAttractor>>  m_attractorList;
        std::unique_ptr<GfxBuffer>                  m_attractorsBuffer;

        bool m_resetParticles = true;

        std::unique_ptr<GfxTexture2D>               m_noiseTexture;

        std::vector<std::unique_ptr<IParticleEmitter>>   m_particleEmitters;

        // Force field
        std::unique_ptr<GfxTexture3D>               m_forceFieldTexture;
        FGAParser::FGAContent                       m_content;
        std::unique_ptr<GfxVertexShader>            m_renderForceFieldVS;
        std::unique_ptr<GfxGeometryShader>          m_renderForceFieldGS;
        std::unique_ptr<GfxPixelShader>             m_renderForceFieldPS;
        RenderForceFieldConstantBuffer              m_renderForceFieldConstantBufferData;
        std::unique_ptr<GfxBuffer>                  m_renderForceFieldConstantBuffer;
        bool                                        m_renderForceField = false;
        int                                         m_forceFieldSampleMode = 0;

        struct ForceField
        {
            std::string m_fileName;
            FGAParser::FGAContent m_content;
            bool m_loaded = false;

            ForceField(std::string fileName) { m_fileName = fileName; }
        };

        std::vector<ForceField>                     m_forceFieldList;
        std::string                                 m_currentForceField = "VF_Vortex.fga";
        size_t                                      m_currentlyLoadedForceField = 0;

        bool m_sortParticles = false;

        std::string m_emitterNameToDelete;
        std::string m_attractorNameToDelete;

        int m_currentParticlesCount = 0;
        bool m_measureParticlesCount = false;
        const int m_updateParticlesCountDelay = 1;
        int m_updateParticlesCountBeginTime = 0;

        std::unique_ptr<RenderModelAndEmitBuffer>   m_modelToEmit;
        bool m_modelToEmitEnabled = false;

        std::unique_ptr<GfxTexture2D>               m_particleTexture1;

        // Counter staging buffer (for particle count readback)
        std::unique_ptr<GfxBuffer>                  m_counterStagingBuffer;
    };
}
