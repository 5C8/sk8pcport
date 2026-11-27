// sk8movie_path_test: plays the first frames of a movie through rwmovie as the game's MoviePlayer sets it up
// (sk8/code/fe/movieplayer/MoviePlayer.cpp): EA chunk stream parser, VideoDecoder_Vp6 on an EA::Jobs scheduler
// (vp6 decode/pc critical path), AudioDecoder_Snd9 (the movie's SND9 stream tap: sst.cpp, EA-XA) rendered by the
// game's AudioRenderer_RWAudio into rwaudiocore (PC Dac, WAV sink), and a video renderer that uploads the three
// planes the way VideoRenderer_RwTexture does: into three PIXELFORMAT_LIN_L8 renderengine textures through
// Texture::Lock / Unlock (renderengine PC target). The planes are read back from the textures' CPU copies and
// written as raw I420 (bottom-up, as VP6 stores frames), for port/video/tools/vp6_compare.py.
//
//   sk8movie_path_test <data root> <movie game path, e.g. data\movies\Attract_english_ntsc.vp6> <out dir> [frames]
//   writes <out>/frames.yuv, <out>/audio.wav, <out>/audio.wav.log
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
#include "rw/audio/core/plugins/dac.h"
#include "rw/audio/core/plugins/submix.h"
#include "rw/core/filesys/manager.h"
#include "rw/core/resource/resourceallocatorregistry.h"
#include "rwmovie/movieplayer.h"
#include "rwmovie/irenderer.h"
#include "rwmovie/renderable.h"
#include "rwmovie/decoders/videodecoder_vp6.h"
#include "rwmovie/decoders/audiodecoder_snd9.h"
#include "rwmovie/utils/eachunkutils.h"
#include "renderengine/texture2d.h"
#include "job_manager/job_scheduler.h"
#include "job_manager/allocator.h"
#include "snd/sndo.h"
#include "fe/movieplayer/audio/audiorenderer_rwaudio.h"
#include "sk8pc/paths.h"
#include "sk8pc/crash.h"
#include "sk8pc/log.h"
#include "eaassert/eaassert.h"
#include <stdarg.h>

namespace {

// Without --jobs the VP6 decoder runs on the movie decode thread (VP6_DecodeFrameToYUV) instead of the job
// scheduler: VideoDecoder_Vp6::mUseJOBs is private, reached through an explicit instantiation (which ignores access).
template <typename Tag, typename Tag::type M> struct MemberAccess
{
    friend typename Tag::type Get(Tag) { return M; }
};
struct UseJobsTag
{
    typedef bool rw::movie::VideoDecoder_Vp6::*type;
    friend type Get(UseJobsTag);
};
template struct MemberAccess<UseJobsTag, &rw::movie::VideoDecoder_Vp6::mUseJOBs>;

bool AssertCallback(const char *expr, const char *file, int line, const char *function, const char *msg, va_list args)
{
    char text[512] = "";
    if (msg)
        vsnprintf(text, sizeof(text), msg, args);
    sk8pc::Logf("[assert] %s at %s:%d (%s): %s\n", expr ? expr : "", file ? file : "", line, function ? function : "", text);
    return false;   // continue
}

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

MallocAllocator gAllocator;

/// VideoRenderableOperations_RwTexture's buffers: one per plane, Y at full width, chroma at half width.
class TestRenderableOps : public rw::movie::IVideoRenderableOperations
{
public:
    void Init(EA::Allocator::ICoreAllocator *) override {}
    void Shutdown() override {}
    void Prepare(rw::movie::VideoRenderable *r, unsigned int width, unsigned int height,
                 rw::movie::VideoRenderable::VideoFormat format, unsigned int numBuffers) override
    {
        r->SetNumBuffersUsed(numBuffers);
        unsigned int sizes[3];
        rw::movie::VideoRenderable::GetDataBufSizes(width, height, format, numBuffers, sizes);
        for (unsigned int i = 0; i < numBuffers; ++i)
        {
            r->SetData(static_cast<unsigned char *>(gAllocator.Alloc(sizes[i], "plane", 0, 16, 0)), i);
            r->SetSize(sizes[i], i);
            r->SetContext(NULL, i);
        }
        r->SetStride(width, 0);
        r->SetStride(width / 2, 1);
        r->SetStride(width / 2, 2);
        r->SetWidth(width);
        r->SetHeight(height);
        r->SetFormat(format);
    }
    void Release(rw::movie::VideoRenderable *r) override
    {
        for (unsigned int i = 0; i < r->GetNumBuffersUsed(); ++i)
        {
            gAllocator.Free(r->GetData(i), 0);
            r->SetData(NULL, i);
        }
    }
    void PreModify(rw::movie::VideoRenderable *) override {}
    void PostModify(rw::movie::VideoRenderable *) override {}
};

struct PlaneTexture
{
    rw::Resource resource;
    renderengine::Texture *texture = NULL;
};

PlaneTexture CreatePlaneTexture(unsigned int width, unsigned int height)
{
    // VideoRenderer_RwTexture::CreateTexture: an 8-bit luminance texture of one level, renderable.
    renderengine::Texture2D::Parameters p;
    p.SetFlags(renderengine::Texture::FLAG_RENDERABLE);
    p.SetWidth(width);
    p.SetHeight(height);
    p.SetMipLevels(1);
    p.SetFormat(renderengine::PIXELFORMAT_LIN_L8);
    PlaneTexture t;
    rw::ResourceDescriptor d = renderengine::Texture2D::GetResourceDescriptor(p);
    t.resource = rw::GetDefaultAllocator().Allocate(d, NULL);
    t.texture = renderengine::Texture2D::Initialize(t.resource, p);
    return t;
}

/// VideoRenderer_RwTexture's plane upload (FillTextureData) without the draw; the frame is read back from the
/// textures' CPU copies into the I420 file.
class TestVideoRenderer : public rw::movie::IVideoRenderer
{
public:
    FILE *mOut = NULL;
    int mFrames = 0;
    int mLockFailures = 0;
    void (*mRelease)(rw::movie::VideoRenderable *, rw::movie::MovieDecoder *) = NULL;
    rw::movie::MovieDecoder *mReleaseCtx = NULL;
    PlaneTexture mTex[3];

    void Init(EA::Allocator::ICoreAllocator *, unsigned int width, unsigned int height) override
    {
        mTex[0] = CreatePlaneTexture(width, height);
        mTex[1] = CreatePlaneTexture(width / 2, height / 2);
        mTex[2] = CreatePlaneTexture(width / 2, height / 2);
    }
    unsigned int GetNumberOfVideoBuffers(rw::movie::VideoRenderable::VideoFormat) override { return 3; }
    float GetRenderingDelay() override { return 0.0f; }
    void SetReleaseRenderableCallback(void (*f)(rw::movie::VideoRenderable *, rw::movie::MovieDecoder *),
                                      rw::movie::MovieDecoder *c) override
    {
        mRelease = f;
        mReleaseCtx = c;
    }
    void SetPositionX(float) override {}
    void SetPositionY(float) override {}
    void SetPositionZ(float) override {}
    float GetPositionX() override { return 0; }
    float GetPositionY() override { return 0; }
    float GetPositionZ() override { return 0; }
    void SetScaleX(float) override {}
    void SetScaleY(float) override {}
    float GetScaleX() override { return 1; }
    float GetScaleY() override { return 1; }

    static void Fill(unsigned int w, unsigned int h, const unsigned char *src, renderengine::Texture::Locked &dst)
    {
        unsigned char *line = static_cast<unsigned char *>(dst.pixelData);
        if (dst.stride == w)
            memcpy(line, src, w * h);
        else
            for (unsigned int y = 0; y < h; ++y, src += w, line += dst.stride)
                memcpy(line, src, w);
    }

    double mRenderMs = 0, mLockMs = 0;
    std::vector<unsigned char> mFrame;
    void Render(rw::movie::VideoRenderable *r) override
    {
        auto r0 = std::chrono::steady_clock::now();
        const unsigned int w = r->GetWidth(), h = r->GetHeight();
        const unsigned int pw[3] = { w, w / 2, w / 2 }, ph[3] = { h, h / 2, h / 2 };
        renderengine::Texture::Locked locked[3];
        for (int i = 0; i < 3; ++i)
        {
            if (!mTex[i].texture || !mTex[i].texture->Lock(renderengine::Texture::LOCK_WRITE, 0, 0, locked[i]))
            {
                ++mLockFailures;
                continue;
            }
            Fill(pw[i], ph[i], r->GetData(i), locked[i]);
        }
        for (int i = 0; i < 3; ++i)
        {
            if (locked[i].pixelData)
            {
                // the uploaded copy: what the GPU texture gets
                const unsigned char *p = static_cast<const unsigned char *>(locked[i].pixelData);
                for (unsigned int y = 0; y < ph[i]; ++y)
                    mFrame.insert(mFrame.end(), p + y * locked[i].stride, p + y * locked[i].stride + pw[i]);
                mTex[i].texture->Unlock(locked[i]);
            }
        }
        mLockMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - r0).count();
        fwrite(mFrame.data(), 1, mFrame.size(), mOut);
        mFrame.clear();
        ++mFrames;
        mRenderMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - r0).count();
        if (mRelease)
            mRelease(r, mReleaseCtx);
    }
};

} // namespace

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (argc < 4)
    {
        fprintf(stderr, "usage: sk8movie_path_test <data root> <movie game path> <out dir> [frames]\n");
        return 1;
    }
    const std::string root = argv[1], movie = argv[2], outDir = argv[3];
    const int wantFrames = argc > 4 ? atoi(argv[4]) : 300;
    const bool useJobs = argc > 5 && !strcmp(argv[5], "--jobs");
    const std::string wav = outDir + "\\audio.wav";
    sk8pc::LogOpen((wav + ".log").c_str(), true);
    sk8pc::LogCaptureDebugOutput();
    sk8pc::CrashInstall(NULL);
    EA::Assert::SetFailureCallback(AssertCallback);
    _putenv(("SK8_AUDIO_SINK=wav:" + wav).c_str());

    sk8pc::PathsInit(root.c_str(), (outDir + "\\cache").c_str());
    rw::core::filesys::Options ops(&gAllocator);
    ops.mAllocator = &gAllocator;
    ops.mMaxSearchLocations = 6;
    ops.mMaxSearchPathLength = 256;
    rw::core::filesys::Manager *fileSys = rw::core::filesys::Manager::CreateInstance(ops);
    fileSys->SetCWD("d:");
    fileSys->SetSearchPath("d:");

    // Audio: rwaudiocore with the mastering voice (SubMix -> Dac), then SND9 on it (AudioCore::InitializeAudioCore).
    rw::audio::core::System *pSystem = rw::audio::core::System::CreateInstance(&gAllocator, 0x20000);
    pSystem->Lock();
    pSystem->SetCpuLoadLimit(100.0f);
    pSystem->RegisterStandardRunTime();
    rw::audio::core::PlugInRegistry *pRegistry = pSystem->GetPlugInRegistry();
    pSystem->GetDecoderRegistry()->RegisterAllDecoders();
    rw::audio::core::SubMix::ConstructorParams subMixParams;
    subMixParams.pName = "Master";
    rw::audio::core::PlugInConfig master[2];
    master[0].pConstructorParams = &subMixParams;
    master[0].plugInHandle = pRegistry->GetPlugInHandle(rw::audio::core::SubMix::GUID);
    master[0].outputChannels = 6;
    master[1].pConstructorParams = NULL;
    master[1].plugInHandle = pRegistry->GetPlugInHandle(rw::audio::core::Dac::GUID);
    master[1].outputChannels = 0;
    rw::audio::core::PlugIn **ppMaster = NULL;
    rw::audio::core::Voice *pMasterVoice = rw::audio::core::Voice::CreateInstance(255, 2, master, &ppMaster, pSystem);
    pSystem->SetMasteringSubMix(ppMaster[0]);
    rw::audio::core::Dac::SetSampleRateParams rateParams;
    rateParams.sampleRate = 48000.0f;
    ppMaster[1]->Event(rw::audio::core::Dac::EVENT_SETSAMPLERATE, &rateParams);
    ppMaster[1]->Event(rw::audio::core::Dac::EVENT_START, NULL);
    pSystem->Unlock();
    printf("[step] snd9\n");
    Snd9::System::Init(NULL);

    printf("[step] jobs\n");
    // The job scheduler the VP6 decode jobs run on (cJobManager::Init: three job threads).
    EA::Jobs::SetAllocator(gAllocator);   // Sk8AppMan does this at start-up
    EA::Jobs::JobScheduler *pScheduler = new EA::Jobs::JobScheduler;
    pScheduler->Initialize(128, 0);
    EA::Jobs::JobThreadParameters jp;
    pScheduler->AddThread(jp);
    EA::Jobs::JobThreadParameters jp1;
    jp1.affinity = EA::Jobs::JOB_AFFINITY_0;
    pScheduler->AddThread(jp1);
    EA::Jobs::JobThreadParameters jp2;
    jp2.affinity = EA::Jobs::JOB_AFFINITY_2;
    pScheduler->AddThread(jp2);

    printf("[step] player\n");
    // MoviePlayer::Init / Play.
    rw::movie::MoviePlayer *pPlayer = new rw::movie::MoviePlayer(&gAllocator);
    rw::movie::VideoDecoder_Vp6 *pVideoDecoder = new rw::movie::VideoDecoder_Vp6(
        rw::movie::VideoRenderable::VIDEOFORMAT_YV12, rw::movie::VP6_DEC_USE_JOBS, pScheduler, EA::Jobs::JOB_AFFINITY_ANY);
    if (!useJobs)
        pVideoDecoder->*Get(UseJobsTag()) = false;   // VP6_DecodeFrameToYUV on the movie decode thread instead of the jobs
    pPlayer->SetVideoDecoder(pVideoDecoder);
    pPlayer->SetNumVideoRenderables(4);
    TestVideoRenderer *pRenderer = new TestVideoRenderer;
    pRenderer->mOut = fopen((outDir + "\\frames.yuv").c_str(), "wb");
    pPlayer->SetVideoRenderer(pRenderer);
    rw::movie::AudioDecoder_Snd9 *pAudioDecoder = new rw::movie::AudioDecoder_Snd9(&gAllocator);
    pPlayer->SetAudioDecoder(pAudioDecoder);
    rw::movie::AudioRenderer_RWAudio *pAudioRenderer = new rw::movie::AudioRenderer_RWAudio;
    pPlayer->SetAudioRenderer(pAudioRenderer);
    TestRenderableOps *pOps = new TestRenderableOps;
    pPlayer->SetVideoRenderableOperations(pOps);
    pPlayer->SetStreamerParseFunc(rw::movie::EAChunkUtils::EAChunkStreamerParseFunc);
    pPlayer->SetStreamerVideoFilterFunc(rw::movie::EAChunkUtils::EAChunkStreamerVideoFilterFunc);
    pPlayer->SetStreamerAudioFilterFunc(rw::movie::EAChunkUtils::EAChunkStreamerAudioFilterFunc);
    if (pPlayer->SetVideoFile(movie.c_str(), 0, 0) != 0)
    {
        fprintf(stderr, "SetVideoFile failed: %s\n", movie.c_str());
        return 2;
    }
    printf("[step] open\n");
    pPlayer->OpenFiles(rw::movie::MoviePlayer::MOVIE_STREAM_BUFFER_SIZE, rw::movie::MoviePlayer::MOVIE_GREEDY_THRESHOLD, 0, 0, 0);
    printf("[step] prepare\n");
    pPlayer->PreparePlayer(true);
    printf("movie %s prepared\n", movie.c_str());

    printf("[step] loop\n");
    // MoviePlayer::Update / Render, once per game frame (60 Hz).
    auto t0 = std::chrono::steady_clock::now();
    const double limit = wantFrames / 29.97 + 10.0;
    while (pRenderer->mFrames < wantFrames && !pPlayer->IsFinished())
    {
        auto d0 = std::chrono::steady_clock::now();
        pPlayer->Decode();
        auto d1 = std::chrono::steady_clock::now();
        pPlayer->Render();
        auto d2 = std::chrono::steady_clock::now();
        static int slow = 0;
        if ((d2 - d0) > std::chrono::milliseconds(50) && slow++ < 10)
            printf("  slow iteration: Decode %.1f ms Render %.1f ms (frames %d, upload total %.1f ms, lock+copy %.1f ms)\n", std::chrono::duration<double, std::milli>(d1 - d0).count(), std::chrono::duration<double, std::milli>(d2 - d1).count(), pRenderer->mFrames, pRenderer->mRenderMs, pRenderer->mLockMs);
        std::this_thread::sleep_for(std::chrono::microseconds(16667));
        static int tick = 0;
        if (++tick % 60 == 0 || (d2 - d0) > std::chrono::milliseconds(400))
        {
            SNDSTREAMSTATUS st = {};
            SNDREQUESTSTATUS rs = {};
            int h = pAudioDecoder->GetSndStrmHandle();
            int sr = h >= 0 ? SNDSTRM_status(h, &st) : -99;
            int rr = h >= 0 ? SNDSTRM_requeststatus(st.currentrequest, &rs) : -99;
            printf("  t=%d s frames %d snd stream %d (%d): outstanding %d current %d buffered %d; request %d state %d, audio position %.2f\n", tick / 60, pRenderer->mFrames, h, sr, st.outstandingrequests, st.currentrequest, st.timebuffered, rr, rs.state, pAudioRenderer->GetRenderingPosition());
        }
        double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        if (t > limit)
        {
            printf("time limit\n");
            break;
        }
    }
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    printf("rendered %d frames in %.2f s (%.2f fps), %d texture lock failures\n", pRenderer->mFrames, secs,
           pRenderer->mFrames / secs, pRenderer->mLockFailures);
    fclose(pRenderer->mOut);

    pPlayer->Shutdown();
    Snd9::System::Restore();
    pSystem->Lock();
    pMasterVoice->Release();
    pSystem->Unlock();
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    pSystem->Release();
    printf("done\n");
    return pRenderer->mFrames >= wantFrames ? 0 : 3;
}
