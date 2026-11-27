// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AssociationManagerListener, the callbacks through which the association manager reports loaded and changed
/// association lists.

#ifndef FESL_ASSOCIATIONMANAGER_ASSOCIATIONMANAGERLISTENER_H
#define FESL_ASSOCIATIONMANAGER_ASSOCIATIONMANAGERLISTENER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

class AssociationList;
class AssociationListOutcomeCollection;

/// Listener of the association manager (AssociationManager::AddListener): a list was loaded (LookupList,
/// SubscribeList, Refresh) or associates were added to or deleted from one, by a request of this client or by a
/// server notification. err is 0 or one of the association manager's error codes (associationmanager.h); a failed
/// request may report a NULL list.
class AssociationManagerListener
{
public:
    // 0x82CBDFD8
    virtual ~AssociationManagerListener()
    {
    }

    virtual void OnListLoaded(const AssociationList *theList, int err) = 0;

    virtual void OnAssociationsAdded(const AssociationList *theList, const AssociationListOutcomeCollection *outcomes,
                                     int err) = 0;

    virtual void OnAssociationsDeleted(const AssociationList *theList, const AssociationListOutcomeCollection *outcomes,
                                       int err) = 0;
};

} // namespace Fesl

#endif // FESL_ASSOCIATIONMANAGER_ASSOCIATIONMANAGERLISTENER_H
