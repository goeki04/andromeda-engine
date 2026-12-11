#pragma once

/**
 * @file resource_manager.h
 * @brief Central asset-management subsystem: loads, caches and serves meshes, textures, cubemaps, shaders and materials.
 */

#include <vector>
#include <unordered_map>
#include <string>
#include <memory>
#include <assimp/scene.h>
#include "a_components.hpp"
#include "a_geometry.hpp"
#include "a_primitives.hpp"
#include "a_ISubsystem.hpp"
#include "a_CubemapData.hpp"
#include "a_IGraphicsContext.hpp"
#include "a_Material.hpp"
#include "a_event_manager.hpp"
#include "a_AssetRegistry.hpp"
#include "a_IMeshLookup.hpp"
#include "a_ProjectPaths.hpp"
#include "a_ProjectSettings.hpp"
#include <filesystem>
namespace Andromeda {

    /**
     * @class ResourceManager
     * @brief asset management subsystem for the Andromeda Engine.
     * * The ResourceManager handles the asynchronous or synchronous loading, caching,
     * and distribution of all heavy assets. This includes 3D models (via Assimp),
     * textures, HDR/LDR cubemaps, UI icons, and the compilation of OpenGL shader programs.
     * It answers the scene serializer's mesh questions through IMeshLookup.
     */
    class ResourceManager : public ISubsystem, public IMeshLookup {
    public:
        /** @brief Sets up the project paths; nothing is loaded before start(). */
        ResourceManager();

        static constexpr std::array<std::string_view, 2> s_SupportedModelFormat{
            ".fbx",
            ".obj"
        };

        /** @brief CPU-side storage of loaded mesh geometry, mapped by unique ID. */
        std::unordered_map<u32, Andromeda::Mesh> m_Meshes;

        /** @brief GPU textures of the UI/Editor icons, mapped by filename. */
        std::unordered_map<std::string, Texture> m_EditorIcons;

        /** @brief Loaded cubemap environment data (LDR skies or HDR panoramas), mapped by name. */
        std::unordered_map<std::string, CubemapData> m_CubemapData;

        static constexpr std::array<std::string_view, 2> m_MeshImportFilter{".obj", ".fbx"};

        /**
         * @brief What the imported model files declared about their materials, keyed by material name.
         * @details Filled while importing, consumed by the renderer once it has a shader and a
         *          context to build real Materials from. Submesh::materialName indexes into this.
         */
        std::unordered_map<std::string, MaterialDef> m_MaterialDefs;

        /** @brief GPU textures loaded for model materials, keyed by absolute file path. A textureID of 0 records a failed load. */
        std::unordered_map<std::string, Texture> m_ModelTextures;

        std::unordered_map<Guid, u32> m_MeshIDbyGuid; ///< Bridge from the registry to the loaded mesh, until the engine works with Guids itself.

        /**
         * @brief Loads a model texture once and returns its GPU id, 0 when it cannot be loaded.
         * @details Repeated calls with the same path return the cached texture, so materials that
         *          share a map do not upload it twice. Unlike the editor icons these are sampled
         *          with wrapping and mipmaps, which is what surface textures need.
         * @param srgb True for colour maps (albedo, emissive), which are authored in sRGB and have
         *             to be converted to linear before lighting. False for data maps such as
         *             roughness and normals - converting those would corrupt their values.
         */
        u32 loadModelTexture(const std::string& path, bool srgb);

        /**
         * @brief Gets the static compile-time string identifier of the subsystem.
         * @return A string_view containing "ResourceManager".
         */
        static constexpr std::string_view GetStaticName() { return "ResourceManager"; }

        /**
         * @brief Gets the runtime string identifier of the subsystem.
         * @return A C-string containing the subsystem's name.
         */
        [[nodiscard]] const char* getSubsystemName() const override { return GetStaticName().data(); }

        /**
         * @brief Initializes the subsystem, pre-compiles core shaders, and initiates the asset loading pipeline.
         */
        void start() override;

        /**
         * @brief Hands the manager the graphics context for GPU uploads. Call before start().
         * @param context Non-owning; may be nullptr (e.g. in tests), in which case GPU uploads
         *                keep their current fallback.
         */
        void setGraphicsContext(IGraphicsContext* context) { m_GraphicsContext = context; }

        /**
         * @brief Recursively scans the "models" directory and loads all .fbx and .obj files via Assimp.
         */
        void loadModels();

        /**
         * @brief Scans and loads all cubemaps and environment maps.
         * Handles both LDR sets (6 individual textures) and HDR equirectangular panoramas.
         */
        void loadAllCubeMaps();


        /**
         * @brief Loads PNG/JPG editor UI icons from the designated asset folder and registers them.
         */
        void loadEditorIcons();

        /**
         * @brief Retrieves the GUI handle of a specific editor icon, ready for ImGui.
         * @param name The filename of the icon (without path).
         * @return The GUI texture handle. Throws an exception if the icon is not found.
         */
        GuiTextureHandle getEditorIcon(const std::string& name);

        /**
         * @brief Retrieves the OpenGL Vertex Array Object (VAO) ID for a given mesh.
         * @param meshID The unique identifier of the mesh.
         * @return The OpenGL VAO ID.
         */
        [[nodiscard]] VertexInputHandle getMeshVaoByID(u32 meshID) const;

        /**
         * @brief Retrieves the number of indices for a given mesh, required for glDrawElements.
         * @param meshID The unique identifier of the mesh.
         * @return The size of the index buffer.
         */
        [[nodiscard]] u32 getMeshIndexSizeByID(u32 meshID) const;

        /**
         * @brief Retrieves the CPU-side mesh data structure.
         * @param meshID The unique identifier of the mesh.
         * @return A constant reference to the Mesh data.
         */
        [[nodiscard]] const Mesh& getMeshByID(u32 meshID) const;

        /**
         * @brief Resolves a (volatile) mesh ID to its stable, persistable name.
         * @param id The session-local mesh ID.
         * @return The mesh name, or an empty string if the ID is unknown.
         */
        [[nodiscard]] std::string getMeshNameByID(u32 id) const override;

        /**
         * @brief Resolves a stable mesh name to the current session's mesh ID.
         * @param name The stable mesh name (e.g. "Default_Cube").
         * @param out Receives the resolved mesh ID on success.
         * @return true if the name is known, false otherwise.
         */
        [[nodiscard]] bool tryGetMeshIDByName(const std::string& name, u32& out) const override;

        /**
         * @brief Finds the loaded mesh that belongs to an asset of the registry.
         * @details A bool plus out parameter rather than a sentinel: mesh IDs start at 0, so
         *          the first loaded mesh has ID 0 and no ID value can mean "not found".
         * @param guid Guid of a Mesh record in the AssetRegistry.
         * @param out  Receives the mesh ID; left untouched if none was loaded for that asset.
         * @return True if a mesh was loaded for the asset.
         */
        [[nodiscard]] bool tryGetMeshIDByGuid(const Guid& guid, u32& out) const override;

        /**
         * @brief The reverse of tryGetMeshIDByGuid(): the asset a loaded mesh was imported from.
         * @param meshID ID of a loaded mesh.
         * @param out    Receives the Guid; left untouched if the mesh has none.
         * @return False for meshes without a file, such as the built-in primitives.
         */
        [[nodiscard]] bool tryGetGuidByMeshID(u32 meshID, Guid& out) const override;

        /**
         * @brief Registers the built-in primitive meshes (Cube, Plane, Sphere) under
         *        stable names so that loaded scenes can always resolve them.
         */
        void registerDefaultPrimitives();

        /**
         * @brief Gets the total amount of unique 3D models currently loaded in memory.
         * @return The number of entries in getMeshNames().
         */
        [[nodiscard]] u32 getMeshNamesSize() const;

        /**
         * @brief The display name of every loaded mesh, by mesh ID.
         * @return A constant reference to the map of mesh names.
         */
        [[nodiscard]] const std::unordered_map<u32, std::string>& getMeshNames() const;


        /**
         * @brief Decodes an image file and uploads it as an RGBA 2D texture through the graphics context.
         * @param path The filepath to the image.
         * @param sampler Filtering/wrapping to apply; mips are generated if its min filter needs them.
         * @param format RGBA8_UNORM for data and UI, RGBA8_SRGB for colour maps.
         * @return The uploaded texture, or one with textureID 0 if the file could not be decoded
         *         or no graphics context is set.
         */
        Texture loadTextureFromFile(const char* path, const SamplerState& sampler, TextureFormat format);

        /**
         * @brief Loads a traditional 6-face LDR cubemap.
         * @param name The unique identifier for this cubemap.
         * @param paths A vector containing exactly 6 file paths mapped to cube faces.
         */
        void loadAndStoreCubemap(const std::string& name, const std::vector<std::string>& paths);

        /**
         * @brief Loads a single-file HDR/HDRI equirectangular panorama.
         * @param file The full system path to the HDR file.
         */
        void loadAndStoreCubemap(const std::string& file);


        /**
         * @brief Dynamically registers a custom, procedurally generated mesh into the resource manager.
         * @param mesh The generated Mesh data (passed via r-value reference for move semantics).
         * @param name The display name of the mesh (e.g., "Cube", "Sphere").
         * @return The newly assigned unique mesh ID.
         */
        u32 registerCustomMesh(Mesh&& mesh, const std::string& name);


        /**
         * @brief Loads, compiles and caches a shader program through the RHI under a lookup name.
         * @param ctx The graphics context used to create the program (backend-agnostic).
         * @param name The key under which the resulting shader is cached and later retrieved.
         * @param vertPath Path to the vertex shader source.
         * @param fragPath Path to the fragment shader source.
         * @return A handle to the created (or already cached) shader program.
         */
        ShaderProgramHandle loadShaderRHI(IGraphicsContext* ctx, const std::string& name, const std::string& vertPath, const std::string& fragPath);

        /**
         * @brief Loads, compiles and caches a compute shader program through the RHI under a lookup name.
         * @details Shares the same name -> handle cache as @c loadShaderRHI, so compute and
         *          graphics programs must use distinct cache keys.
         * @param ctx The graphics context used to create the program (backend-agnostic).
         * @param name The key under which the resulting shader is cached and later retrieved.
         * @param computePath Path to the compute shader source.
         * @return A handle to the created (or already cached) compute program.
         */
        ShaderProgramHandle loadComputeShaderRHI(IGraphicsContext* ctx, const std::string& name, const std::string& computePath);
        ShaderProgramHandle loadComputeShaderRHI(IGraphicsContext* ctx, const std::string& name, const std::string& computePath, const char* stageName);
        /**
         * @brief Retrieves a previously loaded shader program by name.
         * @param name The cache key the shader was registered under.
         * @return The cached shader handle (a default/zero handle if not found).
         */
        ShaderProgramHandle getShaderRHI(const std::string& name) const;

        /**
         * @brief Creates and caches a material instance bound to a given shader program.
         * @param materialName The key under which the material is cached.
         * @param shaderHandle The shader program the material wraps.
         * @param ctx The graphics context used to allocate any backing GPU resources (e.g. UBOs).
         * @return A shared pointer to the newly created material.
         */
        std::shared_ptr<Material> createMaterial(const std::string& materialName, ShaderProgramHandle shaderHandle, IGraphicsContext* ctx);

        /**
         * @brief Retrieves a previously created material by name.
         * @param materialName The cache key the material was registered under.
         * @return A shared pointer to the material, or nullptr if not found.
         */
        std::shared_ptr<Material> getMaterial(const std::string& materialName) const;

        /**
         * @brief Releases all GPU-side RHI resources (shaders, materials, textures) owned by the manager.
         * @details Must be called while the graphics context is still valid, i.e. before shutdown.
         * @param ctx The graphics context used to destroy the resources.
         */
        void destroyRHIResources(IGraphicsContext* ctx);

        /** @brief GUI handle of the mesh's rendered preview, 0 if there is none yet. */
        GuiTextureHandle getPreviewImage(const u32 meshID) const;
        void setPreviewImage(const u32 meshID, const GuiTextureHandle image);
        AssetManagement::AssetRegistry& getAssetRegistry();

        /** @brief The project's settings, loaded from ProjectSettings/project.json in start(). */
        ProjectSettings& getProjectSettings();

        /** @brief Where the project lives; converts the paths stored in its settings. */
        [[nodiscard]] const ProjectPaths& getProjectPaths() const;

        /**
         * @brief Writes the settings to ProjectSettings/project.json.
         * @return false if writing failed, or if the file could not be read at startup - a file that
         *         could not be read is never overwritten, so it can still be repaired by hand.
         */
        bool saveProjectSettings() const;

        /**
         * @brief Registers an asset directory with the registry, scans it and saves the asset database.
         * @param directory Relative to the project root, or absolute for a folder outside the project.
         */
        void scanAssetDirectory(const std::string& directory);

        /**
         * @brief Stops importing from an asset directory.
         * @note Records already found there stay in the registry until the next start - the registry
         *       cannot drop every record below a path yet.
         */
        void forgetAssetDirectory(const std::string& directory);

        /**
         * @brief Renames an asset's file on disk and keeps its Guid.
         * @details Updates the registry, the loaded mesh's name and the asset database. The
         *          extension stays as it is, so @p newName is the name without it.
         * @param guid    Guid of the asset to rename.
         * @param newName New file name without extension.
         * @return False if the name is invalid, already taken or the file could not be renamed;
         *         the reason is logged.
         */
        bool renameAsset(const Guid& guid, const std::string& newName);

        /**
         * @brief Moves an asset's file to the Recycle Bin and forgets its record.
         * @details A loaded mesh stays in memory, so objects in the open scene keep showing it until
         *          the scene is loaded again. The asset database is saved afterwards.
         * @param guid Guid of the asset to delete.
         * @return False if the asset is unknown or its file could not be moved; the reason is logged.
         */
        bool deleteAsset(const Guid& guid);
    private:
        IGraphicsContext* m_GraphicsContext = nullptr; ///< Injected from main.cpp, not owned.

        /** @brief Uploads a loaded cubemap source through the graphics context (no-op without one). */
        void uploadCubemap(CubemapData& data) const;

        /**
         * @brief (Re)creates the GPU buffers of a loaded mesh through the graphics context.
         * @param meshID A mesh already stored in m_Meshes; its previous GPU buffers are released.
         */
        void uploadMesh(u32 meshID);

        /** @brief Reads project.json; a missing file keeps the defaults and is written once. */
        void loadProjectSettings();

        /** @brief Saves the registry to asset_db.json, unless that file was unreadable at startup. */
        bool saveAssetDatabase() const;

        /** @brief asset_db.json inside the database folder set in the project settings. */
        std::filesystem::path assetDatabaseFile() const;

        /**
         * @brief Decodes image data from disk into CPU memory using stb_image.
         * @param data Reference to the CubemapData structure to populate.
         */
        static void loadCubemapTexture(CubemapData& data);

        /**
         * @brief Maps a file path to its corresponding cube face index based on naming conventions.
         * @param data The CubemapData structure where the path will be assigned.
         * @param path The file path to analyze.
         */
        static void MapCubemapFacesLDR(CubemapData& data, const std::string& path);

        ProjectPaths m_ProjectPaths;                    /**< The project folder; declared before the registry, which is built from it. */
        AssetManagement::AssetRegistry m_AssetRegistry; /**< The central registry of all assets on disk, keyed by GUID. */
        ProjectSettings m_ProjectSettings;              /**< Loaded from ProjectSettings/project.json, edited by the editor. */
        bool m_ProjectSettingsReadable = true;          /**< False if project.json existed but could not be read. */
        bool m_AssetDatabaseReadable = false;           /**< False if asset_db.json existed but could not be read. */
        std::unordered_map<u32, std::string> m_MeshNames;        /**< Display name of each loaded mesh, by mesh ID. */
        std::unordered_map<i32, MeshGPUHandle> m_GPUMeshes;      /**< GPU handles (vertex input + buffers) of the loaded meshes. */
        std::unordered_map<std::string, u32> m_MeshIDbyName;     /**< Maps string names to internal Mesh IDs to prevent duplicates. */
        std::unordered_map<u32, GuiTextureHandle> m_PreviewImages; /**< GUI handles of the mesh previews, by mesh ID. */
        EventListenerID m_OnFileChangedListener; /**< Listener ID for file change events, used to reload assets on-the-fly. */
        /** @brief Cached RHI shader programs, keyed by their registration name. */
        std::unordered_map<std::string, ShaderProgramHandle> m_RhiShaders;
        /** @brief Cached material instances, keyed by their registration name. */
        std::unordered_map<std::string, std::shared_ptr<Material>> m_Materials;

        u32 m_NextMeshID = 0; /**< Autoincrementing counter for assigning unique Mesh IDs. */

        /**
         * @brief Recursively processes Assimp nodes, extracting vertex and index data into Andromeda format.
         * @param meshId The internal Andromeda ID being assigned to this scene.
         * @param scene The parent Assimp scene.
         * @param node The current Assimp node being processed.
         */
        void processNode(Mesh& mesh, const aiScene* scene, aiNode* node, const std::string& modelDirectory);

        /**
         * @brief Records one imported material under its name and returns that name.
         * @param material The Assimp material to read.
         * @param modelDirectory Directory of the model file, the base for its relative texture paths.
         */
        std::string recordMaterial(const aiMaterial* material, const std::string& modelDirectory);


        /**
         * @brief Initiates the Assimp importer for a specific file and sets up the internal Mesh structure.
         * @param path The full system path to the 3D model file.
         */
        void loadScene(const std::string& path);

    };
}