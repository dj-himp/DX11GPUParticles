# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Build

Open `DemoParticles.sln` in Visual Studio 2022 and build. The primary target is **Debug|x64** or **Release|x64** using MSVC toolset v143 and C++17.

HLSL shaders are compiled automatically by Visual Studio's FxCompile build step (Shader Model 5.0) into `.cso` files placed alongside the executable. There is no separate offline shader compilation step. When adding a new `.hlsl` file, register it in `DemoParticles.vcxproj` with the appropriate `<FxCompile>` entry and `<ShaderType>`.

The working directory is set to `$(OutDir)` (via `OutputDir.props`), so shaders and data assets are resolved relative to the output binary location.

## Architecture

### Entry point and main loop

`App.cpp` creates the Win32 window and drives the `Game` class. `Game` owns a `DX::DeviceResources` (D3D11 device + swapchain wrapper) and calls `Tick()` each frame, which calls `Update()` then `Render()`. On device lost/restored, `Game::OnDeviceLost()`/`OnDeviceRestored()` rebuild all GPU resources.

### Interface hierarchy

All GPU objects implement one of two interfaces:

- **`IRenderable`** (`Src/Content/IRenderable.h`): `createDeviceDependentResources()`, `createWindowSizeDependentResources()`, `releaseDeviceDependentResources()`, `update()`, `render()`, `RenderImGui()`, `save(json&)`, `load(json&)`. This lifecycle pattern must be followed for device lost/restored to work correctly.
- **`IParticleEmitter`** (`Src/Content/IParticleEmitter.h`): `createDeviceDependentResources()`, `update()`, `emit()`, `RenderImGui()`, `reset()`, `save(json&)`, `load(json&)`. Emitters are owned by `RenderParticles`.

### Scene structure

`SceneMenger` (`Src/Scene/`) is the only concrete `IScene` and is the top-level container. It owns `BakeModelParticles`, `RenderParticles`, `RenderModel`, render targets for baking, and a shared `SceneConstantBuffer` (view, projection, camera, lighting, time) uploaded to the GPU each frame.

### Particle system (`RenderParticles`)

`Src/Content/RenderParticles.h/cpp` is the core. GPU buffer layout:

- **Particle buffer**: flat array of `Particle` structs (position, velocity, color, lifeSpan, etc.)
- **Dead list**: append/consume UAV tracking free slots
- **Alive index buffers** [2]: double-buffered ping-pong; each holds `ParticleIndexElement` (squared camera distance + particle index) for sorting
- **Indirect dispatch/draw args buffers**: filled by compute shaders to avoid CPU readback

Each frame: reset indirect args → emit (via emitters) → simulate → optionally bitonic sort (AMD `SortLib`, `Src/Common/SortLib.h`) → draw via VS+GS+PS with `DrawInstancedIndirect`.

### Emitters

| Class | Type enum | Shader |
|---|---|---|
| `ParticleEmitterPoint` | `ET_Point` | `EmitParticlesPoint_CS.hlsl` |
| `ParticleEmitterSphere` | `ET_Sphere` | `EmitParticlesSphere_CS.hlsl` |
| `ParticleEmitterCube` | `ET_Cube` | `EmitParticlesCube_CS.hlsl` |
| `ParticleEmitterMesh` | `ET_Mesh` | `EmitParticlesMesh_CS.hlsl` |
| `ParticleEmitterBuffer` | `ET_Buffer` | `EmitParticlesFromBuffer_CS.hlsl` |
| `ParticleEmitterAppendBuffer` | `ET_AppendBuffer` | `EmitParticlesFromAppendBuffer_CS.hlsl` |

### Model-based surface emission

Two approaches are implemented:

1. **UV-baked** (`BakeModelParticles`): renders the mesh into position/normal render targets once. `SceneMenger` runs `PackParticles_CS.hlsl` to compact the results into a GPU buffer used by `ParticleEmitterBuffer`.

2. **View-independent GS streaming** (`RenderModelAndEmitBuffer`): each frame the model is rendered through `RenderModelAndEmit_GS.hlsl` which streams triangle-sampled positions/normals into an append UAV, consumed by `ParticleEmitterAppendBuffer`. Supports skinned meshes (bone transforms via `SkinnedConstantBuffer`, up to 96 bones).

### Shader wrappers

`ComputeShader`, `VertexShader`, `PixelShader`, `GeometryShader` in `Src/Common/` are thin wrappers that load precompiled `.cso` files via `D3DReadFileToBlob`. Call `begin()`/`end()` around compute dispatch to bind/unbind UAVs cleanly.

### CPU/GPU constant buffer bridge

All structs shared between C++ and HLSL are in `Src/Content/ShaderStructures.h`. Every struct must be a multiple of 16 bytes—use the `UINT padding[]` fields as needed. The `Particle` struct is what the GPU particle buffer contains.

Global limits: `MAX_ATTRACTORS = 10` (macro in `ShaderStructures.h`), max particles defaults to 2M per `RenderParticles::m_maxParticles`. The bitonic sort's `MAX_NUM_TG` constant in `SortLib.cpp` must be updated if increasing beyond the current limit.

### Model loading

`ModelLoader` (`Src/Model/`) uses Assimp to produce a `Model` containing `ModelMesh` instances. Animated models use `ModelAnimator` + `AnimEvaluator`. The Assimp-to-DX mapping is in `Src/Model/AssimpToDX.h`.

### GUI and persistence

All UI uses ImGui (`Extern/imgui/`), with ImGuizmo for 3D transform gizmos (emitter placement) and `Gui/Sequencer.cpp` wrapping ImSequencer + Choreograph for timeline animation. NFD (`Extern/nfd/`) provides native file dialogs for save/load.

Scene state is serialized to JSON using nlohmann/json (`Extern/Json/json.hpp`). Every `IRenderable` and `IParticleEmitter` subclass participates via `save(json&)`/`load(json&)`.

### Global settings

`Src/GlobalSettings.h` has static inline globals (C++17): cull mode, blend mode, particle shape, emit rate, max particle count. These drive ImGui UI options and shader constants.

### Precompiled header

`Src/pch.h` must be the first include in every `.cpp` file. It pulls in all Windows headers, DirectX headers, DirectXTK (`SimpleMath`, `Mouse`, `Keyboard`, `DDSTextureLoader`), ImGui, nlohmann/json, Assimp helpers, and the common DX utility headers.

## Include path conventions

The project adds three include roots:
- `$(ProjectDir)\Extern` — third-party libraries (imgui, assimp, etc.)
- `$(ProjectDir)\Src` — project source (use paths like `"Common/DeviceResources.h"`)
- `$(ProjectDir)` — project root (for `Extern/nfd/nfd.h` style includes)

## Key file locations

| Purpose | Path |
|---|---|
| D3D11 device wrapper | `Src/Common/DeviceResources.h` |
| All constant buffer structs + Particle struct | `Src/Content/ShaderStructures.h` |
| Core particle system | `Src/Content/RenderParticles.h/cpp` |
| Particle emitter base | `Src/Content/IParticleEmitter.h` |
| Global settings | `Src/GlobalSettings.h` |
| All HLSL shaders | `Data/Shaders/` and `Data/Shaders/Particles/` |
| Shader globals (HLSL includes) | `Data/Shaders/Globals.h`, `Data/Shaders/Particles/ParticlesGlobals.h` |
| Force field files (FGA/VF) | `Data/ForceFields/` |
