// (c) Electronic Arts. All Rights Reserved.
/// \file
/// StateOnlineRecentSkaters: keeps the online "recent skaters" record (the user ids of the players met online
/// lately, Transaction_GetRecentSkaterUserIds / Transaction_UpdateRecentSkaterUserIds) in sync with the platform's
/// association list (the recent player list the network loads, adds to and deletes from), and hands the list
/// to the front end's messenger.
#include "StateOnlineRecentSkaters.h"
#include "fe/fe.h"
#include "main/flow/FlowFactory.h"
#include "net/net.h"
#include "net/nettransactions.h"
#include "net/NetUtil.h"
#include "EASTL/algorithm.h"
#include <string.h>
namespace Sk8 {
namespace Flow {








static StateRegObject sRegStateOnlineRecentSkaters(STATE_OnlineRecentSkaters, CreateHelper<StateOnlineRecentSkaters>);

/**
  \brief Makes the recent skaters state: no record read yet, both id lists empty (-1).
  \param manager  The flow manager.
*/
// 0x82C415D8
#line 35
StateOnlineRecentSkaters::StateOnlineRecentSkaters(Manager *manager) : StateOnlineBase(manager), mHasRecord(true), mRecordIsLoaded(false), mAssociationManagerEvent(AME_NULL), mHasError(false)
{

    eastl::fill(mRecentSkaterIds, mRecentSkaterIds + Net::MAX_NUM_RECENT_SKATERS, (__int64)-1);
}

/**
  \brief Whether a user id is in the recent skaters list (the list ends at the first -1).
  \param userId  The user id; -1 is never in the list.
*/
// 0x82C1FF20
#line 44
bool StateOnlineRecentSkaters::IsUserExist(__int64 userId)
{
    if (userId != -1)
    {
        for (int i = 0; i < Net::MAX_NUM_RECENT_SKATERS; ++i)
        {
            if (userId == mRecentSkaterIds[i])
            {
                return true;
            }
            if (mRecentSkaterIds[i] == -1)
            {
                break;
            }
        }
    }

    return false;
}

/** \brief The number of ids in the recent skaters list (up to the first -1). */
// 0x82C1FF78
#line 66
int StateOnlineRecentSkaters::GetNumberOfRecentSkaters()
{
    int count = 0;
    for (int i = 0; i < Net::MAX_NUM_RECENT_SKATERS; ++i)
    {
        if (mRecentSkaterIds[i] == -1)
        {
            break;
        }
        ++count;
    }


    return count;
}

/** \brief The number of ids waiting to be added (mPendingAddUserIds, up to the first -1). */
// 0x82C20020
#line 83
int StateOnlineRecentSkaters::GetNumberOfPendingAddSkaters()
{
    int count = 0;
    for (int i = 0; i < Net::MAX_NUM_RECENT_SKATERS; ++i)
    {
        if (mPendingAddUserIds[i] == -1)
        {
            break;
        }
        ++count;
    }


    return count;
}

/** \brief Whether the platform's association list and the recent skaters list differ (count or any id). */
// 0x82C200C8
#line 100
bool StateOnlineRecentSkaters::IsDesynchronized()
{
    bool isDesynchronized = false;

    const int numberOfAssociatedPlayers = Sk8::Net::GetNumberOfAssociatedPlayers();
    const int numberOfRecentSkaters = GetNumberOfRecentSkaters();

    if (numberOfAssociatedPlayers != numberOfRecentSkaters)
    {
        isDesynchronized = true;
    }
    else
    {
        for (int i = 0; i < numberOfAssociatedPlayers; ++i)
        {
            if (!IsUserExist(Sk8::Net::GetAssociatedPlayerByIndex(i)))
            {
                isDesynchronized = true;
                break;
            }
        }
    }

    return isDesynchronized;
}

/** \brief Forgets the last transaction, association event and error. */
// 0x82C50410
#line 126
void StateOnlineRecentSkaters::Reset()
{
    mTransactionResult = NULL;
    mAssociationManagerEvent = AME_NULL;
    mHasError = false;
}

/** \brief Starts the state: reads the recent skaters record first, unless it is loaded already or there is none. */
// 0x82C82E18
#line 135
void StateOnlineRecentSkaters::LoadRecentPlayers()
{

    if (!mRecordIsLoaded && mHasRecord)
    {
        TransitionTo(&StateOnlineRecentSkaters::GetRecentSkatersUserIds);
    }
    else
    {
        TransitionTo(&StateOnlineRecentSkaters::RecentPlayersUpdated);
    }



}

/**
  \brief State function: the list is in sync; hands the associated players to the front end's messenger and ends
         the state.
  \param event  The flow event.
*/
// 0x82C504C8
#line 153
void StateOnlineRecentSkaters::RecentPlayersUpdated(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            Reset();
            break;




        case Event_Update:

            if (!mHasError)
            {
                const int numberOfAssociatedPlayers = Sk8::Net::GetNumberOfAssociatedPlayers();
                XCORE_PRINT("Plasma", "INFO: StateOnlineRecentSkaters::Total players:%d !!!\n", numberOfAssociatedPlayers);
                XCORE_PRINT("Plasma", "INFO:: StateOnlineRecentSkaters::RecentPlayersUpdated, recent skaters loaded and verified, OK !!! \n");
                mRecordIsLoaded = true;

                Sk8::Net::NetUserData recentSkaters[Net::MAX_NUM_RECENT_SKATERS];
                for (int i = 0; i < numberOfAssociatedPlayers; ++i)
                {
                    Sk8::Net::PopulateNetFriendData(recentSkaters[i], Sk8::Net::GetAssociatedPlayerByIndex(i));
                    XCORE_PRINT("Plasma", "INFO: StateOnlineRecentSkaters::RecentPlayersUpdated usrId[%d]=%d\n", i, Sk8::Net::GetAssociatedPlayerByIndex(i));
                }
                FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                FE::MessengerManager *mm = &fe->GetMessengerManager();
                mm->UpdateRecentPlayers(recentSkaters, numberOfAssociatedPlayers);

                TransitionToExit();
            }
            else
            {
                XCORE_PRINT("Plasma", "ERROR:: StateOnlineRecentSkaters::RecentPlayersUpdated, has error, exit \n");
                TransitionToExit();
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;
    }





}

/**
  \brief State function: reads the recent skaters record (Transaction_GetRecentSkaterUserIds). No record is no
         error (the player met nobody yet: mHasRecord is cleared, so the next save adds one). Then the platform's
         list is loaded (GetRecentPlayerList).
  \param event  The flow event.
*/
// 0x82C7D468
#line 207
void StateOnlineRecentSkaters::GetRecentSkatersUserIds(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            Reset();
            XCORE_PRINT("Plasma", "INFO: StateOnlineRecentSkaters::GetRecentSkatersUserIds \n");
            Sk8::Net::Ptr<Sk8::Net::ITransaction> newTransaction = new ("Transaction_GetRecentSkaterUserIds") Sk8::Net::Transaction_GetRecentSkaterUserIds();
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().StartTransaction(newTransaction, this);
        }
            break;




        case Event_Update:

            if (mTransactionResult && mTransactionResult->GetType() == Sk8::Net::TT_GetRecentSkaterUserIds)
            {
                XCORE_PRINT("Plasma", "INFO: StateOnlineRecentSkaters::TT_GetRecentSkaterUserIds\n");
                Sk8::Net::CastPtr<Sk8::Net::Transaction_GetRecentSkaterUserIds> transData(mTransactionResult);
                if (!mTransactionResult->HasError() || (transData && transData->HasNoRecord()))
                {
                    if (transData->HasNoRecord())
                    {
                        mHasRecord = false;
                    }
                    else
                    {
                        mHasRecord = true;
                    }
                    int counter = transData->GetRecentSkatersCount();
                    counter = eastl::min_alt(counter, (int)Net::MAX_NUM_RECENT_SKATERS);
                    for (int i = 0; i < counter; ++i)
                    {
                        mRecentSkaterIds[i] = transData->GetSkaterIdByIndex(i);
                    }
                    TransitionTo(&StateOnlineRecentSkaters::GetRecentPlayerList);
                }
                else
                {
                    XCORE_PRINT("Plasma", "ERROR:: StateOnlineRecentSkaters::GetRecentSkatersUserIds, has error, exit \n");
                    TransitionToExit();
                }
            }
            else if (mHasError

                     || Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {


                TransitionToExit();
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;
    }





}

/**
  \brief State function: loads the platform's recent player list (InputEvent_GetRecentSkatersList); once loaded,
         resynchronizes it with the record when they differ, else the list is up to date.
  \param event  The flow event.
*/
// 0x82C78B20
#line 277
void StateOnlineRecentSkaters::GetRecentPlayerList(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            Reset();
            XCORE_PRINT("Plasma", "INFO: StateOnlineRecentSkaters::GetRecentPlayerList\n");
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().PostEvent(Sk8::Net::InputEvent_GetRecentSkatersList());
            break;



        case Event_Update:

            if (!mHasError)
            {
                if (mAssociationManagerEvent != AME_NULL)
                {
                    if (mAssociationManagerEvent == AME_Loaded)
                    {
                        // The platform's list is loaded: compare it with the record.







                        if (IsDesynchronized())
                        {
                            Resync();
                        }
                        else
                        {
                            TransitionTo(&StateOnlineRecentSkaters::RecentPlayersUpdated);
                        }
                    }
                    else
                    {
                        XCORE_ASSERT(xFAIL);
                        TransitionToExit();
                    }
                }
            }
            else
            {
                XCORE_PRINT("Plasma", "ERROR:: StateOnlineRecentSkaters::GetRecentPlayerList, has error, exit \n");
                TransitionToExit();
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;
    }





}

/**
  \brief Rebuilds the platform's list from the record: deletes all of it first when it has players, else adds the
         record's players (when there are any).
*/
// 0x82C70E78
#line 344
void StateOnlineRecentSkaters::Resync()
{
    XCORE_PRINT("Plasma", "INFO: StateOnlineRecentSkaters:: Start Resync !!!\n");
    if (Sk8::Net::GetNumberOfAssociatedPlayers() > 0)
    {
        TransitionTo(&StateOnlineRecentSkaters::DeleteAll);
    }
    else
    {
        if (GetNumberOfRecentSkaters() > 0)
        {
            TransitionTo(&StateOnlineRecentSkaters::AddAll);
        }
        else
        {
            TransitionTo(&StateOnlineRecentSkaters::RecentPlayersUpdated);
        }
    }
}

/**
  \brief State function: empties the platform's recent player list (InputEvent_DeleteAllRecentPlayers), then adds
         the record's players back (AddAll), when there are any.
  \param event  The flow event.
*/
// 0x82C6B8C0
#line 366
void StateOnlineRecentSkaters::DeleteAll(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            Reset();
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().PostEvent(Sk8::Net::InputEvent_DeleteAllRecentPlayers());
            break;



        case Event_Update:

            if (!mHasError)
            {
                if (mAssociationManagerEvent != AME_NULL)
                {
                    if (mAssociationManagerEvent == AME_Deleted)
                    {
                        if (GetNumberOfRecentSkaters() > 0)
                        {
                            TransitionTo(&StateOnlineRecentSkaters::AddAll);
                        }
                        else
                        {
                            TransitionTo(&StateOnlineRecentSkaters::RecentPlayersUpdated);
                        }
                    }
                    else
                    {
                        XCORE_ASSERT(xFAIL);
                        TransitionToExit();
                    }
                }
            }
            else
            {
                XCORE_PRINT("Plasma", "ERROR:: StateOnlineRecentSkaters::DeleteAll, has error, exit \n");
                TransitionToExit();
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;
    }





}

/**
  \brief State function: adds the record's players to the platform's list (InputEvent_AddRecentPlayersToList);
         saves the record again when the lists still differ, else the list is up to date.
  \param event  The flow event.
*/
// 0x82C61F20
#line 423
void StateOnlineRecentSkaters::AddAll(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            Reset();
            XCORE_PRINT("Plasma", "WARNING: StateOnlineRecentSkaters::AddAll\n");
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().PostEvent(Sk8::Net::InputEvent_AddRecentPlayersToList(mRecentSkaterIds, GetNumberOfRecentSkaters()));
            break;



        case Event_Update:

            if (!mHasError)
            {
                if (mAssociationManagerEvent != AME_NULL)
                {
                    if (mAssociationManagerEvent == AME_Added)
                    {
                        if (IsDesynchronized())
                        {
                            TransitionTo(&StateOnlineRecentSkaters::SaveRecentSkaterUserIds);
                        }
                        else
                        {
                            TransitionTo(&StateOnlineRecentSkaters::RecentPlayersUpdated);
                        }
                    }
                    else
                    {
                        XCORE_ASSERT(xFAIL);
                        TransitionToExit();
                    }
                }
            }
            else
            {
                XCORE_PRINT("Plasma", "ERROR:: StateOnlineRecentSkaters::AddAll, has error, exit \n");
                TransitionToExit();
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;
    }





}

/**
  \brief State function: writes the platform's list into the recent skaters record (Transaction_UpdateRecentSkaterUserIds:
         the record is updated when it exists, else added).
  \param event  The flow event.
*/
// 0x82C50740
#line 481
void StateOnlineRecentSkaters::SaveRecentSkaterUserIds(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            Reset();
            XCORE_PRINT("Plasma", "WARNING: StateOnlineRecentSkaters::SaveRecentSkaterUserIds\n");
            const int numberOfAssociatedPlayers = Sk8::Net::GetNumberOfAssociatedPlayers();
            for (int i = 0; i < Net::MAX_NUM_RECENT_SKATERS; ++i)
            {
                if (i < numberOfAssociatedPlayers)
                {
                    mRecentSkaterIds[i] = Sk8::Net::GetAssociatedPlayerByIndex(i);
                }
                else
                {
                    mRecentSkaterIds[i] = -1;
                }
                XCORE_PRINT("Plasma", "INFO: StateOnlineRecentSkaters::SaveRecentSkaterUserIds mRecentSkaterUserIds[%d]=%d\n", i, mRecentSkaterIds[i]);
            }

            Sk8::Net::Ptr<Sk8::Net::ITransaction> newTransaction;
            if (mHasRecord)
            {
                newTransaction = new ("Transaction_UpdateRecentSkaterUserIds") Sk8::Net::Transaction_UpdateRecentSkaterUserIds(mRecentSkaterIds, numberOfAssociatedPlayers, Sk8::Net::Transaction_UpdateRecentSkaterUserIds::RSRET_Update);
            }
            else
            {
                newTransaction = new ("Transaction_UpdateRecentSkaterUserIds") Sk8::Net::Transaction_UpdateRecentSkaterUserIds(mRecentSkaterIds, numberOfAssociatedPlayers, Sk8::Net::Transaction_UpdateRecentSkaterUserIds::RSRET_Add);
            }
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().StartTransaction(newTransaction, this);
        }
            break;


        case Event_Update:

            if (!mHasError)
            {
                if (mTransactionResult && mTransactionResult->GetType() == Sk8::Net::TT_UpdateRecentSkaterUserIds)
                {
                    TransitionTo(&StateOnlineRecentSkaters::RecentPlayersUpdated);
                }
            }
            else    // (the original prints GetRecentSkatersUserIds' message here)
            {
                XCORE_PRINT("Plasma", "ERROR:: StateOnlineRecentSkaters::GetRecentSkatersUserIds, has error, exit \n");
                TransitionToExit();
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;
    }





}

/**
  \brief Adds players to the list: the ones not in it yet become the pending ids, added by AddPlayers (DeletePlayers
         first makes room when the list would overflow).
  \param newPlayers          The user ids.
  \param numberOfNewPlayers  Their number.
*/
// 0x82C82E90
#line 548
void StateOnlineRecentSkaters::AddRecentPlayers(__int64 newPlayers[], int numberOfNewPlayers)
{
    XCORE_PRINT("Plasma", "INFO: StateOnlineRecentSkaters::AddRecentPlayers\n");








    eastl::fill(mPendingAddUserIds, mPendingAddUserIds + Net::MAX_NUM_RECENT_SKATERS, (__int64)-1);

    int numberOfPendingPlayers = 0;
    for (int i = 0; i < numberOfNewPlayers; ++i)
    {
        if (!IsUserExist(newPlayers[i]))
        {

            mPendingAddUserIds[numberOfPendingPlayers++] = newPlayers[i];
        }
    }



    if (numberOfPendingPlayers > 0)
    {
        const int numberOfPlayers = GetNumberOfRecentSkaters() + numberOfPendingPlayers;


        if (numberOfPlayers <= Net::MAX_NUM_RECENT_SKATERS) TransitionTo(&StateOnlineRecentSkaters::AddPlayers);
        else
        {
            // The list would overflow: delete the oldest players first.
            TransitionTo(&StateOnlineRecentSkaters::DeletePlayers);
        }
    }
    else
    {
        XCORE_PRINT("Plasma", "INFO:: StateOnlineRecentSkaters::Add, Players already exists. \n");
        TransitionTo(&StateOnlineRecentSkaters::RecentPlayersUpdated);
    }
}

/**
  \brief State function: removes the oldest players (the end of the list) from the platform's list so the pending
         ones fit (InputEvent_RemoveRecentPlayersFromList), then adds them (AddPlayers).
  \param event  The flow event.
*/
// 0x82C7D878
#line 594
void StateOnlineRecentSkaters::DeletePlayers(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            Reset();
            XCORE_PRINT("Plasma", "INFO: StateOnlineRecentSkaters::DeletePlayers \n");

            __int64 pendingDeletePlayers[Net::MAX_NUM_RECENT_SKATERS];
            int numberOfDeletePlayers = 0;
            const int numberOfRecentSkaters = GetNumberOfRecentSkaters();
            const int numberToKeep = Net::MAX_NUM_RECENT_SKATERS - GetNumberOfPendingAddSkaters();

            for (int i = numberToKeep; i < numberOfRecentSkaters; ++i)
            {
                pendingDeletePlayers[numberOfDeletePlayers++] = mRecentSkaterIds[i];
            }

            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().PostEvent(Sk8::Net::InputEvent_RemoveRecentPlayersFromList(pendingDeletePlayers, numberOfDeletePlayers));
        }
            break;


        case Event_Update:

            if (!mHasError)
            {
                if (mAssociationManagerEvent != AME_NULL)
                {
                    if (mAssociationManagerEvent == AME_Deleted)
                    {
                        TransitionTo(&StateOnlineRecentSkaters::AddPlayers);
                    }
                    else
                    {
                        XCORE_ASSERT(xFAIL);
                        TransitionToExit();
                    }
                }
            }
            else
            {
                XCORE_PRINT("Plasma", "ERROR:: StateOnlineRecentSkaters::DeletePlayers, has error, exit \n");
                TransitionToExit();
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;
    }





}

/**
  \brief State function: adds the pending players to the platform's list (InputEvent_AddRecentPlayersToList), then
         puts them at the front of the record (UpdateNewRecentSkaterUserIds).
  \param event  The flow event.
*/
// 0x82C78D10
#line 656
void StateOnlineRecentSkaters::AddPlayers(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            Reset();
            XCORE_PRINT("Plasma", "INFO: myOwnId=%d\n", Sk8::Net::GetUserManager()->GetLocalUser()->GetUserId());
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().PostEvent(Sk8::Net::InputEvent_AddRecentPlayersToList(mPendingAddUserIds, GetNumberOfPendingAddSkaters()));
            break;



        case Event_Update:

            if (!mHasError)
            {
                if (mAssociationManagerEvent != AME_NULL)
                {
                    if (mAssociationManagerEvent == AME_Added)
                    {
                        // Added: put them into the record.
                        TransitionTo(&StateOnlineRecentSkaters::UpdateNewRecentSkaterUserIds);
                    }




                    else
                    {
                        XCORE_ASSERT(xFAIL);
                        TransitionToExit();
                    }
                }
            }
            else
            {
                XCORE_PRINT("Plasma", "ERROR:: StateOnlineRecentSkaters::DeletePlayers, has error, exit \n");
                TransitionToExit();
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;
    }





}

/**
  \brief State function: puts the pending players at the front of the recent skaters list (the older ones move back,
         the oldest drop off a full list) and saves the record (Transaction_UpdateRecentSkaterUserIds); once saved,
         resynchronizes when the lists still differ.
  \param event  The flow event.
*/
// 0x82C70F48
#line 712
void StateOnlineRecentSkaters::UpdateNewRecentSkaterUserIds(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            Reset();
            XCORE_PRINT("Plasma", "INFO: StateOnlineRecentSkaters::UpdateNewRecentSkaterUserIds\n");

            const int endIndex = GetNumberOfPendingAddSkaters();

            const int numberOfRecentSkaters = GetNumberOfRecentSkaters();

            const int numberOfPlayers = numberOfRecentSkaters + endIndex;

            int startIndex = Net::MAX_NUM_RECENT_SKATERS - 1;
            if (numberOfPlayers < Net::MAX_NUM_RECENT_SKATERS)
            {
                // Not full: the last slot the list needs.
                startIndex = numberOfPlayers - 1;
            }

            int index = startIndex;
            for (; index >= endIndex; --index)
            {
                // Move the older ids back by the number of pending ones.
                mRecentSkaterIds[index] = mRecentSkaterIds[index - endIndex];
            }

            XCORE_PRINT("Plasma", "INFO: StateOnlineRecentSkaters::UpdateNewRecentSkaterUserIds startIndex=%d, endIndex=%d, index=%d \n", startIndex, endIndex, index);
            XCORE_ASSERT(index==endIndex-1);
            for (int i = 0; i <= index; ++i)
            {
                // The pending ids go to the front.
                mRecentSkaterIds[i] = mPendingAddUserIds[i];
            }
            Sk8::Net::Ptr<Sk8::Net::ITransaction> newTransaction;
            if (mHasRecord)
            {
                newTransaction = new ("Transaction_UpdateRecentSkaterUserIds") Sk8::Net::Transaction_UpdateRecentSkaterUserIds(mRecentSkaterIds, GetNumberOfRecentSkaters(), Sk8::Net::Transaction_UpdateRecentSkaterUserIds::RSRET_Update);
            }
            else
            {
                newTransaction = new ("Transaction_UpdateRecentSkaterUserIds") Sk8::Net::Transaction_UpdateRecentSkaterUserIds(mRecentSkaterIds, GetNumberOfRecentSkaters(), Sk8::Net::Transaction_UpdateRecentSkaterUserIds::RSRET_Add);
            }
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().StartTransaction(newTransaction, this);

        }
            break;


        case Event_Update:

            if (!mHasError)
            {
                if (mTransactionResult && mTransactionResult->GetType() == Sk8::Net::TT_UpdateRecentSkaterUserIds)
                {
                    if (IsDesynchronized())
                    {
                        Resync();
                    }
                    else
                    {
                        TransitionTo(&StateOnlineRecentSkaters::RecentPlayersUpdated);
                    }
                }
            }
            else
            {
                XCORE_PRINT("Plasma", "ERROR:: StateOnlineRecentSkaters::UpdateNewRecentSkaterUserIds, has error, exit \n");
                TransitionToExit();
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;
    }





}

/**
  \brief Network events: the transaction results (a missing record is no error for the read), the association
         manager's operations on the platform's list, cancels and disconnects (which stop the state functions).
  \param event  The network event.
*/
// 0x82C50B18
#line 803
void StateOnlineRecentSkaters::OnEvent(const Sk8::Net::OutputEvent &event)
{
    switch (event.mType)
    {




        case Sk8::Net::OE_OnTransactionCanceled:


            XCORE_PRINT("Plasma", "INFO:: StateOnlineRecentSkaters::OnEvent OE_OnTransactionCanceled \n");
            mHasError = true;
            break;

        case Sk8::Net::OE_OnTransactionCompleted:

            XCORE_PRINT("Plasma", "INFO:: StateOnlineRecentSkaters::OnEvent OE_OnTransactionCompleted \n");
            mTransactionResult = static_cast<const Sk8::Net::OutputEvent_OnTransactionComplete &>(event).mTransaction;
            if (mTransactionResult->HasError())
            {
                if (mTransactionResult->GetType() != Sk8::Net::TT_GetRecentSkaterUserIds)
                {
                    mHasError = true;
                }
            }
            break;

        case Sk8::Net::OE_RecentSkatersListUpdated:
        {
            XCORE_PRINT("Plasma", "INFO:: StateOnlineRecentSkaters::OnEvent OE_RecentSkatersListUpdated \n");
            const Sk8::Net::OutputEvent_RecentSkatersListUpdated recentSkatersEvent = static_cast<const Sk8::Net::OutputEvent_RecentSkatersListUpdated &>(event);
            if (recentSkatersEvent.mErrorCode != 0)
            {
                // The association manager failed.

                mHasError = true;
            }
            else switch (recentSkatersEvent.mAssociationEventType)
            {
                case Sk8::Net::OutputEvent_RecentSkatersListUpdated::AET_Added:

                    mAssociationManagerEvent = AME_Added;
                    break;

                case Sk8::Net::OutputEvent_RecentSkatersListUpdated::AET_Deleted:

                    mAssociationManagerEvent = AME_Deleted;
                    break;

                case Sk8::Net::OutputEvent_RecentSkatersListUpdated::AET_Loaded:

                    mAssociationManagerEvent = AME_Loaded;
                    break;

                default:

                    mAssociationManagerEvent = AME_NULL;
                    break;
            }
        }
            break;

        case Sk8::Net::OE_Disconnected:
            mHasError = true;
            break;
    }
}

/**
  \brief State function (PS3 path): loads the platform's recent player list and deletes it when it has players.
  \param event  The flow event.
*/
// 0x82C62128
#line 874
void StateOnlineRecentSkaters::PS3GetRecentPlayerList(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            Reset();
            XCORE_PRINT("Plasma", "INFO: StateOnlineRecentSkaters::PS3GetRecentPlayerList\n");
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().PostEvent(Sk8::Net::InputEvent_GetRecentSkatersList());
            break;



        case Event_Update:

            if (!mHasError)
            {
                if (mAssociationManagerEvent != AME_NULL)
                {
                    if (mAssociationManagerEvent == AME_Loaded)
                    {

                        if (Sk8::Net::GetNumberOfAssociatedPlayers() > 0)
                        {
                            TransitionTo(&StateOnlineRecentSkaters::PS3DeleteAll);
                        }
                        else
                        {
                            TransitionTo(&StateOnlineRecentSkaters::RecentPlayersUpdated);
                        }
                    }
                    else
                    {
                        XCORE_ASSERT(xFAIL);
                        TransitionToExit();
                    }
                }
            }
            else
            {
                XCORE_PRINT("Plasma", "ERROR:: StateOnlineRecentSkaters::PS3GetRecentPlayerList, has error, exit \n");
                TransitionToExit();
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;
    }





}

/**
  \brief State function (PS3 path): empties the platform's recent player list.
  \param event  The flow event.
*/
// 0x82C50D98
#line 933
void StateOnlineRecentSkaters::PS3DeleteAll(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            Reset();
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().PostEvent(Sk8::Net::InputEvent_DeleteAllRecentPlayers());
            break;



        case Event_Update:

            if (!mHasError)
            {
                if (mAssociationManagerEvent != AME_NULL)
                {
                    if (mAssociationManagerEvent == AME_Deleted)
                    {
                        TransitionTo(&StateOnlineRecentSkaters::RecentPlayersUpdated);
                    }
                    else
                    {
                        XCORE_ASSERT(xFAIL);
                        TransitionToExit();
                    }
                }
            }
            else
            {
                XCORE_PRINT("Plasma", "ERROR:: StateOnlineRecentSkaters::DeleteAll, has error, exit \n");
                TransitionToExit();
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;
    }





}

} // namespace Flow
} // namespace Sk8
