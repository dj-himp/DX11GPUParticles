//
// Game.cpp
//

#include "pch.h"
#include "Game.h"

#include "Camera/CameraControllerFPS.h"
#include "Common/InputManager.h"
#include "Content/RenderModel.h"
#include "Content/MengerRenderer.h"
#include "Content/RenderFullscreenQuad.h"
#include "Content/BakeModelParticles.h"

#include "Model/MeshFactory.h"
#include "Content/DebugRenderer.h"
#include "Model/Model.h"
#include "Camera/Camera.h"
#include "Scene/SceneMenger.h"
#include "Common/RenderStatesHelper.h"

#include <iomanip>
#include <Extern/nfd/nfd.h>

extern void ExitGame();

using namespace DirectX;
using namespace DemoParticles;

using Microsoft::WRL::ComPtr;
using json = nlohmann::json;

Game::Game() noexcept(false)
{
    m_gfxDevice = std::make_unique<DX11Device>();
    m_gfxDevice->RegisterNotify(this);

    m_inputManager = std::make_unique<InputManager>();
}


//needed to use forward declaration of a unique_ptr :
//default destructor is inline so the unique_ptr type is incomplete in the header
Game::~Game()
{

}

// Initialize the Direct3D resources required to run.
void Game::Initialize(HWND window, int width, int height)
{

    m_mouse = std::make_unique<DirectX::Mouse>();
    m_keyboard = std::make_unique<DirectX::Keyboard>();

    m_gfxDevice->Init(window, width, height);

    //init MeshFactory
    MeshFactory::getInstance().setDeviceResources(m_gfxDevice->GetDeviceResources());

    DebugRenderer::instance().pushBackModel(MeshFactory::getInstance().createAxis());

    m_cameraControllerFPS = std::make_unique<CameraControllerFPS>(m_gfxDevice->GetDeviceResources());

    m_sceneMenger = std::make_unique<DemoParticles::SceneMenger>(m_gfxDevice.get());

    CreateDeviceDependentResources();
    CreateWindowSizeDependentResources();
    loadPrevious();

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.WantCaptureMouse = true;

    // Setup Dear ImGui style
    ImGui::StyleColorsDark();

    // Setup Platform/Renderer bindings
    ImGui_ImplWin32_Init(window);
    ImGui_ImplDX11_Init(m_gfxDevice->GetRawDevice(), m_gfxDevice->GetRawContext());
}

#pragma region Frame Update
// Executes the basic game loop.
void Game::Tick()
{
    m_timer.Tick([&]()
    {
        Update(m_timer);
    });

    Render();
}

// Updates the world.
void Game::Update(DX::StepTimer const& timer)
{
    m_inputManager->update();
    m_cameraControllerFPS->update(m_timer);

    for (auto& renderable : m_renderables)
    {
        renderable->update(m_timer, m_cameraControllerFPS->getCamera());
    }

    m_sceneMenger->update(timer, m_cameraControllerFPS->getCamera());
    DebugRenderer::instance().update(timer, m_cameraControllerFPS->getCamera());
}
#pragma endregion

#pragma region Frame Render
// Draws the scene.
void Game::Render()
{
    // Don't try to render anything before the first Update.
    if (m_timer.GetFrameCount() == 0)
    {
        return;
    }

    GpuProfiler::instance().beginFrame();

    Clear();

    m_gfxDevice->GetDeviceResources()->PIXBeginEvent(L"Render");

    for (auto& renderable : m_renderables)
    {
        renderable->render();
    }

    m_sceneMenger->render();

    DebugRenderer::instance().render();

    m_gfxDevice->GetDeviceResources()->PIXEndEvent();

    GpuProfiler::instance().waitAndGetData(m_timer);

    RenderImGui();

    // Show the new frame.
    m_gfxDevice->Present();

    GpuProfiler::instance().endFrame();
}

// Helper method to clear the back buffers.
void Game::Clear()
{
    m_gfxDevice->GetDeviceResources()->PIXBeginEvent(L"Clear");

    // Clear the views.
    auto context = m_gfxDevice->GetRawContext();
    auto renderTarget = m_gfxDevice->GetDeviceResources()->GetRenderTargetView();
    auto depthStencil = m_gfxDevice->GetDeviceResources()->GetDepthStencilView();

    context->ClearRenderTargetView(renderTarget, Colors::Black);
    context->ClearDepthStencilView(depthStencil, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
    context->OMSetRenderTargets(1, &renderTarget, depthStencil);

    // Set the viewport.
    auto viewport = m_gfxDevice->GetDeviceResources()->GetScreenViewport();
    context->RSSetViewports(1, &viewport);

    m_gfxDevice->GetDeviceResources()->PIXEndEvent();
}
#pragma endregion

#pragma region Message Handlers
// Message handlers
void Game::OnActivated()
{
}

void Game::OnDeactivated()
{
}

void Game::OnSuspending()
{
}

void Game::OnResuming()
{
    m_timer.ResetElapsedTime();
}

void Game::OnWindowMoved()
{
    auto r = m_gfxDevice->GetDeviceResources()->GetOutputSize();
    m_gfxDevice->WindowSizeChanged(r.right, r.bottom);
}

void Game::OnWindowSizeChanged(int width, int height)
{
    if (!m_gfxDevice->WindowSizeChanged(width, height))
        return;

    CreateWindowSizeDependentResources();
}

// Properties
void Game::GetDefaultSize(int& width, int& height) const
{
    width  = 1600;
    height = 900;
}
#pragma endregion

#pragma region Direct3D Resources
// These are the resources that depend on the device.
void Game::CreateDeviceDependentResources()
{
    RenderStatesHelper::instance().init(m_gfxDevice->GetDeviceResources());

    DebugRenderer::instance().setDeviceResources(m_gfxDevice->GetDeviceResources());
    DebugRenderer::instance().createDeviceDependentResources();

    m_sceneMenger->createDeviceDependentResources();

    GpuProfiler::instance().init(m_gfxDevice->GetDeviceResources());
}

// Allocate all memory resources that change on a window SizeChanged event.
void Game::CreateWindowSizeDependentResources()
{
    m_cameraControllerFPS->setAspectRatio(
        (float)m_gfxDevice->GetWidth() / m_gfxDevice->GetHeight());

    DebugRenderer::instance().createWindowSizeDependentResources();
    m_sceneMenger->createWindowSizeDependentResources();
}

void Game::OnDeviceLost()
{
    // TODO: Add Direct3D resource cleanup here.
}

void Game::OnDeviceRestored()
{
    CreateDeviceDependentResources();

    CreateWindowSizeDependentResources();
}

void Game::RenderImGui()
{
    m_gfxDevice->GetDeviceResources()->PIXBeginEvent(L"ImGui");
    // Start the Dear ImGui frame
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
    ImGuizmo::BeginFrame();

    ImGui::Begin("Debug Infos");
    ImGui::Text("FPS : %i", m_timer.GetFramesPerSecond());

    ImGui::Checkbox("Enable details", &ParticlesGlobals::g_enableDetailDebug);

    if (ParticlesGlobals::g_enableDetailDebug)
    {
        for (GpuProfiler::TimeStamp t = GpuProfiler::TimeStamp(0); t < GpuProfiler::TS_Max; t = GpuProfiler::TimeStamp(t + 1))
        {
            ImGui::Text("%s time : %.2f ms", GpuProfiler::s_enumNames[t], 1000.0f * GpuProfiler::instance().getTimestampAverage(t));
        }

        ImGui::NewLine();
        ImGui::Text("Particle Count : %i", m_sceneMenger->getCurrentParticlesCount());
    }

    ImGui::End();

    ImGui::Begin("Particles globals");

    if (m_currentSave != "")
    {
        if (ImGui::Button("Save"))
        {
            save();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Save As"))
    {
        saveAs();
    }
    ImGui::SameLine();
    if (ImGui::Button("Load"))
    {
        load();
    }

    ImGui::Text("%s", m_currentSave.filename().string().c_str());

    if (ImGui::CollapsingHeader("Globals"))
    {
        ImGui::Checkbox("Disable culling", &ParticlesGlobals::g_cullNone);
        const char* items[] = { "Opaque", "NonPremultiplied", "Additive", "Alpha"};
        ImGui::Combo("Blend Mode", &ParticlesGlobals::g_blendMode, items, 4);

        const char* shapeItems[] = { "Point", "Line" };
        ImGui::Combo("Shape", &ParticlesGlobals::g_particleShape, shapeItems, 2);
    }

    m_sceneMenger->RenderImGui(m_cameraControllerFPS->getCamera());

    ImGui::End();


    // Rendering
    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    m_gfxDevice->GetDeviceResources()->PIXEndEvent();
}

void Game::save()
{
    json saveFile;
    saveFile["Global"]["Disable culling"] = ParticlesGlobals::g_cullNone;
    saveFile["Global"]["Blend Mode"] = ParticlesGlobals::g_blendMode;
    saveFile["Global"]["Shape"] = ParticlesGlobals::g_particleShape;

    m_sceneMenger->save(saveFile);

    std::ofstream file(m_currentSave);
    file << std::setw(4) << saveFile;
    file.close();

    std::ofstream lastOpened("lastOpened.sav");
    lastOpened.clear();
    lastOpened << m_currentSave;
    lastOpened.close();
}

void Game::saveAs()
{
    json saveFile;
    saveFile["Global"]["Disable culling"] = ParticlesGlobals::g_cullNone;
    saveFile["Global"]["Blend Mode"] = ParticlesGlobals::g_blendMode;
    saveFile["Global"]["Shape"] = ParticlesGlobals::g_particleShape;

    m_sceneMenger->save(saveFile);

    nfdchar_t* savePath = NULL;
    nfdresult_t result = NFD_SaveDialog("json", NULL, &savePath);
    if (result == NFD_OKAY)
    {
        std::filesystem::path p(savePath);
        free(savePath);

        p.replace_extension("json");
        std::ofstream file(p);
        file << std::setw(4) << saveFile;
        file.close();

        std::ofstream lastOpened("lastOpened.sav");
        lastOpened.clear();
        lastOpened << p;
        lastOpened.close();

        m_currentSave = p;
    }
    else if (result == NFD_CANCEL)
    {
        puts("User pressed cancel.");
    }
    else
    {
        printf("Error: %s\n", NFD_GetError());
    }
}

void Game::load()
{
    json saveFile;

    nfdchar_t* outPath = NULL;
    nfdresult_t result = NFD_OpenDialog("json", NULL, &outPath);
    if (result == NFD_OKAY)
    {
        m_currentSave = std::filesystem::path(outPath);

        std::ifstream file(m_currentSave);
        free(outPath);
        file >> saveFile;
        file.close();

        ParticlesGlobals::g_cullNone = saveFile["Global"]["Disable culling"];
        ParticlesGlobals::g_blendMode = saveFile["Global"]["Blend Mode"];
        ParticlesGlobals::g_particleShape = saveFile["Global"]["Shape"];

        m_sceneMenger->load(saveFile);
    }
    else if (result == NFD_CANCEL)
    {
    }
    else
    {
        printf("Error: %s\n", NFD_GetError());
    }
}

void Game::loadPrevious()
{
    json saveFile;

    std::ifstream lastOpened("lastOpened.sav");
    if (lastOpened)
    {
        std::filesystem::path p;
        lastOpened >> p;
        lastOpened.close();

        std::ifstream file(p);
        if (file)
        {
            file >> saveFile;
            file.close();

            ParticlesGlobals::g_cullNone = saveFile["Global"]["Disable culling"];
            ParticlesGlobals::g_blendMode = saveFile["Global"]["Blend Mode"];
            ParticlesGlobals::g_particleShape = saveFile["Global"]["Shape"];

            m_sceneMenger->load(saveFile);

            m_currentSave = p;
        }
    }
}

#pragma endregion
