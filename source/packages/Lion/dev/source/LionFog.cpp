// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionFog: the particle depth fog and its colour table.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions). LionFog.obj also emitted the inline cLionFog constructor and
/// destructor and cVector::FromU32/ToU32 (0x831F5828, 0x831F5890) first. In this binary nothing calls
/// Enable, Disable, SetPlaneZ, SetPlaneRGBA or BuildTable, and nothing sets mPlaneCount, mNearZ or mFarZ.

#include "lionfog.h"
#include "ext-include/maths/vector.h"

// The map puts the singleton in LionFog.obj; its dynamic initializer (0x841F8120) registers the empty
// destructor with atexit.
cLionFog cLionFog::mSingleton;

// 0x831F58F0
void cLionFog::Enable()
{
    mEnabledFlag = 1;
}

// 0x831F5900
void cLionFog::Disable()
{
    mEnabledFlag = 0;
}

/**
  \brief Sets the depth of a fog plane.
  \param aPlane  Plane index (ePLANE_LIMIT or more is ignored).
  \param aZ      Its depth.
*/
// 0x831F5910
void cLionFog::SetPlaneZ(unsigned int aPlane, float aZ)
{
    if (aPlane < ePLANE_LIMIT)
    {
        mPlaneZ[aPlane] = aZ;
    }
}

/**
  \brief Sets the colour of a fog plane.
  \param aPlane  Plane index (ePLANE_LIMIT or more is ignored).
  \param aRGBA   Packed colour (byte 0 red ... byte 3 alpha, the plane's density out of 128).
*/
// 0x831F5928
void cLionFog::SetPlaneRGBA(unsigned int aPlane, unsigned int aRGBA)
{
    if (aPlane < ePLANE_LIMIT)
    {
        mPlaneRGBA[aPlane] = aRGBA;
    }
}

/**
  \brief Fades a colour towards the fog colour at a depth.

         The table entry at (aZ - mNearZ) * mScale (clamped to 0..255) gives the fog colour; its alpha
         out of 128 is the weight, and the result's alpha fades towards 0 by the same weight.

  \param aZ     Depth of the coloured point.
  \param aRGBA  Packed colour.
  \return       The fogged colour; aRGBA itself in front of mNearZ.
*/
// 0x831F5940
unsigned int cLionFog::GetFoggedRGBA(float aZ, unsigned int aRGBA)
{
    const float depth = aZ - mNearZ;

    if (depth >= 0.0f)
    {
        int entry = (int)(mScale * depth);

        if (entry >= 255)
        {
            entry = 255;
        }
        else if (entry <= 0)
        {
            entry = 0;
        }

        cVector colour;
        colour.FromU32(aRGBA);

        cVector fog;
        fog.FromU32(mPlaneRGBA[entry]);

        const float weight = fog.GetW() * (1.0f / 128.0f);
        fog.SetW(0.0f);

        cVector fogged;
        fogged.Lerp4(colour, fog, weight);

        return fogged.ToU32();
    }

    return aRGBA;
}

/**
  \brief Turns the plane colours into the 256-entry fog colour table.

         Each plane is blended over the previous ones by its alpha (out of 128), the alphas adding up to
         at most 128; the table then samples the blended planes evenly from the first to the last
         (linear between neighbours) and replaces mPlaneRGBA. Last, mScale maps mNearZ..mFarZ onto the
         table. Without planes nothing changes.
*/
// 0x831F5AC0
void cLionFog::BuildTable()
{
    enum { kTableSize = 256 };

    if (mPlaneCount == 0)
    {
        return;
    }

    cVector planes[ePLANE_LIMIT];
    planes[0].FromU32(mPlaneRGBA[0]);

    for (unsigned int plane = 1; plane < mPlaneCount; ++plane)
    {
        cVector colour;
        colour.FromU32(mPlaneRGBA[plane]);

        float alpha = planes[plane - 1].GetW() + colour.GetW();

        if (alpha >= 128.0f)
        {
            alpha = 128.0f;
        }

        planes[plane].Lerp4(planes[plane - 1], colour, colour.GetW() * (1.0f / 128.0f));
        planes[plane].SetW(alpha);
    }

    const float step = (float)(mPlaneCount - 1) * (1.0f / kTableSize);
    float position = 0.0f;

    for (int entry = 0; entry < kTableSize; ++entry)
    {
        const int below = (int)position;
        int above = below + 1;

        if (above >= ePLANE_LIMIT)
        {
            above = ePLANE_LIMIT - 1;
        }

        cVector colour;
        colour.Lerp4(planes[below], planes[above], position - (float)below);
        mPlaneRGBA[entry] = colour.ToU32();

        position += step;
    }

    mScale = (float)kTableSize / (mFarZ - mNearZ);
}
