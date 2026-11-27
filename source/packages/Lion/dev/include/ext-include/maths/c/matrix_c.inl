// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMatrix: Lion's 4x4 matrix (C implementation of the inline functions).

// cVector is defined in ext-include/maths/vector.h; the former global PDB type header included this file after it. The include sits
// outside the guard so that including this file first still defines cMatrix after cVector (from the
// nested include).
#include "ext-include/maths/vector.h"  // cVector

#ifndef EXT_INCLUDE_MATHS_C_MATRIX_C_INL
#define EXT_INCLUDE_MATHS_C_MATRIX_C_INL

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/maths/qtrig.h"

/// 4x4 matrix stored as four cVector rows: the x, y and z axes and the translation (wa); points are
/// row vectors transformed as p.x * xa + p.y * ya + p.z * za + wa.
class cMatrix
{
public:
    cVector xa;
    cVector ya;
    cVector za;
    cVector wa;

    cMatrix(const cVector &, const cVector &, const cVector &, const cVector &);

    // 0x831D62C8: leaves the rows unset.
    cMatrix()
    {
    }

    // 0x831D62D0
    cMatrix &operator=(const cMatrix &aMatrix)
    {
        xa = aMatrix.xa;
        ya = aMatrix.ya;
        za = aMatrix.za;
        wa = aMatrix.wa;
        return *this;
    }

    // 0x831EDE58: w cleared.
    void SetAxisX(const cVector &aAxis)
    {
        xa = aAxis;
        xa.SetW(0.0f);
    }

    // 0x831D7D58
    void SetAxisX(const float aX, const float aY, const float aZ, const float aW)
    {
        xa.Set(aX, aY, aZ, aW);
    }

    // 0x831EDE80: w cleared.
    void SetAxisY(const cVector &aAxis)
    {
        ya = aAxis;
        ya.SetW(0.0f);
    }

    // 0x831D7D78
    void SetAxisY(const float aX, const float aY, const float aZ, const float aW)
    {
        ya.Set(aX, aY, aZ, aW);
    }

    // 0x831EDEB0: w cleared.
    void SetAxisZ(const cVector &aAxis)
    {
        za = aAxis;
        za.SetW(0.0f);
    }

    // 0x831D7D98
    void SetAxisZ(const float aX, const float aY, const float aZ, const float aW)
    {
        za.Set(aX, aY, aZ, aW);
    }

    // 0x831EB340: w set to 1.
    void SetAxisW(const cVector &aAxis)
    {
        wa = aAxis;
        wa.SetW(1.0f);
    }

    // 0x831D7E18
    void SetAxisW(const float aX, const float aY, const float aZ, const float aW)
    {
        wa.Set(aX, aY, aZ, aW);
    }

    // 0x831EB370: the translation row, w set to 1.
    void SetTrans(const cVector &aTrans)
    {
        wa.SetX(aTrans.GetX());
        wa.SetY(aTrans.GetY());
        wa.SetZ(aTrans.GetZ());
        wa.SetW(1.0f);
    }

    void SetTrans(const float, const float, const float);

    // 0x831D7DB0
    void SetXaxisX(const float aValue)
    {
        xa.SetX(aValue);
    }

    // 0x831DF5A8
    void SetXaxisY(const float aValue)
    {
        xa.SetY(aValue);
    }

    // 0x831DF5B0
    void SetXaxisZ(const float aValue)
    {
        xa.SetZ(aValue);
    }

    // 0x831DF5B8
    void SetXaxisW(const float aValue)
    {
        xa.SetW(aValue);
    }

    // 0x831DF5C0
    void SetYaxisX(const float aValue)
    {
        ya.Set(aValue, ya.GetY(), ya.GetZ(), ya.GetW());
    }

    // 0x831D7DB8
    void SetYaxisY(const float aValue)
    {
        ya.Set(ya.GetX(), aValue, ya.GetZ(), ya.GetW());
    }

    // 0x831DF5E0
    void SetYaxisZ(const float aValue)
    {
        ya.Set(ya.GetX(), ya.GetY(), aValue, ya.GetW());
    }

    // 0x831DF600
    void SetYaxisW(const float aValue)
    {
        ya.Set(ya.GetX(), ya.GetY(), ya.GetZ(), aValue);
    }

    // 0x831D7DD8
    void SetZaxisX(const float aValue)
    {
        za.Set(aValue, za.GetY(), za.GetZ(), za.GetW());
    }

    // 0x831D7DF8
    void SetZaxisY(const float aValue)
    {
        za.Set(za.GetX(), aValue, za.GetZ(), za.GetW());
    }

    // 0x831DF620
    void SetZaxisZ(const float aValue)
    {
        za.Set(za.GetX(), za.GetY(), aValue, za.GetW());
    }

    // 0x831DF640
    void SetZaxisW(const float aValue)
    {
        za.Set(za.GetX(), za.GetY(), za.GetZ(), aValue);
    }

    // 0x831E2EF8
    void SetWaxisX(const float aValue)
    {
        wa.Set(aValue, wa.GetY(), wa.GetZ(), wa.GetW());
    }

    // 0x831E2F18
    void SetWaxisY(const float aValue)
    {
        wa.Set(wa.GetX(), aValue, wa.GetZ(), wa.GetW());
    }

    // 0x831E2F38
    void SetWaxisZ(const float aValue)
    {
        wa.Set(wa.GetX(), wa.GetY(), aValue, wa.GetW());
    }

    // 0x831E2F58
    void SetWaxisW(const float aValue)
    {
        wa.Set(wa.GetX(), wa.GetY(), wa.GetZ(), aValue);
    }

    // 0x831D7D50 (map: inline, emitted in Gropers.obj)
    const cVector &GetAxisX() const
    {
        return xa;
    }

    // 0x831D7D70 (map: inline, emitted in Gropers.obj)
    const cVector &GetAxisY() const
    {
        return ya;
    }

    // 0x831D7D90 (map: inline, emitted in Gropers.obj)
    const cVector &GetAxisZ() const
    {
        return za;
    }

    // 0x831D2700 (map: inline, emitted in ParticleEmitterManager.obj)
    const cVector &GetAxisW() const
    {
        return wa;
    }

    void BuildTranslation(const cVector &);

    void BuildScale(const float);

    void BuildScale(const cVector &);

    /**
      \brief Builds a rotation from Euler angles (radians), with qcosf/qsinf; the translation row is
             cleared (w 1).
      \param aAngles  Rotation angles about x, y and z.
    */
    // 0x831EE770
    void BuildRotate(const cVector &aAngles)
    {
        const float angleX = aAngles.GetX();
        const float cosX = qcosf(angleX);
        const float angleY = aAngles.GetY();
        const float cosY = qcosf(angleY);
        const float angleZ = aAngles.GetZ();
        const float cosZ = qcosf(angleZ);
        const float sinX = qsinf(angleX);
        const float sinY = qsinf(angleY);
        const float sinZ = qsinf(angleZ);
        SetXaxisX(cosZ * cosY);
        SetXaxisY(-(sinZ * cosY));
        SetXaxisZ(sinY);
        SetXaxisW(0.0f);
        SetYaxisX(sinY * sinX * cosZ + sinZ * cosX);
        // The binary negates these products on their own and then adds them (fneg + fmadds, no fused
        // subtract), as with the negated terms held in locals.
        const float negSinZSinYSinX = -(sinZ * sinY * sinX);
        SetYaxisY(cosZ * cosX + negSinZSinYSinX);
        SetYaxisZ(-(sinX * cosY));
        SetYaxisW(0.0f);
        const float negSinYCosZCosX = -(sinY * cosZ * cosX);
        SetZaxisX(sinZ * sinX + negSinYCosZCosX);
        SetZaxisY(sinZ * sinY * cosX + sinX * cosZ);
        SetZaxisZ(cosY * cosX);
        SetZaxisW(0.0f);
        SetWaxisX(0.0f);
        SetWaxisY(0.0f);
        SetWaxisZ(0.0f);
        SetWaxisW(1.0f);
    }

    void BuildZero();

    // 0x831D7E30
    void BuildIdentity()
    {
        xa.Set(1.0f, 0.0f, 0.0f, 0.0f);
        ya.Set(0.0f, 1.0f, 0.0f, 0.0f);
        za.Set(0.0f, 0.0f, 1.0f, 0.0f);
        wa.Set(0.0f, 0.0f, 0.0f, 1.0f);
    }

    void BuildRotateX(const float);

    void BuildRotateY(const float);

    void BuildRotateZ(const float);

    void BuildScaleX(const float);

    void BuildScaleY(const float);

    void BuildScaleZ(const float);

    void BuildAxisAngle(const cVector &, const float);

    /**
      \brief this = aA * aB (each row of aA transformed by aB as a 4-component vector); either argument
             may be this matrix (the product goes through a local first).
      \param aA  Left matrix.
      \param aB  Right matrix.
    */
    // 0x831DA980
    void Mul(const cMatrix &aA, const cMatrix &aB)
    {
        cMatrix result;
        const cVector *srcRow = &aA.xa;
        cVector *destRow = &result.xa;
        for (int row = 0; row < 4; ++row, ++srcRow, ++destRow)
        {
            *destRow = cVector(
                srcRow->GetX() * aB.xa.GetX() + srcRow->GetY() * aB.ya.GetX() + srcRow->GetZ() * aB.za.GetX() + srcRow->GetW() * aB.wa.GetX(),
                srcRow->GetX() * aB.xa.GetY() + srcRow->GetY() * aB.ya.GetY() + srcRow->GetZ() * aB.za.GetY() + srcRow->GetW() * aB.wa.GetY(),
                srcRow->GetX() * aB.xa.GetZ() + srcRow->GetY() * aB.ya.GetZ() + srcRow->GetZ() * aB.za.GetZ() + srcRow->GetW() * aB.wa.GetZ(),
                srcRow->GetX() * aB.xa.GetW() + srcRow->GetY() * aB.ya.GetW() + srcRow->GetZ() * aB.za.GetW() + srcRow->GetW() * aB.wa.GetW());
        }
        *this = result;
    }

    cMatrix operator*(const cMatrix &) const;

    float Determinant3x3() const;

    cMatrix Invert3x3() const;

    cMatrix Invert4x3() const;

    void Normalise();

    // 0x831EB398: the rotation part transposed; the w column and the translation row are kept.
    cMatrix Transpose3x3() const
    {
        cMatrix result;
        result.xa.Set(xa.GetX(), ya.GetX(), za.GetX(), xa.GetW());
        result.ya.Set(xa.GetY(), ya.GetY(), za.GetY(), ya.GetW());
        result.za.Set(xa.GetZ(), ya.GetZ(), za.GetZ(), za.GetW());
        result.wa.Set(wa.GetX(), wa.GetY(), wa.GetZ(), wa.GetW());
        return result;
    }

    cMatrix Transpose() const;

    /**
      \brief Blends two matrices element by element: aTo * aWeight + aFrom * (1 - aWeight); the w column
             is then reset (0, 0, 0, 1). Either argument may be this matrix.
      \param aFrom    Matrix at weight 0.
      \param aTo      Matrix at weight 1.
      \param aWeight  Blend weight.
    */
    // 0x831F2DB8
    void Lerp(const cMatrix &aFrom, const cMatrix &aTo, const float aWeight)
    {
        // The x axis goes through the 3-component operators (its w is never read); the other rows
        // blend all four components and then overwrite w, as the binary's stores show. The products
        // are separate from the sums (no fused multiply-add), as with vector temporaries.
        const float fromWeight = 1.0f - aWeight;
        const cVector axisX = aTo.xa * aWeight + aFrom.xa * fromWeight;
        cVector to;
        cVector from;
        cVector axisY;
        to.Mul4(aTo.ya, aWeight);
        from.Mul4(aFrom.ya, fromWeight);
        axisY.Add4(to, from);
        cVector axisZ;
        to.Mul4(aTo.za, aWeight);
        from.Mul4(aFrom.za, fromWeight);
        axisZ.Add4(to, from);
        cVector axisW;
        to.Mul4(aTo.wa, aWeight);
        from.Mul4(aFrom.wa, fromWeight);
        axisW.Add4(to, from);
        SetAxisX(axisX);
        SetAxisY(axisY);
        SetAxisZ(axisZ);
        SetAxisW(axisW);
    }

    void Apply(const unsigned int, const cVector *);

    /**
      \brief Transforms a point: aDest = aSrc.x * xa + aSrc.y * ya + aSrc.z * za + wa (x, y, z only).
      \param aSrc   Point to transform.
      \param aDest  Receives the result; may be aSrc itself, so each component reads aSrc again
                    after the previous one has been stored.
    */
    // 0x837AC5C8
    void Apply(const cVector &aSrc, cVector &aDest) const
    {
        aDest.SetX(aSrc.GetX() * xa.GetX() + aSrc.GetY() * ya.GetX() + aSrc.GetZ() * za.GetX() + wa.GetX());
        aDest.SetY(aSrc.GetX() * xa.GetY() + aSrc.GetY() * ya.GetY() + aSrc.GetZ() * za.GetY() + wa.GetY());
        aDest.SetZ(aSrc.GetX() * xa.GetZ() + aSrc.GetY() * ya.GetZ() + aSrc.GetZ() * za.GetZ() + wa.GetZ());
    }

    /**
      \brief Transforms a point (see Apply(aSrc, aDest)).
      \param aVec  Point to transform.
      \return      The transformed point; its w component is left unset.
    */
    // 0x837AC540
    cVector Apply(const cVector &aVec) const
    {
        cVector result;
        Apply(aVec, result);
        return result;
    }

    // 0x831EB420: rotates a direction: aDest = aSrc.x * xa + aSrc.y * ya + aSrc.z * za (x, y, z).
    void ApplyAxes(const cVector &aSrc, cVector &aDest) const
    {
        aDest.SetX(aSrc.GetX() * xa.GetX() + aSrc.GetY() * ya.GetX() + aSrc.GetZ() * za.GetX());
        aDest.SetY(aSrc.GetX() * xa.GetY() + aSrc.GetY() * ya.GetY() + aSrc.GetZ() * za.GetY());
        aDest.SetZ(aSrc.GetX() * xa.GetZ() + aSrc.GetY() * ya.GetZ() + aSrc.GetZ() * za.GetZ());
    }

    // 0x831EB4A0
    cVector ApplyAxes(const cVector &aVec) const
    {
        cVector result;
        ApplyAxes(aVec, result);
        return result;
    }

    void ApplyInv(const cVector &, cVector &) const;

    cVector ApplyInv(const cVector &) const;

    void ApplyInvAxes(const cVector &, cVector &) const;

    cVector ApplyInvAxes(const cVector &) const;

    void ApplyPers(const cVector &, cVector &) const;

    cVector ApplyPers(const cVector &) const;

    // 0x831EDEE0: aDest = aSrc.x * xa + aSrc.y * ya + aSrc.z * za + aSrc.w * wa (all four).
    void Apply44(const cVector &aSrc, cVector &aDest) const
    {
        aDest.SetX(aSrc.GetX() * xa.GetX() + aSrc.GetY() * ya.GetX() + aSrc.GetZ() * za.GetX() + aSrc.GetW() * wa.GetX());
        aDest.SetY(aSrc.GetX() * xa.GetY() + aSrc.GetY() * ya.GetY() + aSrc.GetZ() * za.GetY() + aSrc.GetW() * wa.GetY());
        aDest.SetZ(aSrc.GetX() * xa.GetZ() + aSrc.GetY() * ya.GetZ() + aSrc.GetZ() * za.GetZ() + aSrc.GetW() * wa.GetZ());
        aDest.SetW(aSrc.GetX() * xa.GetW() + aSrc.GetY() * ya.GetW() + aSrc.GetZ() * za.GetW() + aSrc.GetW() * wa.GetW());
    }
};

#endif // EXT_INCLUDE_MATHS_C_MATRIX_C_INL
