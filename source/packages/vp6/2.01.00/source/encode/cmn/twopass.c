// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's two-pass statistics: the first pass writes one line of statistics per frame (and their totals,
/// to a second ".sst" file); the second pass reads the totals back and derives the worst quality and the bit budget
/// of the clip from them.
/// The vp6encode library shipped without debug info, so this file was rebuilt from the binary (parameter names are
/// Skate 2's; local names are reconstructions). Pass2Control's assert is on the line the binary passes (314).

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "../../decode/cmn/compdll.h"
#include "../../decode/cmn/quantize.h"
#include "../../decode/cmn/vputil_if.h"
#include "twopass.h"

/// FrameType of a key frame.
#define BASE_FRAME              0

/// Length of the statistics file names (the first-pass file name plus ".sst") and of the lines skipped on input.
#define STATS_LINE_LENGTH       1024

/**
  \brief Clears a statistics record (QValue and frame are left as they are).
  \param section  The record.
*/
// 0x83CE3950
void ZeroStats(FIRSTPASS_STATS *section)
{
    section->MotionSpeed = 0;
    section->VarianceX = 0;
    section->VarianceY = 0;
    section->PercentGolden = 0;
    section->PercentMotionY = 0;
    section->PercentMotion = 0;
    section->PercentNewMotion = 0;
    section->MeanInterError = 0;
    section->MeanIntraError = 0;
    section->BitsPerMacroblock = 0;
    section->SqBitsPerMacroblock = 0;
    section->PSNR = 0;
    section->count = 0;
    section->isGolden = 0;
    section->isKey = 0;
}

/**
  \brief Adds one frame's statistics to a running total and counts the frame.
  \param section  The total.
  \param frame    The frame's statistics.
*/
// 0x83CE39A0
void AccumulateStats(FIRSTPASS_STATS *section, FIRSTPASS_STATS *frame)
{
    section->count++;
    section->MotionSpeed += frame->MotionSpeed;
    section->VarianceX += frame->VarianceX;
    section->VarianceY += frame->VarianceY;
    section->PercentGolden += frame->PercentGolden;
    section->PercentMotionY += frame->PercentMotionY;
    section->PercentMotion += frame->PercentMotion;
    section->PercentNewMotion += frame->PercentNewMotion;
    section->MeanInterError += frame->MeanInterError;
    section->MeanIntraError += frame->MeanIntraError;
    section->BitsPerMacroblock += frame->BitsPerMacroblock;
    section->SqBitsPerMacroblock += frame->SqBitsPerMacroblock;
    section->PSNR += frame->PSNR;
    section->isGolden += frame->isGolden;
    section->isKey += frame->isKey;
}

/**
  \brief Turns a total into the average per frame (the real-valued statistics; nothing for an empty total).
  \param section  The total.
*/
// 0x83CE3A90
void AvgStats(FIRSTPASS_STATS *section)
{
    if (section->count)
    {
        section->MotionSpeed *= 1.0 / section->count;
        section->VarianceX *= 1.0 / section->count;
        section->VarianceY *= 1.0 / section->count;
        section->PercentGolden *= 1.0 / section->count;
        section->PercentMotionY *= 1.0 / section->count;
        section->PercentMotion *= 1.0 / section->count;
        section->PercentNewMotion *= 1.0 / section->count;
        section->MeanInterError *= 1.0 / section->count;
        section->MeanIntraError *= 1.0 / section->count;
        section->BitsPerMacroblock *= 1.0 / section->count;
        section->SqBitsPerMacroblock *= 1.0 / section->count;
        section->PSNR *= 1.0 / section->count;
    }
}

/**
  \brief Writes one line of statistics (the columns of the header Pass2Initialize writes).
  \param f      The statistics file.
  \param stats  The statistics.
*/
// 0x83CE3B50
void OutputStats(FILE *f, FIRSTPASS_STATS *stats)
{
    fprintf(f, "%8d %8d %8d %8d %12.04f %12.04f %12.04f %12.04f %12.04f %12.04f %12.04f %12.04f %12.04f %12.04f \n",
            stats->frame, stats->count, stats->isKey, stats->isGolden, stats->BitsPerMacroblock,
            stats->SqBitsPerMacroblock, stats->MeanInterError, stats->MeanIntraError, stats->MotionSpeed,
            stats->VarianceX, stats->VarianceY, stats->PercentMotion, stats->PercentNewMotion, stats->PercentGolden);
}

/**
  \brief Reads one line of statistics written by OutputStats.
  \param f      The statistics file.
  \param stats  Receives the statistics.
*/
// 0x83CE3BE8
void InputStats(FILE *f, FIRSTPASS_STATS *stats)
{
    fscanf(f, "%d %d %d %d %lg %lg %lg %lg %lg %lg %lg %lg %lg %lg \n",
           &stats->frame, &stats->count, &stats->isKey, &stats->isGolden, &stats->BitsPerMacroblock,
           &stats->SqBitsPerMacroblock, &stats->MeanInterError, &stats->MeanIntraError, &stats->MotionSpeed,
           &stats->VarianceX, &stats->VarianceY, &stats->PercentMotion, &stats->PercentNewMotion, &stats->PercentGolden);
}

/**
  \brief Sets up a two-pass encode. First pass: clears the totals and creates the statistics files (the per-frame
         file and its ".sst" totals file) with their header lines. Second pass: opens them, reads the first pass's
         totals and derives the worst quality from the bits per macroblock (and their spread) the target rate
         allows, and the clip's bit budget.
  \param cpi         The encoder instance (cpi->pass says which pass this is).
  \param CompConfig  The configuration, with the statistics file name.
*/
// 0x83CE3C70
void Pass2Initialize(CP_INSTANCE *cpi, COMP_CONFIG_VP6 *CompConfig)
{
    char FileName[STATS_LINE_LENGTH];
    int MBs;
    double Spread;
    double Q;

    if (cpi->pass == 2)
    {
        MBs = (cpi->pb.MBCols - 2 * BORDER_MBS) * (cpi->pb.MBRows - 2 * BORDER_MBS);
        ClearSysState();

        cpi->fs = fopen(CompConfig->FirstPassFile, "r");
        strncpy(FileName, CompConfig->FirstPassFile, STATS_LINE_LENGTH);
        strcat(FileName, ".sst");
        cpi->ss = fopen(FileName, "r");

        // Skip the header lines; the totals file then holds the first pass's totals.
        fgets(FileName, STATS_LINE_LENGTH, cpi->fs);
        fgets(FileName, STATS_LINE_LENGTH, cpi->ss);
        InputStats(cpi->ss, &cpi->fpmss);

        // The quality the target rate allows: the more bits a macroblock had (per frame, against the target), the
        // lower; each step of the quantizer index changes the size by 4%. The spread of the bits per macroblock
        // (their standard deviation) lowers it further.
        Spread = (sqrt(cpi->fpmss.SqBitsPerMacroblock - cpi->fpmss.BitsPerMacroblock * cpi->fpmss.BitsPerMacroblock) +
                  2.0) * (2.0 / 7.0);
        Q = 32.0 - (log((double)cpi->Configuration.OutputFrameRate * MBs * cpi->fpmss.BitsPerMacroblock /
                        cpi->Configuration.TargetBandwidth) / log(1.04) + Spread + 0.5);

        if (Q < cpi->Configuration.WorstQuality)
            Q = cpi->Configuration.WorstQuality;
        if (Q > cpi->Configuration.ActiveBestQuality)
            Q = cpi->Configuration.ActiveBestQuality;

        cpi->PassedInWorstQ = cpi->Configuration.WorstQuality;
        cpi->Configuration.WorstQuality = (int)Q;
        cpi->CalculatedWorstQ = cpi->Configuration.WorstQuality;
        cpi->Configuration.ActiveWorstQuality = cpi->Configuration.WorstQuality;

        cpi->FramesYetToEncode = cpi->fpmss.count;
        cpi->TotalBitsPerMB = cpi->FramesYetToEncode * cpi->fpmss.BitsPerMacroblock;
        cpi->TotalBitsLeftInClip =
            (double)cpi->ActualTargetBitRate * cpi->fpmss.count / cpi->Configuration.OutputFrameRate;
    }
    else if (cpi->pass == 1)
    {
        ZeroStats(&cpi->fpmss);

        cpi->fs = fopen(CompConfig->FirstPassFile, "w");
        fprintf(cpi->fs, "%8s %8s %8s %8s %12s %12s %12s %12s %12s %12s %12s %12s %12s %12s \n", "", "#", "key",
                "golden", "bits/mb", "sq bits/mb", "Inter", "Intra", "Motion", "VarX", "VarY", "%Motion",
                "%NewMotion", "%Golden");

        strncpy(FileName, CompConfig->FirstPassFile, STATS_LINE_LENGTH);
        strcat(FileName, ".sst");
        cpi->ss = fopen(FileName, "w");
        fprintf(cpi->ss, "%8s %8s %8s %8s %12s %12s %12s %12s %12s %12s %12s %12s %12s %12s \n", "", "#", "key",
                "golden", "bits/mb", "sq bits/mb", "Inter", "Intra", "Motion", "VarX", "VarY", "%Motion",
                "%NewMotion", "%Golden");
    }
}

/**
  \brief Per-frame control of the second pass: not implemented in this version (asserts).
  \param cpi  The encoder instance.
*/
// 0x83CE40C8
// The binary's assert passes line 314 (the original file had more above it).
#line 312
void Pass2Control(CP_INSTANCE *cpi)
{
    assert(0 && "don't call this");
}

/**
  \brief First pass: records the statistics of the frame just coded, adds them to the totals and writes them to the
         statistics file.
  \param cpi  The encoder instance.
*/
// 0x83CE40E0
void Pass1Output(CP_INSTANCE *cpi)
{
    int MBs = (cpi->pb.MBCols - 2 * BORDER_MBS) * (cpi->pb.MBRows - 2 * BORDER_MBS);

    ClearSysState();

    cpi->fps.BitsPerMacroblock = (double)cpi->ThisFrameSize / MBs;
    cpi->fps.MeanInterError = (double)cpi->InterErrorb / MBs;
    cpi->fps.MeanIntraError = (double)cpi->IntraError / MBs;
    cpi->fps.SqBitsPerMacroblock = cpi->fps.BitsPerMacroblock * cpi->fps.BitsPerMacroblock;
    cpi->fps.frame = (int)(cpi->CurrentFrame - 1);
    cpi->fps.isKey = (cpi->pb.FrameType == BASE_FRAME);
    cpi->fps.isGolden = cpi->pb.RefreshGoldenFrame;
    cpi->fps.QValue = cpi->pb.quantizer->FrameQIndex;
    cpi->fps.PSNR = 60.0;

    AccumulateStats(&cpi->fpmss, &cpi->fps);
    OutputStats(cpi->fs, &cpi->fps);
}
