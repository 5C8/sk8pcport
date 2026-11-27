// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AssociationServiceImpl: the Fesl association service ("asso": add, delete and get the members
/// association list such as friends or blocked users) and the readers of its responses.

#include "fesl/debug.h"
#include "fesl/domainpartition.h"
#include "fesl/transaction.h"
#include "fesl/transactionkind.h"
#include "fesl/transactor.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/associationservice.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/serviceimpl.h"
#include "fesl/internal/util.h"

#include <stdio.h>
#include <string.h>

namespace Fesl {
const char *ASSOCIATION_SERVICE_NAME = "asso";  // the service's name in its transaction kinds
TransactionKind ASSOCIATION_TXN_ADD_ASSOCIATIONS;   // the service's transactions; AssociationServiceImpl::Init names them
TransactionKind ASSOCIATION_TXN_DELETE_ASSOCIATIONS;
TransactionKind ASSOCIATION_TXN_GET_ASSOCIATIONS;
TransactionKind ASSOCIATION_TXN_NOTIFY_ASSOCIATION_UPDATE;
} // namespace Fesl

// The service's transaction kinds, NULL-terminated (GetTransactionKind looks a TXN name up in them).
static const Fesl::TransactionKind *gAssociationServiceTxnKinds[5] = { &Fesl::ASSOCIATION_TXN_ADD_ASSOCIATIONS,
    &Fesl::ASSOCIATION_TXN_DELETE_ASSOCIATIONS, &Fesl::ASSOCIATION_TXN_GET_ASSOCIATIONS, &Fesl::ASSOCIATION_TXN_NOTIFY_ASSOCIATION_UPDATE };
namespace Fesl {
// Association list types (friends and the three block lists; .data puts them after the transaction kinds).
const char *ASSOCIATION_TYPE_FRIENDS = "IMBuddy";
const char *ASSOCIATION_TYPE_BLOCK_INVITE = "IMBlock_invite";
const char *ASSOCIATION_TYPE_BLOCK_TEXT = "IMBlock_text";
const char *ASSOCIATION_TYPE_BLOCK_VOICE = "IMBlock_voice";

/// Implementation of AssociationService (12 bytes). Each operation fills a Transaction: InitTxn clears it and sets its
/// kind and TXN name, EncodeOwner, EncodeAssociationRequests and EncodeAssociationType write the request fields; the
/// Get...TxnBufferSize functions size its buffer from the number of requests.
class AssociationServiceImpl : public AssociationService, public ServiceImpl
{
protected:
    static bool sInitialized;   // whether the transaction kinds are named (Init, once for all instances)


public:
    /// Creates the service and initializes its transaction kinds.
    // 0x83259050
    AssociationServiceImpl(ServiceHubImpl *shi) : ServiceImpl(shi)
    {
        Init();
    }
    /// Names the service's transaction kinds (once) and checks that a GetAssociations transaction fits its buffer.
    // 0x832590C0
    void Init()
    {
        if (!sInitialized)
        {
            ASSOCIATION_TXN_ADD_ASSOCIATIONS.Init(ASSOCIATION_SERVICE_NAME, "AddAssociations");
            ASSOCIATION_TXN_DELETE_ASSOCIATIONS.Init(ASSOCIATION_SERVICE_NAME, "DeleteAssociations");
            ASSOCIATION_TXN_GET_ASSOCIATIONS.Init(ASSOCIATION_SERVICE_NAME, "GetAssociations");
            ASSOCIATION_TXN_NOTIFY_ASSOCIATION_UPDATE.Init(ASSOCIATION_SERVICE_NAME, "NotifyAssociationUpdate");
            sInitialized = true;
        }

        // Users size the GetAssociations buffer with the constant, so it must stay large enough.
        FESL_VERIFY(ASSOCIATION_TXN_GET_ASSOCIATIONS_SIZE >= GetGetAssociationsTxnBufferSize() && "Warning: Someone probably updated the GetAssociations txn w/o updating the txn size constant!");
    }
    // 0x83259208
    virtual Transactor *GetTransactor()
    {
        return GetServiceHubImpl()->GetFeslConnTransactor();
    }
    // 0x83259250
    virtual const TransactionKind *GetTransactionKind(const Transaction *ft)
    {
        char txnName[32];

        if (!ft->GetString("TXN", txnName, sizeof(txnName)))
        {
            return NULL;
        }
        for (const TransactionKind *const *ftkpp = gAssociationServiceTxnKinds; *ftkpp != NULL; ++ftkpp)
        {
            const char *curName = (*ftkpp)->GetTransactionName();
            if (strcmp(curName, txnName) == 0)
            {
                return *ftkpp;
            }
        }
        return NULL;
    }
    // 0x83259340
    virtual void AddAssociations(Transaction *ft, const char *associationType, AssociationRequest requests[], unsigned int numRequests, const DomainPartition *domainPartition)
    {
        InitTxn(ft, ASSOCIATION_TXN_ADD_ASSOCIATIONS.GetTransactionName());
        DomainPartition::EncodeDomainPartitionToTxn(ft, domainPartition);
        EncodeAssociationType(ft, associationType);
        EncodeAssociationRequests(ft, "addRequests", requests, numRequests);
    }
    // 0x832593C8
    virtual void DeleteAssociations(Transaction *ft, const char *associationType, AssociationRequest requests[], unsigned int numRequests, const DomainPartition *domainPartition)
    {
        InitTxn(ft, ASSOCIATION_TXN_DELETE_ASSOCIATIONS.GetTransactionName());
        DomainPartition::EncodeDomainPartitionToTxn(ft, domainPartition);
        EncodeAssociationType(ft, associationType);
        EncodeAssociationRequests(ft, "deleteRequests", requests, numRequests);
    }
    // 0x83259450
    virtual void GetAssociations(Transaction *ft, const char *associationType, const Owner *owner, const DomainPartition *domainPartition)
    {
        InitTxn(ft, ASSOCIATION_TXN_GET_ASSOCIATIONS.GetTransactionName());
        DomainPartition::EncodeDomainPartitionToTxn(ft, domainPartition);
        EncodeAssociationType(ft, associationType);
        EncodeOwner(ft, "owner.", owner);
    }
    // 0x832594D0
    virtual unsigned int GetAddAssociationsTxnBufferSize(unsigned int numRequests) const
    {
        return DomainPartition::GetEncodedDomainPartitionSize() + 128 + GetEncodedAssociationTypeSize() + GetEncodedAssociationRequestsSize(sizeof("addRequests"), numRequests);
    }
    // 0x83259558
    virtual unsigned int GetDeleteAssociationsTxnBufferSize(unsigned int numRequests) const
    {
        return DomainPartition::GetEncodedDomainPartitionSize() + 128 + GetEncodedAssociationTypeSize() + GetEncodedAssociationRequestsSize(sizeof("deleteRequests"), numRequests);
    }
    // 0x832595B8
    virtual unsigned int GetGetAssociationsTxnBufferSize() const
    {
        return DomainPartition::GetEncodedDomainPartitionSize() + 128 + GetEncodedAssociationTypeSize() + GetEncodedOwnerSize(sizeof("owner.") - 1);
    }


protected:
    /// Starts a transaction of this service: cleared, kind 'asso', its name in the "TXN" field.
    // 0x83259610
    void InitTxn(Transaction *ft, const char *txnName)
    {
        ft->Clear();
        ft->SetKind('asso');
        ft->AddString("TXN", txnName);
    }
    // 0x83259668
    unsigned int GetEncodedOwnerSize(unsigned int prefixLen) const
    {
        return 2 * prefixLen + 45;
    }
    /// Writes an owner's id and type as <prefix>id and <prefix>type.
    // 0x832596A0
    void EncodeOwner(Transaction *ft, const char *prefix, const Owner *owner)
    {
        char tagName[128];

        sprintf(tagName, "%sid", prefix);
        ft->AddInt64(tagName, owner->GetId());
        sprintf(tagName, "%stype", prefix);
        ft->AddInt(tagName, owner->GetType());
    }
    // 0x83259750
    unsigned int GetEncodedAssociationRequestsSize(unsigned int tagNameLen, unsigned int numRequests) const
    {
        return 2 * GetEncodedOwnerSize(tagNameLen + 24) * numRequests;
    }
    /// Writes the requests as the list <tagName>: each one's owner, member and mutual flag.
    // 0x832597A0
    void EncodeAssociationRequests(Transaction *ft, const char *tagName, AssociationRequest requests[], unsigned int numRequests)
    {
        char buffer[128];
        sprintf(buffer, "%s.[]", tagName);
        ft->AddInt(buffer, numRequests);

        for (unsigned int i = 0; i < numRequests; ++i)
        {
            sprintf(buffer, "%s.%d.owner.", tagName, i);
            EncodeOwner(ft, buffer, requests[i].GetOwner());

            sprintf(buffer, "%s.%d.member.", tagName, i);
            EncodeOwner(ft, buffer, requests[i].GetMember());

            sprintf(buffer, "%s.%d.mutual", tagName, i);
            ft->AddBool(buffer, requests[i].IsMutualOperation());
        }
    }
    // 0x83259998
    unsigned int GetEncodedAssociationTypeSize() const
    {
        return 73;
    }
    /// Writes the association type ("type").
    // 0x832599C8
    void EncodeAssociationType(Transaction *ft, const char *associationType)
    {
        ft->AddString("type", associationType);
    }
};

bool AssociationServiceImpl::sInitialized;









/// Reads an owner of a response (<prefix>id, type, name and xuid) into ownerInfo.
// 0x8321F2D8
static void DecodeAssociationOwnerInfo(AssociationOwnerInfo *ownerInfo, const char *prefix, const Transaction *ft)
{
    char tagName[128];

    sprintf(tagName, "%sid", prefix);
    __int64 id = ft->GetInt64(tagName, 0);

    sprintf(tagName, "%stype", prefix);
    int ownerType = ft->GetInt(tagName, 0);

    sprintf(tagName, "%sname", prefix);
    char screenName[33] = "";
    ft->GetString(tagName, screenName, sizeof(screenName));

    sprintf(tagName, "%sxuid", prefix);

    unsigned __int64 xuid = ft->GetInt64(tagName, 0);

    ownerInfo->SetId(id);
    ownerInfo->SetType(ownerType);
    ownerInfo->SetName(screenName);
    ownerInfo->SetXuid(xuid);
}
// 0x8321F028
AssociationBaseResult::AssociationBaseResult(const Transaction *ft)
    : mAssociationRequestOutcomes(NULL), mNumAssociationRequestOutcomes(0), mDomainPartition(""), mIsInError(false)
{
    AllocNamePusher tempMemPusher("AssociationBaseResult");
    mAssociationType[0] = 0;

    char tagName[128];

    ft->GetString("type", mAssociationType, sizeof(mAssociationType));
    DomainPartition::DecodeDomainPartititonFromTxn(&mDomainPartition, ft);


    mNumAssociationRequestOutcomes = ft->GetInt("result.[]", 0);


    if (mNumAssociationRequestOutcomes > 0)
    {

        unsigned int arraySize = mNumAssociationRequestOutcomes * sizeof(AssociationRequestOutcome);
        mAssociationRequestOutcomes = (AssociationRequestOutcome *)AllocatorImpl::InternalInstance()->Alloc(arraySize, ALLOCATION_TYPE_DEFAULT);

        // One owner and member decoded per request, then copied into the outcome.
        AssociationOwnerInfo owner, member;
        int errorCode;
        bool mutual;

        for (unsigned int i = 0; i < mNumAssociationRequestOutcomes; ++i)
        {

            sprintf(tagName, "result.%d.owner.", i);
            DecodeAssociationOwnerInfo(&owner, tagName, ft);


            sprintf(tagName, "result.%d.member.", i);
            DecodeAssociationOwnerInfo(&member, tagName, ft);


            sprintf(tagName, "result.%d.outcome", i);
            errorCode = ft->GetInt(tagName, 0);


            sprintf(tagName, "result.%d.mutual", i);
            mutual = ft->GetBool(tagName, false);

            if (errorCode != 0)
                mIsInError = true;


            new (&mAssociationRequestOutcomes[i]) AssociationRequestOutcome(&owner, &member, mutual, errorCode);
        }
    }

}
// 0x8321F430
AssociationBaseResult::~AssociationBaseResult()
{
    if (mAssociationRequestOutcomes != NULL)
    {

        for (unsigned int i = 0; i < mNumAssociationRequestOutcomes; ++i)
            mAssociationRequestOutcomes[i].~AssociationRequestOutcome();


        AllocatorImpl::InternalInstance()->Free(mAssociationRequestOutcomes, ALLOCATION_TYPE_DEFAULT);
    }
}

/// Reads the response of a GetAssociations transaction: the association type, the domain partition, the owner of
/// the list, its maximum size and its members.
// 0x8321F4E8
AssociationGetAssociationsResult::AssociationGetAssociationsResult(const Transaction *ft)
    : mMembers(NULL), mNumMembers(0), mDomainPartition("")
{
    AllocNamePusher tempMemPusher("AssociationGetAssociationsResult");

    char tagName[128];


    ft->GetString("type", mAssociationType, sizeof(mAssociationType));
    DomainPartition::DecodeDomainPartititonFromTxn(&mDomainPartition, ft);
    DecodeAssociationOwnerInfo(&mOwnerInfo, "owner.", ft);


    mMaxListSize = ft->GetInt("maxListSize", -1);


    mNumMembers = ft->GetInt("members.[]", 0);


    if (mNumMembers > 0)
    {

        unsigned int arraySize = mNumMembers * sizeof(AssociationOwnerInfo);
        mMembers = (AssociationOwnerInfo *)AllocatorImpl::InternalInstance()->Alloc(arraySize, ALLOCATION_TYPE_DEFAULT);


        AssociationOwnerInfo member;
        for (unsigned int i = 0; i < mNumMembers; ++i)
        {

            sprintf(tagName, "members.%d.", i);
            DecodeAssociationOwnerInfo(&member, tagName, ft);


            new (&mMembers[i]) AssociationOwnerInfo(member);
        }
    }
}
// 0x8321F718
AssociationGetAssociationsResult::~AssociationGetAssociationsResult()
{
    if (mMembers != NULL)
    {

        for (unsigned int i = 0; i < mNumMembers; ++i)
            mMembers[i].~AssociationOwnerInfo();


        AllocatorImpl::InternalInstance()->Free(mMembers, ALLOCATION_TYPE_DEFAULT);
    }
}

/// Creates the association service of a service hub.
// 0x8321F7F8
Service *CreateAssociationService(ServiceHubImpl *shi)
{
    return static_cast<AssociationService *>(new AssociationServiceImpl(shi));
}
// 0x8321F868
AssociationNotifyAssociationUpdateResult::AssociationNotifyAssociationUpdateResult(const Transaction *ft) : mDomainPartition("")
{
    mAssociationType[0] = 0;


    ft->GetString("type", mAssociationType, sizeof(mAssociationType));
    DomainPartition::DecodeDomainPartititonFromTxn(&mDomainPartition, ft);
    DecodeAssociationOwnerInfo(&mOwnerInfo, "owner.", ft);
    DecodeAssociationOwnerInfo(&mMemberInfo, "member.", ft);


    mMutualOperation = ft->GetBool("mutual", false);

    // The operation is "add" or "del".
    char operation[8] = "";
    ft->GetString("operation", operation, sizeof(operation));
    if (strcmp("add", operation) == 0)
    {
        mOperation = OPERATION_ADDED;
    }
    else
    {
        if (strcmp("del", operation) == 0)
        {
            mOperation = OPERATION_DELETED;
        }
        else
        {
            FESL_VERIFY(false && "AssociationService Protocol Error: expected operation to be either 'add' or 'del'...");
        }
    }
}
// 0x8321FA88
AssociationOwnerInfo::AssociationOwnerInfo()
{
    mXuid = 0;
    mName[0] = 0;
}

// 0x8321FAE8
AssociationOwnerInfo::AssociationOwnerInfo(const Owner *owner, const char *name, unsigned __int64 xuid) : Owner(owner->GetId(), owner->GetType())
{
    mXuid = xuid;
    SetName(name);
}
// 0x8321FB78
void AssociationOwnerInfo::SetName(const char *name)
{
    Utilities::StringCopy(mName, sizeof(mName), name);
}

} // namespace Fesl
