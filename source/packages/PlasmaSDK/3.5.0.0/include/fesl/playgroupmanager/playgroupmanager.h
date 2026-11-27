// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayGroupManager: interface of the manager of play groups.

#ifndef FESL_PLAYGROUPMANAGER_PLAYGROUPMANAGER_H
#define FESL_PLAYGROUPMANAGER_PLAYGROUPMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/manager.h"
#include "fesl/playgroupmanager/playgrouptypes.h"

namespace Fesl {

class AttributeMap;
class PlasmaUser;
class PlayGroup;
class PlayGroupListener;
class ServiceHubImpl;

/// Interface of the play group manager: listeners, looking up, creating, joining and cancelling joins of play
/// groups, and the current play group. CreatePlayGroupManager makes the implementation.
class PlayGroupManager : public Manager
{
public:
    virtual ~PlayGroupManager();

    virtual void AddListener(PlayGroupListener *) = 0;

    virtual void RemoveListener(PlayGroupListener *) = 0;

    virtual int GetLastInternalError() = 0;

    virtual void LookupPlayGroup(const char *) = 0;

    virtual void LookupPlayGroup(__int64) = 0;

    virtual void LookupPlayGroup(const unsigned __int64 &) = 0;

    virtual void DropLookedUpPlayGroups() = 0;

    virtual void CreatePlayGroup(PlayGroupJoinMode, unsigned int, unsigned int, const AttributeMap *, unsigned int) = 0;

    virtual void JoinPlayGroup(const PlasmaUser *, const AttributeMap *) = 0;

    virtual void JoinPlayGroup(__int64, const AttributeMap *) = 0;

    virtual void JoinPlayGroup(const char *, const AttributeMap *) = 0;

    virtual void JoinPlayGroup(unsigned __int64, const AttributeMap *) = 0;

    virtual void CancelJoinPlayGroup() = 0;

    virtual PlayGroup *GetCurrentPlayGroup() const = 0;
};

Manager *CreatePlayGroupManager(ServiceHubImpl *shi);

} // namespace Fesl

#endif // FESL_PLAYGROUPMANAGER_PLAYGROUPMANAGER_H
