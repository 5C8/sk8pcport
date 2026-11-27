// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::CACMorphParams: the CaC morph screens' targets (zone, labels and range of each stick axis), read
/// from the cac_morph attribute collections.
#include "cacmorphparams.h"
#include "be/be_online.h"
#include "fe/fe_thumbnail.h"
#include "generated/attribsys/classes/cac_morph.h"
#include "scaffold/attrib/attribsysutils.h"
namespace Sk8 {
namespace BE {
/// Reloads every morph screen from the cac_morph collections, keyed by the screen's CaC state.
// 0x83887CC8
void CACMorphParams::Init()
{
    mData.clear();

    eastl::vector<unsigned __int64> keyVector;
    AttribSysUtils::GetCollections(Attrib::Gen::cac_morph::ClassKey(), keyVector);

    eastl::vector<unsigned __int64>::iterator iter = keyVector.begin();
    eastl::vector<unsigned __int64>::iterator enditer = keyVector.end();
    MorphScreenData stored;
    for (; iter != enditer; ++iter)
    {
        stored.Default();

        Attrib::Gen::cac_morph morphdata(*iter, 0);

        stored.label_xneg = morphdata.label_x_axis_negative();
        stored.label_xpos = morphdata.label_x_axis_positive();
        stored.label_yneg = morphdata.label_y_axis_negative();
        stored.label_ypos = morphdata.label_y_axis_positive();

        stored.xDefault = morphdata.x_axis_default();
        stored.xMax = morphdata.x_axis_max();
        stored.xMin = morphdata.x_axis_min();
        stored.xZone = morphdata.x_axis_zone();
        stored.xStep = morphdata.x_axis_step();

        stored.yDefault = morphdata.y_axis_default();
        stored.yMax = morphdata.y_axis_max();
        stored.yMin = morphdata.y_axis_min();
        stored.yZone = morphdata.y_axis_zone();
        stored.yStep = morphdata.y_axis_step();


        XCORE_ASSERT_MSG(mData.size() < 5, "Adding too many morph target screens into morph data container. Max is %d (check attribulator for > %d collections in the cac_morph class", 5, 5);
        XCORE_ASSERT_MSG(Find(morphdata.cac_screen()) == mData.end(), "Adding the same CAC screen identifier (%d) to a list indexed by screen identifiers!! (map collision on insert). Check attribulator cac_morph class collections.", morphdata.cac_screen());
        mData.insert(eastl::make_pair(morphdata.cac_screen(), stored));
    }
}

// 0x83887FE0
void CACMorphParams::RefreshData()
{

    Init();

}
// 0x83888008
bool CACMorphParams::GetMorphTargetLabel(char *buffer, int buflen, Sk8::FE::eCaCState cacstate, Sk8::FE::eCaCMorphAxis axis, int direction) const
{
    MorphDataConstIter target = Find(cacstate);
    if (target != mData.end())
    {
        if (axis == Sk8::FE::eCaCMorphAxis_LeftX)
        {
            if (direction > 0)
            {
                rw::core::stdc::Snprintf(buffer, buflen, "%s", target->second.label_xpos.c_str());
            }
            else
            {
                rw::core::stdc::Snprintf(buffer, buflen, "%s", target->second.label_xneg.c_str());
            }
        }
        else
        {
            if (direction > 0)
            {
                rw::core::stdc::Snprintf(buffer, buflen, "%s", target->second.label_ypos.c_str());
            }
            else
            {
                rw::core::stdc::Snprintf(buffer, buflen, "%s", target->second.label_yneg.c_str());
            }
        }
        return true;
    }
    return false;
}
// 0x83888150
bool CACMorphParams::GetMorphTargetMin(float &min, Sk8::FE::eCaCState cacstate, Sk8::FE::eCaCMorphAxis axis) const
{
    MorphDataConstIter target = Find(cacstate);

    if (target != mData.end())
    {
        if (axis == Sk8::FE::eCaCMorphAxis_LeftX)
        {
            min = target->second.xMin;
        }
        else
        {
            min = target->second.yMin;
        }
        return true;
    }

    return false;
}
// 0x838881F8
bool CACMorphParams::GetMorphTargetMax(float &max, Sk8::FE::eCaCState cacstate, Sk8::FE::eCaCMorphAxis axis) const
{
    MorphDataConstIter target = Find(cacstate);

    if (target != mData.end())
    {
        if (axis == Sk8::FE::eCaCMorphAxis_LeftX)
        {
            max = target->second.xMax;
        }
        else
        {
            max = target->second.yMax;
        }
        return true;
    }

    return false;
}
// 0x838882A0
bool CACMorphParams::GetMorphTargetStep(float &step, Sk8::FE::eCaCState cacstate, Sk8::FE::eCaCMorphAxis axis) const
{
    MorphDataConstIter target = Find(cacstate);

    if (target != mData.end())
    {
        if (axis == Sk8::FE::eCaCMorphAxis_LeftX)
        {
            step = target->second.xStep;
        }
        else
        {
            step = target->second.yStep;
        }
        return true;
    }

    return false;
}
// 0x83888348
bool CACMorphParams::GetMorphDefault(float &defaultvalue, MORPH_ZONES zone) const
{
    MorphDataConstIter target = Find(zone);

    if (target != mData.end())
    {
        if (target->second.xZone == zone)
        {
            defaultvalue = target->second.xDefault;
        }
        else
        {
            defaultvalue = target->second.yDefault;
        }
        return true;
    }

    return false;
}
// 0x838883F8
MORPH_ZONES CACMorphParams::GetMorphZoneForTarget(Sk8::FE::eCaCState cacstate, Sk8::FE::eCaCMorphAxis axis) const
{
    MorphDataConstIter target = Find(cacstate);

    if (target != mData.end())
    {
        if (axis == Sk8::FE::eCaCMorphAxis_LeftX)
        {
            return target->second.xZone;
        }
        else
        {
            return target->second.yZone;
        }
    }

    return MZONE_NONE;
}
// 0x83888488
bool CACMorphParams::IsMorphTargetActive(Sk8::FE::eCaCState cacstate) const
{
    return Find(cacstate) != mData.end();
}
// 0x838884E0
CACMorphParams::MorphDataConstIter CACMorphParams::Find(MORPH_ZONES zone) const
{
    MorphDataConstIter iter = mData.begin();
    MorphDataConstIter enditer = mData.end();

    for (; iter != enditer; ++iter)
    {
        if (iter->second.xZone == zone || iter->second.yZone == zone)
        {
            return iter;
        }
    }

    return enditer;
}
// 0x838885B0
CACMorphParams::MorphDataConstIter CACMorphParams::Find(Sk8::FE::eCaCState cacstate) const
{
    return mData.find(cacstate);
}

} // namespace BE
} // namespace Sk8
