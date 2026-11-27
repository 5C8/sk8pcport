// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionForceParser: parser of the Lion force effect text format.

#ifndef LIONFORCEPARSER_H
#define LIONFORCEPARSER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {

class ITaggedAllocator;

} // namespace Allocator
} // namespace EA

class cLionArgsParser;
class cLionForceEffect;

/// Singleton that builds a cLionForceEffect from its text description (TextLoad), allocating
/// from the allocator it was initialized with.
class cLionForceParser
{
    static cLionForceParser mSingleton;
    EA::Allocator::ITaggedAllocator *mpAllocator;

public:
    void AppInit(EA::Allocator::ITaggedAllocator *);

    void AppDeInit();

    cLionForceEffect *TextLoad(const char *, const unsigned int, unsigned int &, const char *);

    EA::Allocator::ITaggedAllocator *GetpAllocator();

    // 0x82A3CA38
    static cLionForceParser *GetMe()
    {
        return &cLionForceParser::mSingleton;
    }

private:
    unsigned int GetChunkCount(cLionArgsParser &, const char *, const unsigned int, const unsigned int, const unsigned int);

    void ArrayValueWrite(void *, const unsigned int, const unsigned int, char *);
};

#endif // LIONFORCEPARSER_H
