// glue/mg_attributes.cpp - hook H51: Skate 1's 10-slot motion graph attribute list never overflows (session 33).
//
// SkaterMotionGraph keeps a frame's attributes (CreateAttribute behaviours, the OnCar layer's xDisp / zDisp / objSpeed,
// the off-board board behaviours' rows) in Sk8::Skater::MgAttributes = xcore::xfixed_vector<MgAttribute, 10> without
// overflow, and AddMgAttribute pushes unchecked. Retail Skate 3's list is longer (sk83 / retail graphs were written for
// it); session 24 dropped graph rows nothing reads to stay at 10 on every scripted path, but a frame can still reach 11
// (user playtest 2026-11-28: EASTL assert + access violation in DoInsertValue from CreateAttribute::Update while off
// board on a car). When the list is full the row is dropped instead: the frame's motion graph sees the first 10, as on
// every frame that fits. Logged once per dropped name with the list it met (evidence for trimming the graphs further).
// A list that fits is never touched, so Skate 1's own (on-board) frames are unchanged.

#include "entity/iskatermotiongraph.h"
#include "sk8pc/log.h"

#include <stdlib.h>
#include <string.h>

namespace Mods {
namespace OffBoard {

bool MgAttributeFits(const ::Sk8::Skater::MgAttributes &attributes, const Util::FastString<30> &name)
{
    static const bool trace = getenv("OFFBOARD_TRACE_MG") != NULL;   // test only: also log each 10th row (a full list)
    static const int testCap = getenv("OFFBOARD_TEST_MGCAP") ? atoi(getenv("OFFBOARD_TEST_MGCAP")) : 0;   // test only: a smaller list
    const unsigned int capacity = testCap > 0 ? (unsigned int)testCap : (unsigned int)attributes.capacity();
    if (attributes.size() + 1 < capacity || (!trace && attributes.size() < capacity))
        return true;
    static int numTraced = 0;
    if (attributes.size() < capacity && ++numTraced > 300)
        return true;
    if (attributes.size() < capacity)
    {
        char add[Util::FastString<30>::MAX_SIZE], list[512];
        name.ToUpperString(add);
        int n = 0;
        list[0] = 0;
        for (unsigned int i = 0; i < attributes.size() && n < 440; ++i)
        {
            char s[Util::FastString<30>::MAX_SIZE];
            attributes[i].mName.ToUpperString(s);
            n += snprintf(list + n, sizeof(list) - n, "%s%s", i ? " " : "", s);
        }
        sk8pc::Logf("[offboard] motion graph attributes 10th row %s; list: %s\n", add, list);
        return true;
    }
    char dropped[Util::FastString<30>::MAX_SIZE];
    name.ToUpperString(dropped);
    static char logged[16][Util::FastString<30>::MAX_SIZE];
    static int numLogged = 0;
    for (int i = 0; i < numLogged; ++i)
        if (strcmp(logged[i], dropped) == 0)
            return false;
    if (numLogged < 16)
        strcpy(logged[numLogged++], dropped);
    char list[512];
    int n = 0;
    list[0] = 0;
    for (unsigned int i = 0; i < attributes.size() && n < 440; ++i)
    {
        char s[Util::FastString<30>::MAX_SIZE];
        attributes[i].mName.ToUpperString(s);
        n += snprintf(list + n, sizeof(list) - n, "%s%s", i ? " " : "", s);
    }
    sk8pc::Logf("[offboard] motion graph attributes full (%u): %s dropped; list: %s\n", (unsigned int)attributes.size(), dropped, list);
    return false;
}

} // namespace OffBoard
} // namespace Mods
