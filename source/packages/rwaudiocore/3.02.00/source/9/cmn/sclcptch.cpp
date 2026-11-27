// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 pitch calculation: detune in cents to a linear pitch multiplier, and a voice's final pitch from its
/// programmed pitch, initial detune and pitch LFO.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// Both functions are in the Skate 2 sclcptch.cpp (lines 30 and 76), parameter names from the Skate 2 PDB; sndcents
/// was placed here as its only user's file (UNPROVEN). Names of locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"

/// Detune units: cents per octave, and the pitch multiplier of no detune (4.12 fixed point).
enum
{
    kCentsPerOctave = 1200,
    kPitchUnity = 0x1000
};

/// Steps of the sndcents table per octave.
#define SND_CENTS_STEPS 256

/// Pitch LFO table entries are centered on this value.
#define SND_LFO_CENTER 64

/// Fraction of an octave (sndcents[step], step = 1/256 octave) as 256 * (2^(step/256) - 1).
unsigned char sndcents[SND_CENTS_STEPS] =
{
    0, 1, 2, 2, 3, 4, 4, 5, 6, 7, 7, 8, 9, 9, 10, 11,
    12, 12, 13, 14, 14, 15, 16, 17, 17, 18, 19, 20, 20, 21, 22, 23,
    23, 24, 25, 26, 26, 27, 28, 29, 30, 30, 31, 32, 33, 33, 34, 35,
    36, 37, 37, 38, 39, 40, 41, 41, 42, 43, 44, 45, 45, 46, 47, 48,
    49, 50, 50, 51, 52, 53, 54, 55, 55, 56, 57, 58, 59, 60, 61, 61,
    62, 63, 64, 65, 66, 67, 67, 68, 69, 70, 71, 72, 73, 74, 75, 75,
    76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 86, 87, 88, 89, 90,
    91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106,
    107, 108, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 119, 120, 121, 122,
    123, 124, 125, 126, 127, 128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138,
    139, 140, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 154, 155, 156,
    157, 158, 159, 160, 161, 163, 164, 165, 166, 167, 168, 169, 171, 172, 173, 174,
    175, 176, 178, 179, 180, 181, 182, 183, 185, 186, 187, 188, 189, 191, 192, 193,
    194, 196, 197, 198, 199, 200, 202, 203, 204, 205, 207, 208, 209, 210, 212, 213,
    214, 216, 217, 218, 219, 221, 222, 223, 225, 226, 227, 229, 230, 231, 232, 234,
    235, 236, 238, 239, 240, 242, 243, 245, 246, 247, 249, 250, 251, 253, 254, 255
};

/**
  \brief Converts a detune in cents into a linear pitch multiplier: whole octaves double or halve it, the rest is
         looked up in sndcents (in 1/256 octave steps).
  \param detune  The detune, in cents.
  \return        The pitch multiplier, kPitchUnity for no detune.
*/
// 0x8312A868
int iSNDdetunetolinear(int detune)
{
    int pitch = kPitchUnity;

    if (detune >= kCentsPerOctave)
    {
        unsigned int octaves = static_cast<unsigned int>(detune) / kCentsPerOctave;
        detune = static_cast<unsigned int>(detune) % kCentsPerOctave;
        do
        {
            pitch <<= 1;
        } while (--octaves != 0);
    }

    if (detune <= -kCentsPerOctave)
    {
        unsigned int octaves = static_cast<unsigned int>(-kCentsPerOctave - detune) / kCentsPerOctave + 1;
        detune += octaves * kCentsPerOctave;
        do
        {
            pitch >>= 1;
        } while (--octaves != 0);
    }

    // Cents to 1/256 octave steps.
    int step = (detune * ((SND_CENTS_STEPS << 16) / kCentsPerOctave)) >> 16;
    if (step < -(SND_CENTS_STEPS - 1))
    {
        step = -(SND_CENTS_STEPS - 1);
    }
    if (step < 0)
    {
        // Below unity: the step's value one octave up, halved.
        return ((sndcents[step + SND_CENTS_STEPS] + SND_CENTS_STEPS) * pitch) >> 9;
    }
    return ((sndcents[step] + SND_CENTS_STEPS) * pitch) >> 8;
}

/**
  \brief Computes a voice's final pitch: the detune multiplier (initial detune plus the pitch LFO's current step,
         recomputed only when detunepitch was cleared) times the programmed pitch.
  \param chan  The voice.
*/
// 0x8312A928
void iSNDcalcpitch(int chan)
{
    CHANPUB *pChan = &sndgs.chan[chan];

    if (pChan->detunepitch == 0)
    {
        int detune = pChan->initialdetune;
        if (pChan->ppitchlfo != NULL)
        {
            detune += ((pChan->ppitchlfo->xlate[pChan->curpitchlfoentry] - SND_LFO_CENTER) * pChan->pitchlfodepth) >> 6;
        }
        pChan->detunepitch = static_cast<unsigned short>(iSNDdetunetolinear(detune));
    }

    pChan->finalpitch = static_cast<unsigned short>((pChan->progpitch * pChan->detunepitch) >> 12);
}
