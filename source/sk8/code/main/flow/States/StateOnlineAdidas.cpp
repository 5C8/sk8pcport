// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateOnlineAdidas: fetches the Adidas promotion key of an offer slot: signs in, looks for a key this
/// player already used, else asks the Adidas server (found through the play-now file server search) for
/// a new key and posts it as used; the back end screen gets the result when the state ends.

#include "StateOnlineAdidas.h"

#include "StateOnlinePlayNow.h"
#include "StateOnlineSignIn.h"
#include "be/bestates/online/bestate_adidaspromotion.h"
#include "fe/localize/languagemanager.h"
#include "main/flow/FlowFactory.h"
#include "main/flow/flowman.h"
#include "main/modules/debugfe.h"
#include "main/modules/gamemodule.h"
#include "net/net.h"
#include "net/NetBlobs.h"
#include "net/netinputevent.h"
#include "net/netoutputevent.h"
#include "net/NetUtil.h"
#include "netversion.h"

namespace Sk8 {
namespace Flow {

enum
{
    kAdidasServerId = -2,           ///< Peer id of the Adidas key server (Network::SendMessage destination, OnMessage source).

    kAdidasErrorNoMoreKeys = 1,     ///< mError: the server has no key left.
    kAdidasErrorBlobService = 2,    ///< mError: the server's blob service failed.
    kAdidasErrorUnknownResult = 3   ///< mError: the server answered something else.
};

#line 35
static StateRegObject sRegStateOnlineAdidas(STATE_OnlineAdidas, CreateHelper<StateOnlineAdidas>);

/**
  \brief Makes the Adidas key state, with no key and no slot.
  \param manager  The flow manager.
*/
// 0x82C787A0
#line 40
StateOnlineAdidas::StateOnlineAdidas(Manager *manager) : StateOnlineBase(manager)
{
    Reset();
}

/** \brief Forgets the connection, the key, the error, the transaction and the offer slot. */
// 0x82C70708
#line 47
void StateOnlineAdidas::Reset()
{
    mConnected = false;
    mBlobsAvailable = false;
    mUsedId = 0;
    mAdidasKey = "";
    mError = 0;
    mTransaction = NULL;
    mSlot = -1;
}

/**
  \brief Starts fetching the Adidas key of an offer slot; the offer is valid in North America only. Signs in
         first when the player is not connected.
  \param slot  The offer slot.
*/
// 0x82C97BC0
#line 60
void StateOnlineAdidas::GetAdidasKey(int slot)
{
    Reset();
    mSlot = slot;


    if (FE::LanguageManager::IsNorthAmerica())
    {
        if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
        {
            TransitionTo(&StateOnlineAdidas::CheckForUsedKey);
        }
        else
        {
            StateOnlineSignIn *signIn = GetState<StateOnlineSignIn>();
            XCORE_ASSERT(signIn);
            signIn->DoSignIn(false, true);
            TransitionToSubState(&StateOnlineAdidas::AdidasSigninState, signIn);
        }
    }
    else
    {
        StatePrintHelper(this).Print("Console isnt in North America, Adidas Key Offer is not valid\n");
        TransitionToFail();
    }

}

/**
  \brief State function while the sign in runs as the sub state: once it ends connected, looks for a used key;
         otherwise the state ends.
  \param event  The flow event.
*/
// 0x82C94F38
#line 90
void StateOnlineAdidas::AdidasSigninState(EventType event)
{
    switch (event)
    {
        case Event_SubstateExit:
#line 100
            if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
            {
                TransitionTo(&StateOnlineAdidas::CheckForUsedKey);
            }
            else
            {
                TransitionToExit();
            }
            break;

        case Event_RequestExit:
            TransitionToExit();
            break;
    }
#line 125
}

/**
  \brief State function: lists the used-key blobs of the offer slot (Transaction_FindUsedAdidasKey). One found:
         the player got a key before, so it is fetched again (GetUsedKey); none: a new key is asked for
         (CheckForKey).
  \param event  The flow event.
*/
// 0x82C8CAA8
#line 129
void StateOnlineAdidas::CheckForUsedKey(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            DEBUG_SetOnlineStatus("Checking for Used Adidas Blobs");
            StatePrintHelper(this).Print("Checking for Used Adidas Blobs\n");
            mTransaction = NULL;
            Sk8::Net::Ptr<Sk8::Net::ITransaction> ptr = new ("QueryBlob") Sk8::Net::Transaction_FindUsedAdidasKey(mSlot);
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().StartTransaction(ptr, this);
        }
            break;




        case Event_Update:
            if (mError != 0)
            {
                TransitionToExit();
            }
            else if (mTransaction)  // OnEvent stored the completed transaction
            {

                Sk8::Net::CastPtr<Sk8::Net::Transaction_FindUsedAdidasKey> query(mTransaction);

                if (query->GetBlobInfoCount() != 0)
                {
                    XCORE_ASSERT(query->GetBlobInfoCount() == 1);

                    mUsedId = query->GetBlobInfo(0).blobId;
                    StatePrintHelper(this).Print("Used key found, id %I64d\n", mUsedId);
                    TransitionTo(&StateOnlineAdidas::GetUsedKey);
                }
                else
                {

                    TransitionTo(&StateOnlineAdidas::CheckForKey);
                }
            }

            break;
        case Event_RequestExit:
            TransitionToExit();

            break;
    }
#line 182
}

/**
  \brief State function: fetches the blob of the key the player already used (mUsedId); its content is the key.
  \param event  The flow event.
*/
// 0x82C707F0
#line 186
void StateOnlineAdidas::GetUsedKey(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            DEBUG_SetOnlineStatus("Getting used key");
            StatePrintHelper(this).Print("Getting used key\n");
            mTransaction = NULL;
            Sk8::Net::Ptr<Sk8::Net::ITransaction> ptr = new ("QueryBlob") Sk8::Net::Transaction_GetContentBlob(mUsedId);
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().StartTransaction(ptr, this);
        }
            break;




        case Event_Update:
            if (mError != 0)
            {
                TransitionToExit();
            }
            else if (mTransaction)  // OnEvent stored the completed transaction
            {

                Sk8::Net::CastPtr<Sk8::Net::Transaction_GetContentBlob> query(mTransaction);

                if (query->GetContentSize() > 0)
                {

                    mBlobsAvailable = true;
                    mAdidasKey = static_cast<const char *>(query->GetContent());
                    StatePrintHelper(this).Print("Got used key %s\n", mAdidasKey.c_str());
                }
                TransitionToExit();
            }

            break;

        case Event_RequestExit:
            TransitionToExit();

            break;
    }
#line 235
}

/**
  \brief State function: lists the Adidas blobs; when there are some, the play-now state looks for the Adidas
         server (GetAdidasServer waits for it as the sub state), else the state ends.
  \param event  The flow event.
*/
// 0x82C89080
#line 239
void StateOnlineAdidas::CheckForKey(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            DEBUG_SetOnlineStatus("Checking for Adidas Blob(s)");
            StatePrintHelper(this).Print("Checking for Adidas Blob(s)\n");
            mTransaction = NULL;
            Sk8::Net::Ptr<Sk8::Net::ITransaction> ptr = new ("QueryBlob") Sk8::Net::Transaction_ListContentBlobs(Sk8::Net::CT_Adidas, -1, -1);
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().StartTransaction(ptr, this);
        }
            break;




        case Event_Update:
            if (mError != 0)
            {
                TransitionToExit();
            }
            else if (mTransaction)  // OnEvent stored the completed transaction
            {

                Sk8::Net::CastPtr<Sk8::Net::Transaction_ListContentBlobs> query(mTransaction);

                if (query->GetBlobInfoCount() != 0)
                {
                    StatePrintHelper(this).Print("Getting Play Now Server for Adidas!\n");


                    StateOnlinePlayNow *playNow = GetState<StateOnlinePlayNow>();
                    XCORE_ASSERT(playNow);
                    playNow->DoFindFileServer(Sk8::Net::GetAdidasProtocolVersion(), true);

                    TransitionToSubState(&StateOnlineAdidas::GetAdidasServer, playNow);
                }
                else
                {
                    StatePrintHelper(this).Print("No blobs to get!\n");
                    TransitionToExit();
                }
            }

            break;

        case Event_RequestExit:
            TransitionToExit();

            break;
    }
#line 296
}

/**
  \brief State function while the play-now state looks for the Adidas server: connected without error, the key is
         asked for (GetBlob); otherwise the state ends.
  \param event  The flow event.
*/
// 0x82C78A50
#line 300
void StateOnlineAdidas::GetAdidasServer(EventType event)
{
    switch (event)
    {
        case Event_SubstateExit:
#line 311
            if (!mConnected || mError != 0)
            {

                StatePrintHelper(this).Print("No servers to connect to!\n");
                TransitionToExit();
            }
            else
            {
                TransitionTo(&StateOnlineAdidas::GetBlob);
            }
            break;

        case Event_RequestExit:
#line 332
            TransitionToExit();
            break;
    }
#line 339
}

/**
  \brief State function: asks the Adidas server for a key (Message_AdidasKeyRequest; OnMessage takes the answer)
         and disconnects once a key, an error or a disconnection came.
  \param event  The flow event.
*/
// 0x82C70A88
#line 343
void StateOnlineAdidas::GetBlob(EventType event)
{
    DEBUG_SetOnlineStatus("Asking for Adidas Code..");
    switch (event)
    {
        case Event_Enter:
        {
            Sk8::Net::AutoPtr<Sk8::Net::Message_AdidasKeyRequest> msg;
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().SendMessage(msg, kAdidasServerId, false);
        }
            break;





        case Event_Update:
            if (mBlobsAvailable || mError != 0 || !mConnected)
            {
                TransitionTo(&StateOnlineAdidas::DisconnectFromAdidasServer);
            }
            break;


        case Event_RequestExit:
            TransitionToExit();
            break;
    }
#line 377
}

/**
  \brief State function: leaves the Adidas server's game; once disconnected, a key received is posted as used
         (PostUsedBlob), otherwise the state ends.
  \param event  The flow event.
*/
// 0x82C6B780
#line 381
void StateOnlineAdidas::DisconnectFromAdidasServer(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            DEBUG_SetOnlineStatus("Disconnecting...");
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().PostEvent(Sk8::Net::InputEvent_LeaveGame());
            break;





        case Event_Update:
            if (mError != 0)
            {
                TransitionToExit();
            }
            else if (!mConnected)
            {
                if (mBlobsAvailable && !mAdidasKey.empty())
                {
                    TransitionTo(&StateOnlineAdidas::PostUsedBlob);
                }
                else
                {
                    TransitionToExit();
                }
            }
            break;



        case Event_RequestExit:
            TransitionToExit();
            break;
    }
#line 425
}

/**
  \brief State function: posts a used-key blob (CT_AdidasKeyUsed) holding the key for the offer slot, so the
         player gets the same key again later; ends once it completed or failed.
  \param event  The flow event.
*/
// 0x82C61D68
#line 429
void StateOnlineAdidas::PostUsedBlob(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            DEBUG_SetOnlineStatus("Posting Used Blob...");
            StatePrintHelper(this).Print("Posting Used Blob\n");
            mTransaction = NULL;
            Sk8::Net::Ptr<Sk8::Net::ITransaction> ptr = new ("PostBlob") Sk8::Net::Transaction_PostContentBlob(Sk8::Net::CT_AdidasKeyUsed, mAdidasKey.c_str(), mSlot, 0, 0);
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().StartTransaction(ptr, this);
        }
            break;




        case Event_Update:
            if (mError != 0)
            {
                TransitionToExit();
            }
            else if (mTransaction)
            {
                TransitionToExit();
            }

            break;


        case Event_RequestExit:
            TransitionToExit();

            break;
    }
#line 469
}

/** \brief Leaving the state: hands the key (or its absence) to the Adidas promotion screen, then stops listening to
    the network. */
// 0x82C50238
#line 474
void StateOnlineAdidas::OnLeaveState()
{
    if (mBlobsAvailable)
    {
        BackEndState_AdidasPromotion::CodeAvailableCallback(mAdidasKey.c_str());
    }
    else
    {
        BackEndState_AdidasPromotion::CodeNotAvailableCallback();
    }

    StateOnlineBase::OnLeaveState();
}

/**
  \brief Network events: joining or leaving the Adidas server's game sets mConnected; an error, or a completed
         transaction that failed, sets mError; a completed transaction is kept for the state function.
  \param event  The network event.
*/
// 0x82C502B0
#line 490
void StateOnlineAdidas::OnEvent(const Sk8::Net::OutputEvent &event)
{
    switch (event.mType)
    {
        case Sk8::Net::OE_GameJoined:

            mConnected = true;

            break;

        case Sk8::Net::OE_GameLeft:
            mConnected = false;

            break;


        case Sk8::Net::OE_Error:
            mError = static_cast<const Sk8::Net::OutputEvent_Error &>(event).mCode;

            break;

        case Sk8::Net::OE_OnTransactionCompleted:
            mTransaction = static_cast<const Sk8::Net::OutputEvent_OnTransactionComplete &>(event).mTransaction;
            if (mTransaction->HasError())
            {
                mError = mTransaction->GetErrorCode();
            }
            break;
    }
#line 522
}

/**
  \brief Messages from the Adidas server: its answer to the key request gives the key (mAdidasKey) or the reason
         there is none (mError).
  \param msg    The message.
  \param srcId  The sender; only the Adidas server is expected.
*/
// 0x82C70C38
#line 526
void StateOnlineAdidas::OnMessage(const Sk8::Net::Ptr<Sk8::Net::Message> &msg, __int64 srcId)
{
    if (srcId != kAdidasServerId)
    {
        XCORE_ASSERT(0);
        return;
    }


    mAdidasKey.clear();

    if (msg->GetType() == Sk8::Net::MT_AdidasKeyResult)
    {


        Sk8::Net::CastPtr<Sk8::Net::Message_AdidasKeyResult> adidasResultMsg(msg);
        if (adidasResultMsg->mResult == Sk8::Net::Message_AdidasKeyResult::RR_NoMoreKeys)
        {
            StatePrintHelper(this).Print("No Blobs to get\n");
            mBlobsAvailable = false;
            mError = kAdidasErrorNoMoreKeys;
        }
        else if (adidasResultMsg->mResult == Sk8::Net::Message_AdidasKeyResult::RR_BlobServiceError)
        {
            StatePrintHelper(this).Print("Blob error\n");
            mBlobsAvailable = false;
            mError = kAdidasErrorBlobService;
        }
        else if (adidasResultMsg->mResult == Sk8::Net::Message_AdidasKeyResult::RR_Success)
        {
            StatePrintHelper(this).Print("Got us an Adidas Key: %s\n", adidasResultMsg->mKey.c_str());
            mBlobsAvailable = true;
            mAdidasKey = adidasResultMsg->mKey.c_str();
        }
        else
        {
            StatePrintHelper(this).Print("Unknown result\n");
            mBlobsAvailable = false;
            mError = kAdidasErrorUnknownResult;
        }
    }
#line 571
}

} // namespace Flow
} // namespace Sk8
