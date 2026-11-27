// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::SubscriptionServiceImpl: the Fesl subscription service ("subs": pricing selections and options, entitlements,
/// coupons, paying status) and the readers of its responses (SubscriptionGet*Result, ...).

#include "fesl/subscriptionservice.h"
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
const char *SUBSCRIPTION_SERVICE_NAME = "subs";

// The service's transactions (named when they are constructed; this file's own).






static TransactionKind SUBSCRIPTION_TXN_GET_PRICING_SELECTIONS_BY_CODE(SUBSCRIPTION_SERVICE_NAME, "GetPricingSelectionsByCode");
static TransactionKind SUBSCRIPTION_TXN_GET_PRICING_SELECTIONS_BY_BUNDLE(SUBSCRIPTION_SERVICE_NAME, "GetPricingSelectionsByBundle");
static TransactionKind SUBSCRIPTION_TXN_GET_PRICING_SELECTION(SUBSCRIPTION_SERVICE_NAME, "GetPricingSelection");
static TransactionKind SUBSCRIPTION_TXN_APPLY_PRICING_SELECTION(SUBSCRIPTION_SERVICE_NAME, "ApplyPricingSelection");
static TransactionKind SUBSCRIPTION_TXN_GET_ENTITLEMENT_BY_BUNDLE(SUBSCRIPTION_SERVICE_NAME, "GetEntitlementByBundle");
static TransactionKind SUBSCRIPTION_TXN_GET_COUPONS_BY_BUNDLE(SUBSCRIPTION_SERVICE_NAME, "GetCouponsByBundle");
static TransactionKind SUBSCRIPTION_TXN_GET_PRICING_OPTION(SUBSCRIPTION_SERVICE_NAME, "GetPricingOption");
static TransactionKind SUBSCRIPTION_TXN_SUSPEND_ENTITLEMENT(SUBSCRIPTION_SERVICE_NAME, "SuspendEntitlement");
static TransactionKind SUBSCRIPTION_TXN_GET_PAYING_STATUS(SUBSCRIPTION_SERVICE_NAME, "GetPayingStatus");
static TransactionKind SUBSCRIPTION_TXN_GET_SUBSCRIPTION_ABILITY(SUBSCRIPTION_SERVICE_NAME, "GetSubscriptionAbility");
const TransactionKind *gSubscriptionServiceTxnKinds[11] = { &SUBSCRIPTION_TXN_GET_PRICING_SELECTIONS_BY_CODE,
    &SUBSCRIPTION_TXN_GET_PRICING_SELECTIONS_BY_BUNDLE, &SUBSCRIPTION_TXN_GET_PRICING_SELECTION, &SUBSCRIPTION_TXN_APPLY_PRICING_SELECTION,
    &SUBSCRIPTION_TXN_GET_ENTITLEMENT_BY_BUNDLE, &SUBSCRIPTION_TXN_GET_COUPONS_BY_BUNDLE, &SUBSCRIPTION_TXN_GET_PRICING_OPTION,
    &SUBSCRIPTION_TXN_SUSPEND_ENTITLEMENT, &SUBSCRIPTION_TXN_GET_PAYING_STATUS, &SUBSCRIPTION_TXN_GET_SUBSCRIPTION_ABILITY };  // NULL-terminated

/// Implementation of the subscription service (12 bytes; every member is private, it is used through the interface):
/// writes the requests (pricing selections by code or bundle, one selection, applying one, entitlement and coupons of
/// a bundle, pricing option, suspending an entitlement, subscription ability, paying status) into a transaction.
class SubscriptionServiceImpl : private SubscriptionService, private ServiceImpl
{
    friend Service *CreateSubscriptionService(ServiceHubImpl *shi);

















    // 0x8326FB60
    SubscriptionServiceImpl(ServiceHubImpl *shi) : ServiceImpl(shi)
    {
    }

    // 0x8326FC48
    void InitTxn(Transaction *ft, const char *txnType)
    {
        ft->Clear();
        ft->SetKind('subs');
        ft->AddString("TXN", txnType);
    }
    // 0x8326FBC8
    virtual void GetPricingSelectionsByCode(Transaction *ft, const char *code, const char *country)
    {
        InitTxn(ft, SUBSCRIPTION_TXN_GET_PRICING_SELECTIONS_BY_CODE.GetTransactionName());
        ft->AddString("code", code);
        if (country != NULL)
            ft->AddString("country", country);
    }

    // 0x8326FCA0
    virtual void GetPricingSelectionsByBundle(Transaction *ft, const char *bundleId, const char *country)
    {
        InitTxn(ft, SUBSCRIPTION_TXN_GET_PRICING_SELECTIONS_BY_BUNDLE.GetTransactionName());
        ft->AddString("bundleId", bundleId);
        if (country != NULL)
            ft->AddString("country", country);
    }
    // 0x8326FD20
    virtual void GetPricingSelection(Transaction *ft, const char *id, const char *country)
    {
        InitTxn(ft, SUBSCRIPTION_TXN_GET_PRICING_SELECTION.GetTransactionName());
        ft->AddString("pricingSelectionId", id);
        if (country != NULL)
            ft->AddString("country", country);
    }
    // 0x8326FDA0
    virtual void ApplyPricingSelection(Transaction *ft, const char *pricingSelection, const char *code, PaymentType paymentType, const char *gameTimeCode, const char *gameTimePricingSelection)
    {
        InitTxn(ft, SUBSCRIPTION_TXN_APPLY_PRICING_SELECTION.GetTransactionName());
        ft->AddString("pricingSelectionId", pricingSelection);
        ft->AddString("validationCode", code);
        ft->AddString("gameTimeCode", gameTimeCode);
        ft->AddString("gameTimePricingSelectionId", gameTimePricingSelection);
        ft->AddInt("paymentType", paymentType);
    }

    // 0x8326FE58
    virtual void GetEntitlementByBundle(Transaction *ft, const char *bundleId)
    {
        InitTxn(ft, SUBSCRIPTION_TXN_GET_ENTITLEMENT_BY_BUNDLE.GetTransactionName());
        ft->AddString("bundleId", bundleId);
    }
    // 0x8326FEB0
    virtual void GetCouponsByBundle(Transaction *ft, const char *bundleId, const char *country)
    {
        InitTxn(ft, SUBSCRIPTION_TXN_GET_COUPONS_BY_BUNDLE.GetTransactionName());
        ft->AddString("bundleId", bundleId);
        if (country != NULL)
            ft->AddString("country", country);
    }
    // 0x8326FF30
    virtual void GetPricingOption(Transaction *ft, const char *pricingOptionId, const char *country)
    {
        InitTxn(ft, SUBSCRIPTION_TXN_GET_PRICING_OPTION.GetTransactionName());
        ft->AddString("pricingOptionId", pricingOptionId);
        if (country != NULL)
            ft->AddString("country", country);
    }
    /// Suspends (or resumes) the entitlement of a bundle.
    // 0x8326FFB0
    virtual void SuspendEntitlement(Transaction *ft, const char *bundleId, bool suspend)
    {

        InitTxn(ft, SUBSCRIPTION_TXN_SUSPEND_ENTITLEMENT.GetTransactionName());
        ft->AddString("bundleId", bundleId);
        ft->AddBool("suspendType", suspend);
    }

    // 0x83270020
    virtual void GetSubscriptionAbility(Transaction *ft)
    {
        InitTxn(ft, SUBSCRIPTION_TXN_GET_SUBSCRIPTION_ABILITY.GetTransactionName());
    }

    // 0x83270060
    virtual void GetPayingStatus(Transaction *ft, const char *bundleId)
    {
        InitTxn(ft, SUBSCRIPTION_TXN_GET_PAYING_STATUS.GetTransactionName());
        ft->AddString("bundleId", bundleId);
    }
    // 0x832700B8
    virtual Transactor *GetTransactor()
    {
        return GetServiceHubImpl()->GetFeslConnTransactor();
    }
    /// The kind of a subscription transaction, by its TXN name; NULL if it is none of the service's.
    // 0x83270100
    virtual const TransactionKind *GetTransactionKind(const Transaction *ft)
    {
        char txnName[32];

        if (!ft->GetString("TXN", txnName, sizeof(txnName)))
        {
            return NULL;
        }
        for (const TransactionKind **ftkpp = gSubscriptionServiceTxnKinds; *ftkpp != NULL; ftkpp++)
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

// SubscriptionService


/// Makes the subscription service.
// 0x832398C8
Service *CreateSubscriptionService(ServiceHubImpl *shi)
{
    return static_cast<SubscriptionService *>(new SubscriptionServiceImpl(shi));
}

// 0x83239938
SubscriptionService::~SubscriptionService()
{
}
// 0x83239970
SubscriptionGetEntitlementByBundleResult::SubscriptionGetEntitlementByBundleResult(Transaction *ft)
{
    mTransaction = ft;

    mType = mTransaction->GetInt("type", 0);
    mTransaction->GetString("name", mName, sizeof(mName));
    mTransaction->GetString("description", mDescription, sizeof(mDescription));
    mEntitlementStatus = (EntitlementStatusType)mTransaction->GetInt("entitlementStatus", 0);
    mTransaction->GetString("entitlementStatusDesc", mEntitlementStatusDesc, sizeof(mEntitlementStatusDesc));
    mTransaction->GetString("entitlementSuspendDate", mEntitlementSuspendDate, sizeof(mEntitlementSuspendDate));
    mTransaction->GetString("pricingOptionId", mPricingOptionId, sizeof(mPricingOptionId));
}
// 0x83239A90
bool SubscriptionGetCouponsByBundleItem::Init(Transaction *ft, int index)
{
    char fname[64] = "";

    mTransaction = ft;
    // The coupon exists when it has an id.
    sprintf(fname, "couponsByBundle.%d.Id", index);
    bool exists = mTransaction->GetString(fname, mId, sizeof(mId));
    if (!exists)
        return false;
    sprintf(fname, "couponsByBundle.%d.Status", index);
    mStatus = mTransaction->GetInt(fname, 0);

    sprintf(fname, "couponsByBundle.%d.DaysRemaining", index);
    mDaysRemaining = mTransaction->GetInt(fname, 0);

    sprintf(fname, "couponsByBundle.%d.PricingOptionName", index);
    mTransaction->GetString(fname, mPricingOptionName, sizeof(mPricingOptionName));

    sprintf(fname, "couponsByBundle.%d.PricingOptionDescription", index);
    mTransaction->GetString(fname, mPricingOptionDescription, sizeof(mPricingOptionDescription));

    sprintf(fname, "couponsByBundle.%d.Currency", index);
    mTransaction->GetString(fname, mCurrency, sizeof(mCurrency));

    sprintf(fname, "couponsByBundle.%d.StartUseDate", index);
    mTransaction->GetString(fname, mStartUseDate, sizeof(mStartUseDate));

    sprintf(fname, "couponsByBundle.%d.RolloverDate", index);
    mTransaction->GetString(fname, mRolloverDate, sizeof(mRolloverDate));

    sprintf(fname, "couponsByBundle.%d.NextBillDate", index);
    mTransaction->GetString(fname, mNextBillDate, sizeof(mNextBillDate));

    return true;
}
// 0x83239CF8
SubscriptionGetPricingOptionResult::SubscriptionGetPricingOptionResult(Transaction *tr)
{
    char value[64];

    mTransaction = tr;

    mTransaction->GetString("name", mName, sizeof(mName));
    mTransaction->GetString("description", mDescription, sizeof(mDescription));
    mType = (PricingOptionType)mTransaction->GetInt("type", 0);
    mRevenueType = (RevenueType)mTransaction->GetInt("revenueType", 0);
    mValue = mTransaction->GetInt("value", 0);
    mUnits = mTransaction->GetInt("units", 0);
    mTransaction->GetString("price", value, sizeof(value));
    sscanf(value, "%lf", &mPrice);
    mTransaction->GetString("expirationDate", mExpirationDate, sizeof(mExpirationDate));
    mRecurringCycles = mTransaction->GetInt("recurringCycles", 0);
}
// 0x83239EA0
bool SubscriptionPricingSelectionsResult::GetNextPricingSelectionItem(SubscriptionPricingSelectionItem *spsi)
{
    bool result = false;
    char name[64];
    char id[64];
    char primaryBundle[128];

    spsi->Clear();

    sprintf(name, "pricingSelection.%d.id", mIndex);

    if (mTransaction->GetString(name, id, sizeof(id)))
    {
        spsi->SetId(id);

        sprintf(name, "pricingSelection.%d.primaryBundle", mIndex);
        mTransaction->GetString(name, primaryBundle, sizeof(primaryBundle));
        spsi->SetPrimaryBundle(primaryBundle);
        mIndex++;
        result = true;
    }

    return result;
}
// 0x83239FB8
bool SubscriptionGetCouponsByBundleResult::GetNextCouponsByBundleItem(SubscriptionGetCouponsByBundleItem *scbi)
{
    bool exists = scbi->Init(mTransaction, mIndex);
    if (!exists)
        return false;

    mIndex++;

    return true;
}
// 0x8323A038
SubscriptionGetPricingSelectionResult::SubscriptionGetPricingSelectionResult(Transaction *ft)
{
    mTransaction = ft;
    mTransaction->GetString("id", mId, sizeof(mId));
    if (!mTransaction->GetString("primaryBundle", mPrimaryBundle, sizeof(mPrimaryBundle)))
    {
        mPrimaryBundle[0] = 0;
    }
    mType = (PricingSelectionType)mTransaction->GetInt("type", 0);
    mTransaction->GetString("name", mName, sizeof(mName));
    mTransaction->GetString("desc", mDesc, sizeof(mDesc));
    mDisplayOrder = mTransaction->GetInt("displayOrder", 0);

    mArrayLength = 0;
    for (int i = 0; i < 8; i++)
        mPaymentTypeArray[i] = (PaymentType)-1;

    // Binary bug, kept: the loop is meant to collect the payment types until the first missing one (-1), but the test
    // is reversed: the first present type ends it (mArrayLength = its index) and missing ones are stored as -1 until
    // one is present. The loop does not stop at 8 either.
    int val;
    char name[64];

    int idx = 0;

    bool loopForever = true;
    while (loopForever == true)
    {
        sprintf(name, "pricingselection.%d.paymentType", idx);
        if ((val = mTransaction->GetInt(name, -1)) > -1)
        {
            mArrayLength = idx;
            break;
        }
        else
            mPaymentTypeArray[idx] = (PaymentType)val;
        idx++;
    }

}
// 0x8323A260
void SubscriptionPricingSelectionItem::SetId(const char *id)
{
    Utilities::StringCopy(mId, sizeof(mId), id);
}
// 0x8323A298
void SubscriptionPricingSelectionItem::SetPrimaryBundle(const char *primaryBundle)
{
    if (primaryBundle != NULL)
        Utilities::StringCopy(mPrimaryBundle, sizeof(mPrimaryBundle), primaryBundle);
    else
        mPrimaryBundle[0] = 0;
}

} // namespace Fesl
