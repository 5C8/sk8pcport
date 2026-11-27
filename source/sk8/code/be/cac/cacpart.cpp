// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::CACPart: one part of the Create-a-Character part database (reset to "no part").

#include "cacpart.h"

namespace Sk8 {
namespace BE {

enum { kCACPartNoManufacturer = 0x3B0ACA82 }; ///< Manufacturer hash of a part without a brand (label unknown).


/// Resets the part: no model or material, no slot, unisex, unset colours (255) and styles, no brand.
// 0x83883250
void CACPart::Init()
{
    mModelID = assman::kNullAssetID;
    mMaterialVariantID = assman::kNullAssetID;
    mSlot = MAX_PARTSLOT;
    mIsInner = false;
    mIsSponsoredItem = false;
    mCost = 0;
    mSkateShop = 0;
    mGender = eCACPartGender_Unisex;
    mColourIndex = 255;
    mSkinToneIndex = 255;
    mHairColourIndex = 255;
    mHairStyle = eCACHeadHair_Count;
    mBeardStyle = eCACBeard_Count;
    mBeardColourIndex = 255;
    mPantStyle = 0;
    mHatType = 0;
    mLockGroup = 0;
    mInnerModel = 0;
    mStyleGroup = 0;
    mManufacturerID = kCACPartNoManufacturer;
    mSkinModel = 0;
    mDefaultGroup = 0;
    mModelName = 0;
    mMaterialVariantName = 0;
    mInGameMatVarName = 0;
    mSponsorID = 0;
    mSupportsWristItems = false;
}

} // namespace BE
} // namespace Sk8
