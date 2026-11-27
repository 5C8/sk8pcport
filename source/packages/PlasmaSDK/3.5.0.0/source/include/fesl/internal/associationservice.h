// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AssociationService, the Plasma association service interface, the association requests and the readers of
/// its results and update notifications.

#ifndef FESL_INTERNAL_ASSOCIATIONSERVICE_H
#define FESL_INTERNAL_ASSOCIATIONSERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/domainpartition.h"
#include "fesl/owner.h"
#include "fesl/service.h"

namespace Fesl {

class AssociationRequest;
class ServiceHubImpl;
class Transaction;

/// Interface of the Plasma association service (implemented by AssociationServiceImpl): adds, deletes and gets the
/// associations of a type (e.g. a friends list) between owners, within a domain partition.
class AssociationService : public Service
{
public:
    // 0x83259AF8
    virtual ~AssociationService()
    {
    }

    virtual void AddAssociations(Transaction *ft, const char *associationType, AssociationRequest *requests, unsigned int numRequests, const DomainPartition *domainPartition) = 0;

    virtual void DeleteAssociations(Transaction *ft, const char *associationType, AssociationRequest *requests, unsigned int numRequests, const DomainPartition *domainPartition) = 0;

    virtual void GetAssociations(Transaction *ft, const char *associationType, const Owner *owner, const DomainPartition *domainPartition) = 0;

    virtual unsigned int GetAddAssociationsTxnBufferSize(unsigned int numRequests) const = 0;

    virtual unsigned int GetDeleteAssociationsTxnBufferSize(unsigned int numRequests) const = 0;

    virtual unsigned int GetGetAssociationsTxnBufferSize() const = 0;
};

Service *CreateAssociationService(ServiceHubImpl *shi);

// The kinds of the association transactions (defined in associationservice.cpp).
extern TransactionKind ASSOCIATION_TXN_ADD_ASSOCIATIONS;
extern TransactionKind ASSOCIATION_TXN_DELETE_ASSOCIATIONS;
extern TransactionKind ASSOCIATION_TXN_GET_ASSOCIATIONS;
extern TransactionKind ASSOCIATION_TXN_NOTIFY_ASSOCIATION_UPDATE;

/// Size of the buffer of a GetAssociations transaction (AssociationManagerImpl::LoadList keeps it on the stack;
/// AssociationServiceImpl::Init checks that GetGetAssociationsTxnBufferSize does not exceed it).
#define ASSOCIATION_TXN_GET_ASSOCIATIONS_SIZE 466

/// An owner (Owner: id and type) with the name and XUID that the association results report for it.
class AssociationOwnerInfo : public Owner
{
    unsigned __int64 mXuid;
    char mName[33];

public:
    AssociationOwnerInfo(const Owner *owner, const char *name, unsigned __int64 xuid);

    AssociationOwnerInfo();

    // 0x83258D60
    virtual ~AssociationOwnerInfo()
    {
    }

    // 0x83293FA0
    const char *GetName() const
    {
        return mName;
    }

    void SetName(const char *name);

    // 0x83293FD0
    const unsigned __int64 GetXuid() const
    {
        return mXuid;
    }

    // 0x83258F98
    void SetXuid(unsigned __int64 xuid)
    {
        mXuid = xuid;
    }
};

/// One association to add or delete: the owner, the member and whether the association goes both ways.
class AssociationRequest
{
protected:
    Owner mOwner;
    Owner mMember;
    bool mMutualOperation;

public:
    // 0x83294B68
    AssociationRequest(const Owner *owner, const Owner *member, bool mutualOperation)
    {
        Initialize(owner, member, mutualOperation);
    }

    AssociationRequest();

    // 0x83294CD0
    ~AssociationRequest()
    {
    }

    // 0x83294BC8
    void Initialize(const Owner *owner, const Owner *member, bool mutualOperation)
    {
        mOwner = *owner;
        mMember = *member;
        mMutualOperation = mutualOperation;
    }

    // 0x83259908
    const Owner *GetOwner() const
    {
        return &mOwner;
    }

    // 0x83259938
    const Owner *GetMember() const
    {
        return &mMember;
    }

    void SetOwner(const Owner *owner);

    void SetMember(const Owner *member);

    // 0x83259968
    bool IsMutualOperation() const
    {
        return mMutualOperation;
    }
};

/// The outcome of one AssociationRequest: the owner and member as the server reports them, the error code and
/// whether the association was mutual.
class AssociationRequestOutcome
{
protected:
    AssociationOwnerInfo mOwnerInfo;
    AssociationOwnerInfo mMemberInfo;
    int mErrorCode;
    bool mMutualOperation;

public:
    // 0x83258DE0
    AssociationRequestOutcome(const AssociationOwnerInfo *ownerInfo, const AssociationOwnerInfo *memberInfo, bool mutualOperation, int errorCode)
    : mOwnerInfo(*ownerInfo),
      mMemberInfo(*memberInfo),
      mErrorCode(errorCode),
      mMutualOperation(mutualOperation)
    {
    }

    // 0x83259018
    ~AssociationRequestOutcome()
    {
    }

    // 0x83294188
    const AssociationOwnerInfo *GetOwnerInfo() const
    {
        return &mOwnerInfo;
    }

    // 0x832941B8
    const AssociationOwnerInfo *GetMemberInfo() const
    {
        return &mMemberInfo;
    }

    bool IsMutualOperation() const;

    // 0x832941E8
    int GetErrorCode() const
    {
        return mErrorCode;
    }
};

/// Reader of an AddAssociations or DeleteAssociations result: the domain partition, the association type ("type")
/// and the outcome of each request ("result.[]": owner, member, outcome, mutual).
class AssociationBaseResult
{
protected:
    AssociationRequestOutcome *mAssociationRequestOutcomes;
    unsigned int mNumAssociationRequestOutcomes;
    DomainPartition mDomainPartition;
    char mAssociationType[65];
    bool mIsInError;

public:
    AssociationBaseResult(const Transaction *ft);

    ~AssociationBaseResult();

    // 0x83294A78
    const DomainPartition *GetDomainPartition() const
    {
        return &mDomainPartition;
    }

    // 0x83294AA8
    const char *GetAssociationType() const
    {
        return mAssociationType;
    }

    // 0x83294218
    unsigned int GetCount() const
    {
        return mNumAssociationRequestOutcomes;
    }

    // 0x83294248
    const AssociationRequestOutcome *GetByIndex(unsigned int index) const
    {
        return &mAssociationRequestOutcomes[index];
    }

    bool IsInError() const;
};

/// Reader of a GetAssociations result: the owner ("owner."), its members ("members.[]"), the largest list size
/// ("maxListSize"), the domain partition and the association type.
class AssociationGetAssociationsResult
{
protected:
    AssociationOwnerInfo *mMembers;
    unsigned int mNumMembers;
    int mMaxListSize;
    AssociationOwnerInfo mOwnerInfo;
    DomainPartition mDomainPartition;
    char mAssociationType[65];

public:
    AssociationGetAssociationsResult(const Transaction *ft);

    ~AssociationGetAssociationsResult();

    const DomainPartition *GetDomainPartition() const;

    const char *GetAssociationType() const;

    const AssociationOwnerInfo *GetOwnerInfo() const;

    // 0x83294000
    unsigned int GetCount() const
    {
        return mNumMembers;
    }

    // 0x83294030
    const AssociationOwnerInfo *GetByIndex(unsigned int index) const
    {
        return &mMembers[index];
    }

    // 0x83294070
    int GetMaxListSize() const
    {
        return mMaxListSize;
    }
};

/// Reader of an association update notification: whether an association was added or deleted ("operation": "add",
/// "del"), its owner and member, domain partition, type and whether it was mutual.
class AssociationNotifyAssociationUpdateResult
{
public:
    enum UpdateOperation
    {
        OPERATION_ADDED = 0,
        OPERATION_DELETED = 1,
    };

protected:
    AssociationNotifyAssociationUpdateResult::UpdateOperation mOperation;
    AssociationOwnerInfo mOwnerInfo;
    AssociationOwnerInfo mMemberInfo;
    DomainPartition mDomainPartition;
    char mAssociationType[65];
    bool mMutualOperation;

public:
    AssociationNotifyAssociationUpdateResult(const Transaction *ft);

    // 0x83294CF0
    ~AssociationNotifyAssociationUpdateResult()
    {
    }

    // 0x83294D28
    const DomainPartition *GetDomainPartition() const
    {
        return &mDomainPartition;
    }

    // 0x83294D58
    const char *GetAssociationType() const
    {
        return mAssociationType;
    }

    const AssociationOwnerInfo *GetOwnerInfo() const;

    // 0x83294668
    const AssociationOwnerInfo *GetMemberInfo() const
    {
        return &mMemberInfo;
    }

    // 0x83294D88
    AssociationNotifyAssociationUpdateResult::UpdateOperation GetOperation() const
    {
        return mOperation;
    }

    bool IsMutualOperation() const;
};

} // namespace Fesl

#endif // FESL_INTERNAL_ASSOCIATIONSERVICE_H
