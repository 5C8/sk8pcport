// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ProfanityFilterService, the Plasma profanity filter service interface, and the string list interface
/// of its requests and results.

#ifndef FESL_PROFANITYFILTERSERVICE_H
#define FESL_PROFANITYFILTERSERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "service.h"

namespace Fesl {

class ServiceHubImpl;
class Transaction;
class TransactionKind;

/// The strings of a profanity filter transaction (sic "Trasaction"): their count, the length of each and a copy
/// of each; implemented by ProfanityFilterFilterProfanityResult and CheckProfanityRequest.
class GenericProfanityFilterTrasactionInterface
{
public:
    // 0x8326BD28
    virtual ~GenericProfanityFilterTrasactionInterface()
    {
    }

    virtual int GetCount() = 0;

    virtual int GetStringLength(int index) const = 0;

    virtual bool GetString(int index, char *buf, unsigned int bufSize) const = 0;
};

/// Reader of the CheckProfanity response (4 bytes): whether it was for real-time chat, the number of strings and
/// whether each one was filtered.
class ProfanityFilterCheckProfanityResult
{
protected:
    Transaction *mTransaction;

public:
    ProfanityFilterCheckProfanityResult(Transaction *ft);

    bool IsRealTimeChat();

    int GetCount();

    bool IsFiltered(int index);
};

/// Reader of the FilterProfanity response (8 bytes): real-time chat flag, substitution character, and per string the
/// filtered flag, length and filtered text.
class ProfanityFilterFilterProfanityResult : public GenericProfanityFilterTrasactionInterface
{
protected:
    Transaction *mTransaction;

public:
    ProfanityFilterFilterProfanityResult(Transaction *ft);

    bool IsRealTimeChat();

    void GetSubChar(char *subChar, unsigned int bufSize) const;

    virtual int GetCount();

    bool IsFiltered(int index);

    virtual int GetStringLength(int index) const;

    virtual bool GetString(int index, char *buf, unsigned int bufSize) const;
};

/// Interface of the Plasma profanity filter service (implemented by ProfanityFilterServiceImpl): filters or
/// checks a list of strings of a category, for real-time chat or not.
class ProfanityFilterService : public Service
{
public:
    virtual ~ProfanityFilterService();

    virtual void FilterProfanity(Transaction *ft, const char *category, const char *strings[], unsigned int numStrings, bool realtimeChat, const char *subChar) = 0;

    virtual void CheckProfanity(Transaction *ft, const char *category, const char *strings[], unsigned int numStrings, bool realtimeChat) = 0;
};

Service *CreateProfanityFilterService(ServiceHubImpl *shi);

// The service's two transactions (defined in profanityfilterservice.cpp; the Xbox 360 profanity filter interceptor
// recognizes them by name).
extern TransactionKind PROFANITY_FILTER_TXN_FILTER_PROFANITY;
extern TransactionKind PROFANITY_FILTER_TXN_CHECK_PROFANITY;

} // namespace Fesl

#endif // FESL_PROFANITYFILTERSERVICE_H
