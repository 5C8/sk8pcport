// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The online messenger's list entries: group headers, buddies, messages, menu items and list items.

#ifndef FE_ONLINE_COMMON_MESSENGER_ENUMS_H
#define FE_ONLINE_COMMON_MESSENGER_ENUMS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netforwards.h"
#include "netmessages.h"
#include "fe/fe_thumbnail.h"
#include "Localizer/localizer.hpp"

#include <string.h>

namespace Sk8 {
namespace FE {

/// Header row of a messenger group: the group, its name and the count text shown next to it.
struct sHeaderInfo
{
    eMessengerGroups group;
    eastl::fixed_string<char,32,1,eastl::allocator> name;
    eastl::fixed_string<char,128,1,eastl::allocator> numberString;

    sHeaderInfo(eMessengerGroups myGroup, const char *myName, const char *myNumber)
    : group(myGroup),
      name(myName),
      numberString(myNumber)
    {
    }

    sHeaderInfo();

    // (destructor: compiler-generated, as the PDB has it)
};

/// A buddy in the messenger lists (skater, observer, friend or recent player): user id, group, name,
/// race and trick progression, rich presence text, platform data and whether it is joinable or muted.
struct sBuddyInfo
{
    __int64 userId;
    eMessengerGroups group;
    eastl::fixed_string<char,32,1,eastl::allocator> name;
    Sk8::Net::ProgressionLevel raceLevel;
    Sk8::Net::ProgressionLevel trickLevel;
    eastl::fixed_string<char,128,1,eastl::allocator> richPresence;
    Sk8::Net::PlatformData platformData;
    bool isJoinable;
    bool isMuted;

    // (copy constructor, destructor, operator=: compiler-generated, as the PDB has it)

    sBuddyInfo(__int64 myId, eMessengerGroups myGroup, const char *myName, Sk8::Net::ProgressionLevel myRaceProg, Sk8::Net::ProgressionLevel myTrickProg, const char *myPresence, Sk8::Net::PlatformData myPlatformData, bool myIsJoinable, bool myIsMuted)
    : userId(myId),
      group(myGroup),
      name(myName),
      raceLevel(myRaceProg),
      trickLevel(myTrickProg),
      richPresence(myPresence),
      platformData(myPlatformData),
      isJoinable(myIsJoinable),
      isMuted(myIsMuted)
    {
    }

    sBuddyInfo()
    {
    }

    void UpdateProgression(Sk8::Net::ProgressionType type, Sk8::Net::ProgressionLevel level);

    bool operator==(const sBuddyInfo &) const;
};

/// A message in the messenger (text, game invite or friend invite): sender, type and read state.
struct sMessageInfo
{
    __int64 senderId;
    eMessageType messageType;
    eastl::fixed_string<char,32,1,eastl::allocator> senderName;
    bool isRead;

    sMessageInfo(__int64, eMessageType, const char *, bool);

    sMessageInfo()
    {
    }

    bool operator==(const sMessageInfo &) const;
};

/// One row of the messenger list: a group header, a buddy or a message, as mType says.
struct sMessengerItem
{
    union
    {
        sHeaderInfo *mHeader;
        sBuddyInfo *mBuddy;
        sMessageInfo *mMessage;
    };
    eMessengerItemType mType;

    sMessengerItem(sMessageInfo *, eMessengerItemType);

    sMessengerItem(sBuddyInfo *buddy, eMessengerItemType type)
    : mBuddy(buddy),
      mType(type)
    {
    }

    sMessengerItem(sHeaderInfo *header, eMessengerItemType type)
    : mHeader(header),
      mType(type)
    {
    }
};

/// Orders buddies by name, with the localizer's ASCII sort order.
struct SortBuddyByName
{
    bool operator()(const sBuddyInfo &b1, const sBuddyInfo &b2) const
    {
        const char *name1 = b1.name.c_str();
        const char *name2 = b2.name.c_str();
        // SortAsciiStringCompare is a qsort comparator: it takes pointers to the strings.
        int cmp = EA::Localizer::LocalizerManager::SortAsciiStringCompare(&name1, &name2);
        if (cmp < 0)
        {
            return true;
        }
        return false;
    }
};

/// An entry of a buddy's messenger menu: the action and the string id of its label.
struct sMenuItem
{
    eMenuItems menuId;
    eastl::basic_string<char,eastl::allocator> stringId;

    // (copy constructor, destructor, operator=: compiler-generated, as the PDB has it)

    sMenuItem(eMenuItems myMenuId, eastl::basic_string<char,eastl::allocator> myStringId)
    : menuId(myMenuId),
      stringId(myStringId)
    {
    }
};

} // namespace FE
} // namespace Sk8

#endif // FE_ONLINE_COMMON_MESSENGER_ENUMS_H
