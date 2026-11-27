// audio/ob_audio_s1.cpp - the Skate 1 side of the OffBoard audio glue (see ob_audio_s1.h, ob_audio_glue.h).
//
// The mod's audio data is data\audio\offboard.big (lane F, tools/data/audio_offboard.py; PC format from the overlay):
//   SK83_AEMS_OffBoard.csi    the sk83 Csis header with the one class playercharacter_footstep (system 23624)
//   fstep_skateshoe1_sm.abk   the AEMS module bank that plays it (the off-board Csis footsteps)
//   sk83_offboard.bnk         a Skate 1 splice bank (SPLICE_Data / SPLICE_SampleRef) of every splice the off-board
//                             code can start (cloth, jump / hippy cloth, rattle, walk collisions, grass / metal / wood
//                             steps, water), as variants: kSk83SpliceRemap (sk83_offboard_splices.h)
//
// Splices without growing Skate 1's SPLICE_TYPE enum (MOD_DESIGN 1.8): the mod's SPLICE_Data are played through
// Skate 1's Splice(SPLICE_Data *, submix). That constructor accepts any SPLICE_Data, but SpliceSample::StartVoice
// finds a sample through SpliceManager::GetSpliceContainer(ref.eSpliceType)->mpTableOfContents[ref.SampleIndex]
// relative to that container's mpSampleData, and m_Splices has exactly MAX_NUM_SPLICE_TYPE (27) entries: there is no
// free type. So the mod "hosts" its samples in a loaded Skate 1 container (SPLICE_TYPE_CONCRETE): it gives that
// container a longer table of contents -- Skate 1's entries unchanged, then one entry per mod sample, as an offset
// from the host's sample data to the mod's sample -- and points its sample refs at the host type and at the entries
// past Skate 1's. Skate 1 never reads past its own entries, and LoadSpliceData (the only writer of the table) would
// simply put Skate 1's back: CreateSplice re-hosts whenever the container's table is not the mod's.

#include "audio/ob_audio_s1.h"

#include "audio/sk83_offboard_splices.h"
#include "glue/mod_state.h"
#include "audio/audiocore.h"
#include "audio/audiosystem.h"
#include "audio/splicer/splicemanager.h"
#include "audio/splicer/spliceobjects.h"
#include "csis/csis.h"
#include "pegasus/collisionsurfacetypes.h"
#include "presentation/presentation.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "sk8pc/log.h"
#include "snd/sndo.h"
#include "xcore/impl/bigfile.h"
#include "xcore/impl/fileloader.h"

#include <stdlib.h>
#include <string.h>

namespace Mods {
namespace OffBoard {
namespace Audio {

namespace {

typedef SingletonHolder<Sk8::Audio::AudioCore, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioCore> > AudioCoreS1;
typedef SingletonHolder<Sk8::Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioSystem> > AudioSystemS1;
typedef SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> > FileLoaderS1;

const char *const kBigFile = "data\\audio/offboard.big";
const char *const kCsiFile = "SK83_AEMS_OffBoard.csi";
const char *const kAbkFile = "fstep_skateshoe1_sm.abk";
const char *const kBnkFile = "sk83_offboard.bnk";

/// The Skate 1 splice container the mod's samples are hosted in (loaded at audio system start, never unloaded).
const SPLICE_TYPE kHostType = SPLICE_TYPE_CONCRETE;

int gLoadState = 0;                    // 0 not tried, 1 loaded, -1 failed
xcore::BigFile *gBigFile = NULL;

// The mod's splice bank (sk83_offboard.bnk, in place).
SPLICE_Data *gSplices = NULL;
int gNumSplices = 0;
SPLICE_SampleRef *gRefs = NULL;
int gNumRefs = 0;
unsigned short *gRefLocalSample = NULL;   // each ref's sample index in the mod bank
int gNumSamples = 0;
const int *gSampleToc = NULL;          // the mod bank's table of contents (offsets from gSampleData)
const char *gSampleData = NULL;

// Hosting (see the file comment).
int *gHostedToc = NULL;                // the table the host container has while the mod's samples are hosted

/// AEMS allocation callback: the module bank stays where it was loaded (Skate 1's _fnBankMallocStayInPlace).
void *BankStayInPlace(void *pBank, int, int)
{
    return pBank;
}

void *LoadFile(const char *name, unsigned int &size)
{
    size = 0;
    xcore::FileLoader &loader = FileLoaderS1::Get();
    if (!loader.FileExists(name))
        return NULL;
    return loader.SyncLoad(name, &size, EA::Allocator::MEM_PERM, 16, AudioCoreS1::Get().GetAudioAllocator());
}

/// Splice bank layout (SpliceManager::SPLICE_Loader / LoadSpliceData): data size, splice count, the SPLICE_Data, their
/// SPLICE_SampleRefs in splice order, then the sample count, the table of contents and the sample data.
bool ParseBank(char *bank, unsigned int size)
{
    if (bank == NULL || size < 8)
        return false;
    int sizeData;
    int numSplices;
    memcpy(&sizeData, bank, 4);
    memcpy(&numSplices, bank + 4, 4);
    char *data = bank + 8;
    if (numSplices <= 0 || sizeData <= 0 || (unsigned int)sizeData + 12 > size || (unsigned int)numSplices * sizeof(SPLICE_Data) > (unsigned int)sizeData)
        return false;

    gSplices = reinterpret_cast<SPLICE_Data *>(data);
    gNumSplices = numSplices;
    char *refs = data + numSplices * sizeof(SPLICE_Data);
    gRefs = reinterpret_cast<SPLICE_SampleRef *>(refs);
    for (int i = 0; i < numSplices; ++i)
    {
        gSplices[i].pSampleRefList = reinterpret_cast<SPLICE_SampleRef *>(refs);
        refs += gSplices[i].Num_SampleRefs * sizeof(SPLICE_SampleRef);
        gNumRefs += gSplices[i].Num_SampleRefs;
    }
    if (refs > data + sizeData)
        return false;

    char *sampleBank = data + sizeData;
    memcpy(&gNumSamples, sampleBank, 4);
    gSampleToc = reinterpret_cast<const int *>(sampleBank + 4);
    gSampleData = reinterpret_cast<const char *>(gSampleToc + gNumSamples);
    if (gNumSamples <= 0 || gSampleData > bank + size)
        return false;

    gRefLocalSample = new unsigned short[gNumRefs > 0 ? gNumRefs : 1];
    for (int i = 0; i < gNumRefs; ++i)
    {
        gRefLocalSample[i] = gRefs[i].SampleIndex;
        if (gRefLocalSample[i] >= gNumSamples)
            gRefLocalSample[i] = 0;
    }
    return true;
}

/// Gives the host container the extended table of contents unless it already has it. False while the host bank is
/// not loaded.
bool EnsureHosted()
{
    SpliceManager *manager = SpliceManager::Get();
    if (manager == NULL)
        return false;
    SpliceManager::SpliceContainer *host = manager->GetSpliceContainer(kHostType);
    if (gHostedToc != NULL && host->mpTableOfContents == gHostedToc)
        return true;
    if (host->mpTableOfContents == NULL || host->mpSampleData == NULL || host->mNumSamples < 0)
        return false;

    const int hostSamples = host->mNumSamples;
    if (hostSamples + gNumSamples > 0xFFFF)
        return false;
    int *toc = new int[hostSamples + gNumSamples];
    memcpy(toc, host->mpTableOfContents, hostSamples * sizeof(int));
    for (int i = 0; i < gNumSamples; ++i)
    {
        // 32-bit build: an offset from the host's sample data reaches any address (pointer arithmetic wraps).
        toc[hostSamples + i] = (int)((unsigned int)(size_t)(gSampleData + gSampleToc[i]) - (unsigned int)(size_t)host->mpSampleData);
    }
    for (int i = 0; i < gNumRefs; ++i)
    {
        gRefs[i].eSpliceType = (signed char)kHostType;
        gRefs[i].SampleIndex = (unsigned short)(hostSamples + gRefLocalSample[i]);
    }
    for (int i = 0; i < gNumSplices; ++i)
        gSplices[i].eSpliceType = (signed char)kHostType;

    int *previous = gHostedToc;
    host->mpTableOfContents = toc;   // the sample voices read it only when they start
    gHostedToc = toc;
    delete[] previous;
    sk8pc::Logf("[offboard] audio: %d bank samples hosted in splice container %d (after its %d)\n", gNumSamples, (int)kHostType, hostSamples);
    return true;
}

} // namespace

bool LoadBankFiles()
{
    if (gLoadState != 0)
        return gLoadState > 0;
    gLoadState = -1;
    if (!DataLoaded())
        return false;

    gBigFile = new (kMemCategory_Audio, "BigFile_OffBoard", EA::Allocator::MEM_PERM) xcore::BigFile(kBigFile, false);
    if (gBigFile == NULL || !gBigFile->IsMounted())
    {
        sk8pc::Logf("[offboard] audio: %s not mounted: no off-board audio\n", kBigFile);
        return false;
    }

    unsigned int csiSize = 0;
    unsigned int abkSize = 0;
    unsigned int bnkSize = 0;
    void *csi = LoadFile(kCsiFile, csiSize);
    void *abk = LoadFile(kAbkFile, abkSize);
    char *bnk = static_cast<char *>(LoadFile(kBnkFile, bnkSize));
    if (csi == NULL || abk == NULL || bnk == NULL)
    {
        sk8pc::Logf("[offboard] audio: bank incomplete (%s %u, %s %u, %s %u bytes): no off-board audio\n", kCsiFile, csiSize,
                    kAbkFile, abkSize, kBnkFile, bnkSize);
        return false;
    }

    // As AudioSystem::LoadCsisEventSystem subscribes Skate 1's .csi files, next to them (the footstep class lives in
    // its own interface system, CRC 23624; Skate 1's SK8_AEMS_Foley is 19604).
    const int csiResult = Csis::System::Subscribe(csi);
    // As AudioAssetManager::ResolveData adds an AEMS bank.
    const int abkHandle = SNDAEMS_addmodulebank(abk, NULL, 0, BankStayInPlace);
    if (!ParseBank(bnk, bnkSize))
    {
        sk8pc::Logf("[offboard] audio: %s is not a Skate 1 splice bank (%u bytes): no off-board splices\n", kBnkFile, bnkSize);
        gNumSplices = 0;
    }

    gLoadState = 1;
    sk8pc::Logf("[offboard] audio: bank loaded: %s %u bytes (Csis subscribe %d), %s %u bytes (AEMS handle %d), %s %u bytes "
                "(%d splices, %d refs, %d samples)\n",
                kCsiFile, csiSize, csiResult, kAbkFile, abkSize, abkHandle, kBnkFile, bnkSize, gNumSplices, gNumRefs, gNumSamples);
    EnsureHosted();
    return true;
}

rw::audio::core::PlugIn *MasterSubMix()
{
    return AudioCoreS1::Get().GetMasterSubMix();
}

::Splice *CreateSplice(int sk83Type, int sk83Index, rw::audio::core::PlugIn *subMix, int *variant)
{
    if (variant != NULL)
        *variant = -1;
    if (gLoadState <= 0 || gNumSplices == 0 || subMix == NULL)
        return NULL;

    const tSk83SpliceRemap *remap = NULL;
    for (unsigned int i = 0; i < sizeof(kSk83SpliceRemap) / sizeof(kSk83SpliceRemap[0]); ++i)
    {
        if (kSk83SpliceRemap[i].sk83Type == sk83Type && kSk83SpliceRemap[i].sk83Index == sk83Index)
        {
            remap = &kSk83SpliceRemap[i];
            break;
        }
    }
    if (remap == NULL || remap->count == 0)
    {
        static int sMissing = 0;
        if (sMissing++ < 8)
            sk8pc::Logf("[offboard] audio: sk83 splice %d/0x%X is not in %s\n", sk83Type, sk83Index, kBnkFile);
        return NULL;
    }
    // sk83 picks a splice of a cluster at random; the converter made each cluster member a variant.
    const int index = remap->first + (remap->count > 1 ? rand() % remap->count : 0);
    if (index >= gNumSplices || !EnsureHosted())
        return NULL;
    SPLICE_Data *data = &gSplices[index];
    if (data->Num_SampleRefs == 0 || data->Num_SampleRefs > 15)
        return NULL;
    if (variant != NULL)
        *variant = index;
    return new (kMemCategory_Audio, "OffBoard Splice", 0) ::Splice(data, subMix);
}

int AudioMaterialOfSurface(unsigned int surfaceID)
{
    const pegasus::tAudioSurfaceType surface = pegasus::cSurfaceID::GetAudioSurface((unsigned short)surfaceID);
    return (int)AudioSystemS1::Get().GetAudioMaterial(surface);
}

bool GetPresentationSkater(int skaterID, PresSkater &out)
{
    Sk8::Presentation *presentation = Sk8::Presentation::Get();
    if (presentation == NULL || skaterID < 0)
        return false;
    const Sk8::AudioPresentation &audio = presentation->GetAudioPresentation();
    if (skaterID >= (int)audio.GetSkaterCount())
        return false;
    const Sk8::AudioPresentation::SkaterData &skater = audio.GetSkater(skaterID);
    out.pos[0] = (float)skater.skaterPos.GetX();
    out.pos[1] = (float)skater.skaterPos.GetY();
    out.pos[2] = (float)skater.skaterPos.GetZ();
    out.vel[0] = (float)skater.skaterVel.GetX();
    out.vel[1] = (float)skater.skaterVel.GetY();
    out.vel[2] = (float)skater.skaterVel.GetZ();
    out.speed = skater.playerSpeed;
    out.local = skater.local;
    return true;
}

} // namespace Audio
} // namespace OffBoard
} // namespace Mods
