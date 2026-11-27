// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionFog: Lion's depth fog for particles (a table of fog colours by distance).
/// The Lion library shipped without debug information: this header was rebuilt from the binary (mangled
/// names of the functions; the file name and the data member names are reconstructions; the members are
/// private as cParticleRender reads mEnabledFlag through IsEnabled; the layout comes from the code:
/// cLionFog::mSingleton is 0x814 bytes).

#ifndef LIONFOG_H
#define LIONFOG_H

#if defined _MSC_VER
    #pragma once
#endif

/// Singleton fog: up to ePLANE_LIMIT fog planes (colour, alpha = density) that BuildTable blends into a
/// 256-entry colour table by depth; cParticleRender::FogApply fades particle colours with GetFoggedRGBA.
class cLionFog
{
public:
    enum
    {
        ePLANE_LIMIT = 256,
    };

private:
    unsigned int mEnabledFlag;
    unsigned int mPlaneCount;
    float mScale;                       ///< Table entries per unit of depth (set by BuildTable).
    float mNearZ;
    float mFarZ;
    float mPlaneZ[256];
    unsigned int mPlaneRGBA[256];       ///< Plane colours; after BuildTable the fog colour table.

public:
    // 0x831F5808: the singleton is constant-initialized (its dynamic initializer only registers the
    // destructor with atexit).
    cLionFog()
    {
        mEnabledFlag = 0;
        mScale = 0.0f;
    }

    // 0x831F5820
    ~cLionFog()
    {
    }

    void Enable();

    void Disable();

    void SetPlaneZ(unsigned int, float);

    void SetPlaneRGBA(unsigned int, unsigned int);

    unsigned int GetFoggedRGBA(float, unsigned int);

    void BuildTable();

    // 0x831F38F8 (emitted in ParticleRender.obj)
    unsigned int IsEnabled() const
    {
        return mEnabledFlag;
    }

    // 0x831F3900 (emitted in ParticleRender.obj)
    static cLionFog *GetMe()
    {
        return &mSingleton;
    }

private:
    static cLionFog mSingleton;
};

#endif // LIONFOG_H
