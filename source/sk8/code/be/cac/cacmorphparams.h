// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CACMorphParams: the Create-a-Character morph screens (labels, zones and ranges of the stick axes).

#ifndef BE_CAC_CACMORPHPARAMS_H
#define BE_CAC_CACMORPHPARAMS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xfixed_hash_map.h"
#include "xcore/containers/xcontainer_common.h"
#include "be/be_online.h"
#include "EASTL/fixed_hash_map.h"
#include "fe/fe_thumbnail.h"
#include "xcore/containers/xfixed_string.h"

namespace Sk8 {
namespace BE {

/// The morph targets of the CaC morph screens, by CaC state, read from the cac_morph attributes:
/// for each screen the morph zone, label and range of the left stick's x and y axes.
class CACMorphParams
{
    typedef xcore::xfixed_string<char,64,9,1,0> MorphLabelString;
public:
    /// One morph screen: the zone, labels and range (minimum, maximum, default, step) of each axis.
    struct MorphScreenData
    {
        xcore::xfixed_string<char,64,9,1,0> label_xpos;
        xcore::xfixed_string<char,64,9,1,0> label_xneg;
        xcore::xfixed_string<char,64,9,1,0> label_ypos;
        xcore::xfixed_string<char,64,9,1,0> label_yneg;
        MORPH_ZONES xZone;
        MORPH_ZONES yZone;
        float xMax;
        float xMin;
        float xDefault;
        float xStep;
        float yMax;
        float yMin;
        float yDefault;
        float yStep;

        MorphScreenData()
        {
            Default();
        }

        void Default()
        {
            label_xpos.clear();
            label_ypos.clear();
            label_xneg.clear();
            label_yneg.clear();
            xStep = 0.0f;
            xDefault = 0.0f;
            xMin = 0.0f;
            xMax = 0.0f;
            yStep = 0.0f;
            yDefault = 0.0f;
            yMin = 0.0f;
            yMax = 0.0f;
            yZone = MZONE_NONE;
            xZone = MZONE_NONE;
        }
    };

    /// Hashes a CaC state as its value.
    struct MorphScreenData_hash
    {
        unsigned int operator()(Sk8::FE::eCaCState val) const
        {
            return val;
        }
    };

    typedef xcore::xfixed_hash_map<enum Sk8::FE::eCaCState,CACMorphParams::MorphScreenData,9,1,5,6,0,CACMorphParams::MorphScreenData_hash,eastl::equal_to<enum Sk8::FE::eCaCState>,0> MorphDataContainer;
    typedef eastl::hashtable_iterator<eastl::pair<enum Sk8::FE::eCaCState const ,CACMorphParams::MorphScreenData>,1,0> MorphDataConstIter;
private:
    xcore::xfixed_hash_map<enum Sk8::FE::eCaCState,CACMorphParams::MorphScreenData,9,1,5,6,0,CACMorphParams::MorphScreenData_hash,eastl::equal_to<enum Sk8::FE::eCaCState>,0> mData;

public:
    CACMorphParams()
    {
    }

    ~CACMorphParams()
    {
    }

    void Init();

    void RefreshData();

    bool GetMorphTargetLabel(char *buffer, int buflen, Sk8::FE::eCaCState cacstate, Sk8::FE::eCaCMorphAxis axis, int direction) const;

    bool GetMorphTargetMin(float &min, Sk8::FE::eCaCState cacstate, Sk8::FE::eCaCMorphAxis axis) const;

    bool GetMorphTargetMax(float &max, Sk8::FE::eCaCState cacstate, Sk8::FE::eCaCMorphAxis axis) const;

    bool GetMorphTargetStep(float &step, Sk8::FE::eCaCState cacstate, Sk8::FE::eCaCMorphAxis axis) const;

    bool GetMorphDefault(float &defaultvalue, MORPH_ZONES zone) const;

    MORPH_ZONES GetMorphZoneForTarget(Sk8::FE::eCaCState cacstate, Sk8::FE::eCaCMorphAxis axis) const;

    bool IsMorphTargetActive(Sk8::FE::eCaCState cacstate) const;

private:
    eastl::hashtable_iterator<eastl::pair<enum Sk8::FE::eCaCState const ,CACMorphParams::MorphScreenData>,1,0> Find(Sk8::FE::eCaCState cacstate) const;

    eastl::hashtable_iterator<eastl::pair<enum Sk8::FE::eCaCState const ,CACMorphParams::MorphScreenData>,1,0> Find(MORPH_ZONES zone) const;
};

} // namespace BE
} // namespace Sk8

#endif // BE_CAC_CACMORPHPARAMS_H
