// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 azimuth to speaker gains: the speaker angles, the equal-power panning tables built from them for every
/// 1/256 of a turn, and the lookup of the output channels' gains for an azimuth.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// SNDI_aztospkrvol (line 156) and SNDI_freespkrtable (line 175) are in the Skate 2 satospkr.cpp; the other
/// functions and the data were placed here by the bulk unit's emission order and their use (UNPROVEN). Names of
/// locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"

/// Azimuth steps of the gain tables (one per 256 units of the 16-bit azimuth).
enum
{
    kAzimuthSteps = 256
};

/// Degrees to radians.
#define SND_DEGREES_TO_RADIANS 0.017453294f

/// Half pi: SNDI_equalpower maps the position between two speakers onto a quarter sine/cosine period.
#define SND_HALF_PI 1.5707964f

/// An angle in degrees as a 16-bit azimuth (65536 = a full turn).
#define SND_AZIMUTH_DEGREES(degrees) static_cast<unsigned short>((degrees) * 65536 / 360)

unsigned char *sndaztospkr[6];
unsigned char **sndaztospkr_buf;

namespace Snd9 {

float gSpeakerPositions[5];

} // namespace Snd9

/**
  \brief Computes the equal-power panning gains of a sound between two speakers: the angle's position from
         speaker2Angle (0) to speaker1Angle (1) is mapped onto a quarter period, gain1 is its sine, gain2 its cosine.
  \param pGains         Receives the gains.
  \param speaker1Angle  Angle of the first speaker, in degrees.
  \param speaker2Angle  Angle of the second speaker, in degrees.
  \param angle          Angle of the sound, in degrees.
*/
// 0x83165B40
void SNDI_equalpower(SNDGAINPAIR *pGains, float speaker1Angle, float speaker2Angle, float angle)
{
    float position = (angle * SND_DEGREES_TO_RADIANS - speaker2Angle * SND_DEGREES_TO_RADIANS) /
                     (speaker1Angle * SND_DEGREES_TO_RADIANS - speaker2Angle * SND_DEGREES_TO_RADIANS) * SND_HALF_PI;
    pGains->gain1 = SNDI_sin(position);
    pGains->gain2 = SNDI_cos(position);
}

/**
  \brief Allocates and fills the speaker gain tables: for each of the 256 azimuth steps, the gains (0-255) of the
         two speakers the azimuth lies between (equal-power panning), 0 for the others. Below the first speaker and
         from the last one on, the sound pans between the last and the first speaker across 0 degrees; with five or
         more outputs an azimuth at or below the first speaker pans between the first two. A single output gets 127
         everywhere.
*/
// 0x83178978
void SNDI_precalcaztospkrvol()
{
    SNDSYS_entercritical();
    sndaztospkr_buf = static_cast<unsigned char **>(
        SNDMEMI_alloc("Azimuth to Spkr Table", sndgs.sso.set.outputchannels * kAzimuthSteps));
    SNDSYS_leavecritical();

    for (int output = 0; output < sndgs.sso.set.outputchannels; ++output)
    {
        sndaztospkr[output] = reinterpret_cast<unsigned char *>(sndaztospkr_buf) + output * kAzimuthSteps;
    }

    for (int step = 0; step < kAzimuthSteps; ++step)
    {
        float azimuth = Snd9::Util::Az65536To360(static_cast<unsigned short>(step << 8));

        if (sndgs.sso.set.outputchannels == 1)
        {
            sndaztospkr[0][step] = 127;
            continue;
        }

        for (int output = 0; output < sndgs.sso.set.outputchannels; ++output)
        {
            sndaztospkr[output][step] = 0;
        }

        SNDGAINPAIR gains;
        if (azimuth <= Snd9::gSpeakerPositions[0])
        {
            if (sndgs.sso.set.outputchannels >= 5)
            {
                SNDI_equalpower(&gains, Snd9::gSpeakerPositions[0], Snd9::gSpeakerPositions[1], azimuth);
                sndaztospkr[0][step] = static_cast<unsigned char>(RoundToInt(gains.gain1 * 255.0f));
                sndaztospkr[1][step] = static_cast<unsigned char>(RoundToInt(gains.gain2 * 255.0f));
            }
            else
            {
                // The last speaker taken as a negative angle.
                SNDI_equalpower(&gains, Snd9::gSpeakerPositions[0],
                                (360.0f - Snd9::gSpeakerPositions[sndgs.sso.set.outputchannels - 1]) * -1.0f, azimuth);
                sndaztospkr[0][step] = static_cast<unsigned char>(RoundToInt(gains.gain1 * 255.0f));
                sndaztospkr[sndgs.sso.set.outputchannels - 1][step] =
                    static_cast<unsigned char>(RoundToInt(gains.gain2 * 255.0f));
            }
        }
        else if (azimuth >= Snd9::gSpeakerPositions[sndgs.sso.set.outputchannels - 1])
        {
            // Past the last speaker: both angles taken as negative, so the sound pans on towards the first speaker.
            float wrapped = (360.0f - azimuth) * -1.0f;
            SNDI_equalpower(&gains, Snd9::gSpeakerPositions[0],
                            (360.0f - Snd9::gSpeakerPositions[sndgs.sso.set.outputchannels - 1]) * -1.0f, wrapped);
            sndaztospkr[0][step] = static_cast<unsigned char>(RoundToInt(gains.gain1 * 255.0f));
            sndaztospkr[sndgs.sso.set.outputchannels - 1][step] =
                static_cast<unsigned char>(RoundToInt(gains.gain2 * 255.0f));
        }
        else
        {
            for (int output = 0; output < sndgs.sso.set.outputchannels; ++output)
            {
                if (azimuth >= Snd9::gSpeakerPositions[output] && azimuth <= Snd9::gSpeakerPositions[output + 1])
                {
                    SNDI_equalpower(&gains, Snd9::gSpeakerPositions[output], Snd9::gSpeakerPositions[output + 1],
                                    azimuth);
                    sndaztospkr[output][step] = static_cast<unsigned char>(RoundToInt(gains.gain1 * 255.0f));
                    sndaztospkr[output + 1][step] = static_cast<unsigned char>(RoundToInt(gains.gain2 * 255.0f));
                }
            }
        }
    }
}

/**
  \brief Looks up the output channels' gains for an azimuth in the speaker gain tables.
  \param azimuth  The azimuth (16-bit units; only bits 8-15 select the table step).
  \param balance  Receives the gain (0 to 1) of each output channel; the LFE's is 0.
*/
// 0x8312A4C8
void SNDI_aztospkrvol(int azimuth, float balance[6])
{
    int step = static_cast<unsigned char>(azimuth >> 8);
    for (int output = 0; output < sndgs.sso.set.outputchannels; ++output)
    {
        balance[output] = static_cast<float>(sndaztospkr[output][step]) * (1.0f / 255.0f);
    }
    balance[kOutputLfe] = 0.0f;
}

/**
  \brief Frees the speaker gain tables (SNDI_precalcaztospkrvol).
*/
// 0x83179068
void SNDI_freespkrtable()
{
    SNDSYS_entercritical();
    SNDMEMI_free(sndaztospkr_buf);
    SNDSYS_leavecritical();
}

/**
  \brief Sets the speaker angles (0, 45, 135, 225 and 315 degrees) and the default azimuths of the channels of
         2-, 4- and 6-channel sources (sndgs.srcchancfg3d, indexed by channel count - 1).
*/
// 0x8312A548
void SNDI_spkrconfig()
{
    Snd9::gSpeakerPositions[0] = 0.0f;
    Snd9::gSpeakerPositions[1] = 45.0f;
    Snd9::gSpeakerPositions[2] = 135.0f;
    Snd9::gSpeakerPositions[3] = 225.0f;
    Snd9::gSpeakerPositions[4] = 315.0f;

    // Stereo: left, right.
    sndgs.srcchancfg3d[1][0] = SND_AZIMUTH_DEGREES(315);
    sndgs.srcchancfg3d[1][1] = SND_AZIMUTH_DEGREES(45);

    // Quad: front left, front right, rear left, rear right.
    sndgs.srcchancfg3d[3][0] = SND_AZIMUTH_DEGREES(315);
    sndgs.srcchancfg3d[3][1] = SND_AZIMUTH_DEGREES(45);
    sndgs.srcchancfg3d[3][2] = SND_AZIMUTH_DEGREES(225);
    sndgs.srcchancfg3d[3][3] = SND_AZIMUTH_DEGREES(135);

    // 5.1: front left, center, front right, rear left, rear right, LFE.
    sndgs.srcchancfg3d[5][0] = SND_AZIMUTH_DEGREES(315);
    sndgs.srcchancfg3d[5][1] = SND_AZIMUTH_DEGREES(0);
    sndgs.srcchancfg3d[5][2] = SND_AZIMUTH_DEGREES(45);
    sndgs.srcchancfg3d[5][3] = SND_AZIMUTH_DEGREES(225);
    sndgs.srcchancfg3d[5][4] = SND_AZIMUTH_DEGREES(135);
    sndgs.srcchancfg3d[5][5] = SND_AZIMUTH_DEGREES(0);
}
