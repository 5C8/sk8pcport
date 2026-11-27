// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionPostProParser: reads the post-processing descriptors of a Lion effect's text into a
/// cLionPostProEffect, and writes them back out.
/// The Lion library shipped without debug information and the Skate 1 PDB has no PostPro type: the class
/// and member function names come from the mangled names, the layout from the code (AppInit; 4 bytes to
/// cLionPostProPluginManager's singleton in the map); the header and data member names are reconstructions
/// (UNPROVEN).

#ifndef LIONPOSTPROPARSER_H
#define LIONPOSTPROPARSER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {

class ITaggedAllocator;

} // namespace Allocator
} // namespace EA

class cLionArgsParser;
class cLionPostProDescriptor;
class cLionPostProEffect;
class cLionTokenTable;
class iLionTokeniserWriter;

/// Singleton that builds a cLionPostProEffect from the post-processing descriptor chunks of an effect's
/// text (each with its plugin's behaviour chunks), and saves one back as text.
class cLionPostProParser
{
    static cLionPostProParser mSingleton;

public:
    EA::Allocator::ITaggedAllocator *mpAllocator;   ///< Allocates the descriptors' strings and behaviours.

    void AppInit(EA::Allocator::ITaggedAllocator *);

    void AppDeInit();

    cLionPostProEffect *TextLoad(const char *, const unsigned int, unsigned int &, const char *);

    void TextUnLoad(const char *, const unsigned int);

    void UnLoad(const unsigned int);

    cLionTokenTable *GetpDescriptorTokenTable();

    void TextSave(cLionPostProEffect *, iLionTokeniserWriter *);

private:
    unsigned int GetChunkCount(cLionArgsParser &, const char *, unsigned int, unsigned int, unsigned int);

    void DescriptorWrite(cLionPostProDescriptor *, iLionTokeniserWriter *);

public:
    // 0x831EA8D0 (emitted in LionPostProDescriptor.obj)
    EA::Allocator::ITaggedAllocator *GetpAllocator()
    {
        return mpAllocator;
    }

    // 0x831CA580 (emitted in LionChunkManager.obj)
    static cLionPostProParser *GetMe()
    {
        return &mSingleton;
    }
};

#endif // LIONPOSTPROPARSER_H
