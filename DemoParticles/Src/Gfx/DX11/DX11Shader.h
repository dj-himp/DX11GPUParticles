#pragma once

#include "Gfx/GfxShader.h"
#include <wrl/client.h>
#include <d3d11_1.h>
#include <string>
#include <vector>

namespace DemoParticles
{

class DX11ComputeShader final : public GfxComputeShader
{
public:
    explicit DX11ComputeShader(ID3D11Device1* device) : m_device(device) {}
    ~DX11ComputeShader() override = default;

    void load(const std::wstring& csoPath) override;

    ID3D11ComputeShader* getShader() const { return m_shader.Get(); }

private:
    ID3D11Device1* m_device;
    Microsoft::WRL::ComPtr<ID3D11ComputeShader> m_shader;
};

class DX11VertexShader final : public GfxVertexShader
{
public:
    explicit DX11VertexShader(ID3D11Device1* device) : m_device(device) {}
    ~DX11VertexShader() override = default;

    void load(const std::wstring& csoPath,
              const GfxInputElement* layout = nullptr,
              uint32_t count = 0) override;

    // Escape hatch: load with D3D11_INPUT_ELEMENT_DESC (for ModelMesh, not yet migrated)
    void loadWithDX11Layout(const std::wstring& csoPath,
                            const std::vector<D3D11_INPUT_ELEMENT_DESC>& desc);

    ID3D11VertexShader* getShader()      const { return m_shader.Get(); }
    ID3D11InputLayout*  getInputLayout() const { return m_inputLayout.Get(); }

private:
    ID3D11Device1* m_device;
    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_shader;
    Microsoft::WRL::ComPtr<ID3D11InputLayout>  m_inputLayout;
};

class DX11GeometryShader final : public GfxGeometryShader
{
public:
    explicit DX11GeometryShader(ID3D11Device1* device) : m_device(device) {}
    ~DX11GeometryShader() override = default;

    void load(const std::wstring& csoPath) override;   // empty string => no GS

    ID3D11GeometryShader* getShader() const { return m_shader.Get(); }

private:
    ID3D11Device1* m_device;
    Microsoft::WRL::ComPtr<ID3D11GeometryShader> m_shader;
};

class DX11PixelShader final : public GfxPixelShader
{
public:
    explicit DX11PixelShader(ID3D11Device1* device) : m_device(device) {}
    ~DX11PixelShader() override = default;

    void load(const std::wstring& csoPath) override;

    ID3D11PixelShader* getShader() const { return m_shader.Get(); }

private:
    ID3D11Device1* m_device;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_shader;
};

} // namespace DemoParticles
