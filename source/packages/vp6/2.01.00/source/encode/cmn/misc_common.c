// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's rate control helpers: the bits-per-macroblock estimate of a quantizer and its correction from
/// the frame sizes reached, the quantizer of a frame (clamped, fixed-quantizer boosts for key and golden frames,
/// the golden frame decision of a fixed-quantizer encode), and the quantizer search for a target size.
/// The vp6encode library shipped without debug info, so this file was rebuilt from the binary (parameter names are
/// Skate 2's; the names of the three static tables are reconstructions).

#include "../../decode/cmn/compdll.h"
#include "../../decode/cmn/decodemode.h"
#include "../../decode/cmn/quantize.h"
#include "../../decode/cmn/vputil_if.h"
#include "../../decode/cmn/misc_common.h"

#define BASE_FRAME              0       // key frame (VP6_GetFrameType)

/// Quantizer indexes (0 .. Q_TABLE_SIZE - 1).
#define Q_TABLE_SIZE            64

/// Bits per macroblock of an inter frame at each quantizer index, as a linear function of the frame's inter error:
/// { per unit of error, constant }, before dividing by the macroblock count (0x82541030).
static const double InterBpbCoefficients[Q_TABLE_SIZE][2] =
{
    { 0.00115, 445.9889 }, { 0.00132, 406.83041 }, { 0.00148, 400.18762 }, { 0.0016, 363.68569 },
    { 0.00174, 378.3347 }, { 0.00199, 377.42412 }, { 0.00237, 300.00652 }, { 0.00262, 266.74763 },
    { 0.0028, 252.69107 }, { 0.00312, 205.72084 }, { 0.00351, 183.14721 }, { 0.00386, 155.88815 },
    { 0.00432, 95.74501 }, { 0.00447, 91.53841 }, { 0.00469, 69.65309 }, { 0.00481, 80.08054 },
    { 0.00496, 63.44023 }, { 0.0052, 110.00485 }, { 0.00542, 108.04172 }, { 0.00558, 165.23727 },
    { 0.00585, 154.1053 }, { 0.006, 176.84087 }, { 0.00621, 169.06892 }, { 0.00641, 157.49036 },
    { 0.00664, 148.93471 }, { 0.00713, 199.24375 }, { 0.00752, 210.01239 }, { 0.00816, 195.86514 },
    { 0.00883, 352.16439 }, { 0.0092, 354.5723 }, { 0.00958, 393.60319 }, { 0.00999, 420.30206 },
    { 0.01063, 529.24195 }, { 0.01118, 538.52879 }, { 0.0117, 651.23813 }, { 0.01218, 713.798 },
    { 0.01263, 788.52303 }, { 0.01321, 871.46329 }, { 0.01393, 1078.68114 }, { 0.01459, 1180.46989 },
    { 0.01529, 1309.93961 }, { 0.01597, 1366.39052 }, { 0.01677, 1627.17452 }, { 0.01762, 1826.38865 },
    { 0.01859, 2010.00287 }, { 0.01963, 2388.91757 }, { 0.0207, 2683.3653 }, { 0.02178, 2875.4906 },
    { 0.0226, 3178.16923 }, { 0.02418, 3572.88801 }, { 0.02531, 4062.37227 }, { 0.02709, 4921.59728 },
    { 0.02918, 5592.29649 }, { 0.03107, 6186.93245 }, { 0.03372, 7376.13311 }, { 0.03768, 9534.78915 },
    { 0.04197, 11906.09757 }, { 0.04691, 15241.79652 }, { 0.05157, 18904.29545 }, { 0.05953, 27091.47553 },
    { 0.07025, 41522.27709 }, { 0.08343, 67789.8618 }, { 0.11547, 124265.9764 }, { 0.1338, 210301.81305 },
};

/// The same for key frames (0x82541430).
static const double KeyBpbCoefficients[Q_TABLE_SIZE][2] =
{
    { 0.00106, 2288.83435 }, { 0.00111, 2381.24321 }, { 0.00116, 2484.21594 }, { 0.0012, 2536.01662 },
    { 0.00127, 2674.68182 }, { 0.00136, 2835.12286 }, { 0.00146, 2946.60819 }, { 0.00154, 3034.48115 },
    { 0.00163, 3117.20084 }, { 0.00172, 3233.89966 }, { 0.00184, 3407.24634 }, { 0.00195, 3543.0365 },
    { 0.0021, 3699.649 }, { 0.00215, 3793.02049 }, { 0.0022, 3854.74475 }, { 0.00224, 3915.99566 },
    { 0.00227, 3959.82316 }, { 0.00233, 4204.84699 }, { 0.00237, 4276.08365 }, { 0.00242, 4387.12774 },
    { 0.00246, 4452.87571 }, { 0.00251, 4578.78112 }, { 0.00256, 4642.65467 }, { 0.00261, 4710.56167 },
    { 0.00267, 4780.30368 }, { 0.00279, 5030.7157 }, { 0.00288, 5170.75293 }, { 0.00303, 5374.83851 },
    { 0.00315, 5872.91562 }, { 0.00324, 6002.40178 }, { 0.00331, 6163.13111 }, { 0.00341, 6330.88665 },
    { 0.00356, 6638.13056 }, { 0.00367, 6813.20389 }, { 0.00378, 7073.27347 }, { 0.00391, 7264.41977 },
    { 0.00401, 7464.35187 }, { 0.00414, 7686.68885 }, { 0.00427, 8222.38307 }, { 0.00442, 8469.27069 },
    { 0.00459, 8750.44432 }, { 0.00472, 8961.97754 }, { 0.00492, 9406.63273 }, { 0.00513, 9784.70928 },
    { 0.00531, 10199.58953 }, { 0.00556, 10786.82064 }, { 0.00582, 11271.5243 }, { 0.00606, 11694.10222 },
    { 0.00631, 12147.95242 }, { 0.00664, 12808.92178 }, { 0.00695, 13528.07213 }, { 0.00732, 14860.00245 },
    { 0.00779, 15815.03822 }, { 0.00822, 16685.69714 }, { 0.00884, 18214.89132 }, { 0.00972, 20431.29266 },
    { 0.01063, 22995.0997 }, { 0.01169, 26309.5945 }, { 0.01275, 29857.49766 }, { 0.01436, 37027.81351 },
    { 0.01637, 49621.40625 }, { 0.01873, 72068.47846 }, { 0.0215, 123873.67566 }, { 0.02488, 208511.43171 },
};

/// Quantizer index boost of a golden frame in a fixed-quantizer encode, per fixed quantizer index (0x82541830).
static const unsigned char GfBoostQAdjustment[Q_TABLE_SIZE] =
{
    20, 22, 23, 23, 23, 24, 25, 26, 27, 27, 28, 28, 29, 29, 28, 28,
    28, 27, 27, 27, 26, 26, 26, 26, 25, 25, 25, 25, 24, 24, 23, 23,
    22, 21, 21, 20, 20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10,  9,
     8,  7,  6,  6,  5,  5,  4,  4,  4,  3,  3,  2,  1,  0,  0,  0,
};

/// Quantizer index boost of a key frame in a fixed-quantizer encode, per fixed quantizer index (halved for a key
/// frame forced by the key frame interval).
unsigned char FixedQKfBoostTable[Q_TABLE_SIZE] =
{
    22, 24, 26, 26, 26, 26, 27, 28, 28, 27, 27, 26, 26, 25, 25, 24,
    24, 23, 23, 22, 22, 21, 21, 20, 20, 19, 18, 18, 17, 16, 16, 15,
    15, 14, 14, 13, 13, 13, 12, 12, 12, 12, 12, 11, 11, 11, 10,  9,
     8,  7,  7,  6,  5,  4,  3,  2,  1,  1,  0,  0,  0,  0,  0,  0,
};

/**
  \brief Estimates the bits per macroblock a frame would take at a quantizer index, from the frame's inter error,
         corrected by the correction factor of its kind (key, golden or inter frame).
  \param cpi           The encoder instance.
  \param TargetQIndex  The quantizer index.
  \return              The estimate.
*/
// 0x83CE4230
double GetEstimatedBpb(CP_INSTANCE *cpi, UINT32 TargetQIndex)
{
    double InterError = (double)cpi->InterError;
    double Bpb;

    if (VP6_GetFrameType(&cpi->pb) == BASE_FRAME)
    {
        Bpb = (KeyBpbCoefficients[TargetQIndex][0] * InterError + KeyBpbCoefficients[TargetQIndex][1]) /
              (double)cpi->pb.UnitFragments;
        return Bpb * cpi->KeyFrameBpbCorrectionFactor;
    }

    Bpb = (InterBpbCoefficients[TargetQIndex][0] * InterError + InterBpbCoefficients[TargetQIndex][1]) /
          (double)cpi->pb.UnitFragments;
    if (cpi->pb.RefreshGoldenFrame)
        return cpi->GfuBpbCorrectionFactor * cpi->BpbCorrectionFactor * Bpb;
    return cpi->BpbCorrectionFactor * Bpb;
}

/**
  \brief Moves the correction factor of the frame's kind toward the ratio of the frame's size to its target: the new
         factor is the old one times (2 * ratio + 3) / 5.
  \param cpi        The encoder instance.
  \param FrameSize  The coded frame's size.
*/
// 0x83CE4318
void UpdateBpbCorrectionFactor2(CP_INSTANCE *cpi, UINT32 FrameSize)
{
    double BpbCorrectionFactor;

    ClearSysState();

    if (VP6_GetFrameType(&cpi->pb) == BASE_FRAME)
        BpbCorrectionFactor = cpi->KeyFrameBpbCorrectionFactor;
    else if (cpi->pb.RefreshGoldenFrame)
        BpbCorrectionFactor = cpi->GfuBpbCorrectionFactor;
    else
        BpbCorrectionFactor = cpi->BpbCorrectionFactor;

    BpbCorrectionFactor = (((double)FrameSize * 2.0) / (double)cpi->ThisFrameTarget + 3.0) * BpbCorrectionFactor * 0.2;

    if (VP6_GetFrameType(&cpi->pb) == BASE_FRAME)
        cpi->KeyFrameBpbCorrectionFactor = BpbCorrectionFactor;
    else if (cpi->pb.RefreshGoldenFrame)
        cpi->GfuBpbCorrectionFactor = BpbCorrectionFactor;
    else
        cpi->BpbCorrectionFactor = BpbCorrectionFactor;
}

/**
  \brief Corrects the correction factor of the frame's kind by a quarter of the frame's size error (in percent of its
         target), when the frame missed its target by more than 1% and the quantizer could still move that way;
         the step is at most 25% up or 20% down and the factor stays within 0.1 .. 10.
  \param cpi        The encoder instance.
  \param FrameSize  The coded frame's size.
*/
// 0x83CE4428
void UpdateBpbCorrectionFactor(CP_INSTANCE *cpi, UINT32 FrameSize)
{
    INT32 CorrectionFactor;
    double BpbCorrectionFactor;

    ClearSysState();

    if (VP6_GetFrameType(&cpi->pb) == BASE_FRAME)
        BpbCorrectionFactor = cpi->KeyFrameBpbCorrectionFactor;
    else if (cpi->pb.RefreshGoldenFrame)
        BpbCorrectionFactor = cpi->GfuBpbCorrectionFactor;
    else
        BpbCorrectionFactor = cpi->BpbCorrectionFactor;

    if (cpi->ThisFrameTarget > 0)
    {
        CorrectionFactor = (100 * FrameSize) / cpi->ThisFrameTarget;

        if (CorrectionFactor > 101 && cpi->pb.quantizer->FrameQIndex > cpi->Configuration.ActiveWorstQuality)
        {
            // Too big: increase the factor
            CorrectionFactor = 100 + (CorrectionFactor - 100) / 4;
            if (CorrectionFactor > 125)
                BpbCorrectionFactor = BpbCorrectionFactor * 125;
            else
                BpbCorrectionFactor = CorrectionFactor * BpbCorrectionFactor;
            BpbCorrectionFactor = BpbCorrectionFactor * 0.01;
            if (BpbCorrectionFactor > 10.0)
                BpbCorrectionFactor = 10.0;
        }
        else if (CorrectionFactor < 99 && cpi->pb.quantizer->FrameQIndex < cpi->Configuration.ActiveBestQuality)
        {
            // Too small: decrease the factor
            CorrectionFactor = 100 - (100 - CorrectionFactor) / 4;
            if (CorrectionFactor < 80)
                BpbCorrectionFactor = BpbCorrectionFactor * 80;
            else
                BpbCorrectionFactor = CorrectionFactor * BpbCorrectionFactor;
            BpbCorrectionFactor = BpbCorrectionFactor * 0.01;
            if (BpbCorrectionFactor < 0.1)
                BpbCorrectionFactor = 0.1;
        }
    }

    if (VP6_GetFrameType(&cpi->pb) == BASE_FRAME)
        cpi->KeyFrameBpbCorrectionFactor = BpbCorrectionFactor;
    else if (cpi->pb.RefreshGoldenFrame)
        cpi->GfuBpbCorrectionFactor = BpbCorrectionFactor;
    else
        cpi->BpbCorrectionFactor = BpbCorrectionFactor;
}

/**
  \brief Sets the frame's quantizer: the index clamped to the active quality range (a key frame of a one-pass
         variable quality encode also to 20 .. 60), or with a fixed quantizer the fixed index plus the key frame
         boost, or for an inter frame the golden frame boost when the frame is made a golden frame (pass 1 at the
         golden frame interval, or a frame with mostly unchanged macroblocks and slow, simple motion).
  \param cpi     The encoder instance.
  \param QIndex  The quantizer index the rate control chose.
*/
// 0x83CE45F0
void ClampAndUpdateQ(CP_INSTANCE *cpi, UINT32 QIndex)
{
    UINT8 KfQIndex;
    UINT32 i;
    UINT32 Total;
    UINT32 PercentNoNewMv;
    UINT32 PercentNoMv;
    UINT32 MaxVariance;
    UINT32 VarianceX;
    UINT32 VarianceY;
    UINT32 NumMvs;
    UINT32 MotionSpeed;

    if (QIndex > cpi->Configuration.ActiveBestQuality)
        QIndex = cpi->Configuration.ActiveBestQuality;
    else if (QIndex < cpi->Configuration.ActiveWorstQuality)
        QIndex = cpi->Configuration.ActiveWorstQuality;

    if (VP6_GetFrameType(&cpi->pb) == BASE_FRAME)
    {
        if (cpi->FixedQ >= 0)
        {
            if (cpi->LastKeyFrame >= cpi->ForceKeyFrameEvery)
                KfQIndex = (UINT8)((FixedQKfBoostTable[cpi->FixedQ] >> 1) + (UINT8)cpi->FixedQ);
            else
                KfQIndex = (UINT8)(FixedQKfBoostTable[cpi->FixedQ] + cpi->FixedQ);
            cpi->pb.quantizer->ThisFrameQuantizerValue = VP6_QThreshTable[KfQIndex];
            cpi->pb.quantizer->FrameQIndex = KfQIndex;
        }
        else
        {
            if (cpi->pass != 2)
            {
                if (QIndex < 20)
                    QIndex = 20;
                else if (QIndex > 60)
                    QIndex = 60;
            }
            cpi->pb.quantizer->ThisFrameQuantizerValue = VP6_QThreshTable[QIndex];
            cpi->pb.quantizer->FrameQIndex = QIndex;
        }

        // A key frame restarts the golden frame statistics
        cpi->GfUpdateInterval = 8;
        cpi->FramesTillGfUpdateDue = 8;
        cpi->GfuMotionSpeed = 6;
        cpi->GfuMotionComplexity = 12;
        cpi->GfuBoost = 0;

        VP6_UpdateQC(cpi->pb.quantizer);
        return;
    }

    if (cpi->FixedQ >= 0)
    {
        cpi->pb.quantizer->ThisFrameQuantizerValue = VP6_QThreshTable[cpi->FixedQ];
        cpi->pb.quantizer->FrameQIndex = cpi->FixedQ;

        // The first pass makes every golden frame interval's frame a golden frame
        if (cpi->pass == 1)
        {
            if (cpi->FramesTillGfUpdateDue == 0)
            {
                cpi->pb.quantizer->FrameQIndex = GfBoostQAdjustment[cpi->FixedQ] + cpi->FixedQ;
                cpi->pb.quantizer->ThisFrameQuantizerValue = VP6_QThreshTable[cpi->pb.quantizer->FrameQIndex];
                cpi->pb.RefreshGoldenFrame = 1;
            }
            else
            {
                cpi->pb.quantizer->FrameQIndex = cpi->FixedQ;
                cpi->pb.quantizer->ThisFrameQuantizerValue = VP6_QThreshTable[cpi->pb.quantizer->FrameQIndex];
            }
        }

        if (cpi->DisableGolden == 0)
        {
            if (cpi->FramesTillGfUpdateDue == 0)
            {
                // The share of macroblocks without a new vector (and of those without any vector) in the last
                // frame
                PercentNoNewMv = 0;
                PercentNoMv = 0;
                MaxVariance = 0;
                Total = 0;
                for (i = 0; i < MAX_MODES; i++)
                    Total += cpi->ModeDist[i];
                if (Total)
                {
                    PercentNoNewMv = 100 * (Total - cpi->ModeDist[CODE_INTER_FOURMV] -
                                            cpi->ModeDist[CODE_INTER_PLUS_MV] - cpi->ModeDist[CODE_INTRA]) / Total;
                    PercentNoMv = 100 * (Total - cpi->ModeDist[CODE_INTER_FOURMV] - cpi->ModeDist[CODE_INTER_PLUS_MV] -
                                         cpi->ModeDist[CODE_INTRA] - cpi->ModeDist[CODE_INTER_NO_MV]) / Total;
                }

                // The motion's speed (largest mean absolute component) and complexity (speed plus the components'
                // variances)
                NumMvs = cpi->FrameMvStats.NumMvs;
                if (NumMvs)
                {
                    if (cpi->FrameMvStats.SumAbsX > cpi->FrameMvStats.SumAbsY)
                        MotionSpeed = cpi->FrameMvStats.SumAbsX / NumMvs;
                    else
                        MotionSpeed = cpi->FrameMvStats.SumAbsY / NumMvs;

                    VarianceX = (cpi->FrameMvStats.SumXSq * NumMvs -
                                 cpi->FrameMvStats.SumX * cpi->FrameMvStats.SumX) / (NumMvs * NumMvs);
                    VarianceY = (cpi->FrameMvStats.SumYSq * NumMvs -
                                 cpi->FrameMvStats.SumY * cpi->FrameMvStats.SumY) / (NumMvs * NumMvs);

                    cpi->GfuMotionSpeed = MotionSpeed;
                    if (VarianceX > VarianceY)
                        MaxVariance = VarianceX;
                    else
                        MaxVariance = VarianceY;

                    cpi->GfuMotionComplexity = MotionSpeed + (VarianceX / 4) + (VarianceY / 4);
                    if (cpi->GfuMotionComplexity > 31)
                        cpi->GfuMotionComplexity = 31;
                }
                else
                {
                    cpi->GfuMotionSpeed = 0;
                    cpi->GfuMotionComplexity = 0;
                }

                // A golden frame when most of the frame is unchanged and the motion is slow and simple
                if (PercentNoNewMv <= 50 || PercentNoMv <= 25 || cpi->GfuMotionSpeed > 16 || MaxVariance > 36)
                {
                    cpi->pb.quantizer->FrameQIndex = cpi->FixedQ;
                    cpi->pb.quantizer->ThisFrameQuantizerValue = VP6_QThreshTable[cpi->pb.quantizer->FrameQIndex];
                    VP6_UpdateQC(cpi->pb.quantizer);
                }
                else
                {
                    cpi->pb.quantizer->FrameQIndex = GfBoostQAdjustment[cpi->FixedQ] + cpi->FixedQ;
                    cpi->pb.quantizer->ThisFrameQuantizerValue = VP6_QThreshTable[cpi->pb.quantizer->FrameQIndex];
                    cpi->pb.RefreshGoldenFrame = 1;
                    VP6_UpdateQC(cpi->pb.quantizer);
                }
            }
            else
            {
                cpi->pb.quantizer->FrameQIndex = cpi->FixedQ;
                cpi->pb.quantizer->ThisFrameQuantizerValue = VP6_QThreshTable[cpi->pb.quantizer->FrameQIndex];
                VP6_UpdateQC(cpi->pb.quantizer);
            }
        }
        else
        {
            VP6_UpdateQC(cpi->pb.quantizer);
        }
    }
    else
    {
        cpi->pb.quantizer->ThisFrameQuantizerValue = VP6_QThreshTable[QIndex];
        cpi->pb.quantizer->FrameQIndex = QIndex;
        VP6_UpdateQC(cpi->pb.quantizer);
    }
}

/**
  \brief Picks the quantizer index whose estimated bits per macroblock comes closest to the target (the last index
         that does not exceed it, or the first that does when that is closer) and sets it.
  \param cpi         The encoder instance.
  \param TargetBits  The frame's target size in bits.
*/
// 0x83CE4AC8
void RegulateQ(CP_INSTANCE *cpi, int TargetBits)
{
    double TargetUnitScaleFactor;
    double PredUnitScaleFactor;
    double LastBitError = 10000.0;     // silly high number
    UINT32 QIndex = Q_TABLE_SIZE - 1;
    UINT32 i;

    TargetUnitScaleFactor = (double)TargetBits / (double)cpi->pb.UnitFragments;

    for (i = 0; i < Q_TABLE_SIZE; i++)
    {
        PredUnitScaleFactor = GetEstimatedBpb(cpi, i);
        if (PredUnitScaleFactor > TargetUnitScaleFactor)
        {
            if ((PredUnitScaleFactor - TargetUnitScaleFactor) <= LastBitError)
                QIndex = i;
            else
                QIndex = i - 1;
            break;
        }
        LastBitError = TargetUnitScaleFactor - PredUnitScaleFactor;
    }

    ClampAndUpdateQ(cpi, QIndex);
}

/**
  \brief Sets the worst quality (and the active worst quality) from a quality setting 0 .. 63.
  \param cpi           The encoder instance.
  \param QualityValue  The quality setting.
*/
// 0x83CE4B70
void ConfigureQuality(CP_INSTANCE *cpi, UINT32 QualityValue)
{
    cpi->Configuration.WorstQuality = 63 - QualityValue;
    cpi->Configuration.ActiveWorstQuality = 63 - QualityValue;
}
