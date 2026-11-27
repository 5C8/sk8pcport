// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The reverb sound object: environmental reverb and flange presets and their transitions.

#ifndef AUDIO_SFXOBJ_SFXOBJ_REVERB_HPP
#define AUDIO_SFXOBJ_SFXOBJ_REVERB_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"
#include "audio/audiocore.h"
#include "nicotine/NFSMixerDefines.hpp"  // eMIXTABLEID
#include "generated/attribsys/classes/aud_flange.h"
#include "generated/attribsys/classes/aud_reverb.h"

namespace Sk8 {
namespace Audio {

class SFXCTL;

/// Sound object of the environmental reverb: picks reverb presets from the world painter and the
/// listener position, cross-fades between two reverbs (by time, distance or sphere) and drives the
/// flange effect.
class SFXObj_Reverb : public SFXObjBase
{
public:
    /// How a change of reverb preset is blended in.
    enum eType
    {
        RVRB_TRANS_TIME = 0,
        RVRB_TRANS_DIST = 1,
        RVRB_TRANS_SPHERE = 2,
        RVRB_TRANS_TYPE_MAX = 3,
    };

    /// The two reverb spheres of a sphere-to-sphere transition.
    enum eRvrbSphere
    {
        RS_0 = 0,
        RS_1 = 1,
        RS_MAX = 2,
    };

    /// A low-frequency oscillator: frequency, phase step, depth and current output.
    struct LFOParms
    {
        float freq;
        float dt;
        float depth;
        float out;
    };

    /// Flange effect settings: delay and notch filter with an LFO on each.
    struct FlangeParms
    {
        unsigned int patchid;
        float delaytime;
        float delayfeedback;
        float notchfreq;
        float notchgain;
        float notchQ;
        float wetdepth;
        float drydepth;
        LFOParms delaylfo;
        LFOParms notchlfo;
    };

    /// One active reverb: its preset attributes, runtime parameters, transition type and mix curve,
    /// LFOs, and transition timing.
    struct RvrbParms
    {
        Attrib::Gen::aud_reverb reverb;
        AudioCore::tEnvRvrbRuntimeParms errp;
        SFXObj_Reverb::eType type;
        eMIXTABLEID curve;
        SFXObj_Reverb::LFOParms notchlfo;
        SFXObj_Reverb::LFOParms delaylfo_0;
        SFXObj_Reverb::LFOParms delaylfo_1;
        SFXObj_Reverb::LFOParms panlfo;
        float start;
        float current;
        float length;
    };

    /// Kind of space the current reverb belongs to.
    enum eReverbCategory
    {
        eReverbCategory_None = 0,
        eReverbCategory_PipesAndTunnels = 1,
        eReverbCategory_Interiors = 2,
        eReverbCategory_Parkade = 3,
    };

protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    SFXObj_Reverb::RvrbParms mrvrb[2];
    Attrib::Class *mReverbClass;
    unsigned __int64 mActiveKey;
    unsigned __int64 mTargetKey;
    int mActiveIndex;
    int mTargetIndex;
    int mSphereIndex;
    tEmitterVolumeStatus *mpevs[2];
    AudioCore::tEnvRvrbPresetParms tpp;
    unsigned int tcount;
    tFlangePresetParms mFlangeAttrib[2];
    Attrib::Class *mFlangeClass;
    unsigned __int64 mFlangeKey[2];
    Attrib::Gen::aud_flange mFlange[2];

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_Reverb::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_Reverb();

    virtual ~SFXObj_Reverb();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void InitSFX();

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

    void InitializeFlange();

private:
    unsigned __int64 GetReverbKey();

    void VerbInit(int nverb, float fxlevel);

    void VerbUpdate(AudioCore::tEnvRvrbRuntimeParms *ptrp);

    void SetupWPVerb(unsigned __int64 newkey, SFXObj_Reverb::eType type);

    void ProcTimeTrans(float t);

    void ProcDistTrans(float t);

    void ProcSprhSphrTrans(float t);

    void ResetDistTrans();

    void PanTransition(int target, tEmitterVolumeStatus *pevsrc);

    void TestVerbs();

    int GetReverbID();

    SFXObj_Reverb::eReverbCategory GetReverbCategory();

    void UpdateNicotine();
};

extern unsigned __int64 verbs[24];

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_REVERB_HPP
