// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::FeedbackService: interface of the FESL feedback service.

#ifndef FESL_FEEDBACKSERVICE_H
#define FESL_FEEDBACKSERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "service.h"

namespace Fesl {

class ChatLog;
class ServiceHubImpl;
class Transaction;

/// Kinds of player feedback (complaints) the feedback service reports.
enum FeedbackType
{
    FEEDBACK_TYPE_HARASSMENT = 11,
    FEEDBACK_TYPE_SCREAMING = 12,
    FEEDBACK_TYPE_LEWDNESS = 13,
    FEEDBACK_TYPE_BAD_NAME = 14,
    FEEDBACK_TYPE_CHEATING = 21,
    FEEDBACK_TYPE_GOOD_SESSION = 50,
    FEEDBACK_TYPE_GOOD_ATTITUDE = 60,
};

/// Target of a feedback report.
enum TargetType
{
    FEEDBACK_TARGET_PLAYER = 1,
    FEEDBACK_TARGET_CLUB = 2,
    FEEDBACK_TARGET_BLOB = 3,
};

/// One chat line (user id and up to 512 characters of text) attached to a feedback report.
class ChatLog
{
    __int64 mUserId;
    char mChat[512];

public:
    ChatLog();

    void SetUserId(__int64 userId);

    __int64 GetUserId() const;

    void SetChatText(const char *text);

    const char *GetChatText() const;
};

/// Interface of the FESL feedback service: reports feedback about users (given by name or by user id)
/// together with a message, the feedback type and optionally their chat log lines.
class FeedbackService : public Service
{
public:
    virtual ~FeedbackService();

    virtual void SendFeedback(Transaction *ft, TargetType targetType, __int64 *targets, int numTargets, __int64 originatorUserId, const char *message, FeedbackType feedbackType, ChatLog *chatLines, int numChatLines, const char *extraFeedbackDetail) = 0;

    virtual void SendFeedback(Transaction *ft, TargetType targetType, const char **targets, int numTargets, __int64 originatorUserId, const char *message, FeedbackType feedbackType, ChatLog *chatLines, int numChatLines, const char *extraFeedbackDetail) = 0;
};

/// Creates the feedback service implementation for a service hub.
Service *CreateFeedbackService(ServiceHubImpl *shi);

} // namespace Fesl

#endif // FESL_FEEDBACKSERVICE_H
