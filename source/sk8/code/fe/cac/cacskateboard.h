// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CACSkateboard: the skateboard shown and edited in Create-a-Character, built from part recipes.

#ifndef FE_CAC_CACSKATEBOARD_H
#define FE_CAC_CACSKATEBOARD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/cac/be_cac_defines.h"
#include "recipes/cacpartsrecipeloader.h"
#include "recipes/characterrecipeloader.h"

namespace Schema {

class CACPartsRecipeLoader;

} // namespace Schema

namespace rw {
namespace math {
namespace vpu {

class Matrix44;

} // namespace vpu
} // namespace math
} // namespace rw

namespace Sk8 {
namespace FE {

/// The Create-a-Character skateboard: the part recipes loading and unloading, and where and how
/// the board is displayed.
class CACSkateboard
{
    typedef eastl::vector<Schema::CACPartsRecipeLoader *,eastl::allocator> CACSkateboardContainer;
public:
    enum eCACSkateboardStatus
    {
        eCACSkateboardStatus_InitialLoad = 0,
        eCACSkateboardStatus_Idle = 1,
        eCACSkateboardStatus_Swapping = 2,
        eCACSkateboardStatus_Loading = 3,
        eCACSkateboardStatus_Unloading = 4,
        eCACSkateboardStatus_Unloaded = 5,
    };

private:
    static const rw::math::vpu::Vector3 kOffscreenPos;
    CACSkateboard::eCACSkateboardStatus mStatus;
    Schema::CACPartsRecipeLoader *mSkateboard;
    rw::math::vpu::Vector3 mPosition;
    float mXRotation;
    float mYRotation;
    eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> mParts;
    eastl::vector<Schema::CACPartsRecipeLoader *,eastl::allocator> mLoading;
    eastl::vector<Schema::CACPartsRecipeLoader *,eastl::allocator> mUnloading;
    unsigned int mBoardRecipeCount;

public:
    CACSkateboard();

    virtual ~CACSkateboard();

    bool IsLoaded() const
    {
        return mSkateboard == NULL || mSkateboard->IsLoaded();
    }

    bool IsUnloaded() const
    {
        return mStatus == eCACSkateboardStatus_Unloaded;
    }

    bool IsValid() const;

    void Load();

    void Unload();

    void Update(float dT);

    void SetPart(const Sk8::BE::_CACPartID &partid, const Sk8::BE::PARTSLOT slot);

    void SwapParts(const eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> &parts);

private:
    void Display();

public:
    void Display(const rw::math::vpu::Vector3 &pos, float xrot, float yrot);

    void MoveAndRotate(const rw::math::vpu::Vector3 &pos, float xrot, float yrot);

    void Rotate(float rotation);

private:
    void GetTransformationMatrix(rw::math::vpu::Matrix44 &mat) const;

    void GetTransformationMatrix(rw::math::vpu::Matrix44 &mat, const rw::math::vpu::Vector3 &pos, const float xrot, const float yrot) const;

    void UpdateTransform(rw::math::vpu::Matrix44 &mat);
};

} // namespace FE
} // namespace Sk8

#endif // FE_CAC_CACSKATEBOARD_H
