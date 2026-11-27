// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionLightBehaviour: the settings of one Lion light (a key frame of a cLionLightDescriptor).
/// The Lion library shipped without debug information and the Skate 1 PDB has no Lights type: the class
/// and member function names come from the mangled names, the layout from the code (132 bytes: GetSize,
/// cLionLightDescriptor::BehaviourAdd), the member names from gLionLightBehaviourTokens ("DIR", "POS",
/// "RGBA0" ...); the header name and the other member names are reconstructions (UNPROVEN).

#ifndef LIONLIGHTBEHAVIOUR_H
#define LIONLIGHTBEHAVIOUR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/common/colour.h"
#include "ext-include/common/keytable.h"
#include "ext-include/maths/vector.h"
#include "liontokeniser.h"
#include "particlewaveform.h"

class cLionLightDescriptor;
class cLionTokenTable;

/// One light's settings: direction, position, an intensity waveform, size and cone, and two colours the
/// light blends between by the waveform (mRGBA, the result, is what is rendered). Its operator= is
/// compiler-generated (0x831E3B48).
class cLionLightBehaviour
{
public:
    cVector mDir;
    cVector mPos;
    cParticleWaveForm mWave;                    ///< Tokens "TYPE", "BASE", "PHASE" ... "CLAMPMAX_VARIANCE".
    float mInnerSize;
    float mOuterSize;
    float mConeAngle;
    float mIntensityBase;
    float mIntensityVariance;
    cColour8 mRGBA0;
    cColour8 mRGBA1;
    cColour8 mRGBA;                             ///< mRGBA0 to mRGBA1 by the waveform (Update).
    cLionLightBehaviour *mpNext;                ///< Next key frame of the descriptor.

    void Init();

    void DeInit();

    unsigned int GetSize();

    void Render(cLionLightDescriptor *);

    void CloneInit(const cLionLightBehaviour *);

    void Lerp(const cLionLightBehaviour &, const cLionLightBehaviour &, float);

    static const cLionTokenTable *GetpTokenTable();
};

/// Names of the waveform types (cParticleWaveForm::eTYPE_*) for the "TYPE" token.
extern sKeyString gLionLightBehaviourWaveTypeStrings[8];

/// The members of cLionLightBehaviour the text sets (eLMT_NONE terminated).
extern sLionMemberToken gLionLightBehaviourTokens[23];

/// Table of gLionLightBehaviourWaveTypeStrings.
extern cKeyStringTable gLionLightBehaviourWaveTypeTokenTable;

#endif // LIONLIGHTBEHAVIOUR_H
