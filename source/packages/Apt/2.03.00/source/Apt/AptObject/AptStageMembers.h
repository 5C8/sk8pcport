// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptStageMembers: the perfect hash (gperf) of the Stage object's property and method names
/// (aptstagemembers.cpp has the code and tables; nothing in this build calls it).
/// Apt.lib shipped without debug info: rebuilt from the Apt 3.02.02 AptStageMembers.h (the binary's
/// tables match it). Location UNPROVEN (Apt 3.02.02's).

#ifndef APTOBJECT_APTSTAGEMEMBERS_H
#define APTOBJECT_APTSTAGEMEMBERS_H

#if defined(_MSC_VER)
    #pragma once
#endif

/* C++ code produced by gperf version 2.7.2 */
/* Command-line: '..\\..\\bin\\util\\gperf.exe' -D -l -t -K szName -E -L C++ -Z StageMembersIndex -k 2,4,8 stagemembers.gperf  */

/// A Stage property or method name and its number.
struct StageMembers { char *szName; int nIndex; };
/* maximum key range = 10, duplicates = 0 */

/// The lookup of a Stage property or method name.
class StageMembersIndex
{
private:
    static inline unsigned int hash (const char *str, unsigned int len);
public:
    static struct StageMembers *in_word_set (const char *str, unsigned int len);
};

#endif // APTOBJECT_APTSTAGEMEMBERS_H
