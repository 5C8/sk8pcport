// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Enums of the Fesl messenger service (roster, presence, invites, messages, attributes).

#ifndef FESL_MESSENGERTYPES_H
#define FESL_MESSENGERTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

/// Messenger service: admin types, attribute flags and types, invites, messages, presence, roster.
enum MessengerAdminType
{
    MESSENGER_ADMIN_UNKNOWN = 0,
    MESSENGER_ADMIN_BOOT = 1,
    MESSENGER_ADMIN_GAG = 2,
    MESSENGER_ADMIN_UNGAG = 3,
    MESSENGER_ADMIN_DUPLICATE = 4,
};

enum MessengerAttributeFlag
{
    MESSENGER_FLAG_NONE = 0,
    MESSENGER_FLAG_VOIP = 1,
    MESSENGER_FLAG_INVITES = 2,
    MESSENGER_FLAG_SUSPEND = 4,
    MESSENGER_FLAG_BLOCK_TEXT = 8,
    MESSENGER_FLAG_ALL = 15,
};

enum MessengerAttributeType
{
    MESSENGER_ATTRIBUTE_NULL = 0,
    MESSENGER_ATTRIBUTE_BLOCK_ALL = 1,
    MESSENGER_ATTRIBUTE_VOIP = 2,
    MESSENGER_ATTRIBUTE_INVITES = 3,
    MESSENGER_ATTRIBUTE_SENT_INVITE = 4,
    MESSENGER_ATTRIBUTE_RECV_INVITE = 5,
    MESSENGER_ATTRIBUTE_TEXTABLE = 6,
};

enum MessengerInviteResponse
{
    MESSENGER_INVITE_YES = 0,
    MESSENGER_INVITE_NO = 1,
    MESSENGER_INVITE_REMOVE = 2,
};

enum MessengerInviteType
{
    MESSENGER_INVITE_NULL = 0,
    MESSENGER_INVITE_INVITE = 1,
    MESSENGER_INVITE_REVOKE = 2,
    MESSENGER_INVITE_ACCEPT = 3,
    MESSENGER_INVITE_DECLINE = 4,
};

enum MessengerMessageType
{
    MESSENGER_MESSAGE_UNKNOWN = 0,
    MESSENGER_MESSAGE_CHAT = 1,
    MESSENGER_MESSAGE_APP = 2,
};

enum MessengerPresenceStatus
{
    MESSENGER_PRESENCE_UNKNOWN = 0,
    MESSENGER_PRESENCE_OFFLINE = 1,
    MESSENGER_PRESENCE_CHAT = 2,
    MESSENGER_PRESENCE_AWAY = 3,
    MESSENGER_PRESENCE_XA = 4,
    MESSENGER_PRESENCE_DND = 5,
    MESSENGER_PRESENCE_GAME = 6,
};

enum MessengerRosterChangeType
{
    MESSENGER_CHANGE_NULL = 0,
    MESSENGER_CHANGE_ADDED = 1,
    MESSENGER_CHANGE_DELETED = 2,
    MESSENGER_CHANGE_STATUS = 3,
};

enum MessengerRosterResponse
{
    MESSENGER_RESPONSE_YES = 0,
    MESSENGER_RESPONSE_NO = 1,
    MESSENGER_RESPONSE_IGNORE = 2,
};

enum MessengerRosterType
{
    MESSENGER_ROSTER_UNKNOWN = 0,
    MESSENGER_ROSTER_BUDDY = 1,
    MESSENGER_ROSTER_IGNORE = 2,
};

} // namespace Fesl

#endif // FESL_MESSENGERTYPES_H
