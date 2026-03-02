#pragma once

#include "Gfx/GfxBuffer.h"
#include <wrl/client.h>
#include <d3d11_1.h>

namespace DemoParticles
{

class DX11Buffer final : public GfxBuffer
{
public:
    ~DX11Buffer() override = default;
    DX11Buffer() = default;

    Microsoft::WRL::ComPtr<ID3D11Buffer>              m_buffer;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>  m_srv;
    Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> m_uav;         // plain UAV (sorting, indirect)
    Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> m_appendUAV;   // APPEND flag
    Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> m_counterUAV;  // COUNTER flag (reserved)
};

} // namespace DemoParticles
