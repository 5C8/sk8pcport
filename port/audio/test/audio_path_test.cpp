// sk8audio_path_test: plays one sound through the real rwaudiocore PC path into a WAV file, headless.
//
//   sk8audio_path_test <data root> <cases.tsv> <case name> <out.wav> [--seconds S]
//
// The path is the game's (sk8/code/audio/audiocore.cpp, sfxobj_plugintest.cpp): rwaudiocore System with the
// standard run time, a mastering voice SubMix (6 ch) -> Dac (PC twin: dac_pc.cpp) whose sink is the WAV backend
// (SK8_AUDIO_SINK=wav:<out>, paced in real time), and a voice SndPlayer1 -> Rechannel -> Resample -> Send to the
// master. The sound comes from the shipped data: a RAM sample (bank) or a header in RAM with the sample data
// streamed from its file through a StreamPool and the RenderWare file system (PC file driver, d: = data root).
// EA-XMA decoding is the PC EaXmaDec (deceaxma_pc.cpp) on the sk8xma library next to the executable.
// Cases: port/audio/tools/make_audio_test_cases.py. Checks: tools/audio_path_check.py.
//
//   sk8audio_path_test <data root> <aems_cases.tsv> <case name> <out.wav> --aems
//
// AEMS: as AudioCore::InitializeAudioCore (Csis, Snd9::System::Init) the case's Csis interface file is subscribed
// and its module bank added (SNDAEMS_addmodulebank; the bank must be the converter's little-endian one), then an instance of
// the module's Csis class is created with the case's member data as the game's wrapper does (released at once
// unless held); the module runs on Snd9's variable timer and plays through the standard AEMS sample player,
// behind a factory that logs every sample start and every input the module sends.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <chrono>
#include <thread>

#include "coreallocator/icoreallocator_interface.h"
#include "rw/audio/core/system.h"
#include "rw/audio/core/voice.h"
#include "rw/audio/core/plugin.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/decoderregistry.h"
#include "rw/audio/core/streampool.h"
#include "rw/audio/core/plugins/dac.h"
#include "rw/audio/core/plugins/submix.h"
#include "rw/audio/core/plugins/sndplayer1.h"
#include "rw/audio/core/plugins/rechannel.h"
#include "rw/audio/core/plugins/resample.h"
#include "rw/audio/core/plugins/send.h"
#include "rw/core/filesys/manager.h"
#include "csis/csis.h"
#include "snd/sndo.h"
#include "packages/rwaudiocore/3.02.00/source/9/cmn/saemssp.h"
#include "sk8pc/paths.h"
#include "sk8pc/crash.h"
#include "sk8pc/log.h"

namespace {

class MallocAllocator : public EA::Allocator::ICoreAllocator
{
public:
    void *Alloc(unsigned int size, const char *, unsigned int) override { return _aligned_malloc(size ? size : 1, 16); }
    void *Alloc(unsigned int size, const char *, unsigned int, unsigned int align, unsigned int) override
    {
        return _aligned_malloc(size ? size : 1, align < 16 ? 16 : align);
    }
    void Free(void *block, unsigned int) override { _aligned_free(block); }
};

std::vector<char> ReadFile(const std::string &path)
{
    std::vector<char> d;
    FILE *f = fopen(path.c_str(), "rb");
    if (!f)
        return d;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    d.resize(n + 64);
    fread(d.data(), 1, n, f);
    fclose(f);
    return d;
}

struct Case
{
    std::string name, kind, header, ram, streamPath;
    int channels = 0, rate = 0;
    long long samples = 0, streamOffset = 0;
};

enum { kPlayer, kRechannel, kResample, kSend, kNumPlugIns };
enum { kMasterSubMix, kMasterDac, kNumMaster };
const unsigned int kStreamPoolGuid = 0x534B5450;   // 'SKTP'

const char *const kInputNames[] = { "pitchmult", "timemult", "vol", "azimuth", "elevation", "fxwet0", "lowpass",
                                    "highpass", "drylevel" };

const char *InputName(int input)
{
    static char user[16];
    if (input >= 0 && input < 9)
        return kInputNames[input];
    sprintf(user, "user%d", input - 9);
    return user;
}

double gAemsT0;
const char *gAemsBank;   // the bank image, for the sample offsets in the log

double AemsSeconds()
{
    return rw::audio::core::System::GetInstance()->GetTime() - gAemsT0;
}

/// The standard AEMS sample player, logging what the module sends it.
class LoggingSamplePlayer : public Snd9::IAemsSamplePlayer
{
public:
    LoggingSamplePlayer(Snd9::IAemsSamplePlayer *pPlayer, int id) : mpPlayer(pPlayer), mId(id) {}
    void Release() override
    {
        printf("  [%.2f s] player %d: release\n", AemsSeconds(), mId);
        mpPlayer->Release();
        delete this;
    }
    void Pause() override { printf("  [%.2f s] player %d: pause\n", AemsSeconds(), mId); mpPlayer->Pause(); }
    void Unpause() override { printf("  [%.2f s] player %d: unpause\n", AemsSeconds(), mId); mpPlayer->Unpause(); }
    void SetInput(InputSelector input, int value) override
    {
        if (mLogged++ < 40)
            printf("  [%.2f s] player %d: %s = %d\n", AemsSeconds(), mId, InputName(input), value);
        mpPlayer->SetInput(input, value);
    }
    void SetAzimuth(int azimuth, const int (*pLegacy)[6][6]) override
    {
        if (mLogged++ < 40)
            printf("  [%.2f s] player %d: azimuth = %d\n", AemsSeconds(), mId, azimuth);
        mpPlayer->SetAzimuth(azimuth, pLegacy);
    }
    void GetOutputs(int numOutputs, int *pValues) override
    {
        mpPlayer->GetOutputs(numOutputs, pValues);
        if (!pValues[PLAYER_OUTPUT_CONTROL] && !mEndLogged)
        {
            printf("  [%.2f s] player %d: sample ended\n", AemsSeconds(), mId);
            mEndLogged = true;
        }
    }

private:
    ~LoggingSamplePlayer() override {}
    Snd9::IAemsSamplePlayer *mpPlayer;
    int mId;
    int mLogged = 0;
    bool mEndLogged = false;
};

class LoggingSamplePlayerFactory : public Snd9::IAemsSamplePlayerFactory
{
public:
    Snd9::IAemsSamplePlayer *CreateInstance(void *pRamSample, int priority, const int *pAzimuths, const char *pStreamPath,
                                            int streamOffset, const Snd9::AemsPlayerInputAccessor *pInputs) override
    {
        const unsigned char *h = static_cast<const unsigned char *>(pRamSample);
        // SNR header: version 4 / codec 4 bits, channels - 1 (6), rate (18), ...; sample count (29) in the 2nd word
        const int codec = h[0] & 15, channels = (h[1] >> 2) + 1;
        const int rate = ((h[1] & 3) << 16) | (h[2] << 8) | h[3];
        const int samples = ((h[4] & 0x1F) << 24) | (h[5] << 16) | (h[6] << 8) | h[7];
        printf("  [%.2f s] start sample %d: codec %d, %d ch, %d Hz, %d samples (%.2f s), priority %d, azimuths %d %d %d %d %d %d, "
               "stream %s +%d, at bank offset %d\n", AemsSeconds(), mStarted, codec, channels, rate, samples, rate ? double(samples) / rate : 0.0,
               priority, pAzimuths[0], pAzimuths[1], pAzimuths[2], pAzimuths[3], pAzimuths[4], pAzimuths[5],
               pStreamPath ? pStreamPath : "-", streamOffset, static_cast<int>(static_cast<const char *>(pRamSample) - gAemsBank));
        for (unsigned int i = 0; i < pInputs->GetNumInputs(); ++i)
            printf("      input %u: %s = %d\n", i, InputName(pInputs->GetType(i)), pInputs->GetValue(i));
        Snd9::IAemsSamplePlayer *pPlayer = mStandard.CreateInstance(pRamSample, priority, pAzimuths, pStreamPath, streamOffset, pInputs);
        if (!pPlayer)
        {
            printf("      the standard factory made no player\n");
            return NULL;
        }
        return new LoggingSamplePlayer(pPlayer, mStarted++);
    }
    void Release() override { mStandard.Release(); }
    int mStarted = 0;

private:
    Snd9::AemsStandardSamplePlayerFactory mStandard;
};

void *BankStaysInPlace(void *pBank, int, int)
{
    return pBank;
}

std::vector<std::string> SplitTabs(std::string s)
{
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r'))
        s.pop_back();
    std::vector<std::string> col;
    size_t a = 0;
    for (;;)
    {
        size_t b = s.find('\t', a);
        col.push_back(s.substr(a, b == std::string::npos ? std::string::npos : b - a));
        if (b == std::string::npos)
            break;
        a = b + 1;
    }
    return col;
}

/// --aems: a module bank sound (see the file comment). Case columns: name, bank, interface file, class, system CRC,
/// interface CRC, hold (1: keep the class instance), seconds, member data (ints).
int RunAems(const std::string &root, const std::string &casesPath, const std::string &caseName, const std::string &outWav)
{
    std::string dir = casesPath.substr(0, casesPath.find_last_of("/\\") + 1);
    std::vector<std::string> col;
    {
        FILE *f = fopen(casesPath.c_str(), "rb");
        char line[2048];
        while (f && fgets(line, sizeof(line), f))
        {
            std::vector<std::string> c = SplitTabs(line);
            if (c.size() >= 8 && c[0] == caseName)
                col = c;
        }
        if (f)
            fclose(f);
    }
    if (col.empty())
    {
        fprintf(stderr, "case %s not found\n", caseName.c_str());
        return 2;
    }
    std::vector<char> bank = ReadFile(dir + col[1]), csi = ReadFile(dir + col[2]);
    if (bank.empty() || csi.empty())
    {
        fprintf(stderr, "cannot read the bank or the interface file\n");
        return 2;
    }
    std::vector<Csis::Parameter> memberData(32);
    for (size_t i = 8; i < col.size() && i - 8 < memberData.size(); ++i)
        memberData[i - 8].iVal = atoi(col[i].c_str());
    const bool hold = atoi(col[6].c_str()) != 0;
    const double seconds = atof(col[7].c_str());

    std::string sink = "SK8_AUDIO_SINK=wav:" + outWav;
    _putenv(sink.c_str());
    static MallocAllocator allocator;
    sk8pc::PathsInit(root.c_str(), (dir + "cache").c_str());
    rw::core::filesys::Options ops(&allocator);
    ops.mAllocator = &allocator;
    ops.mMaxSearchLocations = 6;
    ops.mMaxSearchPathLength = 256;
    rw::core::filesys::Manager *fileSys = rw::core::filesys::Manager::CreateInstance(ops);
    fileSys->SetCWD("d:");
    fileSys->SetSearchPath("d:");

    // AudioCore::InitRWAudioCore / CreateMasteringVoice / StartMasteringVoice / InitializeAudioCore
    printf("[step] csis + system\n");
    Csis::System::SetAllocator(&allocator);
    Csis::System::Init();
    rw::audio::core::System *pSystem = rw::audio::core::System::CreateInstance(&allocator, 64 * 1024);
    pSystem->VectorToCsisMutex();
    pSystem->Lock();
    pSystem->SetCpuLoadLimit(100.0f);
    pSystem->RegisterStandardRunTime();
    rw::audio::core::PlugInRegistry *pRegistry = pSystem->GetPlugInRegistry();
    pSystem->GetDecoderRegistry()->RegisterAllDecoders();
    rw::audio::core::SubMix::ConstructorParams subMixParams;
    subMixParams.pName = "Master";
    rw::audio::core::PlugInConfig master[kNumMaster];
    master[kMasterSubMix].pConstructorParams = &subMixParams;
    master[kMasterSubMix].plugInHandle = pRegistry->GetPlugInHandle(rw::audio::core::SubMix::GUID);
    master[kMasterSubMix].outputChannels = 6;
    master[kMasterDac].pConstructorParams = NULL;
    master[kMasterDac].plugInHandle = pRegistry->GetPlugInHandle(rw::audio::core::Dac::GUID);
    master[kMasterDac].outputChannels = 0;
    rw::audio::core::PlugIn **ppMaster = NULL;
    rw::audio::core::Voice *pMasterVoice = rw::audio::core::Voice::CreateInstance(255, kNumMaster, master, &ppMaster, pSystem);
    if (!pMasterVoice)
    {
        fprintf(stderr, "mastering voice failed\n");
        return 4;
    }
    pSystem->SetMasteringSubMix(ppMaster[kMasterSubMix]);
    rw::audio::core::Dac::SetSampleRateParams rateParams;
    rateParams.sampleRate = 48000.0f;
    ppMaster[kMasterDac]->Event(rw::audio::core::Dac::EVENT_SETSAMPLERATE, &rateParams);
    ppMaster[kMasterDac]->Event(rw::audio::core::Dac::EVENT_START, NULL);
    pSystem->Unlock();

    printf("[step] snd9\n");
    if (Snd9::System::Init(NULL) != Snd9::RESULT_OK)
    {
        fprintf(stderr, "Snd9::System::Init failed\n");
        return 4;
    }
    static LoggingSamplePlayerFactory factory;
    Snd9::Aems::SetSamplePlayerFactory(&factory);

    printf("[step] interface file %s, bank %s (%zu bytes)\n", col[2].c_str(), col[1].c_str(), bank.size() - 64);
    if (Csis::System::Subscribe(csi.data()) != Csis::RESULT_OK)
    {
        fprintf(stderr, "Csis subscribe failed\n");
        return 5;
    }
    pSystem->Lock();
    gAemsT0 = pSystem->GetTime();
    gAemsBank = bank.data();
    const int bankHandle = SNDAEMS_addmodulebank(bank.data(), NULL, 0, BankStaysInPlace);
    pSystem->Unlock();
    printf("module bank handle %d, platform byte now 0x%02X\n", bankHandle, static_cast<unsigned char>(bank[8]));
    if (bankHandle <= 0)
        return 5;

    Csis::InterfaceId id;
    id.pString = col[3].c_str();
    id.systemCrc = static_cast<short>(atoi(col[4].c_str()));
    id.interfaceCrc = static_cast<short>(atoi(col[5].c_str()));
    Csis::ClassHandle classHandle;
    Csis::Class *pClass = NULL;
    Csis::Result r = classHandle.Set(&id);
    if (r == Csis::RESULT_OK)
        r = Csis::Class::CreateInstance(&classHandle, memberData.data(), &pClass);
    printf("case %s: %s(%s %s %s %s): %d%s; running %.1f s\n", caseName.c_str(), col[3].c_str(), col.size() > 8 ? col[8].c_str() : "",
           col.size() > 9 ? col[9].c_str() : "", col.size() > 10 ? col[10].c_str() : "", col.size() > 11 ? col[11].c_str() : "",
           r, hold ? ", held" : ", released at once", seconds);
    if (r != Csis::RESULT_OK)
        return 6;
    if (!hold)
    {
        pClass->Release();
        pClass = NULL;
    }

    auto t0 = std::chrono::steady_clock::now();
    while (std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() < seconds)
        std::this_thread::sleep_for(std::chrono::milliseconds(50));

    if (pClass)
        pClass->Release();
    printf("samples started: %d\n", factory.mStarted);
    Snd9::Aems::BeginRemoveModuleBank(bankHandle);
    for (int i = 0; i < 100 && !Snd9::Aems::IsModuleBankRemoved(bankHandle); ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    Csis::System::Unsubscribe(csi.data());
    Snd9::System::Restore();
    pSystem->Lock();
    pMasterVoice->Release();
    pSystem->Unlock();
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    pSystem->Release();
    rw::core::filesys::Manager::DestroyInstance();
    printf("done: %s\n", outWav.c_str());
    return factory.mStarted ? 0 : 7;
}

} // namespace

int main(int argc, char **argv)
{
    for (int i = 5; i < argc; i++)
    {
        if (!strcmp(argv[i], "--aems"))
        {
            setvbuf(stdout, NULL, _IONBF, 0);
            sk8pc::LogOpen((std::string(argv[4]) + ".log").c_str(), true);
            sk8pc::LogCaptureDebugOutput();
            sk8pc::CrashInstall(NULL);
            return RunAems(argv[1], argv[2], argv[3], argv[4]);
        }
    }
    if (argc < 5)
    {
        fprintf(stderr, "usage: sk8audio_path_test <data root> <cases.tsv> <case> <out.wav> [--seconds S]\n");
        return 1;
    }
    setvbuf(stdout, NULL, _IONBF, 0);
    sk8pc::LogOpen((std::string(argv[4]) + ".log").c_str(), true);
    sk8pc::LogCaptureDebugOutput();
    sk8pc::CrashInstall(NULL);
    const std::string root = argv[1], casesPath = argv[2], caseName = argv[3], outWav = argv[4];
    double seconds = -1;
    for (int i = 5; i + 1 < argc; i++)
        if (!strcmp(argv[i], "--seconds"))
            seconds = atof(argv[i + 1]);

    std::string dir = casesPath.substr(0, casesPath.find_last_of("/\\") + 1);
    Case c;
    {
        FILE *f = fopen(casesPath.c_str(), "rb");
        char line[2048];
        while (f && fgets(line, sizeof(line), f))
        {
            std::vector<std::string> col;
            std::string s(line);
            while (!s.empty() && (s.back() == '\n' || s.back() == '\r'))
                s.pop_back();
            size_t a = 0;
            for (;;)
            {
                size_t b = s.find('\t', a);
                col.push_back(s.substr(a, b == std::string::npos ? std::string::npos : b - a));
                if (b == std::string::npos)
                    break;
                a = b + 1;
            }
            if (col.size() >= 9 && col[0] == caseName)
            {
                c.name = col[0]; c.kind = col[1]; c.channels = atoi(col[2].c_str()); c.rate = atoi(col[3].c_str());
                c.samples = atoll(col[4].c_str()); c.header = col[5]; c.ram = col[6]; c.streamPath = col[7];
                c.streamOffset = atoll(col[8].c_str());
            }
        }
        if (f)
            fclose(f);
    }
    if (c.name.empty())
    {
        fprintf(stderr, "case %s not found\n", caseName.c_str());
        return 2;
    }
    std::vector<char> ramData = ReadFile(dir + (c.kind == "ram" ? c.ram : c.header));
    if (ramData.empty())
    {
        fprintf(stderr, "cannot read the case's RAM data\n");
        return 2;
    }
    if (seconds < 0)
        seconds = double(c.samples) / c.rate + 1.0;

    // The Dac's sink: the WAV backend, paced in real time (as a device would pull).
    std::string sink = "SK8_AUDIO_SINK=wav:" + outWav;
    _putenv(sink.c_str());

    static MallocAllocator allocator;

    // RenderWare file system on the PC file driver (d: = the data root), as pcmain.cpp systemInit does.
    printf("[step] filesys\n");
    sk8pc::PathsInit(root.c_str(), (dir + "cache").c_str());
    rw::core::filesys::Options ops(&allocator);
    ops.mAllocator = &allocator;
    ops.mMaxSearchLocations = 6;
    ops.mMaxSearchPathLength = 256;
    rw::core::filesys::Manager *fileSys = rw::core::filesys::Manager::CreateInstance(ops);
    if (!fileSys)
    {
        fprintf(stderr, "filesys: CreateInstance failed\n");
        return 3;
    }
    fileSys->SetCWD("d:");
    fileSys->SetSearchPath("d:");

    // rwaudiocore as AudioCore::InitRWAudioCore / CreateMasteringVoice / StartMasteringVoice.
    printf("[step] system\n");
    rw::audio::core::System *pSystem = rw::audio::core::System::CreateInstance(&allocator, 64 * 1024);
    pSystem->Lock();
    pSystem->SetCpuLoadLimit(100.0f);
    pSystem->RegisterStandardRunTime();
    rw::audio::core::PlugInRegistry *pRegistry = pSystem->GetPlugInRegistry();
    pSystem->GetDecoderRegistry()->RegisterAllDecoders();

    printf("[step] master voice\n");
    rw::audio::core::SubMix::ConstructorParams subMixParams;
    subMixParams.pName = "Master";
    rw::audio::core::PlugInConfig master[kNumMaster];
    master[kMasterSubMix].pConstructorParams = &subMixParams;
    master[kMasterSubMix].plugInHandle = pRegistry->GetPlugInHandle(rw::audio::core::SubMix::GUID);
    master[kMasterSubMix].outputChannels = 6;
    master[kMasterDac].pConstructorParams = NULL;
    master[kMasterDac].plugInHandle = pRegistry->GetPlugInHandle(rw::audio::core::Dac::GUID);
    master[kMasterDac].outputChannels = 0;
    printf("[step] handles submix %p dac %p sndplayer %p\n", master[kMasterSubMix].plugInHandle, master[kMasterDac].plugInHandle, pRegistry->GetPlugInHandle(rw::audio::core::SndPlayer1::GUID));
    rw::audio::core::PlugIn **ppMaster = NULL;
    rw::audio::core::Voice *pMasterVoice = rw::audio::core::Voice::CreateInstance(255, kNumMaster, master, &ppMaster, pSystem);
    if (!pMasterVoice)
    {
        fprintf(stderr, "mastering voice failed\n");
        return 4;
    }
    pSystem->SetMasteringSubMix(ppMaster[kMasterSubMix]);
    rw::audio::core::Dac::SetSampleRateParams rateParams;
    rateParams.sampleRate = 48000.0f;
    ppMaster[kMasterDac]->Event(rw::audio::core::Dac::EVENT_SETSAMPLERATE, &rateParams);
    ppMaster[kMasterDac]->Event(rw::audio::core::Dac::EVENT_START, NULL);

    printf("[step] stream pool\n");
    rw::audio::core::StreamPool *pPool =
        rw::audio::core::StreamPool::CreateInstance(kStreamPoolGuid, 1, 0x40000, 4, pSystem, NULL, 0);

    printf("[step] voice\n");
    rw::audio::core::SndPlayer1::ConstructorParams playerParams;
    playerParams.maxRequests = 4.0f;
    rw::audio::core::PlugInConfig cfg[kNumPlugIns];
    cfg[kPlayer].pConstructorParams = &playerParams;
    cfg[kPlayer].plugInHandle = pRegistry->GetPlugInHandle(rw::audio::core::SndPlayer1::GUID);
    cfg[kPlayer].outputChannels = c.channels > 2 ? 6 : 2;
    cfg[kRechannel].pConstructorParams = NULL;
    cfg[kRechannel].plugInHandle = pRegistry->GetPlugInHandle(rw::audio::core::Rechannel::GUID);
    cfg[kRechannel].outputChannels = c.channels > 2 ? 6 : 2;
    cfg[kResample].pConstructorParams = NULL;
    cfg[kResample].plugInHandle = pRegistry->GetPlugInHandle(rw::audio::core::Resample::GUID);
    cfg[kResample].outputChannels = c.channels > 2 ? 6 : 2;
    cfg[kSend].pConstructorParams = NULL;
    cfg[kSend].plugInHandle = pRegistry->GetPlugInHandle(rw::audio::core::Send::GUID);
    cfg[kSend].outputChannels = c.channels > 2 ? 6 : 2;
    rw::audio::core::PlugIn **ppVoice = NULL;
    rw::audio::core::Voice *pVoice = rw::audio::core::Voice::CreateInstance(0, kNumPlugIns, cfg, &ppVoice, pSystem);
    if (!pVoice)
    {
        fprintf(stderr, "voice failed\n");
        return 4;
    }
    ppVoice[kSend]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, 1.0f);
    rw::audio::core::Send::ConnectByPointerParams connect;
    connect.pSubMix = pSystem->GetMasteringSubMix();
    ppVoice[kSend]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connect);

    printf("[step] play\n");
    rw::audio::core::SndPlayer1::PlayParams play;
    play.startTime = 0.0;
    play.pRamData = ramData.data();
    play.streamFileOffset = static_cast<double>(c.streamOffset);
    play.pStreamFilePath = c.kind == "ram" ? NULL : c.streamPath.c_str();
    play.streamPoolGuid = kStreamPoolGuid;
    play.expelMode = static_cast<float>(rw::audio::core::SndPlayer1::EXPELMODE_LIVE);
    play.requestHandle = 0.0f;
    ppVoice[kPlayer]->Event(rw::audio::core::SndPlayer1::EVENT_PLAY, &play);
    const double startTime = pSystem->GetTime();
    pSystem->Unlock();

    printf("case %s: %d ch %d Hz %lld samples (%.2f s), %s; playing %.1f s\n", c.name.c_str(), c.channels, c.rate,
           c.samples, double(c.samples) / c.rate, c.kind == "ram" ? "RAM" : c.streamPath.c_str(), seconds);

    // The game's sound server would run here every frame; the request's progress is its sample position.
    double lastPos = -1;
    auto t0 = std::chrono::steady_clock::now();
    for (;;)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        pSystem->Lock();
        double pos = 0;
        ppVoice[kPlayer]->GetAttribute(rw::audio::core::SndPlayer1::ATTRIBUTE_GETSAMPLEPOSITION, &pos);
        double audioTime = pSystem->GetTime() - startTime;
        pSystem->Unlock();
        if (pos != lastPos && (int(t * 10) % 20) == 0)
            printf("  t=%.1f s audio time %.2f s sample position %.0f\n", t, audioTime, pos);
        lastPos = pos;
        if (t >= seconds)
            break;
    }

    pSystem->Lock();
    pVoice->Release();
    pPool->Release();
    pMasterVoice->Release();
    pSystem->Unlock();
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    pSystem->Release();
    rw::core::filesys::Manager::DestroyInstance();
    printf("done: %s\n", outWav.c_str());
    return 0;
}
