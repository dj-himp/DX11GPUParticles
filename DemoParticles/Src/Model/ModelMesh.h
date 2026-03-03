#pragma once

#include <memory>
#include "Gfx/GfxBuffer.h"
#include "Gfx/GfxCommon.h"

namespace DemoParticles
{

struct ModelMesh
{
    std::unique_ptr<GfxBuffer> vertexBuffer;   // GfxBufferUsage::VertexBuffer
    std::unique_ptr<GfxBuffer> indexBuffer;    // GfxBufferUsage::IndexBuffer
    std::unique_ptr<GfxBuffer> vertexSRV;      // GfxBufferUsage::StructuredReadWrite (optional)
    std::unique_ptr<GfxBuffer> indexSRV;       // GfxBufferUsage::StructuredReadWrite (optional)

    int         vertexCount = 0;
    int         indexCount  = 0;
    GfxTopology topology    = GfxTopology::TriangleList;
};

} // namespace DemoParticles
