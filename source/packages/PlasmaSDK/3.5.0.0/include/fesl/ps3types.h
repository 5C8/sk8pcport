// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlayStation 3 NP (PlayStation Network) types used by the platform-independent Plasma interfaces
/// (PlasmaUser::GetSceNpId, the PS3 connection events, the PS3 NP id lookup of TheaterService); in this
/// build Plasma defines them itself, with the layouts the PDB records.

#ifndef FESL_PS3TYPES_H
#define FESL_PS3TYPES_H

#if defined _MSC_VER
    #pragma once
#endif

/// A PSN online id (the name a user signs in with): up to 16 characters and a terminator.
struct SceNpOnlineId
{
    char data[16];
    char term;
    char dummy[3];
};

/// A PSN user id: the online id and opaque option bytes.
struct SceNpId
{
    SceNpOnlineId handle;
    unsigned char opt[8];
    unsigned char reserved[8];
};

/// A PSN user's online (display) name: up to 48 characters and a terminator.
struct SceNpOnlineName
{
    char data[48];
    char term;
    char padding[3];
};

/// The URL of a PSN user's avatar image: up to 127 characters and a terminator.
struct SceNpAvatarUrl
{
    char data[127];
    char term;
    char padding[3];
};

/// A PSN user's id, online name and avatar URL, as the PS3 NP basic events pass them
/// (ConnectionListener::OnPS3ConnectionNpBasicEventData).
struct SceNpUserInfo
{
    SceNpId npid;
    SceNpOnlineName name;
    SceNpAvatarUrl icon;
};

/// A PS3 NP title id (9 characters and a terminator), which the PS3 NP id lookup is created with.
struct SceNpTitleId
{
    char data[9];
    char term;
    unsigned char num;
    char dummy;
};

#endif // FESL_PS3TYPES_H
