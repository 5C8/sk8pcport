// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The public interface of the VP6 decoder: starting and stopping a decoder, its parameters, decoding a frame
/// directly or through the job manager (a decode job and a callback job per frame, two frames in flight), and the
/// decoded frame's buffers.
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (the binary's __FILE__
/// names it vfwpbdll_if.c; it was compiled as C++, the public API extern "C"). Names are Skate 2's (vp6 2.02.01, which
/// has the same functions; VP6_DecodeFrameToYUV_internal is its name for the static decoder) and Skate It's. The
/// asserts sit on the lines the binary passes; the functions without asserts start on Skate 2's lines.

#include "vp6/type_aliases.h"

#include <assert.h>
#include <string.h>

#include "job_manager/job.h"
#include "job_manager/job_scheduler.h"
#include "eathread/eathread_semaphore.h"      // EA::Thread::SemaphoreFactory

#include "vp6/vfw_pb_interface.h"
#include "pbdll.h"
#include "duck_mem.h"

/// This file's asserts test their expression before calling assert, which tests it again: the binary evaluates
/// each expression twice (the second semaphore GetCount call, the repeated PostProcessingLevel test of
/// VP6_GetYUVConfig). The macro's name is a reconstruction.
#define VP6_ASSERT(expr)        if (!(expr)) assert(expr)

/// Frame type of a key frame (PB_INSTANCE::FrameType).
#define BASE_FRAME              0

/// Decode jobs: each frame in flight has a decode job and a callback job that runs when it ends.
#define NUM_DECODE_JOB_SETS     2
#define JOBS_PER_SET            2

/// Post-processing level VP6_SetPbParam ignores.
#define POSTPROC_LEVEL_IGNORED  9

/// Width of the border around the reconstructed luma plane, in pixels (chroma: half), on each side.
#define UMV_BORDER              48

/**
  \brief Gives the decoder's version string.
  \return  "6.1.0.5".
*/
// 0x83CCE408
const char *VP60D_GetVersionNumber()
{
    return "6.1.0.5";
}



































































































































































































































































































































/**
  \brief Creates a decoder for frames of the given size. With useSPU, frames are decoded by jobs on the given
         scheduler (VP6_DecodeFrameToYUV_JOB): the decoder then owns two sets of a decode job and a callback job,
         their parameter blocks and two semaphores.
  \param pbi           Receives the decoder.
  \param ImageWidth    Width of the frames, in pixels.
  \param ImageHeight   Height of the frames, in pixels.
  \param useSPU        Whether to decode through the job manager.
  \param jobScheduler  The scheduler of the decode jobs (useSPU only).
  \param jobAffinity   The affinity of the decode jobs (useSPU only).
  \return              TRUE, or FALSE when the frame buffers could not be allocated (the decoder is deleted).
*/
// 0x83CCE418
int VP6_StartDecoder(PB_INSTANCE **pbi, unsigned int ImageWidth, unsigned int ImageHeight, bool useSPU,
                     EA::Jobs::JobScheduler *jobScheduler, EA::Jobs::JobAffinity jobAffinity)
{
    int i;

    *pbi = VP6_CreatePBInstance();

    (*pbi)->Configuration.VideoFrameWidth = ImageWidth;
    (*pbi)->Configuration.VideoFrameHeight = ImageHeight;
    (*pbi)->frameinfo = CreateFrameInfoInstance(&(*pbi)->Configuration);
    (*pbi)->quantizer = VP6_CreateQuantizer();

    if (!VP6_InitFrameDetails(*pbi))
    {
        VP6_DeletePBInstance(pbi);
        return FALSE;
    }

    // No quantizer tables built yet.
    (*pbi)->quantizer->LastQuantizerValue = 0;

    if (useSPU)
    {
        (*pbi)->useJOB = 1;
        (*pbi)->curJobIndex = 0;
        (*pbi)->jobScheduler = jobScheduler;
        (*pbi)->jobAffinity = jobAffinity;
        (*pbi)->curJobIndex = 0;

        (*pbi)->jobs = (EA::Jobs::Job *)duck_mallocAlign(NUM_DECODE_JOB_SETS * JOBS_PER_SET * sizeof(EA::Jobs::Job), 16,
                                                         DMEM_GENERAL);

























































        VP6_ASSERT((*pbi)->jobs);

        for (i = 0; i < NUM_DECODE_JOB_SETS; i++)
        {
            new (&(*pbi)->jobs[i * JOBS_PER_SET]) EA::Jobs::Job("VP6 Decode Job");
            new (&(*pbi)->jobs[i * JOBS_PER_SET + 1]) EA::Jobs::Job("VP6 Data Transfer Job");
        }

        // The callback job's parameter blocks (32 bytes each) and the decode job's (24 bytes each).
        (*pbi)->decodeCallbakJobParams =
            (DecodeCallBackJobParams *)duck_mallocAlign(NUM_DECODE_JOB_SETS * sizeof(DecodeCallBackJobParams), 16,
                                                        DMEM_GENERAL);

        VP6_ASSERT((*pbi)->decodeCallbakJobParams);
        (*pbi)->decodeJobParams =
            (DecodeJobParams *)duck_mallocAlign(NUM_DECODE_JOB_SETS * sizeof(DecodeJobParams), 16, DMEM_GENERAL);
        VP6_ASSERT((*pbi)->decodeJobParams);
        (*pbi)->pDecDoneSemaphoreMem = duck_mallocAlign(EA::Thread::SemaphoreFactory::GetSemaphoreSize(), 16,
                                                        DMEM_GENERAL);
        VP6_ASSERT((*pbi)->pDecDoneSemaphoreMem);
        (*pbi)->pDecDoneSemaphore = EA::Thread::SemaphoreFactory::ConstructSemaphore((*pbi)->pDecDoneSemaphoreMem);
        (*pbi)->pCallbackDoneSemaphoreMem = duck_mallocAlign(EA::Thread::SemaphoreFactory::GetSemaphoreSize(), 16,
                                                             DMEM_GENERAL);

        VP6_ASSERT((*pbi)->pCallbackDoneSemaphoreMem);
        (*pbi)->pCallbackDoneSemaphore =
            EA::Thread::SemaphoreFactory::ConstructSemaphore((*pbi)->pCallbackDoneSemaphoreMem);
    }
    else
    {
        (*pbi)->useJOB = 0;
    }

    return TRUE;
}

/**
  \brief Reads a decoder parameter: only PBC_SET_POSTPROC (the post-processing level) is answered.
  \param pbi        The decoder.
  \param Command    The parameter.
  \param Parameter  Receives the value; left alone for other parameters.
*/
// 0x83CCE688
void VP6_GetPbParam(PB_INSTANCE *pbi, PB_COMMAND_TYPE Command, unsigned int *Parameter)
{
    switch (Command)
    {
    case PBC_SET_POSTPROC:
        *Parameter = pbi->PostProcessingLevel;
        break;

    default:
        break;
    }
}

/**
  \brief Sets a decoder parameter: the post-processing level (PBC_SET_POSTPROC; level 9 is ignored). This version
         cannot change the reference frame or add noise; the others are ignored.
  \param pbi        The decoder.
  \param Command    The parameter.
  \param Parameter  The value.
*/
// 0x83CCE6A0
void VP6_SetPbParam(PB_INSTANCE *pbi, PB_COMMAND_TYPE Command, unsigned int Parameter)
{
    if (Command == PBC_SET_POSTPROC)
    {
        if (Parameter != POSTPROC_LEVEL_IGNORED)
            pbi->PostProcessingLevel = Parameter;
    }
    else switch (Command)
    {
    case PBC_SET_ADDNOISE:
        // Noise is not supported.





























































        VP6_ASSERT(0);
        break;

    case PBC_SET_REFERENCEFRAME:
        // The reference frame cannot be replaced.





        VP6_ASSERT(0);
        break;

    default:
        break;
    }
}












































































































































/**
  \brief Describes the decoded frame: the plane sizes and strides, and the visible planes inside the last
         reconstructed frame (past its border). Post-processing and interlaced output are not supported.
  \param pbi        The decoder.
  \param YuvConfig  Receives the description.
*/
// 0x83CCE6F8
void VP6_GetYUVConfig(PB_INSTANCE *pbi, YUV_BUFFER_CONFIG *YuvConfig)
{
































































































    VP6_ASSERT(!(pbi->PostProcessingLevel || pbi->Configuration.Interlaced));











































































    VP6_ASSERT(!(pbi->PostProcessingLevel || pbi->Configuration.Interlaced));

    YuvConfig->YWidth = pbi->Configuration.VideoFrameWidth;
    YuvConfig->YHeight = pbi->Configuration.VideoFrameHeight;
    YuvConfig->YStride = pbi->Configuration.YStride;
    YuvConfig->UVWidth = pbi->Configuration.VideoFrameWidth >> 1;
    YuvConfig->UVHeight = pbi->Configuration.VideoFrameHeight >> 1;
    YuvConfig->UVStride = pbi->Configuration.UVStride;

    // The first visible pixel of each plane: UMV_BORDER rows and columns into the plane.
    YuvConfig->YBuffer = (char *)pbi->LastFrameRecon + pbi->ReconYDataOffset +
                         UMV_BORDER * (pbi->Configuration.YStride + 1);
    YuvConfig->UBuffer = (char *)pbi->LastFrameRecon + pbi->ReconUDataOffset +
                         (UMV_BORDER / 2) * (pbi->Configuration.UVStride + 1);
    YuvConfig->VBuffer = (char *)pbi->LastFrameRecon + pbi->ReconVDataOffset +
                         (UMV_BORDER / 2) * (pbi->Configuration.UVStride + 1);
    YuvConfig->YBufferStart = (char *)pbi->LastFrameRecon + pbi->ReconYDataOffset;

    ClearSysState();
}

/**
  \brief Decodes a frame: reads its header, starts the second partition's reader (boolean or Huffman), decodes
         the macroblocks, then rotates the frame buffers (the new frame becomes the last frame; a key frame or a
         golden frame refresh also makes it the golden frame) and extends the new frame's border.
  \param pbi             The decoder.
  \param VideoBufferPtr  The compressed frame.
  \param ByteCount       Its size (not used).
  \param ImageWidth      Not used.
  \param ImageHeight     Not used.
  \return                0, or -1 when the frame header is invalid.
*/
// 0x83CCE868
static int VP6_DecodeFrameToYUV_internal(PB_INSTANCE *pbi, char *VideoBufferPtr, unsigned int ByteCount,
                                         unsigned int ImageWidth, unsigned int ImageHeight)
{
    unsigned char *tmp;

    InitHeaderBuffer(&pbi->Header, (unsigned char *)VideoBufferPtr);
    if (!VP6_LoadFrame(pbi))
        return -1;

    // The second partition: Huffman-coded tokens, or a second boolean coder.
    if (pbi->UseHuffman)
    {
        pbi->br3.bitsinremainder = 0;
        pbi->br3.remainder = 0;
        pbi->br3.position = (unsigned char *)VideoBufferPtr + pbi->Buff2Offset;
    }
    else
    {
        VP6_StartDecode(&pbi->br2, (unsigned char *)VideoBufferPtr + pbi->Buff2Offset);
    }

    VP6_DecodeFrameMbs(pbi);

    // The previous frame's callback job must be done with the frame buffers before they rotate.
    pbi->pCallbackDoneSemaphore->Wait();





















































































    VP6_ASSERT(pbi->pCallbackDoneSemaphore->GetCount() == 0);

    tmp = pbi->LastFrameRecon;
    pbi->LastFrameRecon = pbi->ThisFrameRecon;
    pbi->ThisFrameRecon = pbi->OtherFrameRecon ? pbi->OtherFrameRecon : tmp;
    pbi->OtherFrameRecon = 0;

    UpdateUMVBorder(pbi->frameinfo, pbi->LastFrameRecon);

    if (pbi->FrameType == BASE_FRAME || pbi->RefreshGoldenFrame)
    {
        // The old golden frame's buffer is reused for the next frame.
        pbi->OtherFrameRecon = pbi->GoldenFrame;
        pbi->GoldenFrame = pbi->LastFrameRecon;
    }

    ClearSysState();
    return 0;
}


























































































































































/**
  \brief The callback job of a frame: tells VP6_DecodeFrameToYUV_JOB a new decode may start, hands the decoded
         frame to the user's callback, then signals that the frame buffers are free again.
  \param spuID     Not used.
  \param data      The frame's DecodeCallBackJobParams.
  \param dataSize  Not used.
  \return          0.
*/
// 0x83CCE998
int DecodeCallBackJob(unsigned int spuID, void *data, unsigned int dataSize)
{
    DecodeCallBackJobParams *params = (DecodeCallBackJobParams *)data;
    YUV_BUFFER_CONFIG yuv;

    VP6_GetYUVConfig(params->pbi, &yuv);
    params->pbi->pDecDoneSemaphore->Post(1);

    params->decodeCallback((int)params->frameNumber, yuv.YBufferStart, yuv.YWidth, yuv.YHeight,
                           params->cbUserData1, params->cbUserData2, params->cbUserData3);

    params->pbi->pCallbackDoneSemaphore->Post(1);
    return 0;
}











/**
  \brief The decode job of a frame.
  \param data      The frame's DecodeJobParams.
  \param dataSize  Not used.
  \return          VP6_DecodeFrameToYUV_internal's result.
*/
// 0x83CCEA18
int XenonDecodeJob(unsigned int, void *data, unsigned int dataSize)
{
    DecodeJobParams *params = (DecodeJobParams *)data;

    return VP6_DecodeFrameToYUV_internal(params->pbi, params->inputChunk, params->inputChunkSize, params->imageWidth,
                                         params->imageHeight);
}











/**
  \brief Decodes a frame through the job manager: sets up the next set of a decode job and a callback job that
         depends on it (waiting first for the set's previous callback job, from the third frame on), waits until
         the previous frame's callback job has started, then adds both jobs to the scheduler.
  \param pbi                The decoder.
  \param VideoBufferPtr     The compressed frame.
  \param ByteCount          Its size.
  \param ImageWidth         Not used.
  \param ImageHeight        Not used.
  \param frameNumber        Number of the frame, from 0; passed on to the callback.
  \param decodeCallbackFcn  Called with the decoded frame.
  \param cbUserData1        Passed on to the callback.
  \param cbUserData2        Passed on to the callback.
  \param cbUserData3        Passed on to the callback.
  \return                   0.
*/
// 0x83CCEA38
int VP6_DecodeFrameToYUV_JOB(PB_INSTANCE *pbi, char *VideoBufferPtr, unsigned int ByteCount, unsigned int ImageWidth,
                             unsigned int ImageHeight, int frameNumber, VP6_DECODE_CALLBACK decodeCallbackFcn,
                             void *cbUserData1, void *cbUserData2, void *cbUserData3)
{
    int jobIndex = pbi->curJobIndex;
    EA::Jobs::Job *decodeJob = &pbi->jobs[jobIndex * JOBS_PER_SET];
    EA::Jobs::Job *callbackJob = &pbi->jobs[jobIndex * JOBS_PER_SET + 1];
    DecodeJobParams *decodeParams;
    DecodeCallBackJobParams *callbackParams;

    // This set's jobs were used two frames ago.
    if (frameNumber >= NUM_DECODE_JOB_SETS)
        callbackJob->SleepOn();

    decodeJob->Clear();
    callbackJob->Clear();

    pbi->decodeJobParams[jobIndex].pbi = pbi;
    pbi->decodeJobParams[jobIndex].inputChunk = VideoBufferPtr;
    pbi->decodeJobParams[jobIndex].inputChunkSize = ByteCount;
    pbi->decodeJobParams[jobIndex].frameNumber = frameNumber;

    pbi->decodeCallbakJobParams[jobIndex].pbi = pbi;
    pbi->decodeCallbakJobParams[jobIndex].frameNumber = frameNumber;
    pbi->decodeCallbakJobParams[jobIndex].decodeCallback = decodeCallbackFcn;
    pbi->decodeCallbakJobParams[jobIndex].cbUserData1 = cbUserData1;
    pbi->decodeCallbakJobParams[jobIndex].cbUserData2 = cbUserData2;
    pbi->decodeCallbakJobParams[jobIndex].cbUserData3 = cbUserData3;

    decodeJob->SetData(&pbi->decodeJobParams[jobIndex], sizeof(DecodeJobParams));
    decodeJob->SetCode(EA::Jobs::JOB_ENVIRONMENT_LOCAL, (const void *)XenonDecodeJob, 0);
    decodeJob->SetAffinity((EA::Jobs::JobAffinity)pbi->jobAffinity);

    callbackJob->SetData(&pbi->decodeCallbakJobParams[jobIndex], sizeof(DecodeCallBackJobParams));
    callbackJob->SetCode(EA::Jobs::JOB_ENVIRONMENT_LOCAL, (const void *)DecodeCallBackJob, 0);
    callbackJob->SetAllowSleepOn(true);
    callbackJob->DependsOn(decodeJob, EA::Jobs::Event::EVENT_WHEN_JOB_END);

    // There is no previous frame to wait for: let the first frame through.
    if (frameNumber == 0)
    {
        pbi->pDecDoneSemaphore->Post(1);
        pbi->pCallbackDoneSemaphore->Post(1);
    }

    pbi->pDecDoneSemaphore->Wait();































































    VP6_ASSERT(pbi->pDecDoneSemaphore->GetCount() == 0);

    ((EA::Jobs::JobScheduler *)pbi->jobScheduler)->AddJobs(decodeJob, JOBS_PER_SET);

    pbi->curJobIndex = (pbi->curJobIndex + 1) % NUM_DECODE_JOB_SETS;
    return 0;
}
























































































































































































/**
  \brief Decodes a frame on the calling thread.
  \param pbi             The decoder.
  \param VideoBufferPtr  The compressed frame.
  \param ByteCount       Its size.
  \param ImageWidth      Not used.
  \param ImageHeight     Not used.
  \return                0, or -1 when the frame header is invalid.
*/
// 0x83CCEC38
int VP6_DecodeFrameToYUV(PB_INSTANCE *pbi, char *VideoBufferPtr, unsigned int ByteCount, unsigned int ImageWidth,
                         unsigned int ImageHeight)
{
    return VP6_DecodeFrameToYUV_internal(pbi, VideoBufferPtr, ByteCount, ImageWidth, ImageHeight);
}

/**
  \brief Gives the luma plane of the frame being reconstructed (its buffer start).
  \param pbi  The decoder.
  \return     The plane.
*/
// 0x83CCEC40
unsigned char *VP6_GetPtrToYPlane(PB_INSTANCE *pbi)
{
    return pbi->ThisFrameRecon;
}

/**
  \brief Gives the U plane of the frame being reconstructed.
  \param pbi  The decoder.
  \return     The plane.
*/
// 0x83CCEC48
unsigned char *VP6_GetPtrToUPlane(PB_INSTANCE *pbi)
{
    return pbi->ThisFrameRecon + pbi->ReconUDataOffset;
}

/**
  \brief Gives the V plane of the frame being reconstructed.
  \param pbi  The decoder.
  \return     The plane.
*/
// 0x83CCEC58
unsigned char *VP6_GetPtrToVPlane(PB_INSTANCE *pbi)
{
    return pbi->ThisFrameRecon + pbi->ReconVDataOffset;
}
























/**
  \brief Deletes a decoder: waits for its callback jobs, destroys its jobs and semaphores, then frees its
         quantizer, frame buffers and the instance, and clears the caller's pointer.
  \param pbi  The caller's pointer to the decoder; nothing happens when it is null.
  \return     TRUE.
*/
// 0x83CCEC68
int VP6_StopDecoder(PB_INSTANCE **pbi)
{
    int i;

    if (*pbi)
    {
        if ((*pbi)->useJOB)
        {
            for (i = 0; i < NUM_DECODE_JOB_SETS; i++)
            {
                EA::Jobs::Job *callbackJob = &(*pbi)->jobs[i * JOBS_PER_SET + 1];

                if (callbackJob->GetAllowSleepOn())
                    callbackJob->SleepOn();
            }

            for (i = 0; i < NUM_DECODE_JOB_SETS; i++)
            {
                EA::Jobs::Job *decodeJob = &(*pbi)->jobs[i * JOBS_PER_SET];
                EA::Jobs::Job *callbackJob = &(*pbi)->jobs[i * JOBS_PER_SET + 1];

                decodeJob->~Job();
                callbackJob->~Job();
            }

            duck_freeAlign((*pbi)->jobs);
            (*pbi)->jobs = 0;
            duck_freeAlign((*pbi)->decodeCallbakJobParams);
            (*pbi)->decodeCallbakJobParams = 0;
            duck_freeAlign((*pbi)->decodeJobParams);
            (*pbi)->decodeJobParams = 0;

            EA::Thread::SemaphoreFactory::DestructSemaphore((*pbi)->pDecDoneSemaphore);
            duck_freeAlign((*pbi)->pDecDoneSemaphoreMem);
            (*pbi)->pDecDoneSemaphoreMem = 0;
            EA::Thread::SemaphoreFactory::DestructSemaphore((*pbi)->pCallbackDoneSemaphore);
            duck_freeAlign((*pbi)->pCallbackDoneSemaphoreMem);
            (*pbi)->pCallbackDoneSemaphoreMem = 0;
        }

        (*pbi)->jobScheduler = 0;

        VP6_DeleteQuantizer(&(*pbi)->quantizer);
        DeleteFrameInfoInstance(&(*pbi)->frameinfo);
        VP6_DeleteFragmentInfo(*pbi);
        VP6_DeleteFrameInfo(*pbi);
        VP6_DeletePBInstance(pbi);
    }

    return TRUE;
}
