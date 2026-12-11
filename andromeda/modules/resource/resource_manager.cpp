#include "resource_manager.h"
#include "a_filesystem.hpp"
#include "a_geometry.hpp"
#include "a_primitiveGenerator.hpp"
#include "a_logger.hpp"
#include <string>
#include <fstream>
#include <filesystem>
#define STB_IMAGE_IMPLEMENTATION

#include "stb_image.h"
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include "a_ProjectSettingsFile.hpp"
#include "a_Trash.hpp"

namespace Andromeda {
    namespace {
        // ASSET_PATH is "<project>/assets/" - its parent is the project root.
        std::filesystem::path projectRoot() {
            return std::filesystem::path(ASSET_PATH).parent_path().parent_path();
        }
    }

    ResourceManager::ResourceManager()
        : m_ProjectPaths(projectRoot()), m_AssetRegistry(m_ProjectPaths) {}

    void ResourceManager::start()
    {
        // Settings first: they say which folders to scan and where the asset database lives.
        loadProjectSettings();

        const std::filesystem::path db = assetDatabaseFile();
        m_AssetDatabaseReadable = m_AssetRegistry.loadDatabase(db);
        if (!m_AssetDatabaseReadable) {
            A_ERROR("Asset database {} could not be read - left untouched, assets get temporary Guids this session", Filesystem::toUtf8(db));
        }
        for (const std::string& directory : m_ProjectSettings.assets.directories) {
            // The settings hold UTF-8 (from JSON and ImGui), so the path is built with fromUtf8().
            const std::filesystem::path resolved = m_ProjectPaths.resolve(Filesystem::fromUtf8(directory));
            m_AssetRegistry.addImportDirectory(resolved);
            m_AssetRegistry.scanDirectory(resolved);
        }
        saveAssetDatabase();

        EventManager::getInstance().AddEventListener<FileChanged>([this](const FileChanged& event) {
            // These name a path that no longer exists - a rename reports the old name first, then
            // the new one as RenamedTo. Loading them only ever failed with "Unable to open file".
            if (event.action == FileAction::Removed || event.action == FileAction::RenamedFrom) {
                return;
            }
            for (const auto& s : m_MeshImportFilter) {
                const std::string lowerExt = event.path.extension().string();
                if (s == lowerExt) {
                    A_INFO("Detected model file change: {}", event.path.string());
                    loadScene(event.path.string());
                    return;
                }
            }
        });

        loadModels();
        loadEditorIcons();
        registerDefaultPrimitives();
        loadAllCubeMaps();
        for (const auto& [name, data] : m_CubemapData) {
            A_DEBUG("Cubemap '{}' (ID {}) {}x{}", name, data.textureID, data.width, data.height);
            for (const auto& path : data.texturePath) {
                A_TRACE("    Path: {}", path);
            }
        }
    }

    void ResourceManager::loadModels()
    {
        std::array<std::string, 2> filter;
        filter[0] = ".fbx";
        filter[1] = ".obj";
        const std::vector<std::string> paths = Filesystem::getAllFilesInDirectoryRecursive(ASSET_PATH "models", filter);

        for (auto& v : paths) {
            loadScene(v);
        }
    }

    /**
 * @brief Scans and loads all cubemaps and environment maps from designated directories.
 * * This function handles two distinct loading paths:
 * 1. LDR Cubemaps: Scans the "/LDR" subdirectory for folders containing sets of 6 textures.
 * 2. HDR Panoramas: Scans the "/HDR" subdirectory for single-file .hdr or .hdri images.
 * *
 */
void ResourceManager::loadAllCubeMaps()
{
    std::vector<Filesystem::Directory> cubeMapLDR = Filesystem::getAllDirectories(CUBEMAP_PATH "/LDR");
    const std::vector<std::string> filter = {".hdr", ".hdri"};
    std::vector<std::string> cubeMapHDR = Filesystem::getAllFilesInDirectoryRecursive(CUBEMAP_PATH "/HDR", filter);

    if (!cubeMapLDR.empty())
    {
        for (auto& directory : cubeMapLDR)
        {
            loadAndStoreCubemap(directory.name, directory.files);
        }
    }

    if (!cubeMapHDR.empty())
    {
        for (std::string file : cubeMapHDR)
        {
            loadAndStoreCubemap(file);
        }
    }
}

/**
 * @brief Decodes image data from disk into CPU memory.
 * * Iterates through all registered paths in the CubemapData and uses stb_image
 * to load pixel data. It automatically switches between floating-point loading
 * for HDR and byte loading for standard LDR images.
 * * @param data Reference to the CubemapData structure to be populated with dimensions and pixels.
 * @note Pixel memory is allocated via stb_image and must be freed using CubemapData::freePixelData().
 */
void ResourceManager::loadCubemapTexture(CubemapData& data){
        for (u32 i = 0; i < data.texturePath.size(); i++) {
            const char* path = data.texturePath[i].c_str();
            if (data.isHDR)
            {
                stbi_set_flip_vertically_on_load(true);
                float* pixels = stbi_loadf(path, &data.width, &data.height, &data.channels, 0);
                data.pixelData[i] = pixels;
            }
            else
            {
                stbi_set_flip_vertically_on_load(false);
                unsigned char* pixels = stbi_load(path, &data.width, &data.height, &data.channels, 0);
                data.pixelData[i] = static_cast<void*>(pixels);
            }

            if (!data.pixelData[i])
            {
                A_ERROR("Failed to load cubemap face: {}", path);
            }
        }
}

/**
 * @brief Maps a file path to its corresponding cube face index based on naming conventions.
 * * Standard OpenGL Cubemap indexing:
 * - 0: Positive X (Right)
 * - 1: Negative X (Left)
 * - 2: Positive Y (Top)
 * - 3: Negative Y (Bottom)
 * - 4: Positive Z (Back)
 * - 5: Negative Z (Front)
 * *
 * * @param data The CubemapData structure where the path will be assigned.
 * @param path The file path to analyze.
 */
void ResourceManager::MapCubemapFacesLDR(CubemapData& data, const std::string& path)
{
    std::string fileName = Filesystem::getFileName(path);

    std::string lowerName = fileName;
    std::ranges::transform(lowerName, lowerName.begin(),
                           [](const unsigned char c){ return std::tolower(c); });

    if (lowerName.find("right") != std::string::npos)       data.texturePath[0] = path;
    else if (lowerName.find("left") != std::string::npos)   data.texturePath[1] = path;
    else if (lowerName.find("top") != std::string::npos)    data.texturePath[2] = path;
    else if (lowerName.find("bottom") != std::string::npos) data.texturePath[3] = path;
    else if (lowerName.find("back") != std::string::npos)   data.texturePath[4] = path;
    else if (lowerName.find("front") != std::string::npos)  data.texturePath[5] = path;
    else {
        A_WARN("Could not map cubemap face for file: {}", path);
    }
}
    /**
 * @brief Loads a cubemap from a set of 6 individual image files (LDR).
 * * This function is used for traditional sky boxes where each face of the cube
 * (+X, -X, +Y, -Y, +Z, -Z) is stored in a separate file. The files are
 * automatically mapped to their respective cube faces based on their filenames.
 * * @param name The unique identifier (key) to store the cubemap in the ResourceManager.
 * @param paths A vector containing exactly 6 file paths to the texture images.
 * * @note If the vector does not contain exactly 6 paths, the loading process
 * will be aborted and a warning will be logged to the console.
 * @note The faces are uploaded through IGraphicsContext::uploadCubemap() before the data is
 * moved into the map; that also frees the CPU pixels.
 */
void ResourceManager::loadAndStoreCubemap(const std::string& name, const std::vector<std::string>& paths) {
    constexpr i32 cubemapSizeLDR = 6;
    if (paths.size() == cubemapSizeLDR)
    {
        CubemapData data;
        data.texturePath.resize(6);
        for (u32 i = 0; i < cubemapSizeLDR; i++)
        {
            MapCubemapFacesLDR(data, paths[i]);
        }

        loadCubemapTexture(data);
        uploadCubemap(data);
        m_CubemapData[name] = std::move(data);
    }
    else
    {
        A_WARN("Cubemap directory '{}' contains {} files! Skipping...", name, paths.size());
    }
}

/**
 * @brief Loads an environment map from a single HDR panorama file.
 * * This function automatically detects if the file is in a high dynamic range format.
 * The image is treated as an equirectangular panorama, commonly used for
 * Image Based Lighting (IBL) or high-quality sky boxes.
 * * @param file The full system path to the HDR/HDRI file.
 * * @note This sets the isHDR flag within CubemapData, which makes the upload create a float
 * texture for high precision. Like the LDR overload, it uploads before moving into the map.
 */
void ResourceManager::loadAndStoreCubemap(const std::string& file) {
        if (stbi_is_hdr(file.c_str()))
        {
            CubemapData data;
            data.isHDR = true;
            data.texturePath.push_back(file);

            loadCubemapTexture(data);
            uploadCubemap(data);
            std::string name = Filesystem::getFileName(file);
            m_CubemapData[name] = std::move(data);
        }
}

    void ResourceManager::uploadCubemap(CubemapData& data) const
    {
        if (!m_GraphicsContext) {
            A_WARN("No graphics context set, cubemap not uploaded");
            return;
        }
        m_GraphicsContext->uploadCubemap(data);
    }

    void ResourceManager::uploadMesh(const u32 meshID)
    {
        if (!m_GraphicsContext) {
            A_WARN("No graphics context set, mesh {} not uploaded", meshID);
            return;
        }
        MeshGPUHandle& gpuHandle = m_GPUMeshes[meshID];
        // A reload replaces the old buffers; destroying an empty handle is a no-op.
        m_GraphicsContext->destroyMesh(gpuHandle);
        gpuHandle = m_GraphicsContext->createMesh(m_Meshes[meshID]);
    }

    GuiTextureHandle ResourceManager::getEditorIcon(const std::string& name)
    {
        auto it = m_EditorIcons.find(name);
        if (it != m_EditorIcons.end()) {
            return m_GraphicsContext ? m_GraphicsContext->getGuiTextureHandle(it->second) : 0;
        }
        throw std::runtime_error("Icon not found: " + name + "!");
    }

    u32 ResourceManager::registerCustomMesh(Mesh&& mesh, const std::string& name)
    {
        // Reuse an existing mesh registered under the same name to prevent duplicates
        // and to keep the name -> ID mapping stable across the session.
        if (const auto it = m_MeshIDbyName.find(name); it != m_MeshIDbyName.end()) {
            return it->second;
        }

        const uint32_t id = m_NextMeshID++;

        m_Meshes[id] = std::move(mesh);

        uploadMesh(id);

        m_MeshNames[id] = name;
        m_MeshIDbyName.emplace(name, id);

        return id;
    }

    void ResourceManager::loadEditorIcons()
    {
        std::array<std::string_view,2> filter;
        filter[0] = ".png";
        filter[1] = ".jpg";
        const std::vector<std::string> paths = Filesystem::getAllFilesInDirectory(ASSET_PATH "icons/editor", filter);
        // UI icons are drawn at their native size: no mips, no tiling.
        SamplerState iconSampler;
        iconSampler.minFilter = FilterModeMin::Linear;
        iconSampler.magFilter = FilterModeMag::Linear;

        for (auto& v : paths)
        {
            std::string fileName = Filesystem::getFileName(v);
            m_EditorIcons[fileName] = loadTextureFromFile(v.c_str(), iconSampler, TextureFormat::RGBA8_UNORM);
        }
    }

    VertexInputHandle ResourceManager::getMeshVaoByID(const u32 meshID) const
    {
		auto it = m_GPUMeshes.find(meshID);
		if (it != m_GPUMeshes.end())
		{
			return it->second.vao;
		}
        A_WARN("Mesh ID {} not found!", meshID);
        return VertexInputHandle{};
    }

	u32 ResourceManager::getMeshIndexSizeByID(const u32 meshID) const {
		auto it = m_Meshes.find(meshID);
        if (it != m_Meshes.end())
        {
			return it->second.indexBuffer.size();
        }
        A_WARN("Mesh ID {} not found!", meshID);
        return 0;
    }

    const Mesh& ResourceManager::getMeshByID(const u32 meshID) const
    {
        if (!m_Meshes.contains(meshID))
        {
            A_WARN("m_Meshes doesn't contain the specified meshID");
        }
        return m_Meshes.at(meshID);

    }

    std::string ResourceManager::getMeshNameByID(const u32 id) const
    {
        const auto it = m_MeshNames.find(id);
        return it != m_MeshNames.end() ? it->second : std::string{};
    }

    bool ResourceManager::tryGetMeshIDByName(const std::string& name, u32& out) const
    {
        const auto it = m_MeshIDbyName.find(name);
        if (it == m_MeshIDbyName.end()) return false;
        out = it->second;
        return true;
    }

    bool ResourceManager::tryGetMeshIDByGuid(const Guid& guid, u32& out) const
    {
        const auto it = m_MeshIDbyGuid.find(guid);
        if (it == m_MeshIDbyGuid.end()) return false;
        out = it->second;
        return true;
    }

    bool ResourceManager::tryGetGuidByMeshID(const u32 meshID, Guid& out) const
    {
        // A linear search is fine: only the scene serializer asks, once per entity on save.
        for (const auto& [guid, id] : m_MeshIDbyGuid) {
            if (id == meshID) {
                out = guid;
                return true;
            }
        }
        return false;
    }

    void ResourceManager::registerDefaultPrimitives()
    {
        Mesh cube;
        PrimitiveGenerator::generateCube(cube);
        registerCustomMesh(std::move(cube), "Default_Cube");

        Mesh plane;
        PrimitiveGenerator::generatePlane(plane);
        registerCustomMesh(std::move(plane), "Default_Plane");

        Mesh sphere;
        PrimitiveGenerator::generateSphere(sphere);
        registerCustomMesh(std::move(sphere), "Default_Sphere");
    }

    u32 ResourceManager::getMeshNamesSize() const
    {
        return static_cast<u32>(m_MeshNames.size());
    }

    const std::unordered_map<u32, std::string>& ResourceManager::getMeshNames() const
    {
        return m_MeshNames;
    }

    // Editor icons and model textures go through IGraphicsContext::uploadTexture(). The
    // context is created in main.cpp and handed in before start(); its GL state is already
    // usable at that point because WindowManager has made the native context current.
    // Still open: the texture cooker - BC-compressed assets need a compressed upload path
    // behind the interface.
    Texture ResourceManager::loadTextureFromFile(const char* path, const SamplerState& sampler, const TextureFormat format)
    {
        Texture texture;
        if (!m_GraphicsContext) {
            A_WARN("No graphics context set, texture not uploaded: {}", path);
            return texture;
        }

        i32 w, h, channels;
        unsigned char* pixels = stbi_load(path, &w, &h, &channels, 4);
        if (!pixels) {
            A_WARN("Texture could not be loaded ({}): {}", stbi_failure_reason(), path);
            return texture;
        }

        texture.width = static_cast<u32>(w);
        texture.height = static_cast<u32>(h);
        texture.channels = 4;
        texture.internalFormat = format;
        texture.sampler = sampler;

        const bool needsMips = sampler.minFilter == FilterModeMin::Billinear
                            || sampler.minFilter == FilterModeMin::Trillinear;
        m_GraphicsContext->uploadTexture(texture, pixels, needsMips);

        stbi_image_free(pixels);
        return texture;
    }

    u32 ResourceManager::loadModelTexture(const std::string& path, const bool srgb)
    {
        if (path.empty()) {
            return 0;
        }
        if (const auto it = m_ModelTextures.find(path); it != m_ModelTextures.end()) {
            return it->second.textureID;
        }

        // Surface textures repeat and are minified far more often than icons, so they need
        // wrapping and mipmaps - without them distant geometry aliases badly.
        SamplerState surfaceSampler;
        surfaceSampler.minFilter = FilterModeMin::Trillinear;
        surfaceSampler.magFilter = FilterModeMag::Linear;
        surfaceSampler.wrapS = WrapMode::Repeat;
        surfaceSampler.wrapT = WrapMode::Repeat;

        // A failed load is cached too (textureID 0), so it is not retried every frame.
        const Texture texture = loadTextureFromFile(path.c_str(), surfaceSampler,
            srgb ? TextureFormat::RGBA8_SRGB : TextureFormat::RGBA8_UNORM);
        m_ModelTextures.emplace(path, texture);
        return texture.textureID;
    }
    /**
     * @brief Records what one imported material declares, so the renderer can build it later.
     * @details Texture paths in a model file are relative to the file itself, so they are resolved
     *          against its directory here - the renderer no longer knows where the model came from.
     * @param material The Assimp material to read.
     * @param modelDirectory Directory of the model file, used as the base for relative paths.
     * @return The material name, which is also the key the submesh refers to.
     */
    std::string ResourceManager::recordMaterial(const aiMaterial* material, const std::string& modelDirectory)
    {
        aiString nameValue;
        std::string name = (material->Get(AI_MATKEY_NAME, nameValue) == AI_SUCCESS)
                               ? std::string(nameValue.C_Str())
                               : std::string("UnnamedMaterial");

        // Deliberately no early return on a known name: on a reload the file has just been
        // re-read, and its definition is the current one. Skipping here was why editing a .mtl
        // changed nothing - the mesh came back with new geometry and the old surface.

        MaterialDef def;
        def.name = name;

        aiColor3D diffuse(1.0f, 1.0f, 1.0f);
        if (material->Get(AI_MATKEY_COLOR_DIFFUSE, diffuse) == AI_SUCCESS) {
            def.albedo = vec3(diffuse.r, diffuse.g, diffuse.b);
        }

        // Wavefront stores a specular exponent (Ns, 0..1000), the renderer wants roughness.
        // Higher exponent means a tighter highlight, so the two run in opposite directions.
        float shininess = 0.0f;
        if (material->Get(AI_MATKEY_SHININESS, shininess) == AI_SUCCESS && shininess > 0.0f) {
            def.roughness = std::clamp(1.0f - std::sqrt(shininess / 1000.0f), 0.05f, 1.0f);
        }

        // map_Kd, map_Ns, map_Ke and map_Bump in the order Assimp reports them for Wavefront.
        // map_Bump arrives as HEIGHT rather than NORMALS, so both are tried.
        const auto texturePath = [&](const aiTextureType type) -> std::string {
            aiString relative;
            if (material->GetTexture(type, 0, &relative) != AI_SUCCESS) {
                return {};
            }
            return Filesystem::resolveRelativeTo(modelDirectory, relative.C_Str());
        };

        def.albedoMap = texturePath(aiTextureType_DIFFUSE);
        def.roughnessMap = texturePath(aiTextureType_SHININESS);
        def.emissiveMap = texturePath(aiTextureType_EMISSIVE);
        def.normalMap = texturePath(aiTextureType_NORMALS);
        if (def.normalMap.empty()) {
            def.normalMap = texturePath(aiTextureType_HEIGHT);
        }

        // insert_or_assign, not emplace: emplace keeps the existing entry on a duplicate key,
        // which is the same stale-definition problem one layer down.
        m_MaterialDefs.insert_or_assign(name, std::move(def));
        return name;
    }

    void ResourceManager::processNode(Mesh& temp, const aiScene* scene, aiNode* node,
                                      const std::string& modelDirectory)
    {
        for (unsigned int i = 0; i < node->mNumMeshes; i++) {
            aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
            aiColor3D color(1.0f, 1.0f, 1.0f);
            aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];

            std::vector<unsigned int> indexBuffer;
            std::vector<Vertex> vertices;
            vertices.reserve(mesh->mNumVertices);

            bool hasNormals = mesh->HasNormals();
            if (!hasNormals) {
                A_WARN("Mesh vertex has no normals");
            }
            material->Get(AI_MATKEY_COLOR_DIFFUSE, color);
            for (unsigned int j = 0; j < mesh->mNumVertices; j++) {
                Vertex vertex{};
                aiVector3D worldPos = mesh->mVertices[j];
                vertex.pos = vec3(worldPos.x, worldPos.y, worldPos.z);

                if (hasNormals) {
                    vertex.normal = vec3(mesh->mNormals[j].x, mesh->mNormals[j].y, mesh->mNormals[j].z);
                }

                if (mesh->HasTextureCoords(0)) {
                    vertex.uv = vec2(mesh->mTextureCoords[0][j].x, mesh->mTextureCoords[0][j].y);
                }
                vertex.color = vec3(color.r, color.g, color.b);
                vertices.push_back(vertex);
            }
           
            auto& vb = temp.vertexbuffer;
            auto& ib = temp.indexBuffer;

            const uint32_t baseVertex = static_cast<uint32_t>(vb.size());
            const uint32_t indexStart = static_cast<uint32_t>(ib.size());

            vb.insert(vb.end(), vertices.begin(), vertices.end());

            for (unsigned int k = 0; k < mesh->mNumFaces; k++) {
                const aiFace& f = mesh->mFaces[k];
                for (unsigned int t = 0; t < f.mNumIndices; t++) {
                    ib.push_back(baseVertex + f.mIndices[t]);
                }
            }

            // One submesh per imported mesh: they share the buffers above, but each keeps its
            // own material, so a room does not end up painted in a single texture.
            temp.submeshes.push_back(Submesh{
                indexStart,
                static_cast<uint32_t>(ib.size()) - indexStart,
                recordMaterial(material, modelDirectory)
            });
        }
        for (unsigned int i = 0; i < node->mNumChildren; i++) {
            processNode(temp, scene, node->mChildren[i], modelDirectory);
        }
    }

    void ResourceManager::loadScene(const std::string& path) {
        Assimp::Importer importer;
        const aiScene* scene = importer.ReadFile(
            path.c_str(),
            aiProcess_Triangulate |
            aiProcess_ConvertToLeftHanded |
            aiProcess_FlipUVs |
            aiProcess_GenNormals
        );
        uint32_t id = 0;
        if (!scene) {
            A_WARN("Failed to load model '{}': {}", path, importer.GetErrorString());
            return;
        }
        std::string meshName = Filesystem::getFileName(path);
        if (m_MeshIDbyName.contains(meshName)) {
            A_DEBUG("Mesh '{}' already exists, refreshing asset", meshName);
            id = m_MeshIDbyName.at(meshName);
        } else {
            id = m_NextMeshID++;

            m_Meshes[id] = Andromeda::Mesh{};

            m_MeshNames[id] = meshName;

            m_MeshIDbyName.emplace(meshName, id);

            if (const AssetManagement::AssetRecord* record = m_AssetRegistry.findByPath(path)) {
                m_MeshIDbyGuid[record->guid] = id;
            }
        }


        aiNode* rootNode = scene->mRootNode;
        Mesh temp;
        processNode(temp, scene, rootNode, Filesystem::getDirectory(path));

        m_Meshes[id] = std::move(temp);
        uploadMesh(id);

        // Only now is the mesh fully valid on both sides, so this is the earliest point at
        // which anything derived from it may be rebuilt. Listeners get the id and nothing
        // else - whether this was a first import or a reload, and whether the file was an
        // .obj or an .fbx, is this function's business, not theirs.
        EventManager::getInstance().Dispatch(MeshReloaded::GetStaticType(), MeshReloaded(id));
    }

    ShaderProgramHandle ResourceManager::loadShaderRHI(IGraphicsContext* ctx, const std::string& name, const std::string& vertPath, const std::string& fragPath) {
        auto it = m_RhiShaders.find(name);
        if (it != m_RhiShaders.end()) {
            return it->second;
        }

        ShaderProgramHandle handle = ctx->createShaderProgram(vertPath, fragPath);
        m_RhiShaders[name] = handle;
        return handle;
    }

    ShaderProgramHandle ResourceManager::loadComputeShaderRHI(IGraphicsContext* ctx, const std::string& name, const std::string& computePath) {
        auto it = m_RhiShaders.find(name);
        if (it != m_RhiShaders.end()) {
            return it->second;
        }

        ShaderProgramHandle handle = ctx->createComputeProgram(computePath);
        m_RhiShaders[name] = handle;
        return handle;
    }

    ShaderProgramHandle ResourceManager::loadComputeShaderRHI(IGraphicsContext* ctx, const std::string& name, const std::string& computePath, const char* stageName) {
        auto it = m_RhiShaders.find(name);
        if (it != m_RhiShaders.end()) {
            return it->second;
        }

        std::string entryPoint = computePath;
        size_t spvPos = entryPoint.rfind(".spv");
        if (spvPos != std::string::npos) {
            entryPoint = entryPoint.substr(0, spvPos);
        }
        size_t lastDot = entryPoint.find_last_of('.');
        if (lastDot != std::string::npos) {
            entryPoint = entryPoint.substr(lastDot + 1);
        }

        ShaderProgramHandle handle = ctx->createComputeProgram(computePath, entryPoint.c_str(), stageName);
        m_RhiShaders[name] = handle;
        return handle;
    }

    ShaderProgramHandle ResourceManager::getShaderRHI(const std::string& name) const {
        auto it = m_RhiShaders.find(name);
        if (it != m_RhiShaders.end()) [[likely]] {
            return it->second;
        }
        return ShaderProgramHandle{ 0 };
    }

    std::shared_ptr<Material> ResourceManager::createMaterial(const std::string& materialName, ShaderProgramHandle shaderHandle, IGraphicsContext* ctx) {
        auto it = m_Materials.find(materialName);
        if (it != m_Materials.end()) {
            return it->second;
        }

        auto newMaterial = std::make_shared<Material>(shaderHandle, ctx);
        m_Materials[materialName] = newMaterial;

        return newMaterial;
    }

    std::shared_ptr<Material> ResourceManager::getMaterial(const std::string& materialName) const {
        auto it = m_Materials.find(materialName);
        if (it != m_Materials.end()) [[likely]] {
            return it->second;
        }
        return nullptr;
    }

    void ResourceManager::destroyRHIResources(IGraphicsContext* ctx) {
        for (auto& handle : m_RhiShaders | std::views::values) {
            ctx->destroyShaderProgram(handle);
        }
        m_RhiShaders.clear();
        m_Materials.clear();
        for (auto* textures : { &m_EditorIcons, &m_ModelTextures }) {
            for (Texture& texture : *textures | std::views::values) {
                if (texture.textureID != 0) {
                    ctx->destroyTexture(texture);
                }
            }
            textures->clear();
        }
    }

    GuiTextureHandle ResourceManager::getPreviewImage(const u32 meshID) const
    {
        const auto it = m_PreviewImages.find(meshID);
        return it != m_PreviewImages.end() ? it->second : 0;
    }

    void ResourceManager::setPreviewImage(const u32 meshID, const GuiTextureHandle image)
    {
        m_PreviewImages[meshID] = image;
    }

    ProjectSettings& ResourceManager::getProjectSettings() {
        return m_ProjectSettings;
    }

    void ResourceManager::loadProjectSettings() {
        const std::filesystem::path file = m_ProjectPaths.settingsFile();
        ProjectSettingsFile::LoadResult loaded = ProjectSettingsFile::load(file);
        m_ProjectSettings = std::move(loaded.settings);
        switch (loaded.status) {
            case ProjectSettingsFile::Status::Loaded:
                m_ProjectSettingsReadable = true;
                break;
            case ProjectSettingsFile::Status::Missing:
                // First start of this project: keep the defaults and write them, so the file exists.
                m_ProjectSettingsReadable = true;
                saveProjectSettings();
                break;
            case ProjectSettingsFile::Status::Invalid:
                // Same rule as for the asset database: what could not be read is not overwritten. This
                // session runs on the defaults, the file stays as it is so it can be repaired.
                A_ERROR("Project settings {} could not be read: {}", Filesystem::toUtf8(file), loaded.error);
                m_ProjectSettingsReadable = false;
                break;
        }
    }

    bool ResourceManager::saveProjectSettings() const {
        const std::filesystem::path file = m_ProjectPaths.settingsFile();
        if (!m_ProjectSettingsReadable) {
            A_WARN("Project settings not saved: {} could not be read at startup and is left untouched", Filesystem::toUtf8(file));
            return false;
        }
        std::string error;
        if (!ProjectSettingsFile::save(file, m_ProjectSettings, &error)) {
            A_WARN("Project settings not saved to {}: {}", Filesystem::toUtf8(file), error);
            return false;
        }
        return true;
    }

    std::filesystem::path ResourceManager::assetDatabaseFile() const {
        return m_ProjectPaths.resolve(Filesystem::fromUtf8(m_ProjectSettings.assets.databaseDirectory)) / "asset_db.json";
    }

    bool ResourceManager::saveAssetDatabase() const {
        if (!m_AssetDatabaseReadable) {
            return false;  // reported once at startup, the file is left for repair
        }
        const std::filesystem::path db = assetDatabaseFile();
        if (!m_AssetRegistry.saveDatabase(db)) {
            A_WARN("Could not write asset database {}", Filesystem::toUtf8(db));
            return false;
        }
        return true;
    }

    void ResourceManager::scanAssetDirectory(const std::string& directory) {
        const std::filesystem::path resolved = m_ProjectPaths.resolve(Filesystem::fromUtf8(directory));
        m_AssetRegistry.addImportDirectory(resolved);
        m_AssetRegistry.scanDirectory(resolved);
        saveAssetDatabase();
    }

    void ResourceManager::forgetAssetDirectory(const std::string& directory) {
        m_AssetRegistry.removeImportDirectory(m_ProjectPaths.resolve(Filesystem::fromUtf8(directory)));
    }

    bool ResourceManager::renameAsset(const Guid& guid, const std::string& newName) {
        const AssetManagement::AssetRecord* record = m_AssetRegistry.findByGuid(guid);
        if (record == nullptr) {
            return false;
        }
        const std::string oldName = record->name;
        const std::string oldPath = record->path;

        const AssetManagement::RenameResult result = m_AssetRegistry.renameAsset(guid, newName);
        switch (result.status) {
            case AssetManagement::RenameStatus::Renamed:
                break;
            case AssetManagement::RenameStatus::Unchanged:
                return true;
            case AssetManagement::RenameStatus::UnknownAsset:
                return false;
            case AssetManagement::RenameStatus::InvalidName:
                A_WARN("'{}' is not a valid file name", newName);
                return false;
            case AssetManagement::RenameStatus::NameTaken:
                A_WARN("Cannot rename '{}': an asset called '{}' already exists there", oldPath, newName);
                return false;
            case AssetManagement::RenameStatus::FileError:
                A_WARN("Could not rename '{}': {}", oldPath, result.error.message());
                return false;
        }

        // Has to happen before the file watcher reports the renamed file: loadScene() then finds
        // the mesh under its new name and reloads it in place instead of importing a second copy.
        if (const auto mesh = m_MeshIDbyName.find(oldName); mesh != m_MeshIDbyName.end()) {
            const u32 id = mesh->second;
            m_MeshIDbyName.erase(mesh);
            m_MeshIDbyName[record->name] = id;
            m_MeshNames[id] = record->name;
        }
        saveAssetDatabase();
        return true;
    }

    bool ResourceManager::deleteAsset(const Guid& guid) {
        const AssetManagement::AssetRecord* record = m_AssetRegistry.findByGuid(guid);
        if (record == nullptr) {
            return false;
        }
        const std::string path = record->path; // copied: removeAsset() destroys the record
        if (!OS::moveToTrash(Filesystem::fromUtf8(path))) {
            A_WARN("Could not move '{}' to the Recycle Bin", path);
            return false;
        }
        m_AssetRegistry.removeAsset(guid);
        // The scene serializer must not save a Guid whose file is gone; the mesh itself stays loaded.
        m_MeshIDbyGuid.erase(guid);
        saveAssetDatabase();
        return true;
    }

    const ProjectPaths& ResourceManager::getProjectPaths() const {
        return m_ProjectPaths;
    }

    AssetManagement::AssetRegistry& ResourceManager::getAssetRegistry() {
        return m_AssetRegistry;
    }
}
