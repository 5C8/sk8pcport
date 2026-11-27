// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ShaderMan and cRecShaderHandle: the receffects vertex and pixel shaders, loaded as assman assets
/// and shared through reference-counted handles.

#ifndef RECEFFECTS_SHADERMAN_H
#define RECEFFECTS_SHADERMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "receffects/shaderdefinitions.h"
#include "assman/assetid.h"
#include "renderengine/programbuffer.h"
#include "assman/assettype.h"
#include "xcore/impl/assert.h"

namespace assman
{
    class cAsset;
    class cAssetLoader;
    class cAssetManager;
    class cAssetRegistry;
}

/// Asset types of the shader files (defined in shaderman.cpp; the game registers ShaderMan's asset
/// callbacks for them).
extern const assman::cAssetType kAssetType_PixelShader;
extern const assman::cAssetType kAssetType_VertexShader;

/// One loaded vertex or pixel shader: a copy of the binary definition it was made from and the
/// renderengine program buffer created from that binary, reference counted by its users.
class cRecShaderHandle
{
    unsigned int mRefCount;
    const renderengine::ProgramBuffer::Type mType;
    Materials::tBinaryShaderDefinition mShaderDefinition;
    renderengine::ProgramBuffer *mProgramBuffer;
    static cRecShaderHandle *mCurrent;

public:
    cRecShaderHandle(Materials::tBinaryShaderDefinition *shaderDef, renderengine::ProgramBuffer::Type type);

    ~cRecShaderHandle();

    // 0x82BE91A0
    static void Init()
    {
        mCurrent = NULL;
    }

    static void Purge();

    // 0x82EDD710
    renderengine::ProgramBuffer *GetProgramBuffer()
    {
        return mProgramBuffer;
    }

    const void *GetShaderBinary();

    // 0x839587A8
    const renderengine::ProgramBuffer::Type GetType()
    {
        return mType;
    }

    // 0x839587B0
    Materials::tBinaryShaderDefinition *GetDefinition()
    {
        return &mShaderDefinition;
    }

    void Reload();

    // 0x839587B8
    int IncRef()
    {
        return ++mRefCount;
    }

    // 0x839587D0 (#line: the shipped header has this assert on line 46)
    int DecRef()
    {
#line 46
        XCORE_ASSERT(mRefCount != 0);
        return --mRefCount;
    }
};

/// Loads the receffects shader files (".vsh"/".psh") as vertexShader/pixelShader assets and hands
/// out their cRecShaderHandle objects; the Process/Unprocess functions are the asset callbacks the
/// game registers for the two asset types (the ShaderMan is their user data).
class ShaderMan
{
    assman::cAssetRegistry *mAssetRegistry;
    assman::cAssetLoader *mAssetLoader;
    assman::cAssetManager *mAssetManager;

public:
    ShaderMan(assman::cAssetRegistry *assetRegistry, assman::cAssetLoader *assetLoader, assman::cAssetManager *assetManager);

    ~ShaderMan();

    // 0x82BE91B8
    void Init()
    {
        cRecShaderHandle::Init();
    }

    void Purge();

    cRecShaderHandle *UseRecShaderHandle(char *shaderName);

    unsigned int StopUsingRecShaderHandle(assman::cAssetID schaderHandleAssetID);

    cRecShaderHandle *GetShaderHandleFromAssman(assman::cAssetID shaderHandleAssetID);

    cRecShaderHandle *GetShaderHandleFromAssman(char *shaderName);

    void LoadShaderIntoAssman(const char *shaderFileName);

    void UnloadShaderFromAssman(assman::cAssetID shaderHandleAssetID);

    static renderengine::ProgramBuffer *MakeRecProgramBuffer(const void *program, unsigned int size, renderengine::ProgramBuffer::Type type);

    static void DestroyRecProgramBuffer(renderengine::ProgramBuffer *pb);

    cRecShaderHandle *CreateRecShaderHandle(Materials::tBinaryShaderDefinition *shaderDefinition, renderengine::ProgramBuffer::Type type);

    void DestroyRecShaderHandle(cRecShaderHandle *handle);

protected:
    static assman::cAsset *ProcessPixelShader(assman::cAssetID assetID, rw::Resource assetResource, void *userData);

    static assman::cAsset *ProcessVertexShader(assman::cAssetID assetID, rw::Resource assetResource, void *userData);

    static assman::cAsset *ProcessShader(assman::cAssetID assetID, rw::Resource assetResource, void *userData, renderengine::ProgramBuffer::Type type);

    static rw::Resource UnprocessShader(assman::cAsset *asset, void *userData);
};

#endif // RECEFFECTS_SHADERMAN_H
