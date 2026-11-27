// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AssociationManager, the interface of the association manager (friends, blocked players and other
/// association lists), and the error codes it reports to its listeners.

#ifndef FESL_ASSOCIATIONMANAGER_ASSOCIATIONMANAGER_H
#define FESL_ASSOCIATIONMANAGER_ASSOCIATIONMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/manager.h"

namespace Fesl {

class AssociationList;
class AssociationListType;
class AssociationManagerListener;
class Owner;
class ServiceHubImpl;

/// Error codes the association manager reports to its listeners, besides 0 and codes it passes on unchanged.
/// AssociationManagerImpl::TranslateErrorCode maps the association service's error codes (23001-23006) and failed
/// transactions to them; the other ones come from the manager's own checks.
enum
{
    kAssociationErrorListLoaded = -1001,        ///< The list to look up or subscribe to is already loaded.
    kAssociationErrorSomeFailed = -1002,        ///< An add or delete failed for some of the associates.
    kAssociationErrorService23003 = -1003,      ///< The association service's error 23003.
    kAssociationErrorService23004 = -1004,      ///< The association service's error 23004.
    kAssociationErrorInvalidOwner = -1005,      ///< No list owner, or no local user (the service's error 23001).
    kAssociationErrorNoAssociates = -1006,      ///< An add or delete without associates (the service's error 23002).
    kAssociationErrorService23005 = -1007,      ///< The association service's errors 23005 and 23006.
    kAssociationErrorTransaction = -1008,       ///< The transaction failed (cancelled, not sent, ...).
    kAssociationErrorInvalidListType = -1009,   ///< No list type given.
    kAssociationErrorUseSubscribeList = -1010,  ///< LookupList of a list of the local user: subscribe to it instead.
    kAssociationErrorNoSubscription = -1011,    ///< SubscribeList in a domain partition without list updates.
    kAssociationErrorListLoading = -1012,       ///< The list to look up or subscribe to is already loading.
    kAssociationErrorOwnerInList = -1013        ///< Adding the list's owner to a list without FLAG_ALLOW_OWNER_IN_LIST.
};

/// The association manager (implemented by AssociationManagerImpl, a manager of the service hub): subscribes to the
/// local user's association lists (kept up to date by the server) and looks up those of other owners, hands them out
/// and drops them; the AssociationManagerListeners hear the results.
class AssociationManager : public Manager
{
public:
    // 0x832949E0
    virtual ~AssociationManager()
    {
    }

    virtual void AddListener(AssociationManagerListener *listener) = 0;

    virtual void RemoveListener(AssociationManagerListener *listener) = 0;

    virtual int GetLastInternalError() const = 0;

    virtual void SubscribeList(const AssociationListType *listType) = 0;

    virtual void LookupList(const AssociationListType *listType, const Owner *listOwner) = 0;

    virtual void DropList(const AssociationList *list) = 0;

    virtual unsigned int GetAssociationListCount() const = 0;

    virtual AssociationList *GetAssociationListByIndex(unsigned int index) const = 0;

    virtual AssociationList *GetAssociationListByType(const AssociationListType *listType, const Owner *listOwner) const = 0;

private:
    AssociationManager &operator=(const AssociationManager &);
};

Manager *CreateAssociationManager(ServiceHubImpl *sh);

} // namespace Fesl

#endif // FESL_ASSOCIATIONMANAGER_ASSOCIATIONMANAGER_H
