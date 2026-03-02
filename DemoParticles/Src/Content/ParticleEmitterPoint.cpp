#include "pch.h"
#include "ParticleEmitterPoint.h"

#include "Camera/Camera.h"
#include "Gfx/GfxContext.h"

using namespace DirectX::SimpleMath;
using namespace DirectX;

namespace DemoParticles
{
    ParticleEmitterPoint::ParticleEmitterPoint(GfxDevice* device, std::string name)
        : IParticleEmitter(device, name, EmitterType::ET_Point)
    {
        m_emitterConstantBufferData.rotation = Matrix::CreateFromYawPitchRoll(0.0f, 0.0f, 0.0f);
        m_emitterConstantBufferData.position = Vector4(0.0f, 0.0f, 0.0f, 1.0f);
        m_emitterConstantBufferData.maxSpawn = 100;
        m_emitterConstantBufferData.particleOrientation = 0;
        m_emitterConstantBufferData.particlesBaseSpeed = 1.0f;
        m_emitterConstantBufferData.particlesLifeSpan = 3.0f;
        m_emitterConstantBufferData.particlesMass = 1.0f;
        m_emitterConstantBufferData.colorStart = Color(1.0f, 0.0f, 0.0f, 1.0f);
        m_emitterConstantBufferData.colorEnd = Color(1.0f, 0.0f, 0.0f, 1.0f);
        m_emitterConstantBufferData.particleSizeStart = 0.01f;
        m_emitterConstantBufferData.particleSizeEnd = 0.01f;
        m_emitterConstantBufferData.coneColatitude = 0.0f;
        m_emitterConstantBufferData.coneLongitude = 0.0f;
        m_emitterConstantBufferData.uvSprite = DirectX::SimpleMath::Vector4(0.0f, 0.0f, 512.0f / 2048.0f, 512.0f / 2048.0f);
    }

    void ParticleEmitterPoint::createDeviceDependentResources()
    {
        m_emitParticles = m_gfxDevice->CreateComputeShader();
        m_emitParticles->load(L"EmitParticlesPoint_CS.cso");

        GfxBufferDesc cbDesc;
        cbDesc.byteWidth = sizeof(EmitterPointConstantBuffer);
        cbDesc.usage     = GfxBufferUsage::ConstantBuffer;
        m_emitterConstantBuffer = m_gfxDevice->CreateBuffer(cbDesc);

        m_particleTexture1 = m_gfxDevice->LoadTextureDDS(L"particlesSheetPerso.dds");
    }

    void ParticleEmitterPoint::update(DX::StepTimer const& timer)
    {
        if (!m_enabled)
        {
            return;
        }

        if (m_emissionRate > 0.0f)
        {
            m_emissionRateAccumulation += m_emissionRate * (float)timer.GetElapsedSeconds();

            if (m_emissionRateAccumulation > 1.0f)
            {
                float integerPart = 0.0f;
                float fraction = modf(m_emissionRateAccumulation, &integerPart);
                m_emitterConstantBufferData.maxSpawn = (UINT)integerPart;
                m_emissionRateAccumulation = fraction;
            }
            else
            {
                m_emitterConstantBufferData.maxSpawn = 0;
            }
        }
        else
        {
            m_emitterConstantBufferData.maxSpawn = 0;
            m_emissionRateAccumulation = 0;
        }
    }

    void ParticleEmitterPoint::emit()
    {
        if (!m_enabled || m_emitterConstantBufferData.maxSpawn == 0)
        {
            return;
        }

        auto* ctx = m_gfxDevice->GetContext();
        ctx->UpdateConstantBuffer(m_emitterConstantBuffer.get(), &m_emitterConstantBufferData, sizeof(m_emitterConstantBufferData));
        ctx->BindConstantBuffer(4, m_emitterConstantBuffer.get(), GfxStage_CS);
        ctx->SetComputeShader(m_emitParticles.get());
        ctx->Dispatch(DX::align(m_emitterConstantBufferData.maxSpawn, 256) / 256, 1, 1);
        ctx->SetComputeShader(nullptr);
    }

    void ParticleEmitterPoint::RenderImGui(Camera* camera)
    {
        if (ImGui::TreeNode(toString().c_str()))
        {
            ImGui::Checkbox("Enabled", &m_enabled);

            ImGui::DragInt("uv X", &m_uvTileX, 1, 0, 2);
            ImGui::DragInt("uv y", &m_uvTileY, 1, 0, 0);

            m_emitterConstantBufferData.uvSprite = DirectX::SimpleMath::Vector4(m_uvTileX * 512.0f / 2048.0f, m_uvTileY * 512.0f / 2048.0f, 512.0f / 2048.0f, 512.0f / 2048.0f);
            ImGui::Image((ImTextureID)m_particleTexture1->GetNativeHandle(), ImVec2(64.0f, 64.0f), ImVec2(m_emitterConstantBufferData.uvSprite.x, m_emitterConstantBufferData.uvSprite.y), ImVec2(m_emitterConstantBufferData.uvSprite.x + m_emitterConstantBufferData.uvSprite.z, m_emitterConstantBufferData.uvSprite.y + m_emitterConstantBufferData.uvSprite.w));

            ImGui::DragFloat("Emission Rate", (float*)&m_emissionRate, 1.0f, 0.0f, 10000000.0f);
            const char* orientationItems[] = { "Billboard", "Backed Normal", "Direction" };
            ImGui::Combo("Particles orientation", (int*)&m_emitterConstantBufferData.particleOrientation, orientationItems, 3);
            ImGui::DragFloat("Base speed", &m_emitterConstantBufferData.particlesBaseSpeed, 0.1f, 0.0f, 100.0f);
            ImGui::DragFloat("LifeSpan", &m_emitterConstantBufferData.particlesLifeSpan, 0.1f, -1.0f, 100.0f);
            ImGui::DragFloat("Mass", &m_emitterConstantBufferData.particlesMass, 0.1f, 0.0f, 100.0f);
            ImGui::ColorEdit4("Color Start", (float*)&m_emitterConstantBufferData.colorStart);
            ImGui::ColorEdit4("Color End", (float*)&m_emitterConstantBufferData.colorEnd);
            ImGui::DragFloat("Size Start", &m_emitterConstantBufferData.particleSizeStart, 0.01f, 0.0f, 10.0f);
            ImGui::DragFloat("Size End", &m_emitterConstantBufferData.particleSizeEnd, 0.01f, 0.0f, 10.0f);
            ImGui::SliderAngle("Cone Colatitude", &m_emitterConstantBufferData.coneColatitude, 0.0f, 360.0f);
            ImGui::SliderAngle("Cone Longitude", &m_emitterConstantBufferData.coneLongitude, 0.0f, 360.0f);

            float scale[3];
            ImGuizmo::DecomposeMatrixToComponents(m_worldf, (float*)&m_emitterConstantBufferData.position, (float*)&m_emitterRotation, scale);
            ImGui::DragFloat3("Position", (float*)&m_emitterConstantBufferData.position, 0.01f);
            ImGui::DragFloat3("Rotation", (float*)&m_emitterRotation);
            ImGuizmo::RecomposeMatrixFromComponents((float*)&m_emitterConstantBufferData.position, (float*)&m_emitterRotation, scale, m_worldf);

            if (!m_enabled)
            {
                m_guizmoHidden = true;
            }

            if (ImGui::RadioButton("None", m_guizmoHidden))
            {
                m_guizmoHidden = true;
            }
            ImGui::SameLine();

            static float snap[3] = { 0.1f, 0.1f, 0.1f };
            static float angleSnap[3] = { 1.0f, 1.0f, 1.0f };
            if (ImGui::RadioButton("Translate", m_guizmoOperation == ImGuizmo::TRANSLATE && m_guizmoHidden == false))
            {
                m_guizmoOperation = ImGuizmo::TRANSLATE;
                m_guizmoHidden = false;
            }
            ImGui::SameLine();
            if (ImGui::RadioButton("Rotate", m_guizmoOperation == ImGuizmo::ROTATE && m_guizmoHidden == false))
            {
                m_guizmoOperation = ImGuizmo::ROTATE;
                m_guizmoHidden = false;
            }

            if (m_guizmoHidden == false)
            {
                if (ImGui::RadioButton("Local", m_guizmoMode == ImGuizmo::LOCAL))
                {
                    m_guizmoMode = ImGuizmo::LOCAL;
                }
                ImGui::SameLine();
                if (ImGui::RadioButton("World", m_guizmoMode == ImGuizmo::WORLD))
                {
                    m_guizmoMode = ImGuizmo::WORLD;
                }

                ImGuizmo::SetID(m_guizmoUniqueID);

                ImGuiIO& io = ImGui::GetIO();
                ImGuizmo::SetRect(0, 0, io.DisplaySize.x, io.DisplaySize.y);

                ImGuizmo::Manipulate(&camera->getView().m[0][0], &camera->getProjection().m[0][0], m_guizmoOperation, m_guizmoMode, m_worldf, nullptr, m_guizmoOperation == ImGuizmo::TRANSLATE ? nullptr : angleSnap);

                ImGuizmo::DecomposeMatrixToComponentsRadians(m_worldf, (float*)&m_emitterConstantBufferData.position, (float*)&m_emitterRotation, scale);

                m_emitterConstantBufferData.rotation = Matrix::CreateRotationX(m_emitterRotation.x) * Matrix::CreateRotationY(m_emitterRotation.y) * Matrix::CreateRotationZ(m_emitterRotation.z);
            }

            ImGui::TreePop();
        }
    }

    void ParticleEmitterPoint::save(json& file)
    {
        file["Type"] = m_type;
        file["Name"] = m_name;
        file["Enabled"] = m_enabled;
        file["uvTileX"] = m_uvTileX;
        file["uvTileY"] = m_uvTileY;
        file["EmissionRate"] = m_emissionRate;
        file["Position"] = { m_emitterConstantBufferData.position.x, m_emitterConstantBufferData.position.y, m_emitterConstantBufferData.position.z, m_emitterConstantBufferData.position.w };
        file["Particles orientation"] = m_emitterConstantBufferData.particleOrientation;
        file["Base speed"] = m_emitterConstantBufferData.particlesBaseSpeed;
        file["LifeSpan"] = m_emitterConstantBufferData.particlesLifeSpan;
        file["Mass"] = m_emitterConstantBufferData.particlesMass;
        file["Color"] = { m_emitterConstantBufferData.colorStart.R(), m_emitterConstantBufferData.colorStart.G(), m_emitterConstantBufferData.colorStart.B(), m_emitterConstantBufferData.colorStart.A() };
        file["Color end"] = { m_emitterConstantBufferData.colorEnd.R(), m_emitterConstantBufferData.colorEnd.G(), m_emitterConstantBufferData.colorEnd.B(), m_emitterConstantBufferData.colorEnd.A() };
        file["Size start"] = m_emitterConstantBufferData.particleSizeStart;
        file["Size end"] = m_emitterConstantBufferData.particleSizeEnd;
        file["Cone Colatitude"] = m_emitterConstantBufferData.coneColatitude;
        file["Cone Longitude"] = m_emitterConstantBufferData.coneLongitude;
        file["Rotation"] = { m_emitterRotation.x, m_emitterRotation.y, m_emitterRotation.z };
    }

    void ParticleEmitterPoint::load(json& file)
    {
        m_enabled                                     = file.value("Enabled", false);
        m_uvTileX                                     = file["uvTileX"];
        m_uvTileY                                     = file["uvTileY"];
        m_emissionRate                                = file["EmissionRate"];
        std::vector<float> position                   = file["Position"];
        m_emitterConstantBufferData.position = Vector4(&position[0]);
        m_emitterConstantBufferData.particleOrientation = file["Particles orientation"];
        m_emitterConstantBufferData.particlesBaseSpeed   = file["Base speed"];
        m_emitterConstantBufferData.particlesLifeSpan    = file["LifeSpan"];
        m_emitterConstantBufferData.particlesMass        = file["Mass"];
        std::vector<float> color = file["Color"];
        m_emitterConstantBufferData.colorStart = Vector4(&color[0]);
        std::vector<float> colorEnd = file["Color end"];
        m_emitterConstantBufferData.colorEnd = Vector4(&colorEnd[0]);
        m_emitterConstantBufferData.particleSizeStart = file["Size start"];
        m_emitterConstantBufferData.particleSizeEnd   = file["Size end"];
        m_emitterConstantBufferData.coneColatitude    = file["Cone Colatitude"];
        m_emitterConstantBufferData.coneLongitude     = file["Cone Longitude"];
        std::vector<float> rotation                   = file["Rotation"];
        m_emitterRotation = Vector3(&rotation[0]);

        m_emitterConstantBufferData.rotation = Matrix::CreateRotationX(m_emitterRotation.x) * Matrix::CreateRotationY(m_emitterRotation.y) * Matrix::CreateRotationZ(m_emitterRotation.z);

        float scale[3] = { 1.0f, 1.0f, 1.0f };
        ImGuizmo::RecomposeMatrixFromComponentsRadians((float*)&m_emitterConstantBufferData.position, (float*)&m_emitterRotation, scale, m_worldf);
    }

    std::string ParticleEmitterPoint::toString()
    {
        return std::string("(Point)") + m_name;
    }

}
