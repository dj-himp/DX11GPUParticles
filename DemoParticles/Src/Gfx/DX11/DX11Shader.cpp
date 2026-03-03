#include "pch.h"
#include "DX11Shader.h"
#include "Gfx/GfxCommon.h"
#include "Common/DirectXHelper.h"

namespace DemoParticles
{

// ---------------------------------------------------------------------------
// Format helper

static DXGI_FORMAT ToDXGIFormat(GfxFormat fmt)
{
    switch (fmt)
    {
    case GfxFormat::R8G8B8A8_UNORM:         return DXGI_FORMAT_R8G8B8A8_UNORM;
    case GfxFormat::B8G8R8A8_UNORM_SRGB:    return DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
    case GfxFormat::R16G16B16A16_FLOAT:     return DXGI_FORMAT_R16G16B16A16_FLOAT;
    case GfxFormat::R32_UINT:               return DXGI_FORMAT_R32_UINT;
    case GfxFormat::R32_FLOAT:              return DXGI_FORMAT_R32_FLOAT;
    case GfxFormat::R32G32_FLOAT:           return DXGI_FORMAT_R32G32_FLOAT;
    case GfxFormat::R32G32B32_FLOAT:        return DXGI_FORMAT_R32G32B32_FLOAT;
    case GfxFormat::R32G32B32A32_FLOAT:     return DXGI_FORMAT_R32G32B32A32_FLOAT;
    case GfxFormat::D32_FLOAT:              return DXGI_FORMAT_D32_FLOAT;
    case GfxFormat::R8G8B8A8_UINT:         return DXGI_FORMAT_R8G8B8A8_UINT;
    default:                                return DXGI_FORMAT_UNKNOWN;
    }
}

// ---------------------------------------------------------------------------
// DX11ComputeShader

void DX11ComputeShader::load(const std::wstring& csoPath)
{
    Microsoft::WRL::ComPtr<ID3DBlob> blob;
    DX::ThrowIfFailed(D3DReadFileToBlob(csoPath.c_str(), blob.GetAddressOf()));

    DX::ThrowIfFailed(
        m_device->CreateComputeShader(
            blob->GetBufferPointer(),
            blob->GetBufferSize(),
            nullptr,
            m_shader.ReleaseAndGetAddressOf()
        )
    );
}

// ---------------------------------------------------------------------------
// DX11VertexShader

void DX11VertexShader::load(const std::wstring& csoPath,
                            const GfxInputElement* layout,
                            uint32_t count)
{
    Microsoft::WRL::ComPtr<ID3DBlob> blob;
    DX::ThrowIfFailed(D3DReadFileToBlob(csoPath.c_str(), blob.GetAddressOf()));

    DX::ThrowIfFailed(
        m_device->CreateVertexShader(
            blob->GetBufferPointer(),
            blob->GetBufferSize(),
            nullptr,
            m_shader.ReleaseAndGetAddressOf()
        )
    );

    if (layout && count > 0)
    {
        std::vector<D3D11_INPUT_ELEMENT_DESC> descs(count);
        for (uint32_t i = 0; i < count; ++i)
        {
            descs[i].SemanticName         = layout[i].semanticName;
            descs[i].SemanticIndex        = layout[i].semanticIndex;
            descs[i].Format               = ToDXGIFormat(layout[i].format);
            descs[i].InputSlot            = 0;
            descs[i].AlignedByteOffset    = (layout[i].alignedByteOffset == UINT32_MAX)
                                              ? D3D11_APPEND_ALIGNED_ELEMENT
                                              : layout[i].alignedByteOffset;
            descs[i].InputSlotClass       = D3D11_INPUT_PER_VERTEX_DATA;
            descs[i].InstanceDataStepRate = 0;
        }

        DX::ThrowIfFailed(
            m_device->CreateInputLayout(
                descs.data(), (UINT)descs.size(),
                blob->GetBufferPointer(),
                blob->GetBufferSize(),
                m_inputLayout.ReleaseAndGetAddressOf()
            )
        );
    }
}

void DX11VertexShader::loadWithDX11Layout(const std::wstring& csoPath,
                                           const std::vector<D3D11_INPUT_ELEMENT_DESC>& desc)
{
    Microsoft::WRL::ComPtr<ID3DBlob> blob;
    DX::ThrowIfFailed(D3DReadFileToBlob(csoPath.c_str(), blob.GetAddressOf()));

    DX::ThrowIfFailed(
        m_device->CreateVertexShader(
            blob->GetBufferPointer(),
            blob->GetBufferSize(),
            nullptr,
            m_shader.ReleaseAndGetAddressOf()
        )
    );

    if (!desc.empty())
    {
        DX::ThrowIfFailed(
            m_device->CreateInputLayout(
                desc.data(), (UINT)desc.size(),
                blob->GetBufferPointer(),
                blob->GetBufferSize(),
                m_inputLayout.ReleaseAndGetAddressOf()
            )
        );
    }
}

// ---------------------------------------------------------------------------
// DX11GeometryShader

void DX11GeometryShader::load(const std::wstring& csoPath)
{
    if (csoPath.empty())
    {
        m_shader.Reset();
        return;
    }

    Microsoft::WRL::ComPtr<ID3DBlob> blob;
    DX::ThrowIfFailed(D3DReadFileToBlob(csoPath.c_str(), blob.GetAddressOf()));

    DX::ThrowIfFailed(
        m_device->CreateGeometryShader(
            blob->GetBufferPointer(),
            blob->GetBufferSize(),
            nullptr,
            m_shader.ReleaseAndGetAddressOf()
        )
    );
}

// ---------------------------------------------------------------------------
// DX11PixelShader

void DX11PixelShader::load(const std::wstring& csoPath)
{
    Microsoft::WRL::ComPtr<ID3DBlob> blob;
    DX::ThrowIfFailed(D3DReadFileToBlob(csoPath.c_str(), blob.GetAddressOf()));

    DX::ThrowIfFailed(
        m_device->CreatePixelShader(
            blob->GetBufferPointer(),
            blob->GetBufferSize(),
            nullptr,
            m_shader.ReleaseAndGetAddressOf()
        )
    );
}

} // namespace DemoParticles
