// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Owner: the id and type that name the owner of Plasma data (stats, achievements,
/// association lists), such as a user. The inline members sit on the lines the binary's line tables
/// give them (one-liners, as in the shipped header).

#ifndef FESL_OWNER_H
#define FESL_OWNER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

class PlasmaUser;

/// Owner type of a user (Owner::GetType; "ownerType" in Plasma messages), the type Owner(const PlasmaUser *)
/// gives and the only one that has a PlasmaUser.
enum { kOwnerTypeUser = 1 };

/// The owner of Plasma data, an id with its type: built from a PlasmaUser it is type 1 with the
/// user's id (owner.cpp). Owners compare equal when type and id match; operator< (owner.cpp)
/// orders them by type, then id, for sorted containers.
class Owner
{
    __int64 mId;
    int mType;

public:
    Owner(const PlasmaUser *plasmaUser);

















































    // 0x82C1D028
    Owner() : mId(0), mType(0) {}














    // 0x82CBD510
    Owner(__int64 id, int type) : mId(id), mType(type) {}

























    // 0x82CBD520
    void SetId(__int64 id) { mId = id; }








    // 0x82CBD530
    __int64 GetId() const { return mId; }











    // 0x82CBD540
    void SetType(int type) { mType = type; }









    // 0x83256388
    int GetType() const { return mType; }
    bool operator!=(const Owner &rhs) const;
    // 0x83294100
    bool operator==(const Owner &rhs) const { return (mType == rhs.mType) && (mId == rhs.mId); }

    bool operator<(const Owner &rhs) const;
};

} // namespace Fesl

#endif // FESL_OWNER_H
