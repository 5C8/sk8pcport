// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_Reverb: the environmental reverb and flange sound object (presets from the world
/// painter or the reverb emitter volumes, and the time, distance and sphere-to-sphere transitions).

#include "sfxobj_reverb.hpp"

#include <new>

#include "audio/audiosystem.h"
#include "audio/SFXCTL/sfxctl.hpp"
#include "generated/attribsys/classes/aud_emitter.h"
#include "generated/attribsys/classes/aud_reverb_test.h"
#include "presentation/presentation.h"
#include "rw/math/vpu.h"
#include "xcore/impl/print.h"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<AudioCore, DynamicMemorySingletonTypeTraits<AudioCore> > AudioCoreSingleton;

/// Key of the "test" collection of aud_reverb_test (Attrib::StringToKey("test")): the debug switch that
/// replaces the world painter's reverb with one chosen by number (TestVerbs).
#define REVERB_TEST_COLLECTION_KEY 0xAC1B42053C24CF44ull

enum
{
    // Flange patch ids AudioCore takes: 0x4000 selects the second flange, any other id the first.
    kFlangePatch0 = 0x2000,
    kFlangePatch0Preset = 0x3000,
    kFlangePatch1 = 0x4000,

    // Outputs of this object's mixer preset (read in ProcessUpdate).
    kMixOutFlange0Dry = 0,
    kMixOutFlange0Wet = 1,
    kMixOutFlange1Dry = 2,
    kMixOutFlange1Wet = 3,
    kMixOutGlobalReverbVolume = 4,

    // Mixer inputs that tell the mix which kind of space the reverb belongs to (UpdateNicotine).
    kMixInPipesAndTunnels = 0,
    kMixInInteriors = 1,
    kMixInParkade = 2
};

SndBase::TypeInfo SFXObj_Reverb::s_TypeInfo = { 96, "SFXObj_Reverb", &SndBase::s_TypeInfo, SFXObj_Reverb::CreateObject };

/// Collection keys of the aud_reverb presets, by aud_reverb_test ReverbType - 1 (TestVerbs).
unsigned __int64 verbs[24] = {
    0xa2782d75a971cc8cull,
    0x407afa1d6c7cead8ull,
    0x676210d762d14388ull,
    0x9572128efda5c188ull,
    0x68a9e6020df2076dull,
    0x2c230a8614c360ebull,
    0xf84aca4e713dbcaeull,
    0x40109dd42ca2ff94ull,
    0x138da6eb38a4f705ull,
    0x51decb0978657bd2ull,
    0xbeefc8e3de04fbaeull,
    0xa40cd7a77e6c6572ull,
    0xd2659bde9978cc0bull,
    0x47ca971217c8a2e5ull,
    0xd91803a45ed11e5eull,
    0xc1b2248f0522a937ull,
    0x9339f7b7e0fe2167ull,
    0xeeff7316bf288e8ull,
    0xa8a5222e887419fcull,
    0x5f6f54244bf057f2ull,
    0xdd0b4df2d9681029ull,
    0x8e7b8d05e04c7bdfull,
    0x5754cd40481a8eb4ull,
    0xe0255966a05deed2ull
};

// 0x829213B0
SndBase::TypeInfo *SFXObj_Reverb::GetTypeInfo() const
{
    return &SFXObj_Reverb::s_TypeInfo;
}

// 0x829213C0
const char *SFXObj_Reverb::GetTypeName() const
{
    return SFXObj_Reverb::s_TypeInfo.typeName;
}

/**
  \brief Creates a reverb object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x82943DB0
SndBase *SFXObj_Reverb::CreateObject(unsigned int allocator)
{
    if (allocator != 0)
    {
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_Reverb), s_TypeInfo.typeName, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_Reverb;
    }
    else
    {
        SFXObj_Reverb *reverb = new (kMemCategory_Audio, "SFXObj_Reverb", EA::Allocator::MEM_PERM) SFXObj_Reverb;
        if (reverb != NULL)
            return reverb;
    }

    return NULL;
}

// 0x82928628
SFXObj_Reverb::SFXObj_Reverb()
{
}

// 0x82921438
SFXObj_Reverb::~SFXObj_Reverb()
{
}

// 0x829214D0
int SFXObj_Reverb::GetController(int Index)
{
    return -1;
}

// 0x829214E0
void SFXObj_Reverb::AttachController(SFXCTL *psfxctl)
{
}

/**
  \brief Switches the mixer output on, makes the first reverb preset active in both slots at full and
         silent level, and sets up the flanges.
*/
// 0x82953A80
void SFXObj_Reverb::InitSFX()
{
    SndBase::InitSFX();

    mReverbClass = Attrib::Database::Get().GetClass(Attrib::Gen::aud_reverb::ClassKey());
    mActiveKey = mReverbClass->GetFirstCollection();

    Attrib::Gen::aud_reverb verb1(mActiveKey, 0);
    mrvrb[0].reverb = verb1;
    mrvrb[1].reverb = verb1;

    mTargetKey = mActiveKey;
    mpevs[0] = NULL;
    mpevs[1] = NULL;
    mActiveIndex = 0;
    mTargetIndex = 0;
    mSphereIndex = 0;
    VerbInit(0, 1.0f);
    VerbInit(1, 0.0f);
    tcount = 0;
    InitializeFlange();
}

/**
  \brief Loads the first two aud_flange presets and sends them to the two flanges of the audio core.
*/
// 0x82943E98
void SFXObj_Reverb::InitializeFlange()
{
    mFlangeClass = Attrib::Database::Get().GetClass(Attrib::Gen::aud_flange::ClassKey());
    mFlangeKey[0] = mFlangeClass->GetFirstCollection();
    mFlangeKey[1] = mFlangeClass->GetNextCollection(mFlangeKey[0]);

    Attrib::Gen::aud_flange flng0(mFlangeKey[0], 0);
    Attrib::Gen::aud_flange flng1(mFlangeKey[1], 0);
    mFlange[0] = flng0;
    mFlange[1] = flng1;

    tFlangePresetParms parms;

    parms.patchid = kFlangePatch0Preset;
    parms.delaytime = flng0.delay_time();
    parms.delayfeedback = flng0.delay_feedback();
    parms.notchfreq = flng0.notch_frequency();
    parms.notchgain = flng0.notch_gain();
    parms.notchQ = flng0.notch_q();
    parms.wetdepth = 0.0f;
    parms.drydepth = 0.0f;
    parms.delaylfo.cycletime = 1.0f / flng0.delay_lfo_freq();
    parms.delaylfo.curtime = 0.0f;
    parms.delaylfo.depth = flng0.delay_lfo_depth();
    parms.delaylfo.base = parms.delaytime;
    parms.delaylfo.maxrange = parms.delaytime;
    parms.delaylfo.out = 0.0f;
    parms.notchlfo.cycletime = 1.0f / flng0.notch_lfo_freq();
    parms.notchlfo.curtime = 0.0f;
    parms.notchlfo.depth = flng0.notch_lfo_depth();
    parms.notchlfo.base = parms.notchfreq;
    parms.notchlfo.maxrange = parms.notchfreq;
    parms.notchlfo.out = 0.0f;
    AudioCoreSingleton::Get().SetFlangeParms(0, &parms);

    parms.patchid = kFlangePatch1;
    parms.delaytime = flng1.delay_time();
    parms.delayfeedback = flng1.delay_feedback();
    parms.notchfreq = flng1.notch_frequency();
    parms.notchgain = flng1.notch_gain();
    parms.notchQ = flng1.notch_q();
    parms.wetdepth = 0.0f;
    parms.drydepth = 0.0f;
    parms.delaylfo.cycletime = 1.0f / flng1.delay_lfo_freq();
    parms.delaylfo.curtime = 0.0f;
    parms.delaylfo.depth = flng1.delay_lfo_depth();
    parms.delaylfo.base = parms.delaytime;
    parms.delaylfo.maxrange = parms.delaytime;
    parms.delaylfo.out = 0.0f;
    parms.notchlfo.cycletime = 1.0f / flng1.notch_lfo_freq();
    parms.notchlfo.curtime = 0.0f;
    parms.notchlfo.depth = flng1.notch_lfo_depth();
    parms.notchlfo.base = parms.notchfreq;
    parms.notchlfo.maxrange = parms.notchfreq;
    parms.notchlfo.out = 0.0f;
    // The patch argument is 0 here too; AudioCore picks the flange by parms.patchid.
    AudioCoreSingleton::Get().SetFlangeParms(0, &parms);
}

/**
  \brief Debug: targets the reverb preset that aud_reverb_test's ReverbType selects.
*/
// 0x82928730
void SFXObj_Reverb::TestVerbs()
{
    Attrib::Gen::aud_reverb_test rvt(REVERB_TEST_COLLECTION_KEY, 0);

    unsigned __int64 key = verbs[rvt.ReverbType() - 1];
    if (mActiveKey != key)
        mTargetKey = key;
}

/**
  \brief Sends reverb preset nverb (from its aud_reverb attributes) to the audio core and resets that
         reverb's run-time parameters and LFOs from it.
  \param nverb    The reverb slot (0 or 1).
  \param fxlevel  The level the reverb starts at.
*/
// 0x829445F0
void SFXObj_Reverb::VerbInit(int nverb, float fxlevel)
{
    tpp.inst = nverb;
    tpp.fxlevel = fxlevel;
    tpp.fxgain = mrvrb[nverb].reverb.Env_Gain_In();
    tpp.notch_freq = mrvrb[nverb].reverb.Env_Notch_Frequency();
    tpp.notch_gain = mrvrb[nverb].reverb.Env_Notch_Gain();
    tpp.notch_Q = mrvrb[nverb].reverb.Env_Notch_Q();
    tpp.send_reverb = mrvrb[nverb].reverb.Env_Send_Reverb();
    tpp.send_delay_0 = mrvrb[nverb].reverb.Env_Send_Delay_0();
    tpp.send_delay_1 = mrvrb[nverb].reverb.Env_Send_Delay_1();
    tpp.predelay_time = mrvrb[nverb].reverb.Reverb_PreDelay_Time();
    tpp.predelay_fbgain = mrvrb[nverb].reverb.Reverb_PreDelay_FeedBack();
    tpp.reverb_time = mrvrb[nverb].reverb.Reverb_Model1_Time();
    tpp.reverb_size = mrvrb[nverb].reverb.Reverb_Model1_Size();
    tpp.reverb_brightness = mrvrb[nverb].reverb.Reverb_Model1_Brightness();
    tpp.reverb_gain = mrvrb[nverb].reverb.Reverb_Model1_OutGain();

    // The reverb's left and right outputs and the two delays are panned to fixed positions (left
    // 270 degrees, right 90 degrees); the preset's pan attributes are not used.
    tpp.left_lpf_freq = mrvrb[nverb].reverb.Reverb_Left_LPF_Frequency();
    tpp.left_hpf_freq = mrvrb[nverb].reverb.Reverb_Left_HPF_Frequency();
    tpp.left_gain = mrvrb[nverb].reverb.Reverb_Left_Gain();
    tpp.left_panazimuth = 270.0f;
    tpp.left_panradius = 1.0f;
    tpp.left_lfe_level = 0.5f;
    tpp.right_lpf_freq = mrvrb[nverb].reverb.Reverb_Right_LPF_Frequency();
    tpp.right_hpf_freq = mrvrb[nverb].reverb.Reverb_Right_HPF_Frequency();
    tpp.right_gain = mrvrb[nverb].reverb.Reverb_Right_Gain();
    tpp.right_panazimuth = 90.0f;
    tpp.right_panradius = 1.0f;
    tpp.right_lfe_level = 0.5f;
    tpp.delay_0_time = mrvrb[nverb].reverb.Delay_0_Delay_Time();
    tpp.delay_0_fbgain = mrvrb[nverb].reverb.Delay_0_Delay_Feedback();
    tpp.delay_0_lpf_freq = mrvrb[nverb].reverb.Delay_0_LPF_Frequency();
    tpp.delay_0_hpf_freq = mrvrb[nverb].reverb.Delay_0_HPF_Frequency();
    tpp.delay_0_gain = mrvrb[nverb].reverb.Delay_0_Gain();
    tpp.delay_0_panazimuth = 270.0f;
    tpp.delay_0_panradius = 1.0f;
    tpp.delay_0_lfe_level = 0.5f;
    tpp.delay_1_time = mrvrb[nverb].reverb.Delay_1_Delay_Time();
    tpp.delay_1_fbgain = mrvrb[nverb].reverb.Delay_1_Delay_Feedback();
    tpp.delay_1_lpf_freq = mrvrb[nverb].reverb.Delay_1_LPF_Frequency();
    tpp.delay_1_hpf_freq = mrvrb[nverb].reverb.Delay_1_HPF_Frequency();
    tpp.delay_1_gain = mrvrb[nverb].reverb.Delay_1_Gain();
    tpp.delay_1_panazimuth = 90.0f;
    tpp.delay_1_panradius = 1.0f;
    tpp.delay_1_lfe_level = 0.5f;

    mrvrb[nverb].errp.notch_freq = tpp.notch_freq;
    mrvrb[nverb].errp.left_gain = 1.0f;
    mrvrb[nverb].errp.left_panazimuth = tpp.left_panazimuth;
    mrvrb[nverb].errp.right_gain = 1.0f;
    mrvrb[nverb].errp.right_panazimuth = tpp.right_panazimuth;
    mrvrb[nverb].errp.delay_0_time = tpp.delay_0_time;
    mrvrb[nverb].errp.delay_0_panazimuth = tpp.delay_0_panazimuth;
    mrvrb[nverb].errp.delay_1_time = tpp.delay_1_time;
    mrvrb[nverb].errp.delay_1_panazimuth = tpp.delay_1_panazimuth;

    mrvrb[nverb].notchlfo.depth = mrvrb[nverb].reverb.Env_Notch_LFO_Depth();
    mrvrb[nverb].notchlfo.freq = mrvrb[nverb].reverb.Env_Notch_LFO_Frequency();
    mrvrb[nverb].panlfo.depth = mrvrb[nverb].reverb.Delay_Pan_LFO_Depth();
    mrvrb[nverb].panlfo.freq = mrvrb[nverb].reverb.Delay_Pan_LFO_Frequency();
    mrvrb[nverb].delaylfo_0.depth = mrvrb[nverb].reverb.Delay_0_LFO_Depth();
    mrvrb[nverb].delaylfo_0.freq = mrvrb[nverb].reverb.Delay_0_LFO_Frequency();
    mrvrb[nverb].delaylfo_1.depth = mrvrb[nverb].reverb.Delay_1_LFO_Depth();
    mrvrb[nverb].delaylfo_1.freq = mrvrb[nverb].reverb.Delay_1_LFO_Frequency();

    tpp.notch_freq_lfodepth = mrvrb[nverb].reverb.Env_Notch_LFO_Depth();
    tpp.notch_freq_lfofreq = mrvrb[nverb].reverb.Env_Notch_LFO_Frequency();
    tpp.delay_0_pan_lfodepth = mrvrb[nverb].reverb.Delay_Pan_LFO_Depth();
    tpp.delay_0_pan_lfofreq = mrvrb[nverb].reverb.Delay_Pan_LFO_Frequency();
    tpp.delay_0_time_lfodepth = mrvrb[nverb].reverb.Delay_0_LFO_Depth();
    tpp.delay_0_time_lfofreq = mrvrb[nverb].reverb.Delay_0_LFO_Frequency();
    tpp.delay_1_time_lfodepth = mrvrb[nverb].reverb.Delay_1_LFO_Depth();
    tpp.delay_1_time_lfofreq = mrvrb[nverb].reverb.Delay_1_LFO_Frequency();
    // Both delays share the one pan LFO.
    tpp.delay_1_pan_lfodepth = tpp.delay_0_pan_lfodepth;
    tpp.delay_1_pan_lfofreq = tpp.delay_0_pan_lfofreq;

    AudioCoreSingleton::Get().SetupReverb(&tpp);
}

/**
  \brief Sends the run-time parameters of reverb ptrp->inst to the audio core: its level, and gains, delay
         times and notch frequency from its preset (the delays at fixed pans).
  \param ptrp  The parameters to fill and send; inst and the left/right pans are set by the caller.
*/
// 0x829453A8
void SFXObj_Reverb::VerbUpdate(AudioCore::tEnvRvrbRuntimeParms *ptrp)
{
    ptrp->fxlevel = mrvrb[ptrp->inst].errp.fxlevel;
    ptrp->left_gain = mrvrb[ptrp->inst].reverb.Reverb_Left_Gain();
    ptrp->right_gain = mrvrb[ptrp->inst].reverb.Reverb_Right_Gain();
    ptrp->delay_0_panazimuth = 270.0f;
    ptrp->delay_0_time = mrvrb[ptrp->inst].reverb.Delay_0_Delay_Time();
    ptrp->delay_1_panazimuth = 90.0f;
    ptrp->delay_1_time = mrvrb[ptrp->inst].reverb.Delay_1_Delay_Time();
    ptrp->notch_freq = mrvrb[ptrp->inst].reverb.Env_Notch_Frequency();
    AudioCoreSingleton::Get().UpdateReverb(ptrp);
}

/**
  \brief The reverb preset the world painter wants at the listener (or the debug test preset).
  \return  The aud_reverb collection key, 0 when there is none.
*/
// 0x82928828
unsigned __int64 SFXObj_Reverb::GetReverbKey()
{
    unsigned __int64 key = 0;

    Attrib::Gen::aud_reverb_test rvt(REVERB_TEST_COLLECTION_KEY, 0);
    if (rvt.UseTest())
    {
        TestVerbs();
        key = mTargetKey;
    }
    else
    {
        const AudioPresentation::GlobalData *pGlobalData = Presentation::Get()->GetAudioPresentation().GetGlobalData();
        if (pGlobalData != NULL)
            key = pGlobalData->reverbKey;
    }

    return key;
}

/**
  \brief Starts a transition to reverb preset newkey: loads it into the free slot at level 0.
  \param newkey  The aud_reverb collection key.
  \param type    How the transition is driven.
*/
// 0x82945600
void SFXObj_Reverb::SetupWPVerb(unsigned __int64 newkey, SFXObj_Reverb::eType type)
{
    mTargetKey = newkey;
    // The other of the two slots.
    mTargetIndex = (mActiveIndex - 1) & 1;

    Attrib::Gen::aud_reverb verb(newkey, 0);
    mrvrb[mTargetIndex].reverb = verb;
    mrvrb[mTargetIndex].type = type;
    VerbInit(mTargetIndex, 0.0f);
    mrvrb[mTargetIndex].current = 0.0f;
    mrvrb[mTargetIndex].length = 1.0f;
    mrvrb[mTargetIndex].errp.inst = mTargetIndex;
}

/**
  \brief Picks the reverb for the listener's position (reverb emitter volumes first, else the world
         painter) and starts or runs the transition to it.
  \param t  Time since the last update.
*/
// 0x829564E0
void SFXObj_Reverb::UpdateParams(float t)
{
    if (Presentation::Get() == NULL)
        return;

    ++tcount;
    UpdateNicotine();

    if (mActiveKey == mTargetKey)
    {
        tEmitterVolumeStatus *pVolume = AudioSystemSingleton::Get().GetCurrentReverbVolume(NULL);
        if (pVolume == NULL)
        {
            // Outside every reverb volume: follow the world painter, fading in time.
            mpevs[0] = NULL;
            mpevs[1] = NULL;
            unsigned __int64 key = GetReverbKey();
            if (key != 0 && mActiveKey != key)
                SetupWPVerb(key, RVRB_TRANS_TIME);
        }
        else if (mpevs[0] == NULL)
        {
            // Entered a reverb volume: fade to its reverb by distance into it.
            mpevs[0] = pVolume;
            Attrib::Gen::aud_emitter emitter(pVolume->key, 0);
            SetupWPVerb(emitter.reverbType().GetCollectionKey(), RVRB_TRANS_DIST);
            mSphereIndex = mTargetIndex;
        }
        else
        {
            tEmitterVolumeStatus *pInnerVolume = AudioSystemSingleton::Get().GetCurrentReverbVolume(pVolume);
            if (pInnerVolume != NULL)
            {
                // Inside two overlapping reverb volumes: cross-fade between their reverbs.
                Attrib::Gen::aud_emitter emitterA(pVolume->key, 0);
                Attrib::Gen::aud_emitter emitterB(pInnerVolume->key, 0);
                unsigned __int64 keyA = emitterA.reverbType().GetCollectionKey();
                unsigned __int64 keyB = emitterB.reverbType().GetCollectionKey();
                if (keyA == keyB)
                {
                    if (mActiveKey == keyA)
                    {
                        // #line: the binary prints from line 507.
#line 507
                        XCORE_PRINT("Audio", "Inside Two Reverb Spheres - SAME KIND, Update: %d\n", tcount);
                        mTargetIndex = mActiveIndex;
                        return;
                    }

                    SetupWPVerb(keyA, RVRB_TRANS_SPHERE);
                    mpevs[1] = pVolume;
                }
                else if (mActiveKey == keyA)
                {
                    SetupWPVerb(keyB, RVRB_TRANS_SPHERE);
                    mpevs[1] = pInnerVolume;
                }
                else
                {
                    SetupWPVerb(keyA, RVRB_TRANS_SPHERE);
                    mpevs[1] = pVolume;
                }
            }
            else if (mpevs[0]->distance > 0.0f && mSphereIndex == mActiveIndex)
            {
                // Leaving the volume: fade back to the world painter's reverb.
                unsigned __int64 key = GetReverbKey();
                if (key != 0)
                {
                    SetupWPVerb(key, RVRB_TRANS_DIST);
                    mSphereIndex = mActiveIndex;
                }
            }
        }

        VerbInit(mActiveIndex, 1.0f);
        InitializeFlange();
    }
    else
    {
        // A transition is running.
        switch (mrvrb[mTargetIndex].type)
        {
        case RVRB_TRANS_TIME:
            ProcTimeTrans(t);
            break;
        case RVRB_TRANS_DIST:
            ProcDistTrans(t);
            break;
        case RVRB_TRANS_SPHERE:
            ProcSprhSphrTrans(t);
            break;
        default:
            mTargetIndex = mActiveIndex;
            break;
        }
    }
}

/**
  \brief Runs a timed transition: raises the target reverb's level over its length and lowers the
         active one's; the target becomes active at full level.
  \param t  Time since the last update.
*/
// 0x82945738
void SFXObj_Reverb::ProcTimeTrans(float t)
{
    mrvrb[mTargetIndex].current += t;
    mrvrb[mTargetIndex].errp.fxlevel = mrvrb[mTargetIndex].current / mrvrb[mTargetIndex].length;

    float activeLevel;
    if (mrvrb[mTargetIndex].errp.fxlevel >= 1.0f)
    {
        mrvrb[mTargetIndex].errp.fxlevel = 1.0f;
        activeLevel = 0.0f;
    }
    else
    {
        activeLevel = 1.0f - mrvrb[mTargetIndex].errp.fxlevel;
    }
    mrvrb[mActiveIndex].errp.fxlevel = activeLevel;

    AudioCore::tEnvRvrbRuntimeParms trp;
    trp.inst = mTargetIndex;
    trp.left_panazimuth = 270.0f;
    trp.right_panazimuth = 90.0f;
    VerbUpdate(&trp);
    trp.inst = mActiveIndex;
    VerbUpdate(&trp);

    if (mrvrb[mTargetIndex].errp.fxlevel >= 1.0f)
    {
        mActiveIndex = mTargetIndex;
        mActiveKey = mTargetKey;
    }
}

/**
  \brief Runs a distance transition: the reverb level follows how far the listener is into the reverb
         volume; at its edge the transition ends (or is undone when the listener left).
  \param t  Time since the last update (unused).
*/
// 0x82953BE8
void SFXObj_Reverb::ProcDistTrans(float t)
{
    tEmitterVolumeStatus *pVolume = AudioSystemSingleton::Get().GetCurrentReverbVolume(NULL);
    tEmitterVolumeStatus *pInnerVolume = AudioSystemSingleton::Get().GetCurrentReverbVolume(pVolume);

    if (pVolume == NULL)
    {
        ResetDistTrans();
        return;
    }

    if (mpevs[0] != pVolume)
    {
        if (pInnerVolume != NULL)
        {
            if (mpevs[0] != pInnerVolume)
            {
                ResetDistTrans();
                return;
            }
        }
        else
        {
            // Another volume of the same emitter.
            if (mpevs[0]->key != pVolume->key)
            {
                ResetDistTrans();
                return;
            }
            mpevs[0] = pVolume;
        }
    }

    mrvrb[mSphereIndex].current = mpevs[0]->distance;
    if (mrvrb[mSphereIndex].current == 0.0f)
    {
        // At the volume's edge: finish the transition into it, or back out of it.
        if (mTargetIndex == mSphereIndex)
        {
            mActiveIndex = mTargetIndex;
            mActiveKey = mTargetKey;
        }
        else
        {
            mTargetKey = mActiveKey;
            mTargetIndex = mActiveIndex;
        }

        AudioCore::tEnvRvrbRuntimeParms trp;
        mrvrb[mActiveIndex].errp.fxlevel = 1.0f;
        int otherIndex = (mActiveIndex - 1) & 1;
        trp.left_panazimuth = 270.0f;
        trp.right_panazimuth = 90.0f;
        mrvrb[otherIndex].errp.fxlevel = 0.0f;
        trp.inst = mActiveIndex;
        VerbUpdate(&trp);
        trp.inst = otherIndex;
        VerbUpdate(&trp);
    }
    else
    {
        PanTransition(mSphereIndex, mpevs[0]);
    }
}

/**
  \brief Runs a transition between two overlapping reverb volumes, by the listener's distance into the
         second one.
  \param t  Time since the last update (unused).
*/
// 0x82953E10
void SFXObj_Reverb::ProcSprhSphrTrans(float t)
{
    tEmitterVolumeStatus *pVolume = AudioSystemSingleton::Get().GetCurrentReverbVolume(NULL);
    tEmitterVolumeStatus *pInnerVolume = AudioSystemSingleton::Get().GetCurrentReverbVolume(pVolume);

    if (pVolume == NULL)
    {
        InitSFX();
        return;
    }

    if (pInnerVolume == NULL)
    {
        // Left one of the two volumes: settle on the reverb of the one still around the listener.
        if (mpevs[0] != pVolume)
            mpevs[0] = mpevs[1];

        Attrib::Gen::aud_emitter emitterA(mpevs[0]->key, 0);
        if (mActiveKey == emitterA.reverbType().GetCollectionKey())
        {
            mrvrb[mActiveIndex].errp.fxlevel = 1.0f;
            mrvrb[mTargetIndex].errp.fxlevel = 0.0f;
        }
        else
        {
            mrvrb[mTargetIndex].errp.fxlevel = 1.0f;
            mrvrb[mActiveIndex].errp.fxlevel = 0.0f;
        }

        AudioCore::tEnvRvrbRuntimeParms trp;
        trp.inst = mTargetIndex;
        trp.left_panazimuth = 270.0f;
        trp.right_panazimuth = 90.0f;
        VerbUpdate(&trp);
        trp.inst = mActiveIndex;
        VerbUpdate(&trp);

        mpevs[1] = NULL;
        mTargetKey = mActiveKey;
        mTargetIndex = mActiveIndex;
        mSphereIndex = mActiveIndex;
        return;
    }

    if ((mpevs[0] != pVolume && mpevs[0] != pInnerVolume) || (mpevs[1] != pVolume && mpevs[1] != pInnerVolume))
    {
        // Not the two volumes the transition started in.
        InitSFX();
        return;
    }

    if (mpevs[0]->key == mpevs[1]->key)
    {
        // Both volumes belong to the same emitter: stay on the active reverb.
        AudioCore::tEnvRvrbRuntimeParms trp;
        mrvrb[mActiveIndex].errp.fxlevel = 1.0f;
        mrvrb[mTargetIndex].errp.fxlevel = 0.0f;
        trp.inst = mTargetIndex;
        trp.left_panazimuth = 270.0f;
        trp.right_panazimuth = 90.0f;
        VerbUpdate(&trp);
        trp.inst = mActiveIndex;
        VerbUpdate(&trp);

        mSphereIndex = mActiveIndex;
        mTargetKey = mActiveKey;
        mTargetIndex = mActiveIndex;
    }
    else if (mpevs[1]->distance == 0.0f)
    {
        // Fully inside the second volume: its reverb becomes the active one.
        AudioCore::tEnvRvrbRuntimeParms trp;
        mrvrb[mActiveIndex].errp.fxlevel = 0.0f;
        mrvrb[mTargetIndex].errp.fxlevel = 1.0f;
        trp.inst = mTargetIndex;
        trp.left_panazimuth = 270.0f;
        trp.right_panazimuth = 90.0f;
        VerbUpdate(&trp);
        trp.inst = mActiveIndex;
        VerbUpdate(&trp);

        mpevs[0] = mpevs[1];
        mpevs[1] = NULL;
        mActiveKey = mTargetKey;
        mActiveIndex = mTargetIndex;
        mSphereIndex = mTargetIndex;
    }
    else
    {
        mrvrb[mTargetIndex].current = mpevs[1]->distance;
        PanTransition(mTargetIndex, mpevs[1]);
    }
}

/**
  \brief Ends a distance transition at once: completes it if the listener was going into the volume,
         otherwise returns to the active reverb.
*/
// 0x82945888
void SFXObj_Reverb::ResetDistTrans()
{
    AudioCore::tEnvRvrbRuntimeParms trp;
    trp.left_panazimuth = 270.0f;
    trp.right_panazimuth = 90.0f;

    if (mSphereIndex == mActiveIndex)
    {
        trp.inst = mActiveIndex;
        mrvrb[mActiveIndex].errp.fxlevel = 0.0f;
        mrvrb[mTargetIndex].errp.fxlevel = 1.0f;
        VerbUpdate(&trp);
        trp.inst = mTargetIndex;
        VerbUpdate(&trp);
        mActiveIndex = mTargetIndex;
        mActiveKey = mTargetKey;
    }
    else
    {
        trp.inst = mTargetIndex;
        mrvrb[mTargetIndex].errp.fxlevel = 0.0f;
        mrvrb[mActiveIndex].errp.fxlevel = 1.0f;
        VerbUpdate(&trp);
        trp.inst = mActiveIndex;
        VerbUpdate(&trp);
        mTargetIndex = mActiveIndex;
        mTargetKey = mActiveKey;
    }

    mpevs[0] = NULL;
    mpevs[1] = NULL;
}

/**
  \brief Cross-fades reverb target with the other one by its transition fraction, panning target's
         left and right outputs toward the direction of the reverb volume from the skater's board.
  \param target  The reverb slot fading in.
  \param pevsrc  The reverb volume the listener is in.
*/
// 0x829459E8
void SFXObj_Reverb::PanTransition(int target, tEmitterVolumeStatus *pevsrc)
{
    using namespace rw::math::vpu;

    const AudioPresentation::SkaterData *pSkater;
    if (pevsrc == NULL || pevsrc->pVolume == NULL
        || (pSkater = Presentation::Get()->GetAudioPresentation().GetLocalSkater()) == NULL)
    {
        InitSFX();
        return;
    }

    int otherIndex = (target - 1) & 1;

    // Directions on the ground plane (x, z): from the board to the volume, and the board's heading.
    Vector2 volumePos(pevsrc->pVolume->pos[0], pevsrc->pVolume->pos[2]);
    Vector2 vnormpos = Normalize(volumePos - Vector2(pSkater->boardPos.X(), pSkater->boardPos.Z()));
    Vector2 vNormRef = Normalize(Vector2(pSkater->boardLook.X(), pSkater->boardLook.Z()));

    float dot = Clamp(Dot(vnormpos, vNormRef), VecFloat(-1.0f), VecFloat(1.0f));
    float angle = ACos(VecFloat(dot)) * 180.0f / rw::math::fpu::PI;    // degrees between the two, 0..180
    float side = Cross(vnormpos, vNormRef);                             // which side of the heading

    float leftOffset = angle - 270.0f;
    float rightOffset = 90.0f - angle;
    if (side > 0.0f)
    {
        if (angle > 270.0f)
            rightOffset = (360.0f - angle) + 90.0f;
    }
    else if (angle < 90.0f)
    {
        leftOffset = angle + 90.0f;
    }

    // Move the outputs from their usual pans (left 270, right 90) as the transition advances.
    float fraction = mrvrb[target].current;
    float rightPan = 90.0f - fraction * rightOffset;
    float leftPan = fraction * leftOffset + 270.0f;
    if (rightPan > 360.0f)
        rightPan -= 360.0f;
    if (rightPan < 0.0f)
        rightPan += 360.0f;
    if (leftPan > 360.0f)
        leftPan -= 360.0f;
    if (leftPan < 0.0f)
        leftPan += 360.0f;

    AudioCore::tEnvRvrbRuntimeParms trp;
    mrvrb[target].errp.fxlevel = 1.0f - fraction;
    trp.left_panazimuth = leftPan;
    trp.inst = target;
    trp.right_panazimuth = rightPan;
    mrvrb[otherIndex].errp.fxlevel = fraction;
    VerbUpdate(&trp);
    trp.left_panazimuth = 270.0f;
    trp.right_panazimuth = 90.0f;
    trp.inst = otherIndex;
    VerbUpdate(&trp);
}

/**
  \brief Sends the levels of this object's mixer outputs to the flanges and the global reverb.
*/
// 0x82945E20
void SFXObj_Reverb::ProcessUpdate()
{
    // Mixer outputs are 0..kDMixInputMax.
    float flange0Dry = (float)GetDMixOutput(kMixOutFlange0Dry, Nicotine::DMixIO::DMX_VOL) * (1.0f / kDMixInputMax);
    float flange0Wet = (float)GetDMixOutput(kMixOutFlange0Wet, Nicotine::DMixIO::DMX_VOL) * (1.0f / kDMixInputMax);
    float flange1Dry = (float)GetDMixOutput(kMixOutFlange1Dry, Nicotine::DMixIO::DMX_VOL) * (1.0f / kDMixInputMax);
    float flange1Wet = (float)GetDMixOutput(kMixOutFlange1Wet, Nicotine::DMixIO::DMX_VOL) * (1.0f / kDMixInputMax);

    AudioCoreSingleton::Get().SetFlangeDry(kFlangePatch0, flange0Dry);
    AudioCoreSingleton::Get().SetFlangeWet(kFlangePatch0, flange0Wet);
    AudioCoreSingleton::Get().SetFlangeDry(kFlangePatch1, flange1Dry);
    AudioCoreSingleton::Get().SetFlangeWet(kFlangePatch1, flange1Wet);
    AudioCoreSingleton::Get().UpdateFlange(NULL);

    float reverbVolume = (float)GetDMixOutput(kMixOutGlobalReverbVolume, Nicotine::DMixIO::DMX_VOL) * (1.0f / kDMixInputMax);
    AudioCoreSingleton::Get().SetGlobalReverbVolume(reverbVolume);
}

/**
  \brief The ID attribute of the active reverb preset.
*/
// 0x829214E8
int SFXObj_Reverb::GetReverbID()
{
    return mrvrb[mActiveIndex].reverb.ID();
}

/**
  \brief The kind of space the active reverb preset belongs to, by its ID.
*/
// 0x82921560
SFXObj_Reverb::eReverbCategory SFXObj_Reverb::GetReverbCategory()
{
    SFXObj_Reverb::eReverbCategory category = eReverbCategory_None;

    switch (mrvrb[mActiveIndex].reverb.ID())
    {
    case 6:
    case 7:
    case 8:
    case 14:
    case 15:
    case 22:
        category = eReverbCategory_PipesAndTunnels;
        break;
    case 9:
    case 13:
        category = eReverbCategory_Interiors;
        break;
    case 10:
        category = eReverbCategory_Parkade;
        break;
    }

    return category;
}

/**
  \brief Tells the mixer which kind of space the active reverb is (one input at full level).
*/
// 0x82921688
void SFXObj_Reverb::UpdateNicotine()
{
    Set3DMix_Input(kMixInPipesAndTunnels, 0);
    Set3DMix_Input(kMixInInteriors, 0);
    Set3DMix_Input(kMixInParkade, 0);

    SFXObj_Reverb::eReverbCategory category = GetReverbCategory();
    if (category == eReverbCategory_PipesAndTunnels)
        Set3DMix_Input(kMixInPipesAndTunnels, kDMixInputMax);
    else if (category == eReverbCategory_Interiors)
        Set3DMix_Input(kMixInInteriors, kDMixInputMax);
    else if (category == eReverbCategory_Parkade)
        Set3DMix_Input(kMixInParkade, kDMixInputMax);
}

} // namespace Audio
} // namespace Sk8
