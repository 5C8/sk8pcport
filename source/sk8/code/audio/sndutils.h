// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::Utils: the audio code's curve helpers (multi-stage paths, linear slopes, interpolated
/// lines), volume cross-fades and clamping, and the cosine table.

#ifndef AUDIO_SNDUTILS_H
#define AUDIO_SNDUTILS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Audio {
namespace Utils {

/// The shapes of a path or interpolation stage.
enum eCURVETYPE
{
    LINEAR = 0,
    PARABOLIC = 1,
    INV_PARABOLIC = 2,
    SINUSOID = 3,
    POWER = 4,
    EQ_PWR_SQ = 5,
};

/// A value that moves through up to 6 timed stages (each from a start to a finish value along a curve;
/// a linked stage starts where the previous one ended).
class PathLine
{
    float ElapsedTime;
    float Length[6];
    float Start[6];
    float Finish[6];
    bool IsLinked[6];
    eCURVETYPE CurveTypes[6];
    int num_stages;
    int cur_stage;
    float CurValue;
    bool bComplete;

public:
    PathLine();

    ~PathLine();

    void Initialize(float Start, float Finish, int Length);

    void ClearStages();

    int AddStage(float Start, float Finish, int Length, eCURVETYPE Curve);

    int AddLinkedStage(float Finish, int Length, eCURVETYPE Curve);

    void Reset();

    // 0x82907180
    float GetValue()
    {
        return CurValue;
    }

    int iGetValue();

    void Update(float delta_time, float new_Finish);

    void Update(float delta_time);

    // 0x82907190
    bool IsFinished()
    {
        return bComplete;
    }

    int GetStageNumber();
};

/// The input range and the output range of a Slope.
struct SlopeParams
{
    float MinInput;
    float MaxInput;
    float MinOutput;
    float MaxOutput;

    // 0x828CC8B0
    SlopeParams()
        : MinInput(0.0f), MaxInput(0.0f), MinOutput(0.0f), MaxOutput(0.0f)
    {
    }

    // 0x828B8608
    void Reset()
    {
        MinInput = 0.0f;
        MaxInput = 0.0f;
        MinOutput = 0.0f;
        MaxOutput = 0.0f;
    }
};

/// A linear map of an input range onto an output range.
class Slope
{
public:
    SlopeParams mParams;

    Slope(const SlopeParams &params);

    Slope(float MinInput, float MaxInput, float MinOutput, float MaxOutput);

    Slope();

    ~Slope();

    float GetValue(float input);

    void Initialize(const SlopeParams &params);

    void Initialize(float MinInput, float MaxInput, float MinOutput, float MaxOutput);
};

/// A value that moves from a start to a finish value over a time along a curve.
class cInterpLine
{
    float ElapsedTime;
    float Length;
    float Start;
    float Finish;
    eCURVETYPE CurveTypes;
    float CurValue;
    bool bComplete;

public:
    cInterpLine();

    ~cInterpLine();

    void Initialize(float Start, float Finish, float Length, eCURVETYPE Curve);

    void Reset();

    float GetValue();

    int iGetValue();

    void Update(float delta_time, float new_Finish);

    void Update(float delta_time);

    bool IsFinished();
};

int CrossFadeVol(int Volume, int Fade);

int IntClamp(int value, int min, int max);

} // namespace Utils
} // namespace Audio
} // namespace Sk8

extern int g_nArrayCosTable[513];

#endif // AUDIO_SNDUTILS_H
