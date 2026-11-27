// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The types of the simulation commands (Sk8::Command::GetType, each command data class's DATA_TYPE).

#ifndef COMMAND_COMMANDTYPES_H
#define COMMAND_COMMANDTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {

/// Command types: one per command data class of command/commanddata.h, whose DATA_TYPE has the
/// value (AiSpawnData 10 = Command_AiSpawn, AiUnSpawnData 11, ContactData 12, ...).
enum CommandTypes
{
    Command_Invalid = 0,
    Command_PlayerInput = 1,
    Command_PlayerInputGainFocus = 2,
    Command_PlayerSpawn = 3,
    Command_PlayerUnSpawn = 4,
    Command_PlayerTeleport = 5,
    Command_PlayerWipeout = 6,
    Command_PlayerPin = 7,
    Command_PlayerSetTransform = 8,
    Command_GhostSpawn = 9,
    Command_AiSpawn = 10,
    Command_AiUnSpawn = 11,
    Command_Contact = 12,
    Command_SkateboardContacts = 13,
    Command_SkeletonContacts = 14,
    Command_Count = 15,
};

} // namespace Sk8

#endif // COMMAND_COMMANDTYPES_H
