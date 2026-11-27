// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 generic player (Snd9::GenericPlayer): identifies a sound file's format through the registered format
/// handlers and forwards playback control to that format's driver; files are streamed through an
/// rw::core::filesys::Stream whose parse function is gp_GenericParser.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 module file list (UNPROVEN for 3.02.00); the definition order follows the
/// binary's four emission runs, appended in run order (their interleaving is UNPROVEN). Nothing in the game calls
/// GenericPlayer; the linker kept it all.

#include "snd/sndo.h"
#include "sndcmn.h"
#include "sgp.h"

namespace Snd9 {

enum
{
    /// Confidence (percent) from which a format handler's identification is accepted.
    kMinFormatConfidence = 95,
    /// Bytes a streamed file must have buffered before its format is identified.
    kFormatIdentifyBytes = 0x4000,
    /// Requests the player's stream can queue.
    kStreamRequests = 5,
    /// Alignment of the stream buffer.
    kStreamBufferAlignment = 16,
};

// The binary has memFormatHandlers at 0x845A4BDC, fileFormatHandlers at 0x845A4BE0 (an -Ox listing emits the two
// in the same order whichever is defined first). No dynamic initializer at -Ox: the inline constructor is folded.
CListDStack memFormatHandlers;
CListDStack fileFormatHandlers;

/**
  \brief Adds a format that GenericPlayer::PlayMem can identify.
  \param pHandler  The format's identification handler.
*/
// 0x8312AEC8
void registerMemFormatHandler(FormatIDHandler *pHandler)
{
    memFormatHandlers.Push(&pHandler->ln);
}

/**
  \brief Adds a format that GenericPlayer::PlayFile can identify.
  \param pHandler  The format's identification handler.
*/
// 0x8312AEF8
void registerFileFormatHandler(FormatIDHandler *pHandler)
{
    fileFormatHandlers.Push(&pHandler->ln);
}

/**
  \brief Stream parse function of a generic player's file requests. Until a driver plays the file it waits for
  kFormatIdentifyBytes, identifies the format with the file format handlers and starts the format's driver on the
  data; after that every call goes to the driver's Parse.
  \param pData           The buffered data.
  \param dataSize        Bytes buffered.
  \param requestId       The stream request.
  \param pParseContext   The GenericPlayerPrivate.
  \param pFilterFunc     Chunk filter (unused).
  \param pFilterContext  The filter's context (unused).
  \param pBlockSize      Receives the bytes consumed.
  \return                The driver's parse result; PARSE_RETURN_CHUNK_END_REQ when no handler knows the format.
*/
// 0x8312AF28
rw::core::filesys::Stream::ParseReturnValue gp_GenericParser(void *pData, unsigned int dataSize, int requestId,
                                                             void *pParseContext, bool (*pFilterFunc)(void *, void *),
                                                             void *pFilterContext, unsigned int *pBlockSize)
{
    (void)pFilterFunc;
    (void)pFilterContext;

    GenericPlayerPrivate *pPrivate = static_cast<GenericPlayerPrivate *>(pParseContext);
    PlayerDriver *pDriver = 0;
    *pBlockSize = 0;

    if (pPrivate->pDriver)
    {
        return pPrivate->pDriver->Parse(pData, dataSize, requestId, pPrivate->pFormatState, pBlockSize);
    }

    if (dataSize < kFormatIdentifyBytes)
    {
        return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;
    }

    int confidence = 0;
    FormatIDHandler *pHandler = reinterpret_cast<FormatIDHandler *>(fileFormatHandlers.GetHead());
    int fileFormat = -1;
    while (pHandler && confidence < kMinFormatConfidence)
    {
        confidence = pHandler->pidfn(pData, pPrivate->size, &pDriver, &fileFormat);
        pHandler = reinterpret_cast<FormatIDHandler *>(pHandler->ln.GetNext());
    }

    if (!pHandler && confidence < kMinFormatConfidence)
    {
        pPrivate->status = STATUS_OVER;
        *pBlockSize = 0;
        return rw::core::filesys::Stream::PARSE_RETURN_CHUNK_END_REQ;
    }

    unsigned int parsedSize = 0;
    pPrivate->fileFormat = fileFormat;
    pPrivate->pFormatState = pDriver->PlayFile(&pPrivate->playerState, static_cast<unsigned char *>(pData), dataSize,
                                               pPrivate->file, pPrivate->pStream, &parsedSize, pPrivate->fileSize);
    pPrivate->pDriver = pDriver;
    pDriver->GetPlayStatus(pPrivate->pFormatState, &pPrivate->status);
    *pBlockSize = parsedSize;
    return static_cast<rw::core::filesys::Stream::ParseReturnValue>(parsedSize > 0);
}

/**
  \brief Variable timer client of SetAutoVolume: steps the volume towards the target each period (the step is
  skipped while it would leave 0..1) and removes itself after the last step. Does nothing while paused.
  \param pClientData  The GenericPlayerPrivate.
*/
// 0x8312B078
void gp_AutoVolServer(void *pClientData)
{
    GenericPlayerPrivate *pPrivate = static_cast<GenericPlayerPrivate *>(pClientData);
    if (pPrivate->autoVolPaused || !pPrivate->pDriver)
    {
        return;
    }

    float volume = pPrivate->autoVolumeInc + pPrivate->playerState.volume;
    if (volume <= 1.0f && volume >= 0.0f)
    {
        pPrivate->playerState.volume = volume;
        pPrivate->pDriver->SetVol(&pPrivate->playerState, pPrivate->pFormatState);
    }

    if (--pPrivate->autoTimes < 0)
    {
        Util::RemoveVariableTimerClient(&pPrivate->variableTimerClient2);
        pPrivate->autoVolActive = 0;
    }
}

/**
  \brief Clears a new player and sets its defaults: full volume, pitch and dry level, the effect levels after the
  record, filters open (low pass 44 kHz, high pass 0), stopped.
  \param pPrivate  The player.
  \return          RESULT_OK.
*/
// 0x8312B158
Result InitializeClass(GenericPlayerPrivate *pPrivate)
{
    memset(pPrivate, 0, sizeof(GenericPlayerPrivate));
    pPrivate->playerState.volume = 1.0f;
    pPrivate->pMem = 0;
    pPrivate->playerState.pitch = 1.0f;
    pPrivate->size = 0;
    pPrivate->playerState.dry = 1.0f;
    pPrivate->playerState.wet = reinterpret_cast<float *>(pPrivate + 1);
    pPrivate->status = STATUS_OVER;
    pPrivate->playerState.lowpass = 44000.0f;
    pPrivate->playerState.highpass = 0.0f;
    return RESULT_OK;
}

// 0x8312B1D8
GenericPlayer::GenericPlayer()
{
}

/**
  \brief Sets the buffer files are streamed through and creates the player's stream on it.
  \param pBuffer        The buffer; its start is moved up to a 16-byte boundary.
  \param bufferSize     Bytes in the buffer.
  \param readBlockSize  Bytes the stream reads at a time.
  \return               RESULT_OK; RESULT_ERR_ALREADYINUSE when the player has a stream already.
*/
// 0x8312B1E0
Result GenericPlayer::SetStreamBuffer(void *pBuffer, int bufferSize, int readBlockSize)
{
    GenericPlayerPrivate *pPrivate = reinterpret_cast<GenericPlayerPrivate *>(this);
    if (!pPrivate)
    {
        return RESULT_ERR_NOTINIT;
    }
    if (pPrivate->pStream)
    {
        return RESULT_ERR_ALREADYINUSE;
    }

    while (reinterpret_cast<unsigned int>(pBuffer) & (kStreamBufferAlignment - 1))
    {
        pBuffer = static_cast<char *>(pBuffer) + 1;
        --bufferSize;
    }
    pPrivate->pMem = pBuffer;
    pPrivate->size = bufferSize;
    memset(pBuffer, 0, bufferSize);

    pPrivate->status = STATUS_STOPPED;
    pPrivate->pStream = rw::core::filesys::Stream::Create(kStreamRequests, pPrivate->pMem, pPrivate->size,
                                                          readBlockSize, gp_GenericParser, pPrivate);
    return RESULT_OK;
}

/**
  \brief Pauses playback (and the auto volume fade).
  \return  The driver's result; RESULT_OK when nothing plays.
*/
// 0x8312B2A0
Result GenericPlayer::Pause()
{
    GenericPlayerPrivate *pPrivate = reinterpret_cast<GenericPlayerPrivate *>(this);
    if (!pPrivate)
    {
        return RESULT_ERR_NOTINIT;
    }
    if (pPrivate->autoVolActive)
    {
        pPrivate->autoVolPaused = 1;
    }
    if (pPrivate->pDriver)
    {
        Result result = pPrivate->pDriver->Pause(pPrivate->pFormatState);
        pPrivate->pDriver->GetPlayStatus(pPrivate->pFormatState, &pPrivate->status);
        return result;
    }
    return RESULT_OK;
}

/**
  \brief Resumes paused playback (and the auto volume fade).
  \return  The driver's result; RESULT_OK when nothing plays.
*/
// 0x8312B338
Result GenericPlayer::Resume()
{
    GenericPlayerPrivate *pPrivate = reinterpret_cast<GenericPlayerPrivate *>(this);
    if (!pPrivate)
    {
        return RESULT_ERR_NOTINIT;
    }
    if (pPrivate->autoVolActive)
    {
        pPrivate->autoVolPaused = 0;
    }
    if (pPrivate->pDriver)
    {
        Result result = pPrivate->pDriver->Resume(&pPrivate->playerState, pPrivate->pFormatState);
        pPrivate->pDriver->GetPlayStatus(pPrivate->pFormatState, &pPrivate->status);
        return result;
    }
    return RESULT_OK;
}

/**
  \brief Stops playback: ends the auto volume fade, cancels the stream request and stops the driver.
  \return  The driver's result; RESULT_OK when nothing plays.
*/
// 0x8312B3D8
Result GenericPlayer::Stop()
{
    GenericPlayerPrivate *pPrivate = reinterpret_cast<GenericPlayerPrivate *>(this);
    if (!pPrivate)
    {
        return RESULT_ERR_NOTINIT;
    }
    if (pPrivate->autoVolActive)
    {
        Util::RemoveVariableTimerClient(&pPrivate->variableTimerClient2);
        pPrivate->autoVolActive = 0;
    }
    if (pPrivate->requestId)
    {
        pPrivate->pStream->CancelRequest(pPrivate->requestId);
        pPrivate->requestId = 0;
    }
    if (pPrivate->pDriver)
    {
        Result result = pPrivate->pDriver->Stop(pPrivate->pFormatState);
        pPrivate->pDriver = 0;
        pPrivate->pFormatState = 0;
        pPrivate->status = STATUS_STOPPED;
        return result;
    }
    return RESULT_OK;
}

/**
  \brief Sets the dry (direct output) level.
  \param dry  The level.
  \return     The driver's result; RESULT_OK when nothing plays (the level applies to the next sound).
*/
// 0x8312B4C0
Result GenericPlayer::SetDry(float dry)
{
    GenericPlayerPrivate *pPrivate = reinterpret_cast<GenericPlayerPrivate *>(this);
    if (!pPrivate)
    {
        return RESULT_ERR_NOTINIT;
    }
    pPrivate->playerState.dry = dry;
    if (pPrivate->pDriver)
    {
        return pPrivate->pDriver->SetDry(&pPrivate->playerState, pPrivate->pFormatState);
    }
    return RESULT_OK;
}

/**
  \brief Sets the send level to one effect bus.
  \param bus  The effect bus.
  \param wet  The level.
  \return     The driver's result; RESULT_OK when nothing plays.
*/
// 0x8312B500
Result GenericPlayer::SetWet(int bus, float wet)
{
    GenericPlayerPrivate *pPrivate = reinterpret_cast<GenericPlayerPrivate *>(this);
    if (!pPrivate)
    {
        return RESULT_ERR_NOTINIT;
    }
    pPrivate->playerState.wet[bus] = wet;
    if (pPrivate->pDriver)
    {
        return pPrivate->pDriver->SetWet(&pPrivate->playerState, bus, pPrivate->pFormatState);
    }
    return RESULT_OK;
}

/**
  \brief Sets the pitch.
  \param pitch  The pitch (1 = original).
  \return       The driver's result; RESULT_OK when nothing plays.
*/
// 0x8312B548
Result GenericPlayer::SetPitch(float pitch)
{
    GenericPlayerPrivate *pPrivate = reinterpret_cast<GenericPlayerPrivate *>(this);
    if (!pPrivate)
    {
        return RESULT_ERR_NOTINIT;
    }
    pPrivate->playerState.pitch = pitch;
    if (pPrivate->pDriver)
    {
        return pPrivate->pDriver->SetPitch(&pPrivate->playerState, pPrivate->pFormatState);
    }
    return RESULT_OK;
}

/**
  \brief Sets the volume, ending an auto volume fade.
  \param volume  The volume (0 to 1).
  \return        The driver's result; RESULT_OK when nothing plays.
*/
// 0x8312B588
Result GenericPlayer::SetVolume(float volume)
{
    GenericPlayerPrivate *pPrivate = reinterpret_cast<GenericPlayerPrivate *>(this);
    if (!pPrivate)
    {
        return RESULT_ERR_NOTINIT;
    }
    if (pPrivate->autoVolActive)
    {
        Util::RemoveVariableTimerClient(&pPrivate->variableTimerClient2);
        pPrivate->autoVolActive = 0;
    }
    pPrivate->playerState.volume = volume;
    if (pPrivate->pDriver)
    {
        return pPrivate->pDriver->SetVol(&pPrivate->playerState, pPrivate->pFormatState);
    }
    return RESULT_OK;
}

/**
  \brief Fades the volume to a target over a time, with a variable timer client (gp_AutoVolServer). A fade
  already running is replaced. Nothing starts while the current volume is outside 0..1; the binary then leaves
  autoVolActive set although the old client was removed (kept).
  \param seconds       Duration of the fade.
  \param targetVolume  Volume at the end of the fade.
  \return              RESULT_OK.
*/
// 0x8312B620
Result GenericPlayer::SetAutoVolume(float seconds, float targetVolume)
{
    GenericPlayerPrivate *pPrivate = reinterpret_cast<GenericPlayerPrivate *>(this);
    if (!pPrivate)
    {
        return RESULT_ERR_NOTINIT;
    }
    if (pPrivate->autoVolActive)
    {
        Util::RemoveVariableTimerClient(&pPrivate->variableTimerClient2);
    }

    float volume = pPrivate->playerState.volume;
    if (volume <= 1.0f && volume >= 0.0f)
    {
        // gVariableTimerPeriod is in milliseconds.
        int steps = RoundToInt((seconds * 1000.0f) / gVariableTimerPeriod) + 1;
        pPrivate->variableTimerClient2.pClientData = pPrivate;
        pPrivate->variableTimerClient2.pClientFunc = gp_AutoVolServer;
        pPrivate->autoTimes = steps;
        pPrivate->autoVolumeInc = (targetVolume - volume) / steps;
        Util::AddVariableTimerClient(&pPrivate->variableTimerClient2);
        pPrivate->autoVolPaused = 0;
        pPrivate->autoVolActive = 1;
    }
    return RESULT_OK;
}

/**
  \brief Sets the low pass filter cutoff.
  \param lowPass  The cutoff in Hz.
  \return         The driver's result; RESULT_OK when nothing plays.
*/
// 0x8312B760
Result GenericPlayer::SetLowPass(float lowPass)
{
    GenericPlayerPrivate *pPrivate = reinterpret_cast<GenericPlayerPrivate *>(this);
    if (!pPrivate)
    {
        return RESULT_ERR_NOTINIT;
    }
    pPrivate->playerState.lowpass = lowPass;
    if (pPrivate->pDriver)
    {
        return pPrivate->pDriver->SetLowPass(&pPrivate->playerState, pPrivate->pFormatState);
    }
    return RESULT_OK;
}

/**
  \brief Sets the high pass filter cutoff.
  \param highPass  The cutoff in Hz.
  \return          The driver's result; RESULT_OK when nothing plays.
*/
// 0x8312B7A0
Result GenericPlayer::SetHighPass(float highPass)
{
    GenericPlayerPrivate *pPrivate = reinterpret_cast<GenericPlayerPrivate *>(this);
    if (!pPrivate)
    {
        return RESULT_ERR_NOTINIT;
    }
    pPrivate->playerState.highpass = highPass;
    if (pPrivate->pDriver)
    {
        return pPrivate->pDriver->SetHighPass(&pPrivate->playerState, pPrivate->pFormatState);
    }
    return RESULT_OK;
}

/**
  \brief Reads the volume.
  \param pVolume  Receives the volume.
  \return         RESULT_OK.
*/
// 0x8312B7E0
Result GenericPlayer::GetVolume(float *pVolume)
{
    GenericPlayerPrivate *pPrivate = reinterpret_cast<GenericPlayerPrivate *>(this);
    if (!pPrivate)
    {
        return RESULT_ERR_NOTINIT;
    }
    *pVolume = pPrivate->playerState.volume;
    return RESULT_OK;
}

/**
  \brief Reads the play status: the driver's, or while a file request has not reached a driver, the player's own
  (a request the stream completed without a driver playing it ends as STATUS_OVER).
  \param pStatus  Receives the status.
  \return         RESULT_OK, or the driver's result.
*/
// 0x8312B800
Result GenericPlayer::GetPlayStatus(Status *pStatus)
{
    GenericPlayerPrivate *pPrivate = reinterpret_cast<GenericPlayerPrivate *>(this);
    if (!pPrivate)
    {
        return RESULT_ERR_NOTINIT;
    }
    if (!pPrivate->pDriver)
    {
        if (pPrivate->requestId && pPrivate->status != STATUS_OVER && pPrivate->status != STATUS_STOPPED &&
            pPrivate->pStream->GetRequestState(pPrivate->requestId) == rw::core::filesys::Stream::REQUESTSTATE_COMPLETED)
        {
            Stop();
            pPrivate->status = STATUS_OVER;
        }
        *pStatus = pPrivate->status;
        return RESULT_OK;
    }
    return pPrivate->pDriver->GetPlayStatus(pPrivate->pFormatState, pStatus);
}

/**
  \brief Reads the play position.
  \param pSeconds  Receives the position in seconds.
  \return          The driver's result; RESULT_ERR_NOTINIT when nothing plays.
*/
// 0x8312B8B8
Result GenericPlayer::GetCurPosInTime(float *pSeconds)
{
    GenericPlayerPrivate *pPrivate = reinterpret_cast<GenericPlayerPrivate *>(this);
    if (!pPrivate)
    {
        return RESULT_ERR_NOTINIT;
    }
    if (!pPrivate->pDriver)
    {
        return RESULT_ERR_NOTINIT;
    }
    return pPrivate->pDriver->GetCurPosInTime(pPrivate->pFormatState, pSeconds);
}

/**
  \brief Reads the length of the sound.
  \param pSeconds  Receives the length in seconds.
  \return          The driver's result; RESULT_ERR_NOTINIT when nothing plays.
*/
// 0x8312B8E8
Result GenericPlayer::GetLengthInTime(float *pSeconds)
{
    GenericPlayerPrivate *pPrivate = reinterpret_cast<GenericPlayerPrivate *>(this);
    if (!pPrivate)
    {
        return RESULT_ERR_NOTINIT;
    }
    if (!pPrivate->pDriver)
    {
        return RESULT_ERR_NOTINIT;
    }
    return pPrivate->pDriver->GetLengthInTime(pPrivate->pFormatState, pSeconds);
}

/**
  \brief Reads the format of the sound playing.
  \param pFileFormat  Receives the format.
  \return             RESULT_OK; RESULT_ERR_NOTINIT when nothing plays.
*/
// 0x8312B918
Result GenericPlayer::GetFileFormat(FileFormat *pFileFormat)
{
    GenericPlayerPrivate *pPrivate = reinterpret_cast<GenericPlayerPrivate *>(this);
    if (!pPrivate)
    {
        return RESULT_ERR_NOTINIT;
    }
    if (!pPrivate->pDriver)
    {
        return RESULT_ERR_NOTINIT;
    }
    *pFileFormat = static_cast<FileFormat>(pPrivate->fileFormat);
    return RESULT_OK;
}

/**
  \brief Streams a file through the player's stream buffer (SetStreamBuffer); a sound that is stopped or over is
  stopped first. The format is identified when the data arrives (gp_GenericParser).
  \param fileName  The file.
  \param offset    Byte offset of the sound in the file.
  \param fileSize  Bytes of the sound, -1 when unknown.
  \return          RESULT_OK; RESULT_ERR_INVOPT while a sound plays or is paused, RESULT_ERR_NOTINIT without a
                   stream buffer.
*/
// 0x83166560
Result GenericPlayer::PlayFile(const char *fileName, int offset, int fileSize)
{
    GenericPlayerPrivate *pPrivate = reinterpret_cast<GenericPlayerPrivate *>(this);
    if (!pPrivate)
    {
        return RESULT_ERR_NOTINIT;
    }
    if (!pPrivate->size)
    {
        return RESULT_ERR_NOTINIT;
    }

    if (pPrivate->pDriver)
    {
        pPrivate->pDriver->GetPlayStatus(pPrivate->pFormatState, &pPrivate->status);
        if (pPrivate->status == STATUS_PLAYING || pPrivate->status == STATUS_PAUSED)
        {
            return RESULT_ERR_INVOPT;
        }
        if (pPrivate->status == STATUS_STOPPED || pPrivate->status == STATUS_OVER)
        {
            Stop();
        }
    }

    pPrivate->file = const_cast<char *>(fileName);
    pPrivate->fileSize = fileSize;
    pPrivate->requestId = pPrivate->pStream->QueueFile(fileName, offset, gp_GenericParser, pPrivate);
    return RESULT_OK;
}

/**
  \brief Frees a player record (never called through delete; Release frees the record itself).
*/
// 0x83166630
GenericPlayer::~GenericPlayer()
{
    GenericPlayerPrivate *pPrivate = reinterpret_cast<GenericPlayerPrivate *>(this);
    if (pPrivate)
    {
        rw::audio::core::System::GetInstance()->Free(pPrivate);
    }
}

/**
  \brief Plays a sound file image in memory; a sound that is stopped or over is stopped first.
  \param pMem     The file image.
  \param memSize  Bytes in the image; 0 plays nothing (the player is left STATUS_OVER).
  \return         RESULT_OK; RESULT_ERR_INVOPT while a sound plays or is paused, RESULT_ERR_MEMERROR when no
                  memory format handler knows the data.
*/
// 0x83166668
Result GenericPlayer::PlayMem(void *pMem, int memSize)
{
    GenericPlayerPrivate *pPrivate = reinterpret_cast<GenericPlayerPrivate *>(this);
    PlayerDriver *pDriver = 0;
    if (!pPrivate)
    {
        return RESULT_ERR_NOTINIT;
    }

    if (pPrivate->pDriver)
    {
        pPrivate->pDriver->GetPlayStatus(pPrivate->pFormatState, &pPrivate->status);
        if (pPrivate->status == STATUS_PLAYING || pPrivate->status == STATUS_PAUSED)
        {
            return RESULT_ERR_INVOPT;
        }
        if (pPrivate->status == STATUS_STOPPED || pPrivate->status == STATUS_OVER)
        {
            Stop();
        }
    }

    if (memSize)
    {
        int confidence = 0;
        FormatIDHandler *pHandler = reinterpret_cast<FormatIDHandler *>(memFormatHandlers.GetHead());
        int fileFormat = -1;
        while (pHandler && confidence < kMinFormatConfidence)
        {
            confidence = pHandler->pidfn(pMem, memSize, &pDriver, &fileFormat);
            pHandler = reinterpret_cast<FormatIDHandler *>(pHandler->ln.GetNext());
        }

        if (!pHandler && confidence < kMinFormatConfidence)
        {
            pPrivate->status = STATUS_OVER;
            return RESULT_ERR_MEMERROR;
        }

        pPrivate->pDriver = pDriver;
        pPrivate->fileFormat = fileFormat;
        pPrivate->pFormatState = pDriver->PlayMem(&pPrivate->playerState, static_cast<unsigned char *>(pMem), memSize);
        pPrivate->pDriver->GetPlayStatus(pPrivate->pFormatState, &pPrivate->status);
        return RESULT_OK;
    }

    // An empty image plays nothing.
    pPrivate->status = STATUS_OVER;
    return RESULT_OK;
}

/**
  \brief Streams a whole file from its start (PlayFile with offset 0 and unknown size).
  \param fileName  The file.
  \return          As PlayFile.
*/
// 0x83179D50
Result GenericPlayer::PlayFile(const char *fileName)
{
    return PlayFile(fileName, 0, -1);
}

/**
  \brief Creates a player: allocates its record with gMaxFxBuses effect levels after it and sets the defaults.
  \param ppPlayer  Receives the player.
  \return          RESULT_OK; RESULT_ERR_MEMERROR when out of memory.
*/
// 0x83179D60
Result GenericPlayer::CreateInstance(GenericPlayer **ppPlayer)
{
    SNDSYS_entercritical();
    int size = sizeof(GenericPlayerPrivate) + gMaxFxBuses * sizeof(float);
    GenericPlayerPrivate *pPrivate =
        static_cast<GenericPlayerPrivate *>(rw::audio::core::System::GetInstance()->Alloc(size, "GenericPlayerPrivate Instance"));
    SNDSYS_leavecritical();

    // The binary clears the allocation before checking it (kept).
    memset(pPrivate, 0, sizeof(GenericPlayerPrivate) + gMaxFxBuses * sizeof(float));
    if (!pPrivate)
    {
        return RESULT_ERR_MEMERROR;
    }

    Result result = InitializeClass(pPrivate);
    *ppPlayer = reinterpret_cast<GenericPlayer *>(pPrivate);
    return result;
}

/**
  \brief Stops the player, destroys its stream and frees it.
  \return  RESULT_OK.
*/
// 0x831865E8
Result GenericPlayer::Release()
{
    SNDSYS_entercritical();
    Stop();
    SNDSYS_leavecritical();

    GenericPlayerPrivate *pPrivate = reinterpret_cast<GenericPlayerPrivate *>(this);
    if (pPrivate->pStream)
    {
        pPrivate->pStream->Kill();
        pPrivate->pStream->Destroy();
        pPrivate->pStream = 0;
    }

    SNDSYS_entercritical();
    rw::audio::core::System::GetInstance()->Free(pPrivate);
    SNDSYS_leavecritical();
    return RESULT_OK;
}

} // namespace Snd9
