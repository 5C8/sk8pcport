// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptCXForm: Flash colour transforms (AptCXForm) and their packed ARGB colour helpers, built
/// without APT_USE_FLASH_COLOR_RANGE (one byte per channel).
/// Apt.lib shipped without debug info: this file was rebuilt from the binary; Apt 3.02.02
/// AptObject/AptCXForm.cpp is the model and gives the definition order.

#include <string.h>

#include "_Apt.h"
#include "AptStd/aptcxform.h"

/**
  \brief Packs four floats (0..1, ARGB) into the colour.
  \param paCXForm  The four channels.
*/
// 0x839E4A50
void AptColorHelper::CopyFromFloatArray(const float *paCXForm)
{
    unsigned int nTmp = (unsigned int)(paCXForm[0] * 255.f);
    mnVal = (mnVal & 0x00ffffff) | (nTmp << 24);
    nTmp = (unsigned int)(paCXForm[1] * 255.f);
    mnVal = (mnVal & 0xff00ffff) | (nTmp << 16);
    nTmp = (unsigned int)(paCXForm[2] * 255.f);
    mnVal = (mnVal & 0xffff00ff) | (nTmp << 8);
    nTmp = (unsigned int)(paCXForm[3] * 255.f);
    mnVal = (mnVal & 0xffffff00) | (nTmp << 0);
}

/**
  \brief Unpacks the colour into four floats (0..1, ARGB).
  \param fColorArray  Gets the four channels.
*/
// 0x839FC9F8
void AptColorHelper::CopyToFloatArray4(float *fColorArray) const
{
    fColorArray[0] = GetValuef(Alpha);
    fColorArray[1] = GetValuef(Red);
    fColorArray[2] = GetValuef(Green);
    fColorArray[3] = GetValuef(Blue);
}

/**
  \brief One channel as a float.
  \param eColor  The channel.
  \return        Its value, 0..1.
*/
// 0x839F2F20
float AptColorHelper::GetValuef(AptColorValue eColor) const
{
    return GetValue(eColor) / 255.f;
}

/**
  \brief One channel (eColor * 8 selects its byte, counted from the top).
  \param eColor  The channel.
  \return        Its value, 0..255.
*/
// 0x839E4AF8
int AptColorHelper::GetValue(AptColorValue eColor) const
{
    return (mnVal & (0xff000000u >> ((int)eColor << 3))) >> ((3 - (int)eColor) << 3);
}

/**
  \brief Copies a colour transform (or leaves this one cleared).
  \param pCXForm  The transform, or NULL.
*/
// 0x839FCA78
AptCXForm::AptCXForm(AptCXForm *pCXForm)
{
    AptCXFormCopy(pCXForm);
}

/**
  \brief Makes a colour transform from a float array one (or leaves it cleared).
  \param pFloatCXForm  The transform, or NULL.
*/
// 0x839FCAC8
AptCXForm::AptCXForm(AptFloatArrayCXForm *pFloatCXForm)
{
    AptFloatArrayCXFormCopy(pFloatCXForm);
}

/**
  \brief Makes a colour transform from a packed one (or leaves it cleared).
  \param pUintCXForm  The transform, or NULL.
*/
// 0x839FCB30
AptCXForm::AptCXForm(AptUint32CXForm *pUintCXForm)
{
    AptUint32CXFormCopy(pUintCXForm);
}

/**
  \brief Copies a colour transform (all 16 bytes); NULL leaves this one as it is.
  \param pCXForm  The transform.
*/
// 0x839E4B20
void AptCXForm::AptCXFormCopy(const AptCXForm *pCXForm)
{
    if (pCXForm != NULL)
    {
        memcpy(this, pCXForm, sizeof(AptCXForm));
    }
}

/**
  \brief Copies a float array colour transform; NULL leaves this one as it is.
  \param pCXForm  The transform.
*/
// 0x839E4B50
void AptCXForm::AptFloatArrayCXFormCopy(const AptFloatArrayCXForm *pCXForm)
{
    if (pCXForm != NULL)
    {
        scale.CopyFromFloatArray(pCXForm->scale);
        translate.CopyFromFloatArray(pCXForm->translate);
    }
}

/**
  \brief Copies a packed colour transform; NULL leaves this one as it is.
  \param pCXForm  The transform.
*/
// 0x839F2F68
void AptCXForm::AptUint32CXFormCopy(const AptUint32CXForm *pCXForm)
{
    if (pCXForm != NULL)
    {
        scale.CopyFromUint32ARGB(&pCXForm->nScale);
        translate.CopyFromUint32ARGB(&pCXForm->nBias);
    }
}
