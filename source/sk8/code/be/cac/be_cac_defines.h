// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Create-a-character definitions: the saved character record, part ids (model and material) and
/// the part slot hash.

#ifndef BE_CAC_BE_CAC_DEFINES_H
#define BE_CAC_BE_CAC_DEFINES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_hash_map.h"
#include "xcore/containers/xcontainer_common.h"
#include "xcore/containers/xvector.h"
#include "EASTL/map.h"
#include "physics/iphysical.h"
#include "rw/collision/aabbox.h"
#include "rw/collision/volume.h"
#include "rw/collision/featureintersection.h"
#include "rw/math/vpu/matrix44affine.h"
#include "score/trickpattern.h"
#include "util/collector.h"
#include "xcore/containers/xless.h"
#include "assman/assetid.h"
#include "pegasus/pegasus.h"
#include "rw/core/resource/resourcetarget.h"
#include "scaffold/util/StringPool.h"
#include "pegasus/raindata.h"
#include "xcore/containers/xhash_map.h"
#include "xcore/containers/xstring.h"
#include "recipes/hat_types.h"
#include "recipes/recipedefs.h"
#line 14
#include "be/be_online.h"
#include "scaffold/core/confman/consolevar.h"

namespace Sk8 {
namespace BE {

static cVarBoolRef kbEnableAssetAttributeAsserts("FE_CAC", "kbEnableAssetAttributeAsserts", "Enable asserts on colour swapping", false, NULL);

/// A created character as it is saved and sent (Pack/Unpack, DataVersion 3): the packed recipe
/// (up to RecipeMaxSize bytes) and its size, the morph and tuning values, hat type, stance, style
/// and gestures.
struct CACRecordData
{
    enum
    {
        DataVersion = 3,
        RecipeMaxSize = 8192,
    };

    char recipeData[8192];
    unsigned int recipeDatasize;
    bool validMorphes;
    float morphes[11];
    float tuningValues[2];
    Schema::eHatType hatType;
    eCACCharacterStance stance;
    eCACCharacterStyle style;
    eCACCharacterGestures gestures;
private:
    int padding;

public:
    // 0x82C1CE88
    CACRecordData()
    {
        Reset();
    }

    void Reset();

    bool IsValid() const;

    void Pack(Sk8::ByteStream &bs) const;

    void Unpack(Sk8::ByteStream &bs);
};

/// Hash of a part slot for hash maps keyed by PARTSLOT: the slot's value.
struct PARTSLOT_Hash
{
    // 0x838F8FC8
    unsigned int operator()(const PARTSLOT &slot) const
    {
        return static_cast<unsigned int>(slot);
    }
};

/// A create-a-character part: its model and material ids. Note that operator< orders by rhs first
/// (true when rhs's model, then material, is the smaller one), as the binary does.
struct _CACPartID
{
    unsigned __int64 _model;
    unsigned __int64 _material;

    // 0x83837D90
    _CACPartID() : _model(0), _material(0) {}
    // 0x82A945E8
    _CACPartID(unsigned __int64 modelID, unsigned __int64 materialID) : _model(modelID), _material(materialID) {}
    // 0x83837DB8
    _CACPartID &operator=(const _CACPartID &rhs) { _model = rhs.model(); _material = rhs.material(); return *this; }
    // 0x83837E00
    bool operator==(const _CACPartID &rhs) const { return rhs.model() == model() && rhs.material() == material(); }
    // 0x838E83A8
    bool operator<(const _CACPartID &rhs) const { return rhs.model() < model() || (rhs.model() == model() && rhs.material() < material()); }
    // 0x82A9B600
    bool operator!=(const _CACPartID &rhs) const { return rhs.model() != model() || rhs.material() != material(); }
    // 0x82A945F8
    unsigned __int64 model() const { return _model; }
    // 0x82A94608
    unsigned __int64 material() const { return _material; }
};

} // namespace BE
} // namespace Sk8

#endif // BE_CAC_BE_CAC_DEFINES_H
