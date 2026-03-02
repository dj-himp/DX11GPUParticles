#include "pch.h"
#include "RenderParticles.h"

#include "Gfx/GfxContext.h"
#include "Gfx/DX11/DX11Device.h"
#include "Gfx/DX11/DX11Buffer.h"
#include "Gfx/DX11/DX11Texture.h"
#include "Gfx/DX11/DX11Shader.h"

#include "Camera/Camera.h"
#include "Content/DebugRenderer.h"
#include "Model/MeshFactory.h"
#include "Model/Model.h"
#include "ParticleEmitterSphere.h"
#include "ParticleEmitterPoint.h"
#include "ParticleEmitterCube.h"
#include "ParticleEmitterBuffer.h"
#include "ParticleEmitterMesh.h"
#include "Content/RenderModelAndEmitBuffer.h"
#include "ParticleEmitterAppendBuffer.h"
#include "ParticleAttractor.h"

#include <filesystem>

using namespace DirectX;
using namespace DirectX::SimpleMath;

namespace DemoParticles
{
    RenderParticles::RenderParticles(GfxDevice* device)
        : IRenderable(device)
    {
        m_simulateParticlesBufferData.aizamaParams1 = Vector4(0.41f, 0.45f, 0.27f, 6.5f);
        m_simulateParticlesBufferData.aizamaParams2 = Vector4(0.75f, 3.0f, 0.0f, 0.0f);
        m_simulateParticlesBufferData.lorenzParams1 = Vector4(10.0f, 8.0f/3.0f, 10.0f, 0.0f);
        m_simulateParticlesBufferData.dragCoefficient = 0.001f;
        m_simulateParticlesBufferData.curlScale = 1.0f;
        m_simulateParticlesBufferData.curlNoiseFactor = 1.0f;
        m_simulateParticlesBufferData.forceFieldForceScale = 1.0f;
        m_simulateParticlesBufferData.forceFieldIntensity = 1.0f;

        for (const auto& file : std::filesystem::directory_iterator("."))
        {
            if (file.path().extension().compare(".fga") == 0 || file.path().extension().compare(".vf") == 0)
            {
                m_forceFieldList.emplace_back(file.path().filename().string());
            }
        }

        m_modelToEmit = std::make_unique<RenderModelAndEmitBuffer>(device);
    }

    void RenderParticles::createDeviceDependentResources()
    {
        // MAIN PARTICLE POOL
        {
            GfxBufferDesc desc;
            desc.byteWidth       = sizeof(Particle) * m_maxParticles;
            desc.structureStride = sizeof(Particle);
            desc.usage           = GfxBufferUsage::StructuredReadWrite;
            desc.debugName       = "ParticleBuffer";
            m_particleBuffer = m_gfxDevice->CreateBuffer(desc);
        }

        // DEAD LIST
        {
            GfxBufferDesc desc;
            desc.byteWidth       = sizeof(UINT) * m_maxParticles;
            desc.structureStride = sizeof(UINT);
            desc.usage           = GfxBufferUsage::AppendConsume;
            desc.debugName       = "DeadListBuffer";
            m_deadListBuffer = m_gfxDevice->CreateBuffer(desc);
        }

        // ALIVE PARTICLE INDEX BUFFERS (double-buffered)
        for (int i = 0; i < 2; ++i)
        {
            GfxBufferDesc desc;
            desc.byteWidth       = sizeof(ParticleIndexElement) * m_maxParticles;
            desc.structureStride = sizeof(ParticleIndexElement);
            desc.usage           = GfxBufferUsage::AppendConsume;
            desc.debugName       = (i == 0) ? "AliveIndexBuffer0" : "AliveIndexBuffer1";
            m_aliveIndexBuffer[i] = m_gfxDevice->CreateBuffer(desc);
        }

        // INIT DEAD LIST SHADER
        m_initDeadListShader = m_gfxDevice->CreateComputeShader();
        m_initDeadListShader->load(L"ResetParticles_CS.cso");

        // DEAD LIST COUNT CONSTANT BUFFER
        {
            GfxBufferDesc desc;
            desc.byteWidth = sizeof(DeadListCountConstantBuffer);
            desc.usage     = GfxBufferUsage::ConstantBuffer;
            desc.debugName = "DeadListCountCB";
            m_deadListCountConstantBuffer = m_gfxDevice->CreateBuffer(desc);
        }

        // ALIVE LIST COUNT CONSTANT BUFFER
        {
            GfxBufferDesc desc;
            desc.byteWidth = sizeof(DeadListCountConstantBuffer);
            desc.usage     = GfxBufferUsage::ConstantBuffer;
            desc.debugName = "AliveListCountCB";
            m_aliveListCountConstantBuffer = m_gfxDevice->CreateBuffer(desc);
        }

        // INDIRECT SIMULATE DISPATCH ARGS BUFFERS
        for (int i = 0; i < 2; ++i)
        {
            GfxBufferDesc desc;
            desc.byteWidth = 3 * sizeof(UINT);
            desc.usage     = GfxBufferUsage::IndirectArgs;
            desc.debugName = (i == 0) ? "IndirectDispatchArgs0" : "IndirectDispatchArgs1";
            m_indirectDispatchArgsBuffer[i] = m_gfxDevice->CreateBuffer(desc);
        }

        // INIT SIMULATE DISPATCH ARGS CONSTANT BUFFER
        {
            GfxBufferDesc desc;
            desc.byteWidth = sizeof(InitIndirectComputeArgs1DConstantBuffer);
            desc.usage     = GfxBufferUsage::ConstantBuffer;
            desc.debugName = "InitSimulateDispatchArgsCB";
            m_initSimulateDispatchArgsBuffer = m_gfxDevice->CreateBuffer(desc);
        }

        // INDIRECT DRAW ARGS BUFFER
        {
            GfxBufferDesc desc;
            desc.byteWidth = 5 * sizeof(UINT);
            desc.usage     = GfxBufferUsage::IndirectArgs;
            desc.debugName = "IndirectDrawArgsBuffer";
            m_indirectDrawArgsBuffer = m_gfxDevice->CreateBuffer(desc);
        }

        // PARTICLES GLOBAL SETTINGS CONSTANT BUFFER
        {
            GfxBufferDesc desc;
            desc.byteWidth = sizeof(ParticlesGlobalsConstantBuffer);
            desc.usage     = GfxBufferUsage::ConstantBuffer;
            desc.debugName = "ParticlesGlobalSettingsCB";
            m_particlesGlobalSettingsBuffer = m_gfxDevice->CreateBuffer(desc);
        }

        // SIMULATE PARTICLES CONSTANT BUFFER
        {
            GfxBufferDesc desc;
            desc.byteWidth = sizeof(SimulateParticlesConstantBuffer);
            desc.usage     = GfxBufferUsage::ConstantBuffer;
            desc.debugName = "SimulateParticlesCB";
            m_simulateParticlesBuffer = m_gfxDevice->CreateBuffer(desc);
        }

        // ATTRACTORS BUFFER (SRV-only structured buffer)
        {
            GfxBufferDesc desc;
            desc.byteWidth       = sizeof(Attractor) * MAX_ATTRACTORS;
            desc.structureStride = sizeof(Attractor);
            desc.usage           = GfxBufferUsage::StructuredReadWrite;
            desc.debugName       = "AttractorsBuffer";
            m_attractorsBuffer = m_gfxDevice->CreateBuffer(desc);
        }

        // NOISE TEXTURE
        m_noiseTexture = m_gfxDevice->LoadTextureDDS(L"noisy-texture-256x256.dds");

        // SIMULATE SHADER
        m_simulateShader = m_gfxDevice->CreateComputeShader();
        m_simulateShader->load(L"SimulateParticles_CS.cso");

        // INIT SIMULATE DISPATCH ARGS SHADER
        m_initSimulateDispatchArgsShader = m_gfxDevice->CreateComputeShader();
        m_initSimulateDispatchArgsShader->load(L"InitIndirectComputeArgs1D_CS.cso");

        // STAGING COUNTER BUFFER (for particle count readback)
        {
            GfxBufferDesc desc;
            desc.byteWidth = sizeof(UINT);
            desc.usage     = GfxBufferUsage::Staging;
            desc.debugName = "CounterStagingBuffer";
            m_counterStagingBuffer = m_gfxDevice->CreateBuffer(desc);
        }

        initForceField();
        initTextures();

        m_modelToEmit->createDeviceDependentResources();
    }

    void RenderParticles::createWindowSizeDependentResources()
    {
        m_modelToEmit->createWindowSizeDependentResources();
    }

    void RenderParticles::releaseDeviceDependentResources()
    {
    }

    void RenderParticles::update(DX::StepTimer const& timer, Camera* camera /*= nullptr*/)
    {
        if (!camera)
            assert(0);

        float scale = 0.01f;
        Vector3 volumeOffset = m_forceFieldList[m_currentlyLoadedForceField].m_content.boundMin;
        Vector3 volumeScale  = m_forceFieldList[m_currentlyLoadedForceField].m_content.boundMax - m_forceFieldList[m_currentlyLoadedForceField].m_content.boundMin;
        Matrix volume2World  = Matrix::CreateScale(volumeScale * scale) * Matrix::CreateTranslation(volumeOffset * scale);
        m_simulateParticlesBufferData.forceFieldWorld2Volume = volume2World.Invert();
        m_simulateParticlesBufferData.forceFieldWorld2Volume = m_simulateParticlesBufferData.forceFieldWorld2Volume.Transpose();

        for (auto&& emitter : m_particleEmitters)
        {
            emitter->update(timer);
        }

        if (m_renderForceField)
        {
            updateForceField();
        }

        if (timer.GetTotalSeconds() > m_updateParticlesCountBeginTime + m_updateParticlesCountDelay)
        {
            m_measureParticlesCount = true;
            m_updateParticlesCountBeginTime = (int)timer.GetTotalSeconds();
        }

        m_modelToEmit->setShowModel(m_modelToEmitEnabled);
        m_modelToEmit->update(timer);
    }

    void RenderParticles::render()
    {
        GpuProfiler::instance().beginTimestamp(GpuProfiler::TS_RenderToEmit);

        m_modelToEmit->render();

        GpuProfiler::instance().endTimestamp(GpuProfiler::TS_RenderToEmit);

        auto* ctx = m_gfxDevice->GetContext();

        ctx->UpdateConstantBuffer(m_particlesGlobalSettingsBuffer.get(), &m_particlesGlobalSettingsBufferData, sizeof(m_particlesGlobalSettingsBufferData));
        ctx->BindConstantBuffer(1, m_particlesGlobalSettingsBuffer.get(), GfxStage_VS | GfxStage_GS | GfxStage_PS | GfxStage_CS);

        if (m_resetParticles)
        {
            resetParticles();
            m_resetParticles = false;
        }

        GpuProfiler::instance().beginTimestamp(GpuProfiler::TS_Emit);
        emitParticles();
        GpuProfiler::instance().endTimestamp(GpuProfiler::TS_Emit);

        GpuProfiler::instance().beginTimestamp(GpuProfiler::TS_Simulate);
        simulateParticles();
        GpuProfiler::instance().endTimestamp(GpuProfiler::TS_Simulate);

        GpuProfiler::instance().beginTimestamp(GpuProfiler::TS_Sort);
        if (m_sortParticles)
        {
            ctx->SortStructuredBuffer(m_aliveIndexBuffer[m_currentAliveBuffer].get(), m_aliveListCountConstantBuffer.get(), m_maxParticles);
        }
        GpuProfiler::instance().endTimestamp(GpuProfiler::TS_Sort);

        GpuProfiler::instance().beginTimestamp(GpuProfiler::TS_Render);

        ctx->SetVertexShader(m_renderParticleVS.get());
        if (ParticlesGlobals::g_particleShape == 0)
        {
            ctx->SetGeometryShader(m_renderParticleGS.get());
        }
        else
        {
            ctx->SetGeometryShader(m_renderParticleLineGS.get());
        }
        ctx->SetPixelShader(m_renderParticlePS.get());

        ctx->SetTopology(GfxTopology::PointList);

        // Particles are drawn with no vertex buffer — VS reads from SRV
        // t0 = particle pool, t1 = alive index list (both bound to VS)
        ctx->BindVSSRV(0, m_particleBuffer.get());
        ctx->BindVSSRV(1, m_aliveIndexBuffer[m_currentAliveBuffer].get());
        ctx->BindConstantBuffer(3, m_aliveListCountConstantBuffer.get(), GfxStage_VS);

        // Render state based on blend mode
        GfxRenderStateDesc rsDesc;
        rsDesc.raster = ParticlesGlobals::g_cullNone ? GfxRasterPreset::CullNone : GfxRasterPreset::CullCCW;
        switch (ParticlesGlobals::g_blendMode)
        {
        case 0:
            rsDesc.blend = GfxBlendPreset::Opaque;
            rsDesc.depth = GfxDepthPreset::Default;
            break;
        case 1:
            rsDesc.blend = GfxBlendPreset::NonPremultiplied;
            rsDesc.depth = GfxDepthPreset::ReadOnly;
            break;
        case 2:
            rsDesc.blend = GfxBlendPreset::Additive;
            rsDesc.depth = GfxDepthPreset::None;
            break;
        case 3:
            rsDesc.blend = GfxBlendPreset::AlphaBlend;
            rsDesc.depth = GfxDepthPreset::Default;
            break;
        default:
            rsDesc.blend = GfxBlendPreset::Additive;
            rsDesc.depth = GfxDepthPreset::None;
            break;
        }
        ctx->SetRenderState(m_gfxDevice->GetRenderState(rsDesc));

        ctx->SetSampler(0, m_gfxDevice->GetSamplerState(GfxSamplerPreset::LinearClamp), GfxStage_PS);
        ctx->BindPSSRV(0, m_particleTexture1.get());

        ctx->DrawInstancedIndirect(m_indirectDrawArgsBuffer.get());

        ctx->UnbindPSSRV(0);
        // VS SRVs (slots 0,1) will be overwritten next frame; no explicit unbind in the Gfx API
        ctx->SetGeometryShader(nullptr);

        if (m_renderForceField)
        {
            renderForceField();
        }

        GpuProfiler::instance().endTimestamp(GpuProfiler::TS_Render);
    }

    void RenderParticles::RenderImGui(Camera* camera)
    {
        if (ImGui::CollapsingHeader("Renderers"))
        {
            ImGui::Checkbox("ModelToEmit enabled", &m_modelToEmitEnabled);

            m_modelToEmit->RenderImGui(camera);
        }
        if (ImGui::CollapsingHeader("Emitters"))
        {
            static EmitterType emitterType;
            if (ImGui::Button("Point"))
            {
                emitterType = EmitterType::ET_Point;
                ImGui::OpenPopup("Select name");
            }
            ImGui::SameLine();
            if (ImGui::Button("Sphere"))
            {
                emitterType = EmitterType::ET_Sphere;
                ImGui::OpenPopup("Select name");
            }
            ImGui::SameLine();
            if (ImGui::Button("Cube"))
            {
                emitterType = EmitterType::ET_Cube;
                ImGui::OpenPopup("Select name");
            }
            ImGui::SameLine();
            if (ImGui::Button("Buffer"))
            {
                emitterType = EmitterType::ET_Buffer;
                ImGui::OpenPopup("Select name");
            }
            ImGui::SameLine();
            if (ImGui::Button("Mesh"))
            {
                emitterType = EmitterType::ET_Mesh;
                ImGui::OpenPopup("Select name");
            }
            ImGui::SameLine();
            if (ImGui::Button("AppendBuffer"))
            {
                emitterType = EmitterType::ET_AppendBuffer;
                ImGui::OpenPopup("Select name");
            }

            if (ImGui::BeginPopupModal("Select name", NULL, ImGuiWindowFlags_AlwaysAutoResize))
            {
                static bool errorName = false;
                if (errorName)
                {
                    ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Name already exist");
                }
                static char name[10] = "0";
                ImGui::InputText("Name", name, IM_ARRAYSIZE(name));
                if (ImGui::Button("OK"))
                {
                    auto p = [this](auto const& emitter)
                    {
                        return emitter->getName() == name;
                    };
                    if (std::find_if(m_particleEmitters.begin(), m_particleEmitters.end(), p) != m_particleEmitters.end())
                    {
                        errorName = true;
                    }
                    else
                    {
                        ImGui::CloseCurrentPopup();
                        addEmitter(emitterType, name);
                        errorName = false;
                    }
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel"))
                {
                    ImGui::CloseCurrentPopup();
                    errorName = false;
                }
                ImGui::EndPopup();
            }

            ImGui::Separator();

            for (auto&& emitter : m_particleEmitters)
            {
                if (ImGui::Button(std::string("Delete " + emitter->getName()).c_str()))
                {
                    m_emitterNameToDelete = emitter->getName();
                    ImGui::OpenPopup("Delete");
                }
                emitter->RenderImGui(camera);
                ImGui::Separator();
            }
            if (ImGui::BeginPopupModal("Delete", NULL, ImGuiWindowFlags_AlwaysAutoResize))
            {
                ImGui::Text("Delete %s ? ", m_emitterNameToDelete.c_str());
                if (ImGui::Button("OK"))
                {
                    ImGui::CloseCurrentPopup();
                    m_particleEmitters.erase(std::remove_if(m_particleEmitters.begin(), m_particleEmitters.end(), [this](auto const& emitter) { return emitter->getName() == m_emitterNameToDelete; }));
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel"))
                {
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }
        }

        if (ImGui::CollapsingHeader("Attractors"))
        {
            if (m_attractorList.size() < MAX_ATTRACTORS)
            {
                if (ImGui::Button("Add"))
                {
                    ImGui::OpenPopup("Select attractor name");
                }
            }

            if (ImGui::BeginPopupModal("Select attractor name", NULL, ImGuiWindowFlags_AlwaysAutoResize))
            {
                static bool errorName = false;
                if (errorName)
                {
                    ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Name already exist");
                }
                static char name[10] = "0";
                ImGui::InputText("Name", name, IM_ARRAYSIZE(name));
                if (ImGui::Button("OK"))
                {
                    auto p = [this](auto const& attractor)
                    {
                        return attractor->getName() == name;
                    };
                    if (std::find_if(m_attractorList.begin(), m_attractorList.end(), p) != m_attractorList.end())
                    {
                        errorName = true;
                    }
                    else
                    {
                        ImGui::CloseCurrentPopup();
                        addAttractor(name);
                        errorName = false;
                    }
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel"))
                {
                    ImGui::CloseCurrentPopup();
                    errorName = false;
                }
                ImGui::EndPopup();
            }

            ImGui::Separator();
            for (auto&& attractor : m_attractorList)
            {
                if (ImGui::Button(std::string("Delete " + attractor->getName()).c_str()))
                {
                    m_attractorNameToDelete = attractor->getName();
                    ImGui::OpenPopup("Delete attractor");
                }
                attractor->RenderImGui(camera);
            }
            if (ImGui::BeginPopupModal("Delete attractor", NULL, ImGuiWindowFlags_AlwaysAutoResize))
            {
                ImGui::Text("Delete %s ? ", m_attractorNameToDelete.c_str());
                if (ImGui::Button("OK"))
                {
                    ImGui::CloseCurrentPopup();
                    m_attractorList.erase(std::remove_if(m_attractorList.begin(), m_attractorList.end(), [this](auto const& attractor) { return attractor->getName() == m_attractorNameToDelete; }));
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel"))
                {
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }
        }

        if (ImGui::CollapsingHeader("Simulation"))
        {
            if (ImGui::Button("Reset"))
            {
                resetParticles();
            }

            ImGui::Checkbox("Sorted", &m_sortParticles);

            if (ImGui::TreeNode("ForceField"))
            {
                ImGui::Checkbox("Enabled", (bool*)&m_simulateParticlesBufferData.addForceField);

                if (ImGui::BeginCombo("file", m_currentForceField.c_str()))
                {
                    for (int i = 0; i < (int)m_forceFieldList.size(); ++i)
                    {
                        bool isSelected = (m_currentForceField == m_forceFieldList[i].m_fileName);
                        if (ImGui::Selectable(m_forceFieldList[i].m_fileName.c_str(), isSelected))
                        {
                            m_currentForceField = m_forceFieldList[i].m_fileName;
                            initForceField();
                        }
                        if (isSelected)
                        {
                            ImGui::SetItemDefaultFocus();
                        }
                    }
                    ImGui::EndCombo();
                }

                const char* modes[] = { "Wrap", "Border", "Clamp" };
                ImGui::Combo("Sample Mode", &m_forceFieldSampleMode, modes, 3);

                ImGui::DragFloat("Force scale", &m_simulateParticlesBufferData.forceFieldForceScale);
                ImGui::DragFloat("Intensity", &m_simulateParticlesBufferData.forceFieldIntensity, 0.05f, 0.0f, 1.0f);
                ImGui::Checkbox("Render", &m_renderForceField);

                ImGui::TreePop();
            }

            if (ImGui::TreeNode("Aizama attractor"))
            {
                ImGui::Checkbox("Enabled", (bool*)&m_simulateParticlesBufferData.addAizama);

                ImGui::DragFloat4("abcd", (float*)&m_simulateParticlesBufferData.aizamaParams1, 0.1f);
                ImGui::DragFloat2("ef", (float*)&m_simulateParticlesBufferData.aizamaParams2, 0.1f);

                ImGui::TreePop();
            }

            if (ImGui::TreeNode("Lorenz attractor"))
            {
                ImGui::Checkbox("Enabled", (bool*)&m_simulateParticlesBufferData.addLorenz);

                ImGui::DragFloat3("abc", (float*)&m_simulateParticlesBufferData.lorenzParams1, 0.1f);

                ImGui::TreePop();
            }

            if (ImGui::TreeNode("Curl noise"))
            {
                ImGui::Checkbox("Enabled", (bool*)&m_simulateParticlesBufferData.addCurlNoise);
                ImGui::DragFloat("Scale", &m_simulateParticlesBufferData.curlScale, 0.005f, 1.0f, 1024.0f);
                ImGui::DragFloat("Noise factor", &m_simulateParticlesBufferData.curlNoiseFactor, 0.001f, 0.0f, 50.0f);

                ImGui::TreePop();
            }

            if (ImGui::TreeNode("Drag"))
            {
                ImGui::Checkbox("Enabled", (bool*)&m_simulateParticlesBufferData.addDrag);
                ImGui::DragFloat("Coefficient", &m_simulateParticlesBufferData.dragCoefficient, 0.001f, 0.0f);

                ImGui::TreePop();
            }
        }
    }

    void RenderParticles::setBakeRenderTargets(GfxRenderTarget* positionRT, GfxRenderTarget* normalRT)
    {
        m_positionRT = positionRT;
        m_normalRT   = normalRT;
    }

    void RenderParticles::resetParticles()
    {
        for (auto&& emitter : m_particleEmitters)
        {
            emitter->reset();
        }

        auto* ctx = m_gfxDevice->GetContext();

        // UAV slot 0: deadList APPEND, initialCount = 0 (reset counter)
        ctx->BindComputeUAV(0, m_deadListBuffer.get(), true, 0);
        // UAV slot 1: particleBuffer plain UAV, initialCount = -1 (preserve counter)
        ctx->BindComputeUAV(1, m_particleBuffer.get(), false, UINT32_MAX);
        // UAV slot 2: indirectDispatchArgs UAV, initialCount = -1
        ctx->BindComputeUAV(2, m_indirectDispatchArgsBuffer[m_currentAliveBuffer].get(), false, UINT32_MAX);

        ctx->SetComputeShader(m_initDeadListShader.get());
        ctx->Dispatch(DX::align(m_maxParticles, 256) / 256, 1, 1);
        ctx->SetComputeShader(nullptr);

        ctx->UnbindComputeUAV(0);
        ctx->UnbindComputeUAV(1);
        ctx->UnbindComputeUAV(2);
    }

    void RenderParticles::emitParticles()
    {
        auto* ctx = m_gfxDevice->GetContext();

        // Bind shared UAVs for all emitters: deadList(0), particleBuffer(1), aliveIndex(2), indirectDispatchArgs(3)
        ctx->BindComputeUAV(0, m_deadListBuffer.get(),                              true,  UINT32_MAX);
        ctx->BindComputeUAV(1, m_particleBuffer.get(),                              false, UINT32_MAX);
        ctx->BindComputeUAV(2, m_aliveIndexBuffer[m_currentAliveBuffer].get(),      true,  UINT32_MAX);
        ctx->BindComputeUAV(3, m_indirectDispatchArgsBuffer[m_currentAliveBuffer].get(), false, UINT32_MAX);

        for (auto&& emitter : m_particleEmitters)
        {
            // Copy the deadList counter into the deadListCount constant buffer
            ctx->CopyStructureCount(m_deadListCountConstantBuffer.get(), 0, m_deadListBuffer.get());
            ctx->BindConstantBuffer(2, m_deadListCountConstantBuffer.get(), GfxStage_CS);

            emitter->emit();
        }

        ctx->UnbindComputeUAV(0);
        ctx->UnbindComputeUAV(1);
        ctx->UnbindComputeUAV(2);
        ctx->UnbindComputeUAV(3);
    }

    void RenderParticles::simulateParticles()
    {
        auto* ctx = m_gfxDevice->GetContext();

        // Init indirect dispatch args (align)
        m_initSimulateDispatchArgsData.nbThreadGroupX = 256.0f;
        ctx->UpdateConstantBuffer(m_initSimulateDispatchArgsBuffer.get(), &m_initSimulateDispatchArgsData, sizeof(m_initSimulateDispatchArgsData));
        ctx->BindConstantBuffer(4, m_initSimulateDispatchArgsBuffer.get(), GfxStage_CS);

        ctx->BindComputeUAV(0, m_indirectDispatchArgsBuffer[m_currentAliveBuffer].get(), false, UINT32_MAX);
        ctx->SetComputeShader(m_initSimulateDispatchArgsShader.get());
        ctx->Dispatch(1, 1, 1);
        ctx->SetComputeShader(nullptr);
        ctx->UnbindComputeUAV(0);

        // Simulation
        m_simulateParticlesBufferData.nbAttractors = (UINT)m_attractorList.size();
        std::vector<Attractor> attractors;
        for (auto&& attractor : m_attractorList)
        {
            attractors.push_back(attractor->getAttractorParam());
        }

        ctx->UpdateConstantBuffer(m_simulateParticlesBuffer.get(), &m_simulateParticlesBufferData, sizeof(m_simulateParticlesBufferData));
        if (!attractors.empty())
        {
            // Update attractors buffer via raw DX11 context (structured buffer, not a constant buffer)
            auto* rawCtx = static_cast<DX11Device*>(m_gfxDevice)->GetRawContext();
            auto* dx11Buf = static_cast<DX11Buffer*>(m_attractorsBuffer.get());
            rawCtx->UpdateSubresource(dx11Buf->m_buffer.Get(), 0, nullptr, attractors.data(), 0, 0);
        }

        ctx->BindConstantBuffer(4, m_simulateParticlesBuffer.get(), GfxStage_CS);

        // Copy alive counter into constant buffer
        ctx->CopyStructureCount(m_aliveListCountConstantBuffer.get(), 0, m_aliveIndexBuffer[m_currentAliveBuffer].get());
        ctx->BindConstantBuffer(3, m_aliveListCountConstantBuffer.get(), GfxStage_CS);

        // UAVs for simulate shader:
        // slot 0: indirectDrawArgs
        // slot 1: aliveIndex next  (APPEND, initialCount=0)
        // slot 2: deadList (APPEND/CONSUME)
        // slot 3: particleBuffer
        // slot 4: aliveIndex current (APPEND/CONSUME, read)
        // slot 5: indirectDispatchArgs next
        ctx->BindComputeUAV(0, m_indirectDrawArgsBuffer.get(),                               false, UINT32_MAX);
        ctx->BindComputeUAV(1, m_aliveIndexBuffer[(m_currentAliveBuffer + 1) % 2].get(),     true,  0);
        ctx->BindComputeUAV(2, m_deadListBuffer.get(),                                        true,  UINT32_MAX);
        ctx->BindComputeUAV(3, m_particleBuffer.get(),                                        false, UINT32_MAX);
        ctx->BindComputeUAV(4, m_aliveIndexBuffer[m_currentAliveBuffer].get(),                true,  UINT32_MAX);
        ctx->BindComputeUAV(5, m_indirectDispatchArgsBuffer[(m_currentAliveBuffer + 1) % 2].get(), false, UINT32_MAX);

        ctx->BindComputeSRV(0, m_attractorsBuffer.get());
        ctx->BindComputeSRV(1, m_noiseTexture.get());
        ctx->BindComputeSRV(2, m_forceFieldTexture.get());

        // Force field sampler
        switch (m_forceFieldSampleMode)
        {
        case 0:
            ctx->SetSampler(0, m_gfxDevice->GetSamplerState(GfxSamplerPreset::LinearWrap),   GfxStage_CS);
            break;
        case 1:
            ctx->SetSampler(0, m_gfxDevice->GetSamplerState(GfxSamplerPreset::LinearBorder), GfxStage_CS);
            break;
        case 2:
            ctx->SetSampler(0, m_gfxDevice->GetSamplerState(GfxSamplerPreset::LinearClamp),  GfxStage_CS);
            break;
        default:
            ctx->SetSampler(0, m_gfxDevice->GetSamplerState(GfxSamplerPreset::LinearWrap),   GfxStage_CS);
            break;
        }

        ctx->SetComputeShader(m_simulateShader.get());
        ctx->DispatchIndirect(m_indirectDispatchArgsBuffer[m_currentAliveBuffer].get(), 0);
        ctx->SetComputeShader(nullptr);

        ctx->UnbindComputeUAV(0);
        ctx->UnbindComputeUAV(1);
        ctx->UnbindComputeUAV(2);
        ctx->UnbindComputeUAV(3);
        ctx->UnbindComputeUAV(4);
        ctx->UnbindComputeUAV(5);
        ctx->UnbindComputeSRV(0);
        ctx->UnbindComputeSRV(1);
        ctx->UnbindComputeSRV(2);

        // Copy alive counter for next frame's sort/draw
        ctx->CopyStructureCount(m_aliveListCountConstantBuffer.get(), 0, m_aliveIndexBuffer[(m_currentAliveBuffer + 1) % 2].get());

        // Particle count readback: copy structure count to staging buffer, then map/read
        if (ParticlesGlobals::g_enableDetailDebug && m_measureParticlesCount)
        {
            ctx->CopyStructureCount(m_counterStagingBuffer.get(), 0, m_aliveIndexBuffer[(m_currentAliveBuffer + 1) % 2].get());
            m_currentParticlesCount = ctx->ReadCounter(m_counterStagingBuffer.get());
            m_measureParticlesCount = false;
        }

        // Advance double-buffer index
        m_currentAliveBuffer = (m_currentAliveBuffer + 1) % 2;
    }

    void RenderParticles::addEmitter(EmitterType type, std::string name)
    {
        switch (type)
        {
            case ET_Point:
            {
                auto emitter = std::make_unique<ParticleEmitterPoint>(m_gfxDevice, name);
                emitter->createDeviceDependentResources();
                m_particleEmitters.push_back(std::move(emitter));
            }
            break;
            case ET_Sphere:
            {
                auto emitter = std::make_unique<ParticleEmitterSphere>(m_gfxDevice, name);
                emitter->createDeviceDependentResources();
                m_particleEmitters.push_back(std::move(emitter));
            }
            break;
            case ET_Cube:
            {
                auto emitter = std::make_unique<ParticleEmitterCube>(m_gfxDevice, name);
                emitter->createDeviceDependentResources();
                m_particleEmitters.push_back(std::move(emitter));
            }
            break;
            case ET_Buffer:
            {
                auto emitter = std::make_unique<ParticleEmitterBuffer>(m_gfxDevice, name);
                emitter->createDeviceDependentResources();
                emitter->setBuffer(m_bakedParticlesBuffer);
                emitter->setIndirectArgsBuffer(m_bakedIndirectArgsBuffer);
                m_particleEmitters.push_back(std::move(emitter));
            }
            break;
            case ET_Mesh:
            {
                auto emitter = std::make_unique<ParticleEmitterMesh>(m_gfxDevice, name);
                emitter->createDeviceDependentResources();
                m_particleEmitters.push_back(std::move(emitter));
            }
            break;
            case ET_AppendBuffer:
            {
                auto emitter = std::make_unique<ParticleEmitterAppendBuffer>(m_gfxDevice, name);
                emitter->createDeviceDependentResources();
                emitter->setAppendBuffer(m_modelToEmit->getParticleBuffer());
                emitter->setIndirectArgsBuffer(m_modelToEmit->getIndirectArgsBuffer());
                m_particleEmitters.push_back(std::move(emitter));
                m_modelToEmitEnabled = true;
            }
            break;
            default:
            break;
        }
    }

    void RenderParticles::addAttractor(std::string name)
    {
        if (m_attractorList.size() < MAX_ATTRACTORS)
        {
            auto attractor = std::make_unique<ParticleAttractor>(name);
            m_attractorList.push_back(std::move(attractor));
        }
    }

    void RenderParticles::initForceField()
    {
        auto it = std::find_if(m_forceFieldList.begin(), m_forceFieldList.end(),
            [&](const ForceField& ff) { return m_currentForceField == ff.m_fileName; });

        if (it != m_forceFieldList.end())
        {
            m_currentlyLoadedForceField = std::distance(m_forceFieldList.begin(), it);

            if (!m_forceFieldList[m_currentlyLoadedForceField].m_loaded)
            {
                FGAParser parser;
                parser.parse(m_forceFieldList[m_currentlyLoadedForceField].m_fileName.c_str(),
                             m_forceFieldList[m_currentlyLoadedForceField].m_content);
                m_forceFieldList[m_currentlyLoadedForceField].m_loaded = true;
            }

            const auto& content = m_forceFieldList[m_currentlyLoadedForceField].m_content;

            GfxTextureDesc texDesc;
            texDesc.width      = (uint32_t)content.sizeX;
            texDesc.height     = (uint32_t)content.sizeY;
            texDesc.depth      = (uint32_t)content.sizeZ;
            texDesc.mipLevels  = 1;
            texDesc.format     = GfxFormat::R32G32B32A32_FLOAT;
            texDesc.initialData = content.forces.data();
            texDesc.pitch       = (uint32_t)(content.sizeX * sizeof(DirectX::XMFLOAT4));
            texDesc.slicePitch  = (uint32_t)(content.sizeX * content.sizeY * sizeof(DirectX::XMFLOAT4));

            m_forceFieldTexture = m_gfxDevice->CreateTexture3D(texDesc);
        }

        // Load render particle shaders (once)
        if (m_renderParticleVS == nullptr)
        {
            m_renderParticleVS = m_gfxDevice->CreateVertexShader();
            // Particles VS reads everything from SRV — load with no input layout
            m_renderParticleVS->load(L"RenderParticles_VS.cso", nullptr, 0);
        }

        if (m_renderParticleGS == nullptr)
        {
            m_renderParticleGS = m_gfxDevice->CreateGeometryShader();
            m_renderParticleGS->load(L"RenderParticles_GS.cso");
        }

        if (m_renderParticlePS == nullptr)
        {
            m_renderParticlePS = m_gfxDevice->CreatePixelShader();
            m_renderParticlePS->load(L"RenderParticles_PS.cso");
        }

        if (m_renderParticleLineGS == nullptr)
        {
            m_renderParticleLineGS = m_gfxDevice->CreateGeometryShader();
            m_renderParticleLineGS->load(L"RenderParticlesLine_GS.cso");
        }

        // Force field render constant buffer
        {
            GfxBufferDesc desc;
            desc.byteWidth = sizeof(RenderForceFieldConstantBuffer);
            desc.usage     = GfxBufferUsage::ConstantBuffer;
            desc.debugName = "RenderForceFieldCB";
            m_renderForceFieldConstantBuffer = m_gfxDevice->CreateBuffer(desc);
        }

        if (m_renderForceFieldVS == nullptr)
        {
            m_renderForceFieldVS = m_gfxDevice->CreateVertexShader();
            m_renderForceFieldVS->load(L"RenderForceField_VS.cso", nullptr, 0);
        }

        if (m_renderForceFieldGS == nullptr)
        {
            m_renderForceFieldGS = m_gfxDevice->CreateGeometryShader();
            m_renderForceFieldGS->load(L"RenderForceField_GS.cso");
        }

        if (m_renderForceFieldPS == nullptr)
        {
            m_renderForceFieldPS = m_gfxDevice->CreatePixelShader();
            m_renderForceFieldPS->load(L"RenderForceField_PS.cso");
        }
    }

    void RenderParticles::initTextures()
    {
        m_particleTexture1 = m_gfxDevice->LoadTextureDDS(L"particlesSheetPerso.dds");
    }

    void RenderParticles::updateForceField()
    {
        const auto& content = m_forceFieldList[m_currentlyLoadedForceField].m_content;

        m_renderForceFieldConstantBufferData.size = Vector4(
            (float)content.sizeX,
            (float)content.sizeY,
            (float)content.sizeZ,
            1.0f);

        float scale = 0.01f;
        Vector3 volumeOffset = content.boundMin;
        Vector3 volumeScale  = content.boundMax - content.boundMin;
        m_renderForceFieldConstantBufferData.forceFieldVolume2World =
            Matrix::CreateScale(volumeScale * scale) * Matrix::CreateTranslation(volumeOffset * scale);
        m_renderForceFieldConstantBufferData.forceFieldVolume2World =
            m_renderForceFieldConstantBufferData.forceFieldVolume2World.Transpose();
    }

    void RenderParticles::renderForceField()
    {
        auto* ctx = m_gfxDevice->GetContext();

        ctx->UpdateConstantBuffer(m_renderForceFieldConstantBuffer.get(), &m_renderForceFieldConstantBufferData, sizeof(m_renderForceFieldConstantBufferData));

        ctx->SetVertexShader(m_renderForceFieldVS.get());
        ctx->SetGeometryShader(m_renderForceFieldGS.get());
        ctx->SetPixelShader(m_renderForceFieldPS.get());

        ctx->SetTopology(GfxTopology::PointList);

        ctx->BindConstantBuffer(4, m_renderForceFieldConstantBuffer.get(), GfxStage_VS | GfxStage_GS);
        ctx->SetSampler(0, m_gfxDevice->GetSamplerState(GfxSamplerPreset::PointClamp), GfxStage_VS);

        // Escape: bind Texture3D SRV to VS (GfxContext has no BindVSSRV(slot, GfxTexture3D*))
        {
            auto* rawCtx  = static_cast<DX11Device*>(m_gfxDevice)->GetRawContext();
            auto* dx11Tex = static_cast<DX11Texture3D*>(m_forceFieldTexture.get());
            ID3D11ShaderResourceView* srv = dx11Tex->m_srv.Get();
            rawCtx->VSSetShaderResources(0, 1, &srv);
        }

        GfxRenderStateDesc rsDesc;
        rsDesc.blend  = GfxBlendPreset::Opaque;
        rsDesc.raster = GfxRasterPreset::CullNone;
        rsDesc.depth  = GfxDepthPreset::None;
        ctx->SetRenderState(m_gfxDevice->GetRenderState(rsDesc));

        ctx->DrawInstanced((uint32_t)m_forceFieldList[m_currentlyLoadedForceField].m_content.forces.size(), 1, 0, 0);

        // Unbind VS SRV slot 0 (escape)
        {
            auto* rawCtx = static_cast<DX11Device*>(m_gfxDevice)->GetRawContext();
            ID3D11ShaderResourceView* nullSRV = nullptr;
            rawCtx->VSSetShaderResources(0, 1, &nullSRV);
        }
        ctx->SetGeometryShader(nullptr);
    }

    void RenderParticles::save(json& file)
    {
        file["Emitters"] = json::array();
        for (auto&& emitter : m_particleEmitters)
        {
            json emitterJson;
            emitter->save(emitterJson);
            file["Emitters"].push_back(emitterJson);
        }

        file["Attractors"] = json::array();
        for (auto&& attractor : m_attractorList)
        {
            json attractorJson;
            attractor->save(attractorJson);
            file["Attractors"].push_back(attractorJson);
        }

        file["Simulation"]["Aizama"]["Enabled"]      = m_simulateParticlesBufferData.addAizama;
        file["Simulation"]["Aizama"]["AizamaParams1"] = { m_simulateParticlesBufferData.aizamaParams1.x, m_simulateParticlesBufferData.aizamaParams1.y, m_simulateParticlesBufferData.aizamaParams1.z, m_simulateParticlesBufferData.aizamaParams1.w };
        file["Simulation"]["Aizama"]["AizamaParams2"] = { m_simulateParticlesBufferData.aizamaParams2.x, m_simulateParticlesBufferData.aizamaParams2.y, m_simulateParticlesBufferData.aizamaParams2.z, m_simulateParticlesBufferData.aizamaParams2.w };

        file["Simulation"]["Lorenz"]["Enabled"]      = m_simulateParticlesBufferData.addLorenz;
        file["Simulation"]["Lorenz"]["lorenzParams1"] = { m_simulateParticlesBufferData.lorenzParams1.x, m_simulateParticlesBufferData.lorenzParams1.y, m_simulateParticlesBufferData.lorenzParams1.z, m_simulateParticlesBufferData.lorenzParams1.w };

        file["Simulation"]["ForceField"]["Enabled"]          = m_simulateParticlesBufferData.addForceField;
        file["Simulation"]["ForceField"]["CurrentForceField"] = m_currentForceField;
        file["Simulation"]["ForceField"]["Render"]            = m_renderForceField;
        file["Simulation"]["ForceField"]["ForceScale"]        = m_simulateParticlesBufferData.forceFieldForceScale;
        file["Simulation"]["ForceField"]["Intensity"]         = m_simulateParticlesBufferData.forceFieldIntensity;

        file["Simulation"]["CurlNoise"]["Enabled"]          = m_simulateParticlesBufferData.addCurlNoise;
        file["Simulation"]["CurlNoise"]["Curl Scale"]       = m_simulateParticlesBufferData.curlScale;
        file["Simulation"]["CurlNoise"]["Curl Noise Factor"] = m_simulateParticlesBufferData.curlNoiseFactor;

        file["Simulation"]["Drag"]["Enabled"]          = m_simulateParticlesBufferData.addDrag;
        file["Simulation"]["Drag"]["Drag Coefficient"] = m_simulateParticlesBufferData.dragCoefficient;
    }

    void RenderParticles::load(json& file)
    {
        m_particleEmitters.clear();
        for (auto json : file["Emitters"])
        {
            addEmitter(json["Type"], json["Name"]);
            m_particleEmitters.back()->load(json);
        }

        m_attractorList.clear();
        for (auto json : file["Attractors"])
        {
            addAttractor(json["Name"]);
            m_attractorList.back()->load(json);
        }

        m_simulateParticlesBufferData.addAizama = file["Simulation"]["Aizama"]["Enabled"];
        std::vector<float> aizamaParams1 = file["Simulation"]["Aizama"]["AizamaParams1"];
        m_simulateParticlesBufferData.aizamaParams1 = Vector4(&aizamaParams1[0]);
        std::vector<float> aizamaParams2 = file["Simulation"]["Aizama"]["AizamaParams2"];
        m_simulateParticlesBufferData.aizamaParams2 = Vector4(&aizamaParams2[0]);

        m_simulateParticlesBufferData.addLorenz = file["Simulation"]["Lorenz"]["Enabled"];
        std::vector<float> lorenzParams1 = file["Simulation"]["Lorenz"]["lorenzParams1"];
        m_simulateParticlesBufferData.lorenzParams1 = Vector4(&lorenzParams1[0]);

        m_simulateParticlesBufferData.addForceField    = file["Simulation"]["ForceField"]["Enabled"];
        m_currentForceField                            = file["Simulation"]["ForceField"]["CurrentForceField"];
        m_renderForceField                             = file["Simulation"]["ForceField"]["Render"];
        m_simulateParticlesBufferData.forceFieldForceScale = file["Simulation"]["ForceField"]["ForceScale"];
        m_simulateParticlesBufferData.forceFieldIntensity  = file["Simulation"]["ForceField"]["Intensity"];

        m_simulateParticlesBufferData.addCurlNoise   = file["Simulation"]["CurlNoise"]["Enabled"];
        m_simulateParticlesBufferData.curlScale       = file["Simulation"]["CurlNoise"]["Curl Scale"];
        m_simulateParticlesBufferData.curlNoiseFactor = file["Simulation"]["CurlNoise"]["Curl Noise Factor"];

        m_simulateParticlesBufferData.addDrag         = file["Simulation"]["Drag"]["Enabled"];
        m_simulateParticlesBufferData.dragCoefficient = file["Simulation"]["Drag"]["Drag Coefficient"];
    }

} // namespace DemoParticles
