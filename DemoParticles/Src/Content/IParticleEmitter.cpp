#include "pch.h"
#include "IParticleEmitter.h"

namespace DemoParticles
{

    IParticleEmitter::IParticleEmitter(GfxDevice* device, std::string name, EmitterType type)
        : m_gfxDevice(device)
        , m_name(name)
        , m_type(type)
        , m_guizmoUniqueID(guizmoUniqueIDGenerator++)
    {

    }

    IParticleEmitter::~IParticleEmitter()
    {

    }
}
