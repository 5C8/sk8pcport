// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::FeedbackServiceImpl: the Fesl feedback service ("fdbk": SendFeedback reports players, clubs or blobs with
/// a message, a feedback type and chat log lines) and ChatLog, one chat line of such a report.

#include "fesl/feedbackservice.h"
#include "fesl/transaction.h"
#include "fesl/transactionkind.h"
#include "fesl/transactor.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/serviceimpl.h"
#include "fesl/internal/util.h"

#include <stdio.h>
#include <string.h>

namespace Fesl {

// The service's name in its transaction kinds.
const char *FEEDBACK_SERVICE_NAME = "fdbk";

// The service's transactions; FeedbackServiceImpl::Init names them (only SendFeedback: the binary never initializes
// GetReputationScore).






TransactionKind FEEDBACK_TXN_SEND_FEEDBACK;
TransactionKind FEEDBACK_TXN_GET_REPUTATION_SCORE;

// The service's transaction kinds, NULL-terminated (GetTransactionKind looks a TXN name up in them).
const TransactionKind *gFeslFeedbackServiceTxnKinds[3] =
{
    &FEEDBACK_TXN_SEND_FEEDBACK,
    &FEEDBACK_TXN_GET_REPUTATION_SCORE
};



/// Implementation of the feedback service: SendFeedback writes the target ids or names, the originator, the
/// message, the feedback type, the chat log lines and the extra detail into the transaction.
class FeedbackServiceImpl : private FeedbackService, private ServiceImpl
{
    friend Service *CreateFeedbackService(ServiceHubImpl *shi);
    static bool mInitialized;
    void UsersRequest(Transaction *ft, __int64 *userIds, int numUsers);


    /**
      \brief Creates the service and initializes its transaction kinds.
      \param shi  The service hub the service belongs to.
    */
    // 0x83260FE8
    FeedbackServiceImpl(ServiceHubImpl *shi) : ServiceImpl(shi)
    {
        Init();
    }

    void Init()  // 0x83261058
    {
        if (!mInitialized)
        {
            FEEDBACK_TXN_SEND_FEEDBACK.Init(FEEDBACK_SERVICE_NAME, "SendFeedback");
            mInitialized = true;
        }
    }


    void InitTxn(Transaction *ft, const char *txnType)  // 0x83261158
    {
        ft->Clear();
        ft->SetKind('fdbk');
        ft->AddString("TXN", txnType);
    }








    /**
      \brief Adds the target ids as targetIds.N and their count as targetIds.[].
      \param ft          The transaction.
      \param targets     The ids of the players, clubs or blobs reported.
      \param numTargets  How many there are.
    */
    // 0x832611B0
    void TargetRequest(Transaction *ft, __int64 *targets, int numTargets)
    {
        for (int i = 0; i < numTargets; ++i)
        {
            char name[32];

            sprintf(name, "targetIds.%d", i);
            ft->AddInt(name, (int)targets[i]); // the 64-bit id goes out truncated to an int, as in the binary
        }
        ft->AddInt("targetIds.[]", numTargets);
    }

    void TargetRequest(Transaction *ft, const char *targets[], int numTargets)  // 0x832614D8
    {
        for (int i = 0; i < numTargets; ++i)
        {
            char name[64];

            sprintf(name, "targetNames.%d", i);
            ft->AddString(name, targets[i]);
        }
        ft->AddInt("targetNames.[]", numTargets);
    }

    void ChatLogRequest(Transaction *ft, ChatLog *chatLines, int numChatLines)  // 0x83261338
    {
        for (int i = 0; i < numChatLines; ++i)
        {
            char name[32];

            sprintf(name, "chatLog.%d.userId", i);
            ft->AddInt64(name, chatLines[i].GetUserId());
            sprintf(name, "chatLog.%d.chat", i);
            ft->AddString(name, chatLines[i].GetChatText());
        }
        ft->AddInt("chatLog.[]", numChatLines);
    }



    // 0x83261280
    void FeedbackRequestCommon(Transaction *ft, TargetType targetType, __int64 originatorUserId, const char *message, FeedbackType feedbackType, ChatLog *chatLines, int numChatLines, const char *extraFeedbackDetail)
    {
        ft->AddInt("targetType", targetType);
        ft->AddInt64("originatorUserId", originatorUserId);
        ft->AddString("message", message);
        ft->AddInt("feedbackType", feedbackType);
        ChatLogRequest(ft, chatLines, numChatLines);
        ft->AddString("extraFeedbackDetail", extraFeedbackDetail);
    }


    // 0x832610C0
    virtual void SendFeedback(Transaction *ft, TargetType targetType, __int64 *targets, int numTargets, __int64 originatorUserId, const char *message, FeedbackType feedbackType, ChatLog *chatLines, int numChatLines, const char *extraFeedbackDetail)
    {
        InitTxn(ft, FEEDBACK_TXN_SEND_FEEDBACK.GetTransactionName());
        TargetRequest(ft, targets, numTargets);

        FeedbackRequestCommon(ft, targetType, originatorUserId, message, feedbackType, chatLines, numChatLines, extraFeedbackDetail);
    }


    // 0x83261440
    virtual void SendFeedback(Transaction *ft, TargetType targetType, const char *targets[], int numTargets, __int64 originatorUserId, const char *message, FeedbackType feedbackType, ChatLog *chatLines, int numChatLines, const char *extraFeedbackDetail)
    {
        InitTxn(ft, FEEDBACK_TXN_SEND_FEEDBACK.GetTransactionName());
        TargetRequest(ft, targets, numTargets);

        FeedbackRequestCommon(ft, targetType, originatorUserId, message, feedbackType, chatLines, numChatLines, extraFeedbackDetail);
    }

    virtual Transactor *GetTransactor()  // 0x832615A0
    {
        return GetServiceHubImpl()->GetFeslConnTransactor();
    }

    virtual const TransactionKind *GetTransactionKind(const Transaction *ft)  // 0x832615E8
    {
        char txnName[32];

        if (!ft->GetString("TXN", txnName, sizeof(txnName)))
        {
            return NULL;
        }

        for (const TransactionKind *const *ftkpp = gFeslFeedbackServiceTxnKinds; *ftkpp != NULL; ++ftkpp)
        {
            const char *curName = (*ftkpp)->GetTransactionName();
            if (strcmp(curName, txnName) == 0)
            {
                return *ftkpp;
            }
        }
        return NULL;
    }
};

bool FeedbackServiceImpl::mInitialized;  // Whether the transaction kinds are initialized (Init, once for all instances).
/**
  \brief Creates the feedback service of a service hub.
  \param shi  The service hub.
  \return     The new service (NULL when out of memory).
*/
// 0x8322CCF8
Service *CreateFeedbackService(ServiceHubImpl *shi)
{
    return static_cast<FeedbackService *>(new FeedbackServiceImpl(shi));
}

// 0x8322CD68
FeedbackService::~FeedbackService()
{
}


// 0x8322CDA0
ChatLog::ChatLog()
{
    mUserId = 0;
    mChat[0] = '\0';

    // The text is set with SetChatText.
}
void ChatLog::SetUserId(__int64 userId)  // 0x8322CDE8
{
    mUserId = userId;
}

__int64 ChatLog::GetUserId() const  // 0x8322CE18
{
    return mUserId;
}

void ChatLog::SetChatText(const char *text)  // 0x8322CE48
{
    Utilities::StringCopy(mChat, sizeof(mChat), text);
}

const char *ChatLog::GetChatText() const  // 0x8322CE80
{
    return mChat;
}

} // namespace Fesl
