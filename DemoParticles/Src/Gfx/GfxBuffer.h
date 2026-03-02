#pragma once

namespace DemoParticles
{

class GfxBuffer
{
public:
    virtual ~GfxBuffer() = default;
    GfxBuffer(const GfxBuffer&) = delete;
    GfxBuffer& operator=(const GfxBuffer&) = delete;
protected:
    GfxBuffer() = default;
};

} // namespace DemoParticles
