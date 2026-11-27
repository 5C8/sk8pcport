// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::Utils: volume cross-fades, multi-stage paths, interpolated lines and linear slopes.
#include "sndutils.h"
#include "nicotine/NFSMixerDefines.hpp"  // eMIXTABLEID
#include "nicotine/nfsmixshape.hpp"
#include "xcore/impl/assert.h"

#include <math.h>

/// Q15 values (0 to 32767) to 0..1.
#define SNDUTILS_Q15_SCALE (1.0f / 32767.0f)
/// Stage lengths are given in milliseconds.
#define SNDUTILS_SECONDS_PER_MS 0.001f
/// Shortest stage length in seconds (a zero length would divide by zero).
#define SNDUTILS_MIN_LENGTH 0.01f
/// Smallest input range of a Slope.
#define SNDUTILS_MIN_SLOPE_RANGE 0.000001f
/// Largest cross-fade position (the cosine table has one entry per two positions).
#define SNDUTILS_MAX_FADE 1024

namespace Sk8 {
namespace Audio {
namespace Utils {

/**
  \brief Scales a volume by an equal-power cross-fade curve (cosine).
  \param Volume  The volume.
  \param Fade    Fade position, 0 (full volume) to 1024 (silent); clamped.
  \return        The faded volume.
*/
// 0x828CED80
int CrossFadeVol(int Volume, int Fade)
{
    if (Fade > SNDUTILS_MAX_FADE)
        Fade = SNDUTILS_MAX_FADE;
    else if (Fade < 0)
        Fade = 0;

    return (g_nArrayCosTable[Fade / 2] * Volume) >> 15;
}

/**
  \brief Makes a path with no stages.
*/
// 0x828CEDD0
PathLine::PathLine()
{
    ClearStages();
    bComplete = true;
}

// 0x828C1D50
PathLine::~PathLine()
{
}

/**
  \brief Makes the path a single linear stage.
  \param _Start  Start value.
  \param _Finish Finish value.
  \param _Length Length in milliseconds.
*/
// 0x828CEE08
void PathLine::Initialize(float _Start, float _Finish, int _Length)
{
    ClearStages();
    AddStage(_Start, _Finish, _Length, LINEAR);
    CurValue = _Start;
}

/**
  \brief Removes every stage; the path is complete at value 0.
*/
// 0x828C1D58
void PathLine::ClearStages()
{
    CurValue = 0.0f;
    cur_stage = 0;
    ElapsedTime = 0.0f;
    num_stages = 0;

    for (int i = 0; i < 6; ++i)
    {
        Start[i] = 0.0f;
        Finish[i] = 0.0f;
        Length[i] = 0.0f;
        IsLinked[i] = false;
        CurveTypes[i] = LINEAR;
    }

    bComplete = true;
}

/**
  \brief Appends a stage (at most 5) and restarts the path.
  \param _Start  Start value.
  \param _Finish Finish value.
  \param _Length Length in milliseconds.
  \param _Curve  Shape of the stage.
  \return        The new number of stages, or -1 when the path is full.
*/
// 0x828C1DC8
int PathLine::AddStage(float _Start, float _Finish, int _Length, eCURVETYPE _Curve)
{
    if (num_stages == 5)
        return -1;

    Length[num_stages] = _Length * SNDUTILS_SECONDS_PER_MS;
    if (Length[num_stages] <= 0.0f)
        Length[num_stages] = SNDUTILS_MIN_LENGTH;
    Finish[num_stages] = _Finish;
    Start[num_stages] = _Start;
    CurveTypes[num_stages] = _Curve;
    IsLinked[num_stages] = false;
    bComplete = false;

    if (num_stages == 0)
        CurValue = Start[0];

    return ++num_stages;
}

/**
  \brief Appends a stage that starts where the previous one finishes.
  \param _Finish Finish value.
  \param _Length Length in milliseconds.
  \param _Curve  Shape of the stage.
  \return        The new number of stages, or -1 when the path has no stage yet.
*/
// 0x828C1ED8
#line 89
int PathLine::AddLinkedStage(float _Finish, int _Length, eCURVETYPE _Curve)
{
    // A linked stage starts at the previous stage's finish value, so the
    // path needs a stage already.
    if (num_stages == 0)
    {
        XCORE_ASSERT(false);
        return -1;
    }

    AddStage(0.0f, _Finish, _Length, _Curve);
    IsLinked[num_stages - 1] = true;
    return num_stages;
}

/**
  \brief Moves the current stage's finish value, then advances the path; a completed path takes
         the new finish value.
  \param delta_time  Frame time in seconds.
  \param _new_Finish The current stage's new finish value.
*/
// 0x828D9698
void PathLine::Update(float delta_time, float _new_Finish)
{
    Finish[cur_stage] = _new_Finish;
    Update(delta_time);
    if (bComplete)
        CurValue = _new_Finish;
}

/**
  \brief Restarts the path at its first stage.
*/
// 0x828C1F88
void PathLine::Reset()
{
    ElapsedTime = 0.0f;
    cur_stage = 0;
    bComplete = false;
    CurValue = Start[0];
}

/**
  \brief Advances the path: the current value along the current stage's curve, then the next stage
         (a linked one starting at the previous finish) or completion.
  \param delta_time  Frame time in seconds.
*/
// 0x828CEE48
#line 128
void PathLine::Update(float delta_time)
{
    if (!bComplete && num_stages != 0)
    {
        // Stage lengths are never 0 (AddStage makes them at least
        // SNDUTILS_MIN_LENGTH), so the curves can divide by them.
        // Advance the time, then the value or the stage.
        XCORE_ASSERT(Length[cur_stage]);
        ElapsedTime += delta_time;

        if (ElapsedTime > Length[cur_stage])
        {
            CurValue = Finish[cur_stage];
            if (cur_stage < num_stages - 1)
            {
                ElapsedTime -= Length[cur_stage];
                ++cur_stage;
                if (IsLinked[cur_stage])
                    Start[cur_stage] = Finish[cur_stage - 1];
            }
            else
            {
                bComplete = true;
            }
        }
        else
        {
            switch (CurveTypes[cur_stage])
            {
                case PARABOLIC:
                {
                    float ratio = ElapsedTime / Length[cur_stage];
                    CurValue = (Finish[cur_stage] - Start[cur_stage]) * ratio * ratio + Start[cur_stage];
                    break;
                }
                case INV_PARABOLIC:
                {
                    float position = 1.0f / Length[cur_stage] * ElapsedTime - 1.0f;
                    CurValue = (1.0f - position * position) * (Finish[cur_stage] - Start[cur_stage]) + Start[cur_stage];
                    break;
                }
                case EQ_PWR_SQ:
                {
                    // The mixer's rising equal-power-squared curve, sampled at the Q15 ratio.
                    float range = Finish[cur_stage] - Start[cur_stage];
                    int q15Ratio = (int)(ElapsedTime / Length[cur_stage] * 32767.0f);
                    if (q15Ratio > 0x7FFF)
                        q15Ratio = 0x7FFF;
                    else if (q15Ratio < 0)
                        q15Ratio = 0;
                    CurValue = NFSMixShape::GetCurveOutput(SHAPE_UP_EQPWR_SQ, q15Ratio, false) * SNDUTILS_Q15_SCALE * range + Start[cur_stage];
                    break;
                }
                default:
                    CurValue = (Finish[cur_stage] - Start[cur_stage]) * (ElapsedTime / Length[cur_stage]) + Start[cur_stage];
                    break;
            }
        }
    }
}

/**
  \brief Makes a completed line at value 0.
*/
// 0x828C1FB8
cInterpLine::cInterpLine()
: CurValue(0.0),
      CurveTypes(LINEAR),
      ElapsedTime(0.0),
      Start(0.0),
      Finish(0.0),
      Length(0.0),
      bComplete(true)
{
}

// 0x828C1FF8
cInterpLine::~cInterpLine()
{
}

/**
  \brief Starts the line.
  \param _Start  Start value.
  \param _Finish Finish value.
  \param _Length Length in milliseconds.
  \param _Curve  Shape of the line.
*/
// 0x828C2000
void cInterpLine::Initialize(float _Start, float _Finish, float _Length, eCURVETYPE _Curve)
{
    Length = _Length * SNDUTILS_SECONDS_PER_MS;
    if (Length <= 0.0f)
        Length = SNDUTILS_MIN_LENGTH;
    Finish = _Finish;
    Start = _Start;
    CurveTypes = _Curve;
    CurValue = _Start;
    ElapsedTime = 0.0f;
    bComplete = false;
}

/**
  \brief Moves the finish value, then advances the line; a completed line takes the new finish value.
  \param delta_time  Frame time in seconds.
  \param _new_Finish The new finish value.
*/
// 0x828D9708
void cInterpLine::Update(float delta_time, float _new_Finish)
{
    Finish = _new_Finish;
    Update(delta_time);
    if (bComplete)
        CurValue = _new_Finish;
}

/**
  \brief Restarts the line.
*/
// 0x828C2060
void cInterpLine::Reset()
{
    CurValue = Start;
    ElapsedTime = 0.0f;
    bComplete = false;
}

/**
  \brief Advances the line: the current value along its curve, or the finish value once its length
         has passed.
  \param delta_time  Frame time in seconds.
*/
// 0x828CF140
#line 276
void cInterpLine::Update(float delta_time)
{
    if (!bComplete)
    {
        // Initialize makes the length at least SNDUTILS_MIN_LENGTH.
        XCORE_ASSERT(Length);
        ElapsedTime += delta_time;

        if (ElapsedTime > Length)
        {
            bComplete = true;
            CurValue = Finish;
            return;
        }

        switch (CurveTypes)
        {
            case PARABOLIC:
            {
                float ratio = ElapsedTime / Length;
                CurValue = (Finish - Start) * ratio * ratio + Start;
                break;
            }
            case INV_PARABOLIC:
            {
                float position = 1.0f / Length * ElapsedTime - 1.0f;
                CurValue = (1.0f - position * position) * (Finish - Start) + Start;
                break;
            }
            case EQ_PWR_SQ:
            {
                // The mixer's rising equal-power-squared curve, sampled at the Q15 ratio.
                int q15Ratio = (int)(ElapsedTime / Length * 32767.0f);
                float range = Finish - Start;
                if (q15Ratio > 0x7FFF)
                    q15Ratio = 0x7FFF;
                else if (q15Ratio < 0)
                    q15Ratio = 0;
                CurValue = NFSMixShape::GetCurveOutput(SHAPE_UP_EQPWR_SQ, q15Ratio, false) * SNDUTILS_Q15_SCALE * range + Start;
                break;
            }
            default:
                CurValue = (Finish - Start) * (ElapsedTime / Length) + Start;
                break;
        }
    }
}

/**
  \brief Makes a slope with empty ranges.
*/
// 0x828CF330
Slope::Slope()
{
}

/**
  \brief Makes a slope from its ranges.
*/
// 0x828CF358
Slope::Slope(const SlopeParams &params)
{
    Initialize(params);
}

/**
  \brief Makes a slope from its ranges.
*/
// 0x828D9768
Slope::Slope(float _MinInput, float _MaxInput, float _MinOutput, float _MaxOutput)
{
    Initialize(_MinInput, _MaxInput, _MinOutput, _MaxOutput);
}

// 0x828C2088
Slope::~Slope()
{
}

/**
  \brief Sets the ranges; an empty input range is widened slightly.
*/
// 0x828CF3D8
void Slope::Initialize(float _MinInput, float _MaxInput, float _MinOutput, float _MaxOutput)
{
    SlopeParams tempparams;
    tempparams.MinInput = _MinInput;
    tempparams.MaxInput = _MaxInput;
    tempparams.MinOutput = _MinOutput;
    tempparams.MaxOutput = _MaxOutput;
    Initialize(tempparams);
}

/**
  \brief Sets the ranges; an empty input range is widened slightly.
*/
// 0x828C2090
void Slope::Initialize(const SlopeParams &params)
{
    mParams = params;
    if (fabsf(mParams.MaxInput - mParams.MinInput) < SNDUTILS_MIN_SLOPE_RANGE)
        mParams.MaxInput += SNDUTILS_MIN_SLOPE_RANGE;
}

/**
  \brief Maps an input onto the output range (inputs outside the input range give the end values).
*/
// 0x828C20F0
float Slope::GetValue(float input)
{
    float ratio = (input - mParams.MinInput) / (mParams.MaxInput - mParams.MinInput);
    // Clamped to 0..1 (written as the compares that select without a branch).
    ratio = -ratio >= 0.0f ? 0.0f : ratio;
    ratio = 1.0f - ratio >= 0.0f ? ratio : 1.0f;
    return ratio * (mParams.MaxOutput - mParams.MinOutput) + mParams.MinOutput;
}

/**
  \brief Clamps a value to a range.
*/
// 0x828C2150
int IntClamp(int value, int min, int max)
{
    if (value > max)
        return max;
    if (value < min)
        return min;
    return value;
}

} // namespace Utils
} // namespace Audio
} // namespace Sk8

// g_nArrayCosTable (the quarter cosine of CrossFadeVol, sndutils.h) is Nicotine's: the map has
// its one definition in Nicotine:NFSMixShape.obj, which holds the same 513 values.
