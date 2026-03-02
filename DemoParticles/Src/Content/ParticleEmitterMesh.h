#pragma once
#include "IParticleEmitter.h"

#include "ShaderStructures.h"
#include "Gfx/GfxShader.h"
#include "Gfx/GfxBuffer.h"
#include "Gfx/GfxTexture.h"

namespace DemoParticles
{
    class Model;
    class ModelLoader;

    class ParticleEmitterMesh : public IParticleEmitter
    {
    public:
        ParticleEmitterMesh(GfxDevice* device, std::string name);

        virtual void createDeviceDependentResources() override;

        virtual void update(DX::StepTimer const& timer) override;
        virtual void emit() override;
        virtual void RenderImGui(Camera* camera) override;
        virtual void save(json& file) override;
        virtual void load(json& file) override;
        virtual std::string toString() override;

    private:

        std::unique_ptr<ModelLoader> m_modelLoader;
        std::unique_ptr<Model>       m_model;
        // Mesh SRV stays as ComPtr — ModelMesh owns it (partially migrated dependency)
        Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_meshSRV;

        std::unique_ptr<GfxComputeShader>                   m_emitParticles;

        EmitterMeshConstantBuffer                           m_emitterConstantBufferData;
        std::unique_ptr<GfxBuffer>                          m_emitterConstantBuffer;

        float m_emissionRate = 100000.0f;
        float m_emissionRateAccumulation = 0.0f;

        DirectX::SimpleMath::Vector3 m_scale    = DirectX::SimpleMath::Vector3(1.0f, 1.0f, 1.0f);
        DirectX::SimpleMath::Vector3 m_position = DirectX::SimpleMath::Vector3(0.0f, 0.0f, 0.0f);
        DirectX::SimpleMath::Vector3 m_rotation = DirectX::SimpleMath::Vector3(0.0f, 0.0f, 0.0f);

        float m_worldf[16] =
        { 1.f, 0.f, 0.f, 0.f,
          0.f, 1.f, 0.f, 0.f,
          0.f, 0.f, 1.f, 0.f,
          0.f, 0.f, 0.f, 1.f };

        bool m_guizmoHidden = true;
        ImGuizmo::OPERATION m_guizmoOperation = ImGuizmo::TRANSLATE;
        ImGuizmo::MODE m_guizmoMode = ImGuizmo::WORLD;

        int m_currentMeshPart = 0;

        std::unique_ptr<GfxTexture2D>                       m_particleTexture1;
        int m_uvTileX = 0;
        int m_uvTileY = 0;
    };
}
