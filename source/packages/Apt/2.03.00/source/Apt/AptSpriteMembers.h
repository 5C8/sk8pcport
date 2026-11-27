// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptSpriteMembers: the perfect hash (gperf) of the movie clip property and method names that
/// AptCIH::objectMemberLookup / objectMemberSet look up (AptObject/AptSpriteMembers.cpp has the
/// code and tables).
/// Apt.lib shipped without debug info: this header was rebuilt from the binary and the Apt 3.02.02
/// AptSpriteMembers.h (the 2.03 file lists are not known; UNPROVEN location).

#ifndef APT_APTSPRITEMEMBERS_H
#define APT_APTSPRITEMEMBERS_H

#if defined(_MSC_VER)
    #pragma once
#endif

/* C++ code produced by gperf */

/// A movie clip property or method name and its number (AptPropertyNumber_*, AptSpriteMethod_*).
struct SpriteMembers { char *szName; int nIndex; };

/// The lookup of a movie clip property or method name.
class SpriteMembersIndex
{
private:
  static unsigned int hash (const char *str, unsigned int len);
public:
  static struct SpriteMembers *in_word_set (const char *str, unsigned int len);
};

#endif // APT_APTSPRITEMEMBERS_H
