// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE cubic splines: a value (and its 2D and 3D vector forms) that moves along a cubic from its
/// current value and derivative to a desired value and derivative over a duration.

#ifndef ICE_RUNTIME_COMMON_ICEPOINT_H
#define ICE_RUNTIME_COMMON_ICEPOINT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/icelist.h"
#include "ICE/runtime/common/icemath.h"  // eICE_CUBIC_STATE, eICE_CUBIC_FLAGS

namespace ICE {

struct Vector2;
struct Vector3;

/// One spline-driven value: current value and derivative, the desired value and derivative it
/// moves to, the cubic's coefficients, elapsed time and duration of the move, its state
/// (eICE_CUBIC_STATE: resting, in progress, or a new spline to build) and flags (eICE_CUBIC_FLAGS).
class Cubic1D
{
    float mVal;
    float mDVal;
    float mValDesired;
    float mDValDesired;
    float mCoeff[4];
    float mTime;
    float mDuration;
    short mState;
    short mFlags;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    // 0x839337C0
    // The defaults are the ones ICETake's Cubics array is built with (re-evaluated splines of one second).
    Cubic1D(short type = eICE_RE_EVALUATE, float dur = 1.0f)
    : mVal(0.0f),
      mDVal(0.0f),
      mValDesired(0.0f),
      mDValDesired(0.0f),
      mTime(0.0f),
      mDuration(dur),
      mState(eICE_RESTING),
      mFlags(type)
    {
        mCoeff[0] = 0.0f;
        mCoeff[1] = 0.0f;
        mCoeff[2] = 0.0f;
        mCoeff[3] = 0.0f;
    }

    void Update(float seconds);

    // 0x83933800
    void Snap()
    {
        mVal = mValDesired;
        mDVal = mDValDesired;
        mState = eICE_RESTING;
    }

    // 0x83933820
    // Changing an end point of the spline makes it rebuild its coefficients on the next update.
    void SetVal(float v)
    {
        mVal = v;
        if (v != mValDesired)
            mState = eICE_NEWSPLINE;
    }

    // 0x83933840
    void SetDVal(float v)
    {
        mDVal = v;
        if (v != mDValDesired)
            mState = eICE_NEWSPLINE;
    }

    // 0x83933860
    void SetValDesired(float v)
    {
        mValDesired = v;
        if (v != mVal)
            mState = eICE_NEWSPLINE;
    }

    // 0x83933880
    void SetDValDesired(float v)
    {
        mDValDesired = v;
    }

    // 0x83933888
    void SetDuration(float t)
    {
        mDuration = t;
    }

    void SetState(short);

    void SetFlags(short);

    float GetDuration();

    // 0x83933890
    float GetVal() const
    {
        return mVal;
    }

    float GetVal(float t) const;

    // 0x83933898
    float GetDVal() const
    {
        return mDVal;
    }

    float GetDVal(float t) const;

    // 0x839338A0
    float GetValDesired() const
    {
        return mValDesired;
    }

    // 0x839338A8
    float GetDValDesired() const
    {
        return mDValDesired;
    }

    void MakeCoeffs();

    int HasArrived() const;
};

/// A 2D spline: one Cubic1D per component of a Vector2.
class Cubic2D
{
public:
    Cubic1D x;
    Cubic1D y;

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    Cubic2D(short, const Vector2 *);

    Cubic2D(short, float);

    void Update(float fSeconds);

    int HasArrived() const;

    void Snap();

    void SetVal(const Vector2 *pV);

    // 0x839338B0
    void SetVal(float vx, float vy)
    {
        x.SetVal(vx);
        y.SetVal(vy);
    }

    void SetDVal(const Vector2 *pV);

    // 0x839338E0
    void SetDVal(float vx, float vy)
    {
        x.SetDVal(vx);
        y.SetDVal(vy);
    }

    void SetValDesired(const Vector2 *pV);

    // 0x83933910
    void SetValDesired(float vx, float vy)
    {
        x.SetValDesired(vx);
        y.SetValDesired(vy);
    }

    void SetDValDesired(const Vector2 *pV);

    // 0x83933940
    void SetDValDesired(float vx, float vy)
    {
        x.SetDValDesired(vx);
        y.SetDValDesired(vy);
    }

    void GetVal(Vector2 *pV, float t) const;

    void GetVal(Vector2 *pV) const;

    void GetDVal(Vector2 *pV, float t) const;

    void GetDVal(Vector2 *pV) const;

    void GetValDesired(Vector2 *pV) const;

    void GetDValDesired(Vector2 *pV) const;

    void SetDuration(const Vector2 *pV);

    // 0x83933950
    void SetDuration(float tx, float ty)
    {
        x.SetDuration(tx);
        y.SetDuration(ty);
    }

    void SetDuration(float);

    void SetState(short);

    void SetFlags(short);

    void MakeCoeffs();
};

/// A 3D spline: one Cubic1D per component of a Vector3 (camera positions and targets).
class Cubic3D
{
public:
    Cubic1D x;
    Cubic1D y;
    Cubic1D z;

    static void *operator new(unsigned int, void *);

    // 0x83933960
    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "Cubic3D");
    }

    static void operator delete(void *, void *);

    // 0x83933970
    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    Cubic3D(short, const Vector3 *);

    // 0x83933978
    Cubic3D(short type, float dur)
    : x(type, dur),
      y(type, dur),
      z(type, dur)
    {
    }

    void Update(float fSeconds);

    int HasArrived() const;

    void Snap();

    void SetVal(const Vector3 *pV);

    // 0x83933A18
    void SetVal(float vx, float vy, float vz)
    {
        x.SetVal(vx);
        y.SetVal(vy);
        z.SetVal(vz);
    }

    void SetDVal(const Vector3 *pV);

    // 0x83933A60
    void SetDVal(float vx, float vy, float vz)
    {
        x.SetDVal(vx);
        y.SetDVal(vy);
        z.SetDVal(vz);
    }

    void SetValDesired(const Vector3 *pV);

    // 0x83933AA8
    void SetValDesired(float vx, float vy, float vz)
    {
        x.SetValDesired(vx);
        y.SetValDesired(vy);
        z.SetValDesired(vz);
    }

    void SetDValDesired(const Vector3 *pV);

    // 0x83933AF0
    void SetDValDesired(float vx, float vy, float vz)
    {
        x.SetDValDesired(vx);
        y.SetDValDesired(vy);
        z.SetDValDesired(vz);
    }

    void GetVal(Vector3 *pV, float t) const;

    void GetVal(Vector3 *pV) const;

    void GetDVal(Vector3 *pV, float t) const;

    void GetDVal(Vector3 *pV) const;

    void GetValDesired(Vector3 *pV) const;

    void GetDValDesired(Vector3 *pV) const;

    void SetDuration(const Vector3 *pV);

    // 0x83933B00
    void SetDuration(float tx, float ty, float tz)
    {
        x.SetDuration(tx);
        y.SetDuration(ty);
        z.SetDuration(tz);
    }

    void SetDuration(float);

    void SetState(short);

    void SetFlags(short);

    void MakeCoeffs();
};

} // namespace ICE

#endif // ICE_RUNTIME_COMMON_ICEPOINT_H
