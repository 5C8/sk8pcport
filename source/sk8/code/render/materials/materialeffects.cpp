// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EffectParser and EffectLoader: build receffects effects from the .fxml effect descriptions in data\render.

#include "materialeffects.h"

#include "EASTL/fixed_string.h"
#include "anim/animtree/attribute.h"
#include "receffects/effectman.h"
#include "receffects/stateman.h"
#include "receffectmaterialresolver/receffectresolver.h"
#include "rw/core/filesys/directory.h"
#include "xcore/impl/fileloader.h"

/**
  \brief Prepares a parser for one effect file; the effect handle is created on StartDocument.
  \param filename   Path of the .fxml file.
  \param shaderMan  Shader manager the passes' shaders come from.
  \param stateMan   State manager the passes' render states come from.
*/
// 0x82F35FC0
EffectParser::EffectParser(const char *filename, ShaderMan *shaderMan, StateMan *stateMan)
    : mShaderMan(shaderMan),
      mStateMan(stateMan),
      mEffectHandle(NULL),
      mVertexShaderHandle(NULL),
      mPixelShaderHandle(NULL),
      mDepthStateHandle(NULL),
      mBlendStateHandle(NULL),
      mRasterizerStateHandle(NULL),
      mFileName(filename)
{
    mVertexShaderFileName[0] = 0;
    mPixelShaderFileName[0] = 0;

    for (int slot = 0; slot < cEffectHandle::MaxSamplerSlots; ++slot)
        mSamplerStateHandle[slot] = NULL;
}

/**
  \brief Parses the effect file.
  \return The effect built from it, or NULL when the file could not be parsed.
*/
// 0x82EEA618
cEffectHandle *EffectParser::Parse()
{
    if (XmlParser::Parse(mFileName.c_str()))
        return mEffectHandle;
    else
        return NULL;
}

/**
  \brief Creates the effect handle, unless one to reload was given with SetHandle.
*/
// 0x82EEA688
void EffectParser::StartDocument()
{
    if (mEffectHandle == NULL)
        mEffectHandle = new (kMemCategory_Render, "cEffectHandle", EA::Allocator::MEM_PERM) cEffectHandle;
}

// 0x82EEA710
void EffectParser::EndDocument()
{
}

/**
  \brief Handles an opening tag: a Technique starts a new technique; VertexShader, PixelShader and the
         Blend/Depth/Rasterizer/SamplerState tags fill in the pass being built.
  \param name            Tag name (not terminated).
  \param namelen         Length of the tag name.
  \param attributes      The tag's attributes; the first holds the shader or state name (a SamplerState's
                         second one names the sampler it applies to).
  \param attributeCount  Number of attributes.
*/
// 0x82F39030
#line 50
void EffectParser::StartElement(const char *name, unsigned int namelen, const rw::core::xml::Attribute *attributes, unsigned int attributeCount)
{
    eastl::fixed_string<char, 256, true> strName(name, name + namelen);

    if (strName == "Technique")
    {
        mCurrentTechniqueName.assign(attributes[0].value, attributes[0].value + attributes[0].valueLen);
        mEffectHandle->AddTechnique(mCurrentTechniqueName.c_str());
        XCORE_PRINT("Materials", "-Found Technique %s\n", mCurrentTechniqueName.c_str());
    }

    if (strName == "VertexShader")
    {
        char filename[256];
        char attribute_val[256];
        char tempBuffer[256];

        const unsigned int valueLen = attributes[0].valueLen;
        rw::core::stdc::StringnCopy(attribute_val, attributes[0].value, valueLen);
        attribute_val[valueLen] = 0;
        rw::core::stdc::Snprintf(tempBuffer, sizeof(tempBuffer), "data\\render/shaders/debug/%s.vsh.o", attribute_val);
        xcore::ConvertSlashes(tempBuffer, filename);
        rw::core::stdc::StringCopy(mVertexShaderFileName, filename);
#line 83
        XCORE_PRINT("Materials", "\tLoading %s vertexshader\n", filename);
        mVertexShaderHandle = mShaderMan->UseRecShaderHandle(filename);
    }
    else if (strName == "PixelShader")
    {
        char filename[256];
        char attribute_val[256];
        char tempBuffer[256];

        const unsigned int valueLen = attributes[0].valueLen;
        rw::core::stdc::StringnCopy(attribute_val, attributes[0].value, valueLen);
        attribute_val[valueLen] = 0;
        rw::core::stdc::Snprintf(tempBuffer, sizeof(tempBuffer), "data\\render/shaders/debug/%s.psh.o", attribute_val);
        xcore::ConvertSlashes(tempBuffer, filename);
        rw::core::stdc::StringCopy(mPixelShaderFileName, filename);
#line 109
        XCORE_PRINT("Materials", "\tLoading %s pixelshader\n", filename);
        mPixelShaderHandle = mShaderMan->UseRecShaderHandle(filename);
    }
    else if (strName == "BlendState")
    {
        char attribute_val[256];

        const unsigned int valueLen = attributes[0].valueLen;
        rw::core::stdc::StringnCopy(attribute_val, attributes[0].value, valueLen);
        attribute_val[valueLen] = 0;
#line 119
        XCORE_PRINT("Materials", "\tUsing state %s\n", attribute_val);
        mBlendStateHandle = mStateMan->mBlendFactory.UseState(attribute_val);
    }
    else if (strName == "DepthState")
    {
        char attribute_val[256];

        const unsigned int valueLen = attributes[0].valueLen;
        rw::core::stdc::StringnCopy(attribute_val, attributes[0].value, valueLen);
        attribute_val[valueLen] = 0;
#line 129
        XCORE_PRINT("Materials", "\tUsing state %s\n", attribute_val);
        mDepthStateHandle = mStateMan->mDepthStencilFactory.UseState(attribute_val);
    }
    else if (strName == "RasterizerState")
    {
        char attribute_val[256];

        const unsigned int valueLen = attributes[0].valueLen;
        rw::core::stdc::StringnCopy(attribute_val, attributes[0].value, valueLen);
        attribute_val[valueLen] = 0;
#line 139
        XCORE_PRINT("Materials", "\tUsing state %s\n", attribute_val);
        mRasterizerStateHandle = mStateMan->mRasterizerFactory.UseState(attribute_val);
    }
    else if (strName == "SamplerState")
    {
        using renderengine::ProgramVariableHandle;

        // First attribute: the sampler state; second: the pixel shader sampler it is bound to.
        ProgramVariableHandle psh;
        char attribute_val[256];
        char attribute_val2[256];

        const unsigned int valueLen = attributes[0].valueLen;
        rw::core::stdc::StringnCopy(attribute_val, attributes[0].value, valueLen);
        attribute_val[valueLen] = 0;
        const unsigned int valueLen2 = attributes[1].valueLen;
        rw::core::stdc::StringnCopy(attribute_val2, attributes[1].value, valueLen2);
        attribute_val2[valueLen2] = 0;

        if (!mPixelShaderHandle->GetProgramBuffer()->GetVariableHandleByName(attribute_val2, psh))
        {
#line 159
            XCORE_SPAM("-- ERROR -- you are defining a SamplerState for sampler %s but this sampler does not exist in the current shader (%s)\n", attribute_val2, mPixelShaderFileName);

            XCORE_ASSERT(0);
        }

        XCORE_PRINT("Materials", "\tUsing state %s for texture %s\n", attribute_val, attribute_val2);
        XCORE_ASSERT(psh.GetConstantIndex() < cEffectHandle::MaxSamplerSlots);
        mSamplerStateHandle[psh.GetConstantIndex()] = mStateMan->mSamplerFactory.UseState(attribute_val);
    }
}

/**
  \brief Handles a closing tag: at the end of a Pass, binds the pixel shader's shadow, lightmap LUT and
         lighting textures to their fixed sampler states and every other sampler without a state to
         StandardBilinearFilteredWrap, adds the pass to the current technique and clears the pass state.
  \param name     Tag name (not terminated).
  \param namelen  Length of the tag name.
*/
// 0x82F39618
void EffectParser::EndElement(const char *name, unsigned int namelen)
{
    eastl::fixed_string<char, 256, true> strName(name, name + namelen);

    if (strName == "Pass")
    {
        using renderengine::ProgramVariableHandle;

        renderengine::ProgramBuffer *programBuffer = mPixelShaderHandle->GetProgramBuffer();
        const unsigned int numStates = programBuffer->GetNumStates();

        {
            ProgramVariableHandle psh;

            if (programBuffer->GetVariableHandleByName("shadowTexture_CSM0", psh))
            {
#line 196
                XCORE_ASSERT(!mSamplerStateHandle[psh.GetConstantIndex()]);
                XCORE_ASSERT(psh.GetDataType() == ProgramVariableHandle::DATATYPE_SAMPLER);
                mSamplerStateHandle[psh.GetConstantIndex()] = mStateMan->mSamplerFactory.UseState("ShadowTextureSampler");
            }

            if (mPixelShaderHandle->GetProgramBuffer()->GetVariableHandleByName("lightmapLUTTexture", psh))
            {
#line 205
                XCORE_ASSERT(!mSamplerStateHandle[psh.GetConstantIndex()]);
                XCORE_ASSERT(psh.GetDataType() == ProgramVariableHandle::DATATYPE_SAMPLER);
                mSamplerStateHandle[psh.GetConstantIndex()] = mStateMan->mSamplerFactory.UseState("lightmapLUTTextureSampler");
            }

            if (mPixelShaderHandle->GetProgramBuffer()->GetVariableHandleByName("lightingTexture", psh))
            {
                XCORE_ASSERT(!mSamplerStateHandle[psh.GetConstantIndex()]);
                XCORE_ASSERT(psh.GetDataType() == ProgramVariableHandle::DATATYPE_SAMPLER);
                mSamplerStateHandle[psh.GetConstantIndex()] = mStateMan->mSamplerFactory.UseState("lightingTextureSampler");
            }
        }

        // Every other sampler of the pixel shader that the effect gave no state gets the default one.
        for (unsigned int stateIndex = 0; stateIndex < numStates; ++stateIndex)
        {
            ProgramVariableHandle psh;

            programBuffer->GetVariableHandleByName(programBuffer->GetStateNameByIndex(stateIndex), psh);
            if (psh.GetDataType() == ProgramVariableHandle::DATATYPE_SAMPLER)
            {
                if (mSamplerStateHandle[psh.GetConstantIndex()] == NULL)
                    mSamplerStateHandle[psh.GetConstantIndex()] = mStateMan->mSamplerFactory.UseState("StandardBilinearFilteredWrap");
            }
        }

#line 231
        XCORE_ASSERT(mVertexShaderHandle && mPixelShaderHandle);
        mEffectHandle->AddPass(mCurrentTechniqueName.c_str(), mVertexShaderHandle, mPixelShaderHandle, mDepthStateHandle, mBlendStateHandle, mRasterizerStateHandle, mSamplerStateHandle);

        mVertexShaderHandle = NULL;
        mPixelShaderHandle = NULL;
        mDepthStateHandle = NULL;
        mBlendStateHandle = NULL;
        mRasterizerStateHandle = NULL;

        for (int slot = 0; slot < cEffectHandle::MaxSamplerSlots; ++slot)
            mSamplerStateHandle[slot] = NULL;
    }
}

// 0x82EEA718
void EffectParser::Cdata(const char *data, unsigned int datalen)
{
}

// 0x82EEA720
unsigned int EffectParser::GetErrorCount() const
{
    return 0;
}

// 0x82EEA730
void EffectParser::Characters(const char *characters, unsigned int charLen)
{
}

/**
  \brief Creates an empty loader; Init connects it to the effect manager.
*/
// 0x82F39A50
EffectLoader::EffectLoader()
    : mbPreLoaded(false),
      mShaderMan(NULL),
      mStateMan(NULL)
{
}

/**
  \brief Frees every loaded effect.
*/
// 0x82F36108
EffectLoader::~EffectLoader()
{
    ShutDown();
}

/**
  \brief Makes this loader the effect manager's loading callback and gives the effect resolvers the
         effect manager.
  \param effectMan  Effect manager whose effects this loader supplies (also the state manager).
  \param shaderMan  Shader manager the effects' shaders come from.
*/
// 0x82F39AB0
void EffectLoader::Init(EffectMan *effectMan, ShaderMan *shaderMan)
{
    mShaderMan = shaderMan;
    mStateMan = effectMan;
    effectMan->SetEffectLoadingCallback(EffectLoader::_loadEffect, this);
    cRECEffectResolver::SetEffectMan(effectMan);
}

/**
  \brief Deletes every loaded effect and empties the effect table.
*/
// 0x82F1F978
void EffectLoader::ShutDown()
{
    for (tEffectHashMap::iterator iter = mEffectHashMap.begin(), iterEnd = mEffectHashMap.end(); iter != iterEnd; ++iter)
        delete iter->second;

    mEffectHashMap.clear();
}

/**
  \brief Loads every .fxml effect in data\render; effects loaded later than this are reported as not preloaded.
*/
// 0x82F39AE0
void EffectLoader::PreLoadAllEffects()
{
    const char *pattern = "*.fxml";
    // Length of the extension to cut off the file names (the pattern without its '*').
    const unsigned int extensionLength = rw::core::stdc::StringLength(pattern) - 1;
    char effectName[256];
    rw::core::filesys::DirectoryEntry directory_entry;

    directory_entry.OpenDirectory("data\\render", pattern);
    while (directory_entry.IsValid())
    {
        rw::core::stdc::StringnCopy(effectName, directory_entry.GetName(), 255);
        effectName[rw::core::stdc::StringLength(effectName) - extensionLength] = 0;
        LoadEffect(effectName, NULL);
        directory_entry.GetNextFile();
    }

    mbPreLoaded = true;
}

/**
  \brief Hashes an effect name, case-insensitively.
  \param effectName  Effect name (shorter than 256 characters).
  \return            FNV-1 hash of the upper-cased name.
*/
// 0x82EEA7A0
unsigned int EffectLoader::GenerateEffectHash(const char *effectName)
{
    char upperCaseName[256];

#line 330
    XCORE_ASSERT_MSG(!(effectName == NULL || rw::core::stdc::StringLength(effectName) >= 256), "GenerateEffectHash effectname %s is invalid!", effectName);
    rw::core::stdc::StringToUpperCase(upperCaseName, effectName);
    return rw::RwHash32String(upperCaseName, rw::RWHASH32_INIT);
}

/**
  \brief Parses data\render\<effectname>.fxml.
  \param effectname  Effect name.
  \param handle      Effect to rebuild in place (a reload), or NULL to create a new one.
  \return            The effect, or NULL when the file could not be parsed.
*/
// 0x82F36150
cEffectHandle *EffectLoader::ParseEffect(const char *effectname, cEffectHandle *handle)
{
    char tempEffectName[256];
    char fullEffectName[256];

    rw::core::stdc::Snprintf(tempEffectName, sizeof(tempEffectName), "data\\render/%s.fxml", effectname);
    xcore::ConvertSlashes(tempEffectName, fullEffectName);
#line 347
    XCORE_PRINT("Materials", "Loading %s effect xml\n", fullEffectName);

    EffectParser parser(fullEffectName, mShaderMan, mStateMan);
    if (handle != NULL)
        parser.SetHandle(handle);
    return parser.Parse();
}

/**
  \brief Effect manager callback body: reloads the given effect, or returns the loaded effect of that name,
         parsing it on first use.
  \param effectname  Effect name.
  \param handle      Effect to reload, or NULL.
  \return            The effect, or NULL when it could not be parsed.
*/
// 0x82F36238
cEffectHandle *EffectLoader::LoadEffect(const char *effectname, cEffectHandle *handle)
{
    if (handle != NULL)
    {
#line 363
        XCORE_SPAM("DEBUG: Reloading Effect %s\n", effectname);
        return ParseEffect(effectname, handle);
    }

    const tEffectHashID effectHash = GenerateEffectHash(effectname);
    tEffectHashMap::iterator iter = mEffectHashMap.find(effectHash);

    if (iter != mEffectHashMap.end())
        return iter->second;

    if (mbPreLoaded)
    {
#line 380
        XCORE_SPAM("WARNING-Rendering Effect %s was not Preloaded!\n", effectname);
    }

    cEffectHandle *effect = ParseEffect(effectname, NULL);
    mEffectHashMap.insert(tEffectHashMap::value_type(effectHash, effect));
    return effect;
}

/**
  \brief Effect manager loading callback.
  \param filename  Effect name.
  \param handle    Effect to reload, or NULL.
  \param pContext  The EffectLoader.
  \return          The effect.
*/
// 0x82F363C0
cEffectHandle *EffectLoader::_loadEffect(const char *filename, cEffectHandle *handle, void *pContext)
{
    return static_cast<EffectLoader *>(pContext)->LoadEffect(filename, handle);
}
