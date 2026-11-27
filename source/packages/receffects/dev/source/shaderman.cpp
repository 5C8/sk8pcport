// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ShaderMan and cRecShaderHandle: the receffects vertex and pixel shaders, loaded as assman assets
/// and turned into renderengine program buffers.

#include "receffects/shaderman.h"
#include "assman/asset.h"
#include "assman/assetmanager.h"
#include "assman/assetutil.h"
#include "assman/assetloader.h"
#include "assman/assetregistry.h"
#include "receffectsuserinclude.h"     // RecEffectsUserInit (memory category, allocator)
#include "rw/core/resource/resourceallocator.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/memory.h"

#include <string.h>

#if defined(SK8_PC)
#include "sk8pc/embedded.h"
#include "sk8pc/log.h"
#include <EASTL/hash_map.h>

namespace {

// PC port: the material shader containers built into the executable (sk8pc::ForEachEmbeddedPcShader), by the
// asset ID the game loads them under (FilenameToAssetID: the file name only; the game asks for
// data\render\shaders\debug\<name>.?sh.o, so the "debug" copies).
struct PcShaderBlob
{
    const void *data;
    unsigned int size;
};
typedef eastl::hash_map<unsigned __int64, PcShaderBlob> PcShaderTable;

void AddPcShader(const char *path, const void *data, size_t size, void *user)
{
    if (strncmp(path, "data/render/shaders/debug/", 26) != 0)
        return;
    PcShaderBlob blob = { data, static_cast<unsigned int>(size) };
    (*static_cast<PcShaderTable *>(user))[static_cast<unsigned __int64>(assman::FilenameToAssetID(path))] = blob;
}

PcShaderTable *MakePcShaderTable()
{
    PcShaderTable *t = new PcShaderTable;
    const size_t n = sk8pc::ForEachEmbeddedPcShader(AddPcShader, t);
    sk8pc::Logf("[sk8pc] shaders: %u built-in PC shader containers (%u by asset ID) used instead of render.big's\n",
                unsigned(n), unsigned(t->size()));
    return t;
}

bool PcBuiltInShader(assman::cAssetID assetID, const void **data, unsigned int *size)
{
    static PcShaderTable *const table = MakePcShaderTable();   // at the first shader load
    PcShaderTable::const_iterator it = table->find(static_cast<unsigned __int64>(assetID));
    if (it == table->end())
        return false;
    *data = it->second.data;
    *size = it->second.size;
    return true;
}

} // namespace
#endif

cRecShaderHandle *cRecShaderHandle::mCurrent;
const assman::cAssetType kAssetType_PixelShader("pixelShader");
const assman::cAssetType kAssetType_VertexShader("vertexShader");

/**
  \brief Makes the handle of a loaded shader: copies the definition and creates the program buffer
         from its binary.
  \param shaderDef  The shader's binary definition (copied).
  \param type       Vertex or pixel program.
*/
// 0x8395DF30
cRecShaderHandle::cRecShaderHandle(Materials::tBinaryShaderDefinition *shaderDef, renderengine::ProgramBuffer::Type type)
    : mRefCount(0),
      mType(type),
      mShaderDefinition(*shaderDef)
{
    mProgramBuffer = ShaderMan::MakeRecProgramBuffer(mShaderDefinition.mShaderBinary, mShaderDefinition.mShaderBinarySize, type);
}

/**
  \brief Releases the program buffer.
*/
// 0x8395A4E8
cRecShaderHandle::~cRecShaderHandle()
{
    mProgramBuffer->Release();
}

/**
  \brief Reloading is not supported: asserts for a shader that was loaded from disk.
*/
// 0x83958830
void cRecShaderHandle::Reload()
{
    if (mShaderDefinition.mLoadedFromDisk)
    {
#line 47
        XCORE_ASSERT(0);
    }
}

/**
  \brief Makes a shader manager that loads through the given assman objects.
  \param assetRegistry  Registry the processed shader assets are added to and looked up in.
  \param assetLoader    Loader that loads and unloads the shader files.
  \param assetManager   Manager that gives the loaded files' asset info.
*/
// 0x83958870
ShaderMan::ShaderMan(assman::cAssetRegistry *assetRegistry, assman::cAssetLoader *assetLoader, assman::cAssetManager *assetManager)
    : mAssetRegistry(assetRegistry),
      mAssetLoader(assetLoader),
      mAssetManager(assetManager)
{
}

// 0x83958880
ShaderMan::~ShaderMan()
{
}

/**
  \brief Asset callback for a loaded pixel shader file (see ProcessShader).
  \param assetID        The shader's asset ID.
  \param assetResource  The loaded file.
  \param userData       The ShaderMan.
  \return               The new asset.
*/
// 0x8395DF98
assman::cAsset *ShaderMan::ProcessPixelShader(assman::cAssetID assetID, rw::Resource assetResource, void *userData)
{
    return ProcessShader(assetID, assetResource, userData, renderengine::ProgramBuffer::TYPE_PIXEL);
}

/**
  \brief Asset callback for a loaded vertex shader file (see ProcessShader).
  \param assetID        The shader's asset ID.
  \param assetResource  The loaded file.
  \param userData       The ShaderMan.
  \return               The new asset.
*/
// 0x8395DFC8
assman::cAsset *ShaderMan::ProcessVertexShader(assman::cAssetID assetID, rw::Resource assetResource, void *userData)
{
    return ProcessShader(assetID, assetResource, userData, renderengine::ProgramBuffer::TYPE_VERTEX);
}

/**
  \brief Turns a loaded shader file into an asset: a new binary shader definition (the file's main
         memory part as the binary, the file's total size) added to the asset registry.
  \param assetID        The shader's asset ID.
  \param assetResource  The loaded file (kept in the definition, given back by UnprocessShader).
  \param userData       The ShaderMan.
  \param type           Vertex or pixel program.
  \return               The new asset, whose data is the definition.
*/
// 0x8395BC38
assman::cAsset *ShaderMan::ProcessShader(assman::cAssetID assetID, rw::Resource assetResource, void *userData, renderengine::ProgramBuffer::Type type)
{
    ShaderMan *shaderMan = static_cast<ShaderMan *>(userData);
    const assman::cAssetInfo *assetInfo = shaderMan->mAssetManager->GetAssetInfo(assetID);

    Materials::tBinaryShaderDefinition *shaderDefinition =
        new (Sk8::Render::RecEffectsUserInit::mMemCategory, "tBinaryShaderDefinition", EA::Allocator::MEM_PERM) Materials::tBinaryShaderDefinition;
    shaderDefinition->mLoadedFromDisk = true;
    shaderDefinition->mShaderBinary = assetResource.GetMemoryResource();
    shaderDefinition->mShaderBinarySize = assetInfo->AssetSize();
#if defined(SK8_PC)
    // PC: the shader containers built into the executable win over the copies in render.big (a shader change
    // reaches an installed game without a new import). The loaded file stays the asset's resource and is freed
    // as before; the built-in data is read-only and lives as long as the process.
    {
        const void *pcBinary = NULL;
        unsigned int pcSize = 0;
        if (PcBuiltInShader(assetID, &pcBinary, &pcSize))
        {
            shaderDefinition->mShaderBinary = const_cast<void *>(pcBinary);
            shaderDefinition->mShaderBinarySize = static_cast<int>(pcSize);
        }
    }
#endif
    shaderDefinition->mAssetResource = assetResource;
    shaderDefinition->mType = type;
    shaderDefinition->mShaderId = assetID;

    // Pixel shaders get the vertex shader asset type too.
    assman::cAsset *asset = new (Sk8::Render::RecEffectsUserInit::mMemCategory, "assman::cAsset", EA::Allocator::MEM_PERM)
        assman::cAsset(assetID, kAssetType_VertexShader, shaderDefinition);
    shaderMan->mAssetRegistry->AddAsset(asset);
    return asset;
}

/**
  \brief Asset callback for an unloaded shader: removes the asset from the registry and frees its
         binary shader definition (not the asset).
  \param asset     The shader's asset.
  \param userData  The ShaderMan.
  \return          The loaded file, for the asset manager to free.
*/
// 0x8395A520
rw::Resource ShaderMan::UnprocessShader(assman::cAsset *asset, void *userData)
{
    ShaderMan *shaderMan = static_cast<ShaderMan *>(userData);
    shaderMan->mAssetRegistry->RemoveAsset(asset);

    Materials::tBinaryShaderDefinition *shaderDefinition = asset->AssetObject<Materials::tBinaryShaderDefinition>();
    rw::Resource assetResource = shaderDefinition->mAssetResource;
    delete shaderDefinition;
    return assetResource;
}

/**
  \brief Gets the handle of a shader, loading the shader if needed, and adds a reference to it.
  \param shaderName  The shader's file name.
  \return            The handle.
*/
// 0x8395E6D8
cRecShaderHandle *ShaderMan::UseRecShaderHandle(char *shaderName)
{
    cRecShaderHandle *handle = GetShaderHandleFromAssman(shaderName);
#line 108
    XCORE_ASSERT(handle);
    handle->IncRef();
    return handle;
}

/**
  \brief Drops a reference to a shader's handle; the last one destroys the handle and unloads the
         shader.
  \param schaderHandleAssetID  The shader's asset ID.
  \return                      The references left.
*/
// 0x8395BD70
unsigned int ShaderMan::StopUsingRecShaderHandle(assman::cAssetID schaderHandleAssetID)
{
    cRecShaderHandle *handle = GetShaderHandleFromAssman(schaderHandleAssetID);
    int refCount = handle->DecRef();
    if (refCount == 0)
    {
        DestroyRecShaderHandle(handle);
        delete handle;
    }
    return refCount;
}

/**
  \brief Makes the handle of a shader.
  \param shaderDefinition  The shader's binary definition.
  \param type              Vertex or pixel program.
  \return                  The new handle.
*/
// 0x8395DFF8
cRecShaderHandle *ShaderMan::CreateRecShaderHandle(Materials::tBinaryShaderDefinition *shaderDefinition, renderengine::ProgramBuffer::Type type)
{
#line 127
    XCORE_ASSERT(shaderDefinition);
    return new (Sk8::Render::RecEffectsUserInit::mMemCategory, "cRecShaderHandle", EA::Allocator::MEM_PERM) cRecShaderHandle(shaderDefinition, type);
}

/**
  \brief Unloads the shader of a handle (the caller deletes the handle).
  \param handle  The handle.
*/
// 0x8395A5E8
void ShaderMan::DestroyRecShaderHandle(cRecShaderHandle *handle)
{
#line 135
    XCORE_ASSERT(handle);
    mAssetLoader->UnloadAsset(handle->GetDefinition()->mShaderId, NULL);
}

/**
  \brief Gets the handle of a shader by file name; a shader not in the registry yet is loaded and
         gets a new handle.
  \param shaderName  The shader's file name.
  \return            The handle.
*/
// 0x8395E070
cRecShaderHandle *ShaderMan::GetShaderHandleFromAssman(char *shaderName)
{
    assman::cAssetID assetID = assman::FilenameToAssetID(shaderName);
    assman::cAsset *pAsset = mAssetRegistry->GetAsset(assetID);
    if (pAsset == NULL)
    {
        LoadShaderIntoAssman(shaderName);
        pAsset = mAssetRegistry->GetAsset(assetID);
        Materials::tBinaryShaderDefinition *shaderDefinition = pAsset->AssetObject<Materials::tBinaryShaderDefinition>();
        shaderDefinition->mRECHandle = CreateRecShaderHandle(shaderDefinition, shaderDefinition->mType);
        return shaderDefinition->mRECHandle;
    }

    return pAsset->AssetObject<Materials::tBinaryShaderDefinition>()->mRECHandle;
}

/**
  \brief Gets the handle of a shader that is in the asset registry.
  \param shaderHandleAssetID  The shader's asset ID.
  \return                     The handle.
*/
// 0x8395A650
cRecShaderHandle *ShaderMan::GetShaderHandleFromAssman(assman::cAssetID shaderHandleAssetID)
{
    assman::cAsset *pAsset = mAssetRegistry->GetAsset(shaderHandleAssetID);
#line 163
    XCORE_ASSERT(pAsset);
    return pAsset->AssetObject<Materials::tBinaryShaderDefinition>()->mRECHandle;
}

/**
  \brief Loads a shader file through the asset loader, as a pixel shader when its name contains
         "psh" and as a vertex shader when it contains "vsh".
  \param shaderFileName  The shader's file name.
*/
// 0x83958888
void ShaderMan::LoadShaderIntoAssman(const char *shaderFileName)
{
    assman::cAssetID assetID = assman::FilenameToAssetID(shaderFileName);
    if (strstr(shaderFileName, "psh") != NULL)
    {
        mAssetLoader->LoadAsset(shaderFileName, assetID, kAssetType_PixelShader, NULL, NULL);
    }
    if (strstr(shaderFileName, "vsh") != NULL)
    {
        mAssetLoader->LoadAsset(shaderFileName, assetID, kAssetType_VertexShader, NULL, NULL);
    }
}

/**
  \brief Unloads a shader file.
  \param shaderHandleAssetID  The shader's asset ID.
*/
// 0x83958920
void ShaderMan::UnloadShaderFromAssman(assman::cAssetID shaderHandleAssetID)
{
    mAssetLoader->UnloadAsset(shaderHandleAssetID, NULL);
}

/**
  \brief Creates a program buffer from a shader binary, in memory from the receffects allocator.
  \param program  The shader binary.
  \param size     The binary's size (not used: the buffer is always made for 30000 bytes).
  \param type     Vertex or pixel program.
  \return         The program buffer.
*/
// 0x8395BE18
renderengine::ProgramBuffer *ShaderMan::MakeRecProgramBuffer(const void *program, unsigned int size, renderengine::ProgramBuffer::Type type)
{
    renderengine::ProgramBuffer::Parameters shaderProgramBufferParams;
    shaderProgramBufferParams.SetType(type);
    shaderProgramBufferParams.SetBuffer(const_cast<void *>(program));
#if defined(SK8_PC)
    // The console passes a fixed 30000 (Xbox microcode is a few hundred bytes); a PC RWSH container
    // carries DXIL and SPIR-V and can be larger (simpledraw_p_c_uv.vsh.o: 30800), so 0 = take the
    // container's own size (ProgramBuffer checks its header).
    shaderProgramBufferParams.SetSize(0);
#else
    shaderProgramBufferParams.SetSize(30000);
#endif

    rw::ResourceDescriptor vertexProgramResDesc = renderengine::ProgramBuffer::GetResourceDescriptor(shaderProgramBufferParams);
    rw::Resource vertexProgramResource = Sk8::Render::RecEffectsUserInit::GetAllocator().Allocate(vertexProgramResDesc);
    return renderengine::ProgramBuffer::Initialize(vertexProgramResource, shaderProgramBufferParams);
}

/**
  \brief Releases a program buffer made by MakeRecProgramBuffer.
  \param pb  The program buffer.
*/
// 0x83958930
void ShaderMan::DestroyRecProgramBuffer(renderengine::ProgramBuffer *pb)
{
    pb->Release();
}
