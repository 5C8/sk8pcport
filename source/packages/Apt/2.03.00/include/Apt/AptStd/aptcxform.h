// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptCXForm: the color transformation of the Apt (Flash) interpreter, and the color helpers it is
/// made of.

#ifndef APTSTD_APTCXFORM_H
#define APTSTD_APTCXFORM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aptdefine.h"
#include "DogmaAllocator.h"

// The color transformations of the movie data (packed ARGB words, float arrays); defined in the Apt
// library's private headers (the PDB has forward references only).
struct AptFloatArrayCXForm;
struct AptUint32CXForm;

/// The base of the color helpers: one ARGB color packed in a word (8 bytes with the vtable pointer).
/// Types moved here from the former global PDB type header (strip60); members as the Skate 1 PDB lists them, bodies as
/// Apt 3.02.02 AptCXForm.h (without APT_USE_FLASH_COLOR_RANGE). Copy assignment is the compiler's.
struct AptColorHelper
{
    enum AptColorValue
    {
        Alpha = 0,
        Red = 1,
        Green = 2,
        Blue = 3,
    };

protected:
    unsigned int mnVal;  // A in the top byte, then R, G, B

public:
    // 0x839E4A38
    explicit AptColorHelper()
        : mnVal(0)
    {
    }

    // 0x839E2120
    virtual ~AptColorHelper()
    {
    }

    void CopyFromFloatArray(const float *paCXForm);

    int GetValue(AptColorHelper::AptColorValue eColor) const;

    float GetValuef(AptColorHelper::AptColorValue eColor) const;

    void CopyToFloatArray4(float *fColorArray) const;
};

/// The color operations of the helpers; scale_factor is the limit of a component (255 here).
/// Constructors and copy assignment are the compiler's. Members without an address were not emitted
/// in the binary (the reference bodies; not verifiable).
template <int scale_factor>
struct AptColorHelperTemplate : public AptColorHelper
{
    enum
    {
        SCALE_FACTOR = scale_factor,
    };

    // 0x839F0F78: AptColorHelperTemplate<255>
    virtual ~AptColorHelperTemplate()
    {
    }

    /**
      \brief Sets one component from a float, truncated and clamped to 0..255.
      \param eColor  The component.
      \param fVal    The value.
    */
    // 0x839FC208: AptColorHelperTemplate<255>
    void SetValuef(AptColorHelper::AptColorValue eColor, float fVal)
    {
        SetValue(eColor, (int)fVal);
    }

    // 0x839FC260: AptColorHelperTemplate<255>
    float GetValuef(AptColorHelper::AptColorValue eColor) const
    {
        return (float)GetValue(eColor);
    }

    // 0x839F0F88: AptColorHelperTemplate<255>
    void Copy(const AptColorHelperTemplate<scale_factor> *pNewColor)
    {
        mnVal = pNewColor->mnVal;
    }

    /**
      \brief One component, 0..255 (eColor * 8 selects its byte, counted from the top).
      \param eColor  The component.
      \return        Its value.
    */
    // 0x839F2188: AptColorHelperTemplate<255>
    int GetValue(AptColorHelper::AptColorValue eColor) const
    {
        return (mnVal & (0xFF000000u >> ((int)eColor << 3))) >> ((3 - (int)eColor) << 3);
    }

    // 0x839F0F98: AptColorHelperTemplate<255>
    void SetValue(unsigned int nVal)
    {
        mnVal = nVal;
    }

    /**
      \brief Sets one component, clamped to 0..255.
      \param eColor  The component.
      \param nVal    The value.
    */
    void SetValue(AptColorHelper::AptColorValue eColor, int nVal)
    {
        nVal = nVal < 0 ? 0 : nVal;
        nVal = nVal > 255 ? 255 : nVal;
        mnVal = (mnVal & ~(0xFF000000u >> (eColor << 3))) | (nVal << ((3 - eColor) << 3));
    }

    void CopyToUint32ARGB(unsigned int *nColor) const
    {
        *nColor = mnVal;
    }

    void CopyToUint32RGBA(unsigned int *nColor) const
    {
        *nColor = ((mnVal & 0x00FFFFFF) << 8) | (mnVal & 0xFF000000) >> 24;
    }

    // 0x839F0FA0: AptColorHelperTemplate<255>
    void CopyFromUint32ARGB(const unsigned int *nColor)
    {
        mnVal = *nColor;
    }

    int GetA() const
    {
        return (int)((mnVal & 0xFF000000) >> 24);
    }

    int GetR() const
    {
        return (int)((mnVal & 0x00FF0000) >> 16);
    }

    int GetG() const
    {
        return (int)((mnVal & 0x0000FF00) >> 8);
    }

    int GetB() const
    {
        return (int)(mnVal & 0x000000FF);
    }

    unsigned int *GetUint32ARGBMember()
    {
        return &mnVal;
    }

    unsigned int GetUint32RGBA() const
    {
        return mnVal;
    }

    unsigned int GetUint32ARGB() const
    {
        return mnVal;
    }

    float GetAf() const
    {
        return (float)((mnVal & 0xFF000000) >> 24) / 255.f;
    }

    float GetRf() const
    {
        return (float)((mnVal & 0x00FF0000) >> 16) / 255.f;
    }

    float GetGf() const
    {
        return (float)((mnVal & 0x0000FF00) >> 8) / 255.f;
    }

    float GetBf() const
    {
        return (float)(mnVal & 0x000000FF) / 255.f;
    }
};

/// A color "scale", multiplied with a color by a transformation. Every member is the compiler's
/// (constructor 0x839FC598, destructor 0x839F2AF8, copy assignment 0x83A00450).
struct AptColorHelperScale : public AptColorHelperTemplate<255>
{
};

/// A color "translate", added to a color by a transformation. Every member is the compiler's
/// (constructor 0x839FC5F8, destructor 0x839F2B08, copy assignment 0x83A00460).
struct AptColorHelperTranslate : public AptColorHelperTemplate<255>
{
};

/// A Flash color transformation (16 bytes): an ARGB scale, multiplied with a color, and an ARGB translate, added to
/// it. Copy constructor, copy assignment (0x83A06BA0: copies both values, not the helpers' vtable pointers) and
/// destructor are the compiler's (PDB attribute compgenx).
struct AptCXForm
{
    AptColorHelperScale scale;
    AptColorHelperTranslate translate;

    AptCXForm(AptUint32CXForm *);

    AptCXForm(AptFloatArrayCXForm *);

    AptCXForm(AptCXForm *);

    // 0x83A01348: leaves both values cleared (the helpers' constructors).
    AptCXForm()
    {
    }

    void AptCXFormCopy(const AptCXForm *);

    void AptFloatArrayCXFormCopy(const AptFloatArrayCXForm *);

    void AptUint32CXFormCopy(const AptUint32CXForm *);

    // 0x83A01370: from the non-GC pool
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    // 0x83A01380
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);
};

#endif // APTSTD_APTCXFORM_H
