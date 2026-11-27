// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The crowd sound object: crowd ambience and the crowd's reactions (cheers, ohhs, applause) to the skater's score.

#ifndef AUDIO_SFXOBJ_SFXOBJ_CROWD_HPP
#define AUDIO_SFXOBJ_SFXOBJ_CROWD_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"
#include "generated/attribsys/classes/aud_crowds.h"
#include "audio/States/state_crowd.hpp"
#include "audio/sk8_aems_crowds.h"
namespace Csis {

class C_crowd_ambience;
class C_crowd_behaviour;

} // namespace Csis

namespace Sk8 {
namespace Audio {

class CSTATE_Base;
class CSTATE_Crowd;
class SFXCTL;
class SFXCTL_3DCrowdPos;

/// Interpolates the crowd intensity between the score envelopes of an attribute (PointNegGraphData4 graphs).
class EnvelopeInterpolator
{
    Attrib::TAttrib<Sk8::PointNegGraphData4> mEnvelopes;

public:
    EnvelopeInterpolator(Attrib::TAttrib<Sk8::PointNegGraphData4> envelopes);

    bool GetInterpolatedValue(float y, float x, float &outIntensity);

private:
    bool GetEnvelopeValue(Sk8::PointNegGraphData4 &envData, float inTime, float &outValue);

    void FindNearestEnvelopes(float score, int &lowerEnvelope, int &higherEnvelope, float &skew);
};

/// Sound object of a crowd: plays its ambience and behaviour (cheer, ohh, anticipation, applause and
/// negative reaction) from the scores of the skater it watches, tuned from the aud_crowds attributes.
class SFXObj_Crowd : public SFXObjBase
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:   friend class CSTATEMGR_Crowd;   // CSTATEMGR_Crowd::CheckConfigVars sets the tuning members (same line: keeps the line numbers)
    CSTATE_Crowd *mpCrowdState;
    SFXCTL_3DCrowdPos *mpSFXCTLPosition;
    bool mEnableAmbience;
    bool mEnableBehaviour;
    Csis::C_crowd_behaviour *mpCrowdBehaviour;
    Csis::C_crowd_ambience *mpCrowdAmbience;
    Attrib::Gen::aud_crowds mAttribCrowds;
    int mPreviousScore;
    int mPreviousWipedOutScore;
    double mPreviousScoreTime;
    int mLastScore;
    int mLastWipedOutScore;
    double mLastScoreTime;
    bool mQuiet;
    int mSkaterID;
    int mPodID;
    int crowd_ambience_volume;
    int common_parms_Volume;
    int common_parms_Azimuth;
    int common_parms_Pitch;
    int common_parms_DryVolume;
    int common_parms_WetVolume;
    int common_parms_Lopass;
    int common_parms_Hipass;
    int Speed;
    int intensity;
    int cheer;
    int ohh;
    int pC_cheer_volume;
    int pC_ohh_volume;
    int nPC_cheer_volume;
    int nPC_ohh_volume;
    int skater;
    int anticipation_Start;
    int anticipation_Stop;
    int anticipation_Volume;
    int applause_Volume;
    int negative_reax;
    int venueSize;
    int neg_reax_volume;
    int distance;
    int crowd_group_size;
    float mArenaVolumeMult;
    bool mbWasCheer;
    bool mbWasOhh;
    int mCheerIntensity;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828B9848
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_Crowd::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_Crowd();

    virtual ~SFXObj_Crowd();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    CSTATE_Crowd *GetCrowdState();

    virtual void SetupSFX(CSTATE_Base *StateBase);

    virtual void InitSFX();

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

    virtual void Detach();

    // 0x829576E8
    bool IsQuiet()
    {
        return mQuiet || GetScaledVolume(common_parms_Volume) == 0;
    }

    void PlayCrowdSound(int skaterID, int score, int wipedOutScore, int scaledScore);

    void StartCrowd();

    void StopCrowd();

    void SetPodID(int id);

    void PlayCheer(int score, int cheer, int scaledScore);

    void PlayOhh(int ohh, int wipedOutScore);

    void PlayNegativeReax(int reax);

private:
    virtual void Destroy();

    bool CrowdLoaded();

    bool CrowdStarted();

    void HandleAmbience();

    void HandleBehaviour();

    void UpdateEnvelopeValues();

    bool CalcCheerIntensityForScore(float score, double time, float &intensity);

    bool CalcOhhIntensityForScore(float score, double time, float &intensity);

    float CalcIntensity();

    /**
      \brief Scales a tuning value of the crowd's aud_crowds attributes to a range.
      \param key       Attribute key of the tuning value (a float, 0 to 1).
      \param maxRange  Value the tuning value 1 maps to.
      \param intVal    Value returned when the attribute is missing.
      \return          The tuning value times maxRange, truncated.
    */
    // 0x8292A4D8
    int TuneFromAttribulator(unsigned __int64 key, float maxRange, int intVal)
    {
        Attrib::TAttrib<float> tuningVal;
        Attrib::Attribute tuningValAttribute;

        if (mAttribCrowds.GetBase().Lookup(key, tuningValAttribute))
        {
            tuningVal = tuningValAttribute;
            intVal = (int)(tuningVal.Get(0) * maxRange);
        }

        return intVal;
    }

    /**
      \brief Scales a volume by the crowd's mixer volume.
      \param unscaledvol  Volume before mixing.
      \return             unscaledvol times the mixer output (0 to 32767 for 0 to 1).
    */
    // 0x82909120
    int GetScaledVolume(int &unscaledvol)
    {
        // Mixer output 1 is the small-crowd volume, output 2 the one of every other crowd.
        int mixOutput = 2;

        if (mpCrowdState != NULL && mpCrowdState->GetCrowdType() == eSmallCrowd)
            mixOutput = 1;
        return (int)(unscaledvol * (SndBase::GetDMixOutput(mixOutput, Nicotine::DMixIO::DMX_VOL) * (1.0f / 32767.0f)));
    }

    /// The crowd's azimuth from the mixer (output 0); the parameter is unused.
    // 0x829091E8
    int GetAzimuth(int &azimuth)
    {
        return SndBase::GetDMixOutput(0, Nicotine::DMixIO::DMX_AZIM);
    }

    /**
      \brief Scales a pitch by the crowd's mixer pitch (output 3).
      \param unscaledpitch  Pitch before mixing.
      \return               unscaledpitch times the mixer output (0 to 4096 for 0 to 1).
    */
    // 0x829091F8
    int GetScaledPitch(int &unscaledpitch)
    {
        return (int)(unscaledpitch * (SndBase::GetDMixOutput(3, Nicotine::DMixIO::DMX_PITCH) * (1.0f / 4096.0f)));
    }
};

void CrowdOverlayPrint3D(rw::math::vpu::Vector3 position, int numFrames, bool forcePrint, const char *format, ...);

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_CROWD_HPP
