#pragma once

#include <string>
#include <memory>
#include <assimp/Importer.hpp>

struct aiScene;
struct aiMesh;

namespace DemoParticles
{

class GfxDevice;
class Model;
class ModelMesh;
class ModelSkeleton;

class ModelLoader
{
public:
    explicit ModelLoader(GfxDevice* device);

    // Loads a model from path. If createSRV is true, also creates StructuredReadWrite
    // copies of vertex/index data usable as compute SRVs.
    std::unique_ptr<Model> load(const std::string& path, bool createSRV = false);

private:
    std::unique_ptr<ModelMesh> buildMesh(const aiMesh*  mesh,
                                         ModelSkeleton* skeleton,
                                         bool           createSRV);

    GfxDevice*       m_gfxDevice;
    Assimp::Importer m_importer;
};

} // namespace DemoParticles
