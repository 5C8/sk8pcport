// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionLightParser: reads the lights of a Lion effect's text into a cLionLightEffect, and writes them back
/// out.
/// The Lion library shipped without debug information and the Skate 1 PDB has no Lights type: the class
/// and member function names come from the mangled names, the layout from the code (AppInit); the header
/// and data member names are reconstructions (UNPROVEN).

#ifndef LIONLIGHTPARSER_H
#define LIONLIGHTPARSER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {

class ITaggedAllocator;

} // namespace Allocator
} // namespace EA

class cLionArgsParser;
class cLionEffectDefinition;
class cLionLightDescriptor;
class cLionLightEffect;
class cLionTokenTable;
class iLionTokeniserWriter;

/// Singleton that builds a cLionLightEffect from the light descriptor chunks of an effect's text (each
/// with its behaviour chunks), and saves one back as text.
class cLionLightParser
{
    static cLionLightParser mSingleton;

public:
    EA::Allocator::ITaggedAllocator *mpAllocator;   ///< Allocates the behaviours.

    void AppInit(EA::Allocator::ITaggedAllocator *);

    void AppDeInit();

    cLionLightEffect *TextLoad(const char *, const unsigned int, unsigned int &, const char *, cLionEffectDefinition *);

    void TextUnLoad(const char *, const unsigned int);

    void UnLoad(const unsigned int);

    cLionTokenTable *GetpDescriptorTokenTable();

    void TextSave(cLionLightEffect *, iLionTokeniserWriter *);

private:
    unsigned int GetChunkCount(cLionArgsParser &, const char *, unsigned int, unsigned int, unsigned int);

    void ArrayValueWrite(void *, unsigned int, unsigned int, char *);

    void DescriptorWrite(cLionLightDescriptor *, iLionTokeniserWriter *);

public:
    // 0x831EA240 (emitted in LionLightDescriptor.obj)
    EA::Allocator::ITaggedAllocator *GetpAllocator()
    {
        return mpAllocator;
    }

    // 0x831CA5B0 (emitted in LionChunkManager.obj)
    static cLionLightParser *GetMe()
    {
        return &mSingleton;
    }
};

#endif // LIONLIGHTPARSER_H
