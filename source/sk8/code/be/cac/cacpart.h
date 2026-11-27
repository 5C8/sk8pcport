// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CACPart: one entry of the Create-a-Character part database.

#ifndef BE_CAC_CACPART_H
#define BE_CAC_CACPART_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be_cac_defines.h"
#include "assman/assetid.h"

namespace Sk8 {
namespace BE {

/// A Create-a-Character part: its model and material variant, slot, gender, style and colour
/// indices, groups (lock, style, default), manufacturer, sponsor, cost and the skate shops that sell it.
class CACPart
{
    unsigned __int64 mModelID;
    unsigned __int64 mMaterialVariantID;
    unsigned int mLockGroup;
    unsigned int mStyleGroup;
    unsigned int mDefaultGroup;
    unsigned int mInnerModel;
    unsigned int mManufacturerID;
    unsigned int mSkinModel;
    unsigned int mModelName;
    unsigned int mMaterialVariantName;
    unsigned int mInGameMatVarName;
    unsigned int mSponsorID;
    unsigned int mCost;
    unsigned int mSkateShop;
    unsigned int mSlot : 8;
    unsigned int mGender : 8;
    unsigned int mColourIndex : 8;
    unsigned int mSkinToneIndex : 8;
    unsigned int mHairColourIndex : 8;
    unsigned int mHairStyle : 8;
    unsigned int mBeardStyle : 8;
    unsigned int mBeardColourIndex : 8;
    unsigned int mPantStyle : 8;
    unsigned int mHatType : 8;
    unsigned int mIsInner : 8;
    unsigned int mIsSponsoredItem : 8;
    unsigned int mSupportsWristItems : 8;
    unsigned int mPadding : 24;

public:
    CACPart()
    {
        Init();
    }

    bool operator<(const CACPart &) const;

    void Init();

    _CACPartID GetPartDatabaseID() const
    {
        return _CACPartID(mModelID, mMaterialVariantID);
    }

    void SetPartDatabaseID(_CACPartID);

    assman::cAssetID GetModelID() const
    {
        return assman::cAssetID(mModelID);
    }

    void SetModelID(assman::cAssetID);

    assman::cAssetID GetMaterialVariantID() const
    {
        return assman::cAssetID(mMaterialVariantID);
    }

    void SetMaterialVariantID(assman::cAssetID);

    PARTSLOT GetSlot() const
    {
        return (PARTSLOT)mSlot;
    }

    void SetSlot(PARTSLOT);

    bool GetIsInner() const
    {
        return mIsInner != 0;
    }

    void SetIsInner(bool);

    int GetCost() const
    {
        return mCost;
    }

    void SetCost(int);

    bool IsFemale() const;

    bool IsMale() const
    {
        return mGender != eCACPartGender_Female;
    }

    eCACPartGender GetGender() const
    {
        return (eCACPartGender)mGender;
    }

    void SetGender(eCACPartGender);

    int GetColourIndex() const
    {
        return mColourIndex;
    }

    void SetColourIndex(int);

    int GetSkinToneIndex() const
    {
        return mSkinToneIndex;
    }

    void SetSkinToneIndex(int);

    bool IsSkinned() const;

    eCACHeadHair GetHairStyle() const
    {
        return (eCACHeadHair)mHairStyle;
    }

    bool HasHairStyle() const;

    void SetHairStyle(eCACHeadHair);

    int GetHairColourIndex() const
    {
        return mHairColourIndex;
    }

    void SetHairColourIndex(int);

    eCACBeard GetBeardStyle() const
    {
        return (eCACBeard)mBeardStyle;
    }

    bool HasBeard() const;

    void SetBeardStyle(eCACBeard);

    int GetBeardColourIndex() const
    {
        return mBeardColourIndex;
    }

    void SetBeardColourIndex(int);

    bool IsSponsored() const
    {
        return mIsSponsoredItem != 0;
    }

    void SetIsSponsored(bool);

    Schema::eHatType GetHatType() const
    {
        return (Schema::eHatType)mHatType;
    }

    void SetHatType(Schema::eHatType);

    eCACPantStyle GetPantStyle() const
    {
        return (eCACPantStyle)mPantStyle;
    }

    void SetPantStyle(eCACPantStyle);

    unsigned int GetLockGroup() const
    {
        return mLockGroup;
    }

    bool HasLockGroup() const
    {
        return mLockGroup != 0;
    }

    void SetLockGroup(unsigned int lockgroupid)
    {
        mLockGroup = lockgroupid;
    }

    unsigned int GetInnerModel() const
    {
        return mInnerModel;
    }

    bool HasInnerModel() const
    {
        return mInnerModel != 0;
    }

    void SetInnerModel(unsigned int);

    unsigned int GetStyleGroup() const
    {
        return mStyleGroup;
    }

    bool HasStyleGroup() const;

    void SetStyleGroup(unsigned int);

    unsigned int GetManufacturerHALID() const
    {
        return mManufacturerID;
    }

    void SetManufacturerHALID(unsigned int);

    unsigned int GetSkinModel() const
    {
        return mSkinModel;
    }

    bool HasSkinModel() const
    {
        return mSkinModel != 0;
    }

    void SetSkinModel(unsigned int);

    unsigned int GetDefaultGroup() const
    {
        return mDefaultGroup;
    }

    bool HasDefaultGroup() const
    {
        return mDefaultGroup != 0;
    }

    void SetDefaultGroup(unsigned int);

    unsigned int GetModelName() const
    {
        return mModelName;
    }

    void SetModelName(unsigned int);

    unsigned int GetMaterialVariantName() const
    {
        return mMaterialVariantName;
    }

    void SetMaterialVariantName(unsigned int);

    unsigned int GetSponsorID() const
    {
        return mSponsorID;
    }

    bool HasSponsorID() const
    {
        return mSponsorID != 0;
    }

    void SetSponsorID(unsigned int);

    unsigned int GetInGameMaterialVariantName() const
    {
        return mInGameMatVarName;
    }

    bool IsInGamePart() const
    {
        return mInGameMatVarName == 0;
    }

    bool IsDisplayPart() const
    {
        return mInGameMatVarName != 0;
    }

    bool HasInGameMaterialVariant() const;

    void SetInGameMaterialVariantName(unsigned int);

    unsigned int GetSkateshops() const
    {
        return mSkateShop;
    }

    void SetSkateshops(unsigned int skateshops4cc)
    {
        mSkateShop = skateshops4cc;
    }

    bool SupportsWristItems() const
    {
        return mSupportsWristItems != 0;
    }

    void SetWristItemSupport(bool);
};

} // namespace BE
} // namespace Sk8

#endif // BE_CAC_CACPART_H
