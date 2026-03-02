//
// Game.h
//

#pragma once

#include "Gfx/DX11/DX11Device.h"
#include "Common/StepTimer.h"
#include "Gfx/GfxDevice.h"


namespace DemoParticles
{
    class IRenderable;
    class CameraControllerFPS;
    class InputManager;
    class SceneMenger;
}

// A basic game implementation that creates a D3D11 device and
// provides a game loop.
class Game final : public DemoParticles::IGfxDeviceNotify
{
public:

    Game() noexcept(false);
    ~Game();

    // Initialization and management
    void Initialize(HWND window, int width, int height);

    // Basic game loop
    void Tick();

    // IGfxDeviceNotify
    virtual void OnDeviceLost() override;
    virtual void OnDeviceRestored() override;

    // Messages
    void OnActivated();
    void OnDeactivated();
    void OnSuspending();
    void OnResuming();
    void OnWindowMoved();
    void OnWindowSizeChanged(int width, int height);

    // Properties
    void GetDefaultSize(int& width, int& height) const;

private:

    void Update(DX::StepTimer const& timer);
    void Render();

    void Clear();

    void CreateDeviceDependentResources();
    void CreateWindowSizeDependentResources();


    void RenderImGui();
    void save();
    void saveAs();
    void load();
    void loadPrevious();

    std::filesystem::path m_currentSave = "";

    // Device (concrete DX11, only this file sees the concrete type)
    std::unique_ptr<DemoParticles::DX11Device> m_gfxDevice;

    // Rendering loop timer.
    DX::StepTimer                           m_timer;

    std::unique_ptr<DirectX::Mouse> m_mouse;
    std::unique_ptr<DirectX::Keyboard> m_keyboard;
    std::unique_ptr<DemoParticles::InputManager> m_inputManager;

    std::vector<std::unique_ptr<DemoParticles::IRenderable>> m_renderables;

    std::unique_ptr<DemoParticles::SceneMenger> m_sceneMenger;

    std::unique_ptr<DemoParticles::CameraControllerFPS> m_cameraControllerFPS;
};
