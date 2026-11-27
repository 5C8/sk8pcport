// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EffectLoader and EffectParser: the game's effect loading callback for receffects (.fxml effect files).

#ifndef RENDER_MATERIALS_MATERIALEFFECTS_H
#define RENDER_MATERIALS_MATERIALEFFECTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_hash_map.h"
#include "EASTL/string.h"
#include "util/sk8xmlparser.h"

class EffectMan;
class ShaderMan;
class StateMan;
class cBlendStateHandle;
class cDepthStencilStateHandle;
class cEffectHandle;
class cRasterizerStateHandle;
class cRecShaderHandle;
class cSamplerStateHandle;
namespace rw {
namespace core {
namespace xml {

struct Attribute;

} // namespace xml
} // namespace core
} // namespace rw

/// Supplies the effect manager's effects: parses data\render\<name>.fxml on first use (or all of them up front)
/// and keeps the effects by the hash of their upper-cased name.
class EffectLoader
{
    typedef unsigned int tEffectHashID;
public:
    enum
    {
        kMaxEffects = 1024,
        kEffectHashTableSize = 256,
    };

    typedef eastl::fixed_hash_map<unsigned int,cEffectHandle *,1024,256,0,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,0,eastl::allocator> tEffectHashMap;
private:
    bool mbPreLoaded;
    ShaderMan *mShaderMan;
    StateMan *mStateMan;
    eastl::fixed_hash_map<unsigned int,cEffectHandle *,1024,256,0,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,0,eastl::allocator> mEffectHashMap;

public:
    EffectLoader();

    ~EffectLoader();

    void Init(EffectMan *effectMan, ShaderMan *shaderMan);

    void ShutDown();

    void PreLoadAllEffects();

    static cEffectHandle *_loadEffect(const char *filename, cEffectHandle *handle, void *pContext);

private:
    cEffectHandle *LoadEffect(const char *effectname, cEffectHandle *handle);

    cEffectHandle *ParseEffect(const char *effectname, cEffectHandle *handle);

    unsigned int GenerateEffectHash(const char *effectName);
};

/// XML parser of one .fxml effect file: builds an effect's techniques and passes from its shader and render
/// state tags.
class EffectParser : public Sk8::XmlParser
{
    friend class EffectLoader;

    ShaderMan *mShaderMan;
    StateMan *mStateMan;
    cEffectHandle *mEffectHandle;
    cRecShaderHandle *mVertexShaderHandle;
    cRecShaderHandle *mPixelShaderHandle;
    cDepthStencilStateHandle *mDepthStateHandle;
    cBlendStateHandle *mBlendStateHandle;
    cRasterizerStateHandle *mRasterizerStateHandle;
    cSamplerStateHandle *mSamplerStateHandle[16];
    eastl::basic_string<char,eastl::allocator> mCurrentTechniqueName;
    eastl::basic_string<char,eastl::allocator> mFileName;
    char mVertexShaderFileName[256];
    char mPixelShaderFileName[256];

public:
    cEffectHandle *Parse();

    virtual void StartDocument();

    virtual void EndDocument();

    virtual void StartElement(const char *name, unsigned int namelen, const rw::core::xml::Attribute *attributes, unsigned int attributeCount);

    virtual void EndElement(const char *name, unsigned int namelen);

    virtual void Cdata(const char *data, unsigned int datalen);

    virtual unsigned int GetErrorCount() const;

    virtual void Characters(const char *characters, unsigned int charLen);

    void SetHandle(cEffectHandle *handle)
    {
        mEffectHandle = handle;
    }

private:
    EffectParser(const char *filename, ShaderMan *shaderMan, StateMan *stateMan);
};

#endif // RENDER_MATERIALS_MATERIALEFFECTS_H
