// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::SubscriptionService: interface of the FESL subscription service (pricing selections and options,
/// entitlements, coupons, paying status), with its pricing selection item and enums.

#ifndef FESL_SUBSCRIPTIONSERVICE_H
#define FESL_SUBSCRIPTIONSERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "service.h"

namespace Fesl {

class ServiceHubImpl;
class Transaction;

/// Subscription entitlement status.
enum EntitlementStatusType
{
    SUBSCRIPTION_ENTITLEMENT_STATUS_ACTIVE = 0,
    SUBSCRIPTION_ENTITLEMENT_STATUS_INACTIVE = 1,
    SUBSCRIPTION_ENTITLEMENT_STATUS_SUSPENDED = 2,
};

/// Subscription payment types.
enum PaymentType
{
    SUBSCRIPTION_PAYMENT_DEFAULT = 0,
    SUBSCRIPTION_PAYMENT_NONE = 1,
    SUBSCRIPTION_PAYMENT_CREDIT_CARD = 2,
    SUBSCRIPTION_PAYMENT_PAID_GAME_TIME = 3,
    SUBSCRIPTION_PAYMENT_PROMO_GAME_TIME = 4,
    SUBSCRIPTION_PAYMENT_CHECK = 5,
    SUBSCRIPTION_PAYMENT_PAYPAL = 6,
};

/// Subscription service: pricing option and selection types.
enum PricingOptionType
{
    SUBSCRIPTION_PRICING_OPTION_FIXED = 0,
    SUBSCRIPTION_PRICING_OPTION_RECURRING = 1,
    SUBSCRIPTION_PRICING_OPTION_PERMANENT = 2,
};

enum PricingSelectionType
{
    SUBSCRIPTION_PRICING_SELECTION_DEFAULT = 0,
    SUBSCRIPTION_PRICING_SELECTION_PRODUCT_REGISTRATION = 1,
    SUBSCRIPTION_PRICING_SELECTION_SUBSCRIPTION = 2,
    SUBSCRIPTION_PRICING_SELECTION_PAID_GAME_TIME = 3,
    SUBSCRIPTION_PRICING_SELECTION_PROMO_GAME_TIME = 4,
    SUBSCRIPTION_PRICING_SELECTION_ADJUSTMENT = 5,
};

/// Subscription revenue types.
enum RevenueType
{
    SUBSCRIPTION_REVENUE_PAID = 0,
    SUBSCRIPTION_REVENUE_FREE = 1,
    SUBSCRIPTION_REVENUE_FREEW = 2,
    SUBSCRIPTION_REVENUE_HYBRID = 3,
    SUBSCRIPTION_REVENUE_GAME_REGISTRATION = 4,
    SUBSCRIPTION_REVENUE_GAME_REGISTRATION_BILLABLE = 5,
    SUBSCRIPTION_REVENUE_ADJUSTMENT = 6,
    SUBSCRIPTION_REVENUE_CRMD_COMP_TIME = 7,
    SUBSCRIPTION_REVENUE_QA = 8,
};

/// One pricing selection of a subscription: its id and primary bundle.
class SubscriptionPricingSelectionItem
{
    char mId[64];
    char mPrimaryBundle[128];

public:
    SubscriptionPricingSelectionItem();















































































































































































































































    // 0x83270340
    void Clear()
    {
        mId[0] = 0;
        mPrimaryBundle[0] = 0;
    }

    void SetId(const char *id);

    void SetPrimaryBundle(const char *primaryBundle);

    const char *GetId() const;

    const char *GetPrimaryBundle() const;
};

/// One coupon of a bundle read from a transaction response: id, status, days remaining, pricing option name and
/// description, currency and the start use, rollover and next bill dates.
class SubscriptionGetCouponsByBundleItem
{
    Transaction *mTransaction;
    char mId[64];
    int mStatus;
    int mDaysRemaining;
    char mPricingOptionName[64];
    char mPricingOptionDescription[128];
    char mCurrency[4];
    char mStartUseDate[16];
    char mRolloverDate[16];
    char mNextBillDate[16];

public:
    bool Init(Transaction *ft, int index);

    const char *GetId() const;

    int GetStatus() const;

    int GetDaysRemaining() const;

    const char *GetPricingOptionName() const;

    const char *GetPricingOptionDescription() const;

    const char *GetCurrency() const;

    const char *GetStartUseDate() const;

    const char *GetRolloverDate() const;

    const char *GetNextBillDate() const;
};

/// Iterator over the coupons of a GetCouponsByBundle response (GetNextCouponsByBundleItem).
class SubscriptionGetCouponsByBundleResult
{
    Transaction *mTransaction;
    int mIndex;

public:
    SubscriptionGetCouponsByBundleResult(Transaction *ft);

    void Reset();

    bool GetNextCouponsByBundleItem(SubscriptionGetCouponsByBundleItem *scbi);
};

/// Entitlement of a bundle read from a transaction response: type, name, description, entitlement status (with its
/// description and suspend date) and pricing option id.
class SubscriptionGetEntitlementByBundleResult
{
    Transaction *mTransaction;
    int mType;
    char mName[128];
    char mDescription[128];
    EntitlementStatusType mEntitlementStatus;
    char mEntitlementStatusDesc[16];
    char mEntitlementSuspendDate[16];
    char mPricingOptionId[128];

public:
    SubscriptionGetEntitlementByBundleResult(Transaction *ft);

    int GetType() const;

    const char *GetName() const;

    const char *GetDescription() const;

    EntitlementStatusType GetEntitlementStatus() const;

    const char *GetEntitlementStatusDesc() const;

    const char *GetEntitlementSuspendDate() const;

    const char *GetPricingOption() const;
};

/// Pricing option read from a transaction response: name, description, type, revenue type, value, units, price,
/// expiration date and recurring cycles.
class SubscriptionGetPricingOptionResult
{
    Transaction *mTransaction;
    char mName[128];
    char mDescription[128];
    PricingOptionType mType;
    RevenueType mRevenueType;
    int mValue;
    int mUnits;
    double mPrice;
    char mExpirationDate[16];
    int mRecurringCycles;

public:
    SubscriptionGetPricingOptionResult(Transaction *tr);

    const char *GetName() const;

    const char *GetDescription() const;

    PricingOptionType GetType() const;

    RevenueType GetRevenueType() const;

    int GetValue() const;

    int GetUnits() const;

    double GetPrice() const;

    const char *GetExpirationDate() const;

    int GetRecurringCycles() const;
};

/// Pricing selection read from a transaction response: id, primary bundle, type, name, description, display order and
/// up to 8 payment types.
class SubscriptionGetPricingSelectionResult
{
    Transaction *mTransaction;
    char mId[64];
    char mPrimaryBundle[128];
    PricingSelectionType mType;
    char mName[128];
    char mDesc[128];
    int mDisplayOrder;
    PaymentType mPaymentTypeArray[8];
    int mArrayLength;

public:
    SubscriptionGetPricingSelectionResult(Transaction *ft);

    const char *GetId() const;

    const char *GetPrimaryBundle() const;

    PricingSelectionType GetType() const;

    const char *GetName() const;

    const char *GetDesc() const;

    int GetDisplayOrder() const;

    int GetPaymentType(const PaymentType *) const;
};

/// Iterator over the pricing selections of a response (GetNextPricingSelectionItem).
class SubscriptionPricingSelectionsResult
{
    Transaction *mTransaction;
    int mIndex;

public:
    SubscriptionPricingSelectionsResult(Transaction *ft);

    void Reset();

    bool GetNextPricingSelectionItem(SubscriptionPricingSelectionItem *spsi);
};

/// Interface of the FESL subscription service: gets pricing selections (by code, by bundle) and pricing
/// options, applies a pricing selection with a payment type, gets entitlements and coupons of a bundle,
/// suspends an entitlement and gets the subscription ability and paying status.
class SubscriptionService : public Service
{
public:
    virtual ~SubscriptionService();

    virtual void GetPricingSelectionsByCode(Transaction *, const char *, const char *) = 0;

    virtual void GetPricingSelectionsByBundle(Transaction *, const char *, const char *) = 0;

    virtual void GetPricingSelection(Transaction *, const char *, const char *) = 0;

    virtual void ApplyPricingSelection(Transaction *, const char *, const char *, PaymentType, const char *, const char *) = 0;

    virtual void GetEntitlementByBundle(Transaction *, const char *) = 0;

    virtual void GetCouponsByBundle(Transaction *, const char *, const char *) = 0;

    virtual void GetPricingOption(Transaction *, const char *, const char *) = 0;

    virtual void SuspendEntitlement(Transaction *, const char *, bool) = 0;

    virtual void GetSubscriptionAbility(Transaction *) = 0;

    virtual void GetPayingStatus(Transaction *, const char *) = 0;
};

Service *CreateSubscriptionService(ServiceHubImpl *shi);

} // namespace Fesl

#endif // FESL_SUBSCRIPTIONSERVICE_H
