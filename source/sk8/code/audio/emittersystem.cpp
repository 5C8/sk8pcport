// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::EmitterSystem: the world's ambience emitters (random one-shots from the world painter's
/// emitter set, and the volumes of the emitter data file: AEMS loops, music, reverb and notification
/// zones), and the GameTalk "Tool.Ambience" channel the ambience editor uses to edit volumes live.

#include "emittersystem.h"

#include <string.h>

#include "audioassetmanager.h"
#include "audiocore.h"
#include "audiosystem.h"
#include "microphone.hpp"
#include "sk8_emitters_project.h"
#include "sk8sampleplayerfactory.h"
#include "assets/gameassetmanager.h"
#include "audio/States/state_emitter.hpp"
#include "debug/widget/widgetrenderer.h"
#include "gametalk/gametalk.h"
#include "generated/attribsys/classes/aud_emitter.h"
#include "generated/attribsys/classes/aud_wp_emitters.h"
#include "presentation/presentation.h"
#include "render/debugdraw.h"
#include "render/renderman.h"
#include "rw/math/random.h"
#include "scaffold/singletons/thexallocator.h"
#include "xcore/impl/fileloader.h"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<AudioAssetManager, DynamicMemorySingletonTypeTraits<AudioAssetManager> > AudioAssetManagerSingleton;
typedef SingletonHolder<AudioCore, DynamicMemorySingletonTypeTraits<AudioCore> > AudioCoreSingleton;
typedef SingletonHolder<MicrophoneMan, DynamicMemorySingletonTypeTraits<MicrophoneMan> > MicrophoneManSingleton;
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerSingleton;
typedef SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> > FileLoaderSingleton;

namespace Internal {

/// The keys of the "Tool.Ambience" GameTalk messages (requests from the ambience editor, answers to it).
static const char *mMessages[12] = {
    "DynamicMode",
    "RequestPosition",
    "CurrentPosition",
    "CreateVolume",
    "UpdateVolume",
    "DeleteVolume",
    "GetCurrentVolume",
    "CurrentVolume",
    "FindVolume",
    "Done",
    "Invalid",
    "Error"
};

} // namespace Internal

/// The collection keys of the reverb presets a reverb volume may name (GetCurrentReverbVolume checks them).
unsigned __int64 verbHash[24] = {
    0xa2782d75a971cc8cull,
    0x407afa1d6c7cead8ull,
    0x676210d762d14388ull,
    0x9572128efda5c188ull,
    0x68a9e6020df2076dull,
    0x2c230a8614c360ebull,
    0xf84aca4e713dbcaeull,
    0x40109dd42ca2ff94ull,
    0x138da6eb38a4f705ull,
    0x51decb0978657bd2ull,
    0xbeefc8e3de04fbaeull,
    0xa40cd7a77e6c6572ull,
    0xd2659bde9978cc0bull,
    0x47ca971217c8a2e5ull,
    0xd91803a45ed11e5eull,
    0xc1b2248f0522a937ull,
    0x9339f7b7e0fe2167ull,
    0xeeff7316bf288e8ull,
    0xa8a5222e887419fcull,
    0x5f6f54244bf057f2ull,
    0xdd0b4df2d9681029ull,
    0x8e7b8d05e04c7bdfull,
    0x5754cd40481a8eb4ull,
    0xe0255966a05deed2ull
};

namespace Internal {

/// The float payload of the last CreateVolume or UpdateVolume message.
static float mFloatBuffer[32];

/// Clears the float payload buffer.
// 0x828C72B0
void ClearInputBuffer()
{
    rw::core::stdc::MemFill8(mFloatBuffer, 0, sizeof(mFloatBuffer));
}

/**
  \brief Handles a "Tool.Ambience" GameTalk message from the ambience editor. Each key is a request: switch
         to the dynamic (editable) volumes, report the position for a new volume or the current volume,
         fly the camera to a volume, or create, update or delete a volume. Requests that report something
         answer and stop; the others are answered with "Done".
  \param message  The received message.
*/
// 0x829027B8 (#line: the assert reports line 161, as in the binary)
void EmitterReceiveGameTalkMessage(EA::GameTalk::GameTalkMessage *message)
{
    const char *channelId = message->GetChannelId();
    const int numKeys = message->GetNumberOfKeys();

    if (rw::core::stdc::StringCompare(channelId, "Tool.Ambience") != 0)
        return;

    for (int i = 0; i < numKeys; ++i)
    {
        if (rw::core::stdc::StringCompare(message->GetKey(i), mMessages[0]) == 0)
        {
            // DynamicMode: the editor takes over the volumes.
            if (*static_cast<const bool *>(message->GetContent(i)))
            {
                EmitterSystem *pEmitterSystem = AudioSystemSingleton::Get().GetEmitterSystem();
                if (pEmitterSystem != NULL)
                {
                    pEmitterSystem->InitDynamicAudioVolumes();

                    EA::GameTalk::GameTalkMessage *pMessage = new EA::GameTalk::GameTalkMessage("Tool.Ambience");
                    pMessage->AddKeyContent(mMessages[9], EA::GameTalk::StringFormat, "Ambience.xenon", rw::core::stdc::StringLength("Ambience.xenon"));
                    EA::GameTalk::GameTalkManager::GetInstance()->SendMessage("Tool.Ambience", pMessage);
                    delete pMessage;
                }
            }
        }
        else if (rw::core::stdc::StringCompare(message->GetKey(i), mMessages[1]) == 0)
        {
            // RequestPosition: answer with CurrentPosition, where a new volume would go.
            EA::GameTalk::GameTalkMessage *pMessage = new EA::GameTalk::GameTalkMessage("Tool.Ambience");
            rw::math::vpu::Vector3 pos = rw::math::vpu::GetVector3_Zero();
            EmitterSystem *pEmitterSystem = AudioSystemSingleton::Get().GetEmitterSystem();
            if (pEmitterSystem != NULL)
            {
                pEmitterSystem->InitDynamicAudioVolumes();
                pos = pEmitterSystem->GetNewVolumePosition();
            }

            float coords[3];
            coords[0] = pos.GetX();
            coords[1] = pos.GetY();
            coords[2] = pos.GetZ();
            pMessage->AddKeyContent(mMessages[2], EA::GameTalk::BinaryFormat, coords, sizeof(coords));
            EA::GameTalk::GameTalkManager::GetInstance()->SendMessage("Tool.Ambience", pMessage);
            delete pMessage;
            return;
        }
        else if (rw::core::stdc::StringCompare(message->GetKey(i), mMessages[8]) == 0)
        {
            // FindVolume: fly the camera to the volume.
            const unsigned int volumeid = *static_cast<const unsigned int *>(message->GetContent(mMessages[8]));
            EmitterSystem *pEmitterSystem = AudioSystemSingleton::Get().GetEmitterSystem();
            if (pEmitterSystem != NULL)
            {
                pEmitterSystem->InitDynamicAudioVolumes();
                pEmitterSystem->FindVolume(volumeid);
            }
        }
        else if (rw::core::stdc::StringCompare(message->GetKey(i), mMessages[6]) == 0)
        {
            // GetCurrentVolume: answer with CurrentVolume, the first loaded volume (0 for none).
            EA::GameTalk::GameTalkMessage *pMessage = new EA::GameTalk::GameTalkMessage("Tool.Ambience");
            unsigned int volumeid = 0;
            EmitterSystem *pEmitterSystem = AudioSystemSingleton::Get().GetEmitterSystem();
            if (pEmitterSystem != NULL)
            {
                pEmitterSystem->InitDynamicAudioVolumes();
                volumeid = pEmitterSystem->GetCurrentVolume();
            }

            pMessage->AddKeyContent(mMessages[7], EA::GameTalk::BinaryFormat, &volumeid, sizeof(volumeid));
            EA::GameTalk::GameTalkManager::GetInstance()->SendMessage("Tool.Ambience", pMessage);
            delete pMessage;
            return;
        }
        else if (rw::core::stdc::StringCompare(message->GetKey(i), mMessages[3]) == 0
                 || rw::core::stdc::StringCompare(message->GetKey(i), mMessages[4]) == 0)
        {
            // CreateVolume / UpdateVolume: the key's content is the identifier, the next key's the
            // position, size, inner radius and orientation (10 floats), the one after it the emitter key.
            const int size = message->GetSize(i + 1);
            const int sizeofarray = sizeof(mFloatBuffer);
#line 161
            XCORE_ASSERT(size <= sizeofarray);
            ClearInputBuffer();
            rw::core::stdc::MemCopy(mFloatBuffer, message->GetContent(i + 1), size);

            tEmitterVolume emittervol;
            emittervol.identifier = *static_cast<const unsigned int *>(message->GetContent(i));
            emittervol.pos[0] = mFloatBuffer[0];
            emittervol.pos[1] = mFloatBuffer[1];
            emittervol.pos[2] = mFloatBuffer[2];
            emittervol.size[0] = mFloatBuffer[3];
            emittervol.size[1] = mFloatBuffer[4];
            emittervol.size[2] = mFloatBuffer[5];
            emittervol.innerRadius = mFloatBuffer[6];
            emittervol.orientation[0] = mFloatBuffer[7];
            emittervol.orientation[1] = mFloatBuffer[8];
            emittervol.orientation[2] = mFloatBuffer[9];
            emittervol.key = *static_cast<const unsigned __int64 *>(message->GetContent(i + 2));

            if (rw::core::stdc::StringCompare(message->GetKey(i), mMessages[3]) == 0)
            {
                EmitterSystem *pEmitterSystem = AudioSystemSingleton::Get().GetEmitterSystem();
                if (pEmitterSystem != NULL)
                {
                    pEmitterSystem->InitDynamicAudioVolumes();
                    pEmitterSystem->AddDynamicAudioVolume(&emittervol);
                }
            }
            else
            {
                EmitterSystem *pEmitterSystem = AudioSystemSingleton::Get().GetEmitterSystem();
                if (pEmitterSystem != NULL)
                {
                    pEmitterSystem->InitDynamicAudioVolumes();
                    pEmitterSystem->UpdateDynamicAudioVolume(&emittervol);
                }
            }
        }
        else if (rw::core::stdc::StringCompare(message->GetKey(i), mMessages[5]) == 0)
        {
            // DeleteVolume: the content is the identifier.
            const unsigned int volumeid = *static_cast<const unsigned int *>(message->GetContent(i));
            EmitterSystem *pEmitterSystem = AudioSystemSingleton::Get().GetEmitterSystem();
            if (pEmitterSystem != NULL)
            {
                pEmitterSystem->InitDynamicAudioVolumes();
                pEmitterSystem->RemoveDynamicAudioVolume(volumeid);
            }
        }

        EA::GameTalk::GameTalkMessage *pMessage = new EA::GameTalk::GameTalkMessage("Tool.Ambience");
        pMessage->AddKeyContent(mMessages[9], EA::GameTalk::StringFormat, "Ambience.xenon", rw::core::stdc::StringLength("Ambience.xenon"));
        EA::GameTalk::GameTalkManager::GetInstance()->SendMessage("Tool.Ambience", pMessage);
        delete pMessage;
    }
}

} // namespace Internal

/**
  \brief Creates the emitter system: its swap bank of AEMS banks in the given memory, and the handler of
         the ambience editor's GameTalk channel.
  \param pSwapSpace  Memory of the swap bank.
  \param swapSize    Its size.
  \param slotSize    The size of one slot.
  \param numSlots    The number of slots.
*/
// 0x82902F78
EmitterSystem::EmitterSystem(char *pSwapSpace, int swapSize, int slotSize, int numSlots)
    : pEmitterUtility(NULL), mStatus(eEmitterSwapStatus_Disabled), mEmitterKey(0), maxRandomTriggers(2),
      numRamdomTriggersLoaded(0), mTimeSinceLast(0.0f), mNextRandomTime(0.0f), mEmitterVolumeTree(NULL),
      mbInGamePlay(false), mpDataFile(NULL), mAttribKeyMusicVolume(0), mLastMusicVolume(0)
{
    mSwapBank = AudioAssetManagerSingleton::Get().CreateSwapBank(pSwapSpace, swapSize, slotSize, numSlots, false);
    EA::GameTalk::GameTalkManager::GetInstance()->RegisterMessageHandler(Internal::EmitterReceiveGameTalkMessage, "Tool.Ambience");
    mbDynamicVolumes = false;
    mbPreviousRenderAudioVolumes = false;
}

/// Leaves game play and frees the swap bank.
// 0x82904E80
EmitterSystem::~EmitterSystem()
{
    ExitGamePlay();
    AudioAssetManagerSingleton::Get().UnloadAllSwapSlots(mSwapBank);
    AudioAssetManagerSingleton::Get().FreeSwapBank(mSwapBank);
    mSwapBank = 0;
}

/// Starts the emitters: builds the volume oct tree over the streamed world (a 2000 unit box around the
/// origin when the world has no bounds), loads the volumes of data\audio\skate.ems and creates the Csis
/// emitter utility.
// 0x828F0988
void EmitterSystem::EnterGamePlay()
{
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> worldBBox = GameAssetManagerSingleton::Get().GetWorldBBox();
    if (worldBBox.m_min == rw::math::vpu::GetVector3_Zero() && worldBBox.m_max == rw::math::vpu::GetVector3_Zero())
    {
        worldBBox.Set(rw::math::vpu::Vector3(-1.0f, -1.0f, -1.0f), rw::math::vpu::Vector3(1.0f, 1.0f, 1.0f));
        worldBBox = worldBBox.Scale(1000.0f);
    }

    mEmitterVolumeTree.Init(worldBBox, TheXAllocator::Get().GetResourceAllocator(kMemCategory_Audio));
    LoadDataFile("data\\audio\\skate.ems");
    pEmitterUtility = new Csis::C_emitter_utility;
    mbInGamePlay = true;
}

/// Wrote a test emitter data file; its body is compiled out.
// 0x828C72D0
void EmitterSystem::CreateTestFile()
{
}

/// Detaches the states of the random emitters that are playing.
// 0x828DFC58
void EmitterSystem::ForceDetachOfRandomEmitters()
{
    for (eastl::list<tEmitterStatus *>::iterator it = mEmitterStatusList.begin(); it != mEmitterStatusList.end(); ++it)
    {
        tEmitterStatus *pEmitterStatus = *it;
        if (pEmitterStatus->pState != NULL)
        {
            pEmitterStatus->pState->Detach();
            pEmitterStatus->pState = NULL;
        }
    }
}

/// Stops the emitters: drops the random emitters and the volume statuses (unloading the AEMS banks no
/// other status shares), frees the Csis emitter utility, the data file and the volume oct tree.
// 0x829045C0 (#line: the asserts report lines 481 and 496, as in the binary)
void EmitterSystem::ExitGamePlay()
{
    ForceDetachOfRandomEmitters();
    ChangeEmitters(0);

    for (eastl::list<tEmitterVolumeStatus *>::iterator it = mEmitterVolumeList.begin(); it != mEmitterVolumeList.end();)
    {
        tEmitterVolumeStatus *pVolumeStatus = *it;
        Attrib::Gen::aud_emitter emitter(pVolumeStatus->key, 0);

        if (emitter.volumeType() == eVolumeType_AEMS)
        {
            if (pVolumeStatus->pState != NULL)
            {
                pVolumeStatus->pState->Detach();
                pVolumeStatus->pState = NULL;
            }

            // A bank another status shares stays loaded for it.
            if (KeyInListMoreThanOnce(pVolumeStatus->key, pVolumeStatus->slot))
            {
                it = mEmitterVolumeList.erase(it);
#line 481
                XCORE_ASSERT(!pVolumeStatus->pState);
                delete pVolumeStatus;
            }
            else
            {
                AudioAssetManagerSingleton::Get().UnloadFromSwapSlot(mSwapBank, pVolumeStatus->slot, true);
                pVolumeStatus->loadStatus = eEmitterLoadStatus_Unloading;
                ++it;
            }
        }
        else
        {
            it = mEmitterVolumeList.erase(it);
#line 496
            XCORE_ASSERT(!pVolumeStatus->pState);
            delete pVolumeStatus;
        }
    }

    delete pEmitterUtility;
    pEmitterUtility = NULL;
    UnloadDataFile();
    mEmitterVolumeTree.DeInit(TheXAllocator::Get().GetResourceAllocator(kMemCategory_Audio));
    mbInGamePlay = false;
}

/**
  \brief Updates the random emitters (in game play) and the volumes around the camera microphone.
  \param deltaTime  The frame time.
*/
// 0x82903158
void EmitterSystem::Update(float deltaTime)
{
    UpdateUnloadRandomEmitter();
    if (mbInGamePlay)
    {
        CheckWorldPainter();
        UpdateLoadedAndPlayingEmitters();
        TryToLoadRandomTrigger();
        TryToPlayRandomTrigger(deltaTime);
    }

    UpdateVolumeUnloads();
    if (mbInGamePlay)
    {
        ResetTouched();
        SearchOctTree();
        RemoveUntouched();
        UpdateVolumeList();
        UpdateMusicVolumes();
    }

    UpdateEmitterSwapStatus();
}

/// Switches the random emitters when the world painter's emitter set changed.
// 0x828FF4B8
void EmitterSystem::CheckWorldPainter()
{
    const unsigned __int64 emitterKey = GetEmitterKey();
    if (emitterKey != mEmitterKey)
        ChangeEmitters(emitterKey);
}

/// Unloads the banks of the random emitters whose state stopped; ages the loaded ones that wait to play.
// 0x828FC9C0
void EmitterSystem::UpdateLoadedAndPlayingEmitters()
{
    for (eastl::list<tEmitterStatus *>::iterator it = mEmitterStatusList.begin(); it != mEmitterStatusList.end(); ++it)
    {
        tEmitterStatus *pEmitterStatus = *it;
        if (pEmitterStatus->pState != NULL)
        {
            if (!pEmitterStatus->pState->IsAttached())
            {
                pEmitterStatus->pState = NULL;
                UnloadRandomEmitter(pEmitterStatus);
            }
        }
        else if (pEmitterStatus->loadStatus == eEmitterLoadStatus_Loaded)
        {
            ++pEmitterStatus->tick;
        }
    }
}

/// Loads a random emitter's bank while fewer than maxRandomTriggers are loaded.
// 0x828FCAB8
void EmitterSystem::TryToLoadRandomTrigger()
{
    if (numRamdomTriggersLoaded < maxRandomTriggers)
    {
        tEmitterStatus *pEmitterStatus = FindRandomEmitter();
        if (pEmitterStatus != NULL)
            LoadRandomEmitter(pEmitterStatus);
    }
}

/**
  \brief Plays a loaded random emitter when its time has come, then picks the time of the next one.
  \param deltaTime  The frame time.
*/
// 0x828F0BE8
void EmitterSystem::TryToPlayRandomTrigger(float deltaTime)
{
    if (mEmitterKey != 0)
    {
        mTimeSinceLast += deltaTime;
        if (mTimeSinceLast > mNextRandomTime)
        {
            tEmitterStatus *pEmitterStatus = FindLoadedEmitterToPlay();
            if (pEmitterStatus != NULL)
                PlayEmitter(pEmitterStatus);
            ChooseTimeForNextRandomEmitter();
        }
    }
}

/**
  \brief The world painter's emitter set (aud_wp_emitters) at the listener, from the audio presentation.
  \return The collection key, or 0 while emitter swapping is not enabled or there is no presentation data.
*/
// 0x828D1748
unsigned __int64 EmitterSystem::GetEmitterKey()
{
    if (mStatus == eEmitterSwapStatus_Enabled)
    {
        const AudioPresentation::GlobalData *pGlobalData = Presentation::Get()->GetAudioPresentation().GetGlobalData();
        if (pGlobalData != NULL)
            return pGlobalData->emitterKey;
    }

    return 0;
}

/**
  \brief Switches the random emitters to an emitter set: the statuses of the old set are dropped (loaded
         ones once unloaded), one status per emitter of the new set is added.
  \param key  The aud_wp_emitters collection, or 0 for none.
*/
// 0x828FCB20
void EmitterSystem::ChangeEmitters(unsigned __int64 key)
{
    mEmitterKey = key;

    for (eastl::list<tEmitterStatus *>::iterator it = mEmitterStatusList.begin(); it != mEmitterStatusList.end();)
    {
        tEmitterStatus *pEmitterStatus = *it;
        if (pEmitterStatus->loadStatus == eEmitterLoadStatus_NotLoaded)
        {
            it = mEmitterStatusList.erase(it);
            delete pEmitterStatus;
        }
        else
        {
            // UpdateUnloadRandomEmitter removes it once unloaded.
            pEmitterStatus->remove = true;
            if (pEmitterStatus->pState == NULL)
                UnloadRandomEmitter(pEmitterStatus);
            ++it;
        }
    }

    if (mEmitterKey != 0)
    {
        Attrib::Gen::aud_wp_emitters attrib(mEmitterKey, 0);
        const int numEmitters = attrib.Num_emitters();
        if (numEmitters > 0)
        {
            const int numWeights = attrib.Num_weight();
            for (int i = 0; i < numEmitters; ++i)
            {
                tEmitterStatus *pNewEmitter = new (kMemCategory_Audio, "EmitterStatus", EA::Allocator::MEM_PERM) tEmitterStatus;
                pNewEmitter->Reset();
                pNewEmitter->key = attrib.emitters(i).GetCollectionKey();
                // Emitters without a weight of their own weigh 10.
                int weight = 10;
                if (i < numWeights)
                    weight = attrib.weight(i);
                pNewEmitter->weight = weight;
                mEmitterStatusList.push_back(pNewEmitter);
            }
        }
    }

    ChooseTimeForNextRandomEmitter();
}

/**
  \brief Picks a random emitter that is not loaded, by weight.
  \return The emitter's status, or NULL when every emitter is loaded (or weighs nothing).
*/
// 0x828DFCC8
tEmitterStatus *EmitterSystem::FindRandomEmitter()
{
    int totalWeight = 0;
    for (eastl::list<tEmitterStatus *>::iterator it = mEmitterStatusList.begin(); it != mEmitterStatusList.end(); ++it)
    {
        if ((*it)->loadStatus == eEmitterLoadStatus_NotLoaded)
            totalWeight += (*it)->weight;
    }

    if (totalWeight == 0)
        return NULL;

    const int pick = rw::math::Random() % totalWeight;
    int weight = 0;
    for (eastl::list<tEmitterStatus *>::iterator it = mEmitterStatusList.begin(); it != mEmitterStatusList.end(); ++it)
    {
        tEmitterStatus *pEmitterStatus = *it;
        if (pEmitterStatus->loadStatus == eEmitterLoadStatus_NotLoaded)
            weight += pEmitterStatus->weight;
        if (weight > pick)
            return pEmitterStatus;
    }

    return NULL;
}

/**
  \brief Starts loading a random emitter's AEMS bank into a free swap slot (none free: nothing happens).
  \param pEmitterStatus  The emitter's status.
*/
// 0x828FA070 (#line: the assert reports line 726, as in the binary)
void EmitterSystem::LoadRandomEmitter(tEmitterStatus *pEmitterStatus)
{
    const int slot = AudioAssetManagerSingleton::Get().FindFreeSlot(mSwapBank, eSearchDirection_Forwards, NULL);
    if (slot != -1)
    {
        Attrib::Gen::aud_emitter emitter(pEmitterStatus->key, 0);
        const unsigned int maxLength = 64;
        char temp[maxLength];
        strcpy(temp, emitter.filename());
#line 726
        XCORE_ASSERT(strlen(temp) < maxLength);
        AudioAssetManagerSingleton::Get().AsyncLoadToSwapSlot(temp, mSwapBank, slot, eAssetType_AEMSBank, 0);
        pEmitterStatus->slot = slot;
        pEmitterStatus->loadStatus = eEmitterLoadStatus_Loaded;
        pEmitterStatus->tick = 0;
        ++numRamdomTriggersLoaded;
    }
}

/**
  \brief Starts unloading a random emitter's bank.
  \param pEmitterStatus  The emitter's status.
*/
// 0x828FA270
void EmitterSystem::UnloadRandomEmitter(tEmitterStatus *pEmitterStatus)
{
    AudioAssetManagerSingleton::Get().UnloadFromSwapSlot(mSwapBank, pEmitterStatus->slot, true);
    pEmitterStatus->loadStatus = eEmitterLoadStatus_Unloading;
}

/// Frees the slots of the random emitters whose banks finished unloading; drops those ChangeEmitters
/// marked for removal.
// 0x828F0C70
void EmitterSystem::UpdateUnloadRandomEmitter()
{
    for (eastl::list<tEmitterStatus *>::iterator it = mEmitterStatusList.begin(); it != mEmitterStatusList.end();)
    {
        tEmitterStatus *pEmitterStatus = *it;
        if (pEmitterStatus->loadStatus == eEmitterLoadStatus_Unloading)
        {
            const eAssetStatus status = AudioAssetManagerSingleton::Get().AsyncToSwapSlotStatus(mSwapBank, pEmitterStatus->slot);
            if (status == eAssetStatus_Empty)
            {
                pEmitterStatus->slot = -1;
                pEmitterStatus->loadStatus = eEmitterLoadStatus_NotLoaded;
                --numRamdomTriggersLoaded;
            }

            if (pEmitterStatus->remove && status == eAssetStatus_Empty)
            {
                it = mEmitterStatusList.erase(it);
                delete pEmitterStatus;
                continue;
            }
        }

        ++it;
    }
}

/// Restarts the random emitter timer with a random wait between the emitter set's min_time and max_time.
// 0x828D1798
void EmitterSystem::ChooseTimeForNextRandomEmitter()
{
    mTimeSinceLast = 0.0f;
    const int random = rw::math::Random() % 1000;
    const float fraction = static_cast<float>(random) * 0.001f;
    Attrib::Gen::aud_wp_emitters attrib(mEmitterKey, 0);
    const float minTime = attrib.min_time();
    const float maxTime = attrib.max_time();
    mNextRandomTime = (maxTime - minTime) * fraction + minTime;
}

/**
  \brief The loaded random emitter that waited longest to play (its bank in, no state yet).
  \return Its status, or NULL.
*/
// 0x828DFDB8
tEmitterStatus *EmitterSystem::FindLoadedEmitterToPlay()
{
    int tick = -1;
    tEmitterStatus *pBestStatus = NULL;
    for (eastl::list<tEmitterStatus *>::iterator it = mEmitterStatusList.begin(); it != mEmitterStatusList.end(); ++it)
    {
        tEmitterStatus *pEmitterStatus = *it;
        if (pEmitterStatus->loadStatus == eEmitterLoadStatus_Loaded
            && AudioAssetManagerSingleton::Get().AsyncToSwapSlotStatus(mSwapBank, pEmitterStatus->slot) == eAssetStatus_Loaded
            && pEmitterStatus->pState == NULL && pEmitterStatus->tick > tick)
        {
            tick = pEmitterStatus->tick;
            pBestStatus = pEmitterStatus;
        }
    }

    return pBestStatus;
}

/**
  \brief Plays a random emitter: an emitter state at a random volume (25% to 100% of the emitter's) from a
         random direction, expiring after the emitter's duration.
  \param pEmitterStatus  The emitter's status; gets the state.
*/
// 0x828DFEA8
void EmitterSystem::PlayEmitter(tEmitterStatus *pEmitterStatus)
{
    tEmitterInfo *pInfo = new (kMemCategory_Audio, "tEmitterInfo", EA::Allocator::MEM_PERM) tEmitterInfo;
    pInfo->Init();

    Attrib::Gen::aud_emitter emitter(pEmitterStatus->key, 0);
    pInfo->aemsID = emitter.aemsID();
    // 25% to 100% of the emitter's volume.
    const int volumePercent = rw::math::Random() % 750 + 250;
    const float volumeScale = static_cast<float>(volumePercent) * 0.001f;
    pInfo->vol = emitter.volume() * volumeScale;
    pInfo->azimuth = rw::math::Random() & 0xFFFF;
    pInfo->timeout = emitter.duration();

    CSTATEMGR_Base *pStateManager = AudioSystemSingleton::Get().GetStateManager(eMM_EMITTER);
    if (pStateManager != NULL)
    {
        CSTATE_Base *pState = pStateManager->GetFreeState(pInfo);
        if (pState != NULL)
        {
            pState->Attach(pInfo);
            pEmitterStatus->pState = static_cast<CSTATE_Emitter *>(pState);
            return;
        }

        delete pInfo;
    }
}

/**
  \brief Adds a volume to the oct tree, as the cube around its largest extent.
  \param volume  The volume.
*/
// 0x828E01A0
void EmitterSystem::AddEmitterVolume(tEmitterVolume *volume)
{
    float maxSize = volume->size[0];
    if (volume->size[1] > maxSize)
        maxSize = volume->size[1];
    if (volume->size[2] > maxSize)
        maxSize = volume->size[2];

    const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox(
        rw::math::vpu::Vector3(volume->pos[0] - maxSize, volume->pos[1] - maxSize, volume->pos[2] - maxSize),
        rw::math::vpu::Vector3(volume->pos[0] + maxSize, volume->pos[1] + maxSize, volume->pos[2] + maxSize));
    mEmitterVolumeTree.Insert(volume, bbox);
}

/**
  \brief Removes a volume from the oct tree.
  \param volume  The volume.
*/
// 0x82901F58
void EmitterSystem::RemoveEmitterVolume(tEmitterVolume *volume)
{
    mEmitterVolumeTree.Remove(volume);
}

/// Checks the volumes the oct tree has around the camera microphone (a 1 unit box).
// 0x82901FA0 (#line: the assert reports line 905, as in the binary)
void EmitterSystem::SearchOctTree()
{
    const rw::math::vpu::Vector3 micPos = MicrophoneManSingleton::Get().GetMicrophone(eMIC_CAMERA).Get3dCurPosition();
    const rw::math::vpu::Vector3 halfSize(0.5f, 0.5f, 0.5f);
    const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox(micPos - halfSize, micPos + halfSize);

    EmitterVolumeTree::tManagedOctTreeCollisionInfo collidingData;
    mEmitterVolumeTree.GetCollisions(bbox, collidingData);
    for (EmitterVolumeTree::tManagedOctTreeDataVector::iterator it = collidingData.Data.begin(); it != collidingData.Data.end(); ++it)
    {
        const tEmitterVolume *instance = *it;
#line 905
        XCORE_ASSERT(instance != 0);
        CheckVolume(instance);
    }
}

/**
  \brief Checks whether the camera microphone is in a volume (a sphere, or an ellipsoid along its
         orientation) and, if so, updates or adds its status with the normalized distance: 0 at the centre
         (or anywhere inside the inner radius), 1 at the surface.
  \param pEmitterVolume  The volume.
*/
// 0x828FCE70 (#line: the asserts report lines 951 and 952, as in the binary)
void EmitterSystem::CheckVolume(const tEmitterVolume *pEmitterVolume)
{
    bool inside = false;
    float distance = 0.0f;

    if (IsSphere(pEmitterVolume))
    {
        const float centerDistance = rw::math::vpu::Magnitude(MicrophoneManSingleton::Get().GetMicrophone(eMIC_CAMERA).Get3dCurPosition()
                                                             - rw::math::vpu::Vector3(pEmitterVolume->pos[0], pEmitterVolume->pos[1], pEmitterVolume->pos[2]));
#line 951
        XCORE_ASSERT(pEmitterVolume->size[0] == pEmitterVolume->size[1]);
        XCORE_ASSERT(pEmitterVolume->size[0] == pEmitterVolume->size[2]);
        if (centerDistance < pEmitterVolume->size[0])
        {
            distance = centerDistance / pEmitterVolume->size[0];
            inside = true;
        }
    }
    else
    {
        // The ellipsoid's axes: the orientation, and the two perpendicular to it (one horizontal).
        const rw::math::vpu::Vector3 micPos = MicrophoneManSingleton::Get().GetMicrophone(eMIC_CAMERA).Get3dCurPosition();
        const rw::math::vpu::Vector3 xAxis(pEmitterVolume->orientation[0], pEmitterVolume->orientation[1], pEmitterVolume->orientation[2]);
        const rw::math::vpu::Vector3 yVector(0.0f, 1.0f, 0.0f);
        const rw::math::vpu::Vector3 offset = micPos - rw::math::vpu::Vector3(pEmitterVolume->pos[0], pEmitterVolume->pos[1], pEmitterVolume->pos[2]);
        const rw::math::vpu::Vector3 zAxis = rw::math::vpu::Normalize(rw::math::vpu::Cross(yVector, xAxis));
        const rw::math::vpu::Vector3 yAxis = rw::math::vpu::Normalize(rw::math::vpu::Cross(xAxis, zAxis));
        const float x = rw::math::vpu::Dot(xAxis, offset);
        const float z = rw::math::vpu::Dot(zAxis, offset);
        const float y = rw::math::vpu::Dot(yAxis, offset);

        float xTerm = 0.0f;
        if (pEmitterVolume->size[0] > 0.0f)
            xTerm = (x * x) / (pEmitterVolume->size[0] * pEmitterVolume->size[0]);
        float yTerm = 0.0f;
        if (pEmitterVolume->size[1] > 0.0f)
            yTerm = (y * y) / (pEmitterVolume->size[1] * pEmitterVolume->size[1]);
        float zTerm = 0.0f;
        if (pEmitterVolume->size[2] > 0.0f)
            zTerm = (z * z) / (pEmitterVolume->size[2] * pEmitterVolume->size[2]);

        const float dist = zTerm + yTerm + xTerm;
        distance = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(dist));
        if (distance < 1.0f)
            inside = true;
    }

    if (inside)
    {
        const float distanceNoInner = distance;
        // Inside the inner radius counts as the centre; the rest is stretched to 0..1.
        if (pEmitterVolume->innerRadius > 0.0f)
        {
            if (distance >= pEmitterVolume->innerRadius && pEmitterVolume->innerRadius < 1.0f)
            {
                const float scale = 1.0f / (1.0f - pEmitterVolume->innerRadius);
                distance = scale * distance + (1.0f - scale);
            }
            else
            {
                distance = 0.0f;
            }
        }

        UpdateOrAddToVolumeList(pEmitterVolume, distance, distanceNoInner);
    }
}

/**
  \brief Marks the status of a volume the microphone is in as touched with its distances, adding one
         (and starting to load its AEMS bank) for a volume that has none. AEMS volumes are only added
         while emitter swapping is enabled; a status that is unloading is left alone.
  \param pEmitterVolume   The volume.
  \param dist             The normalized distance (inner radius applied).
  \param distanceNoInner  The normalized distance without the inner radius.
*/
// 0x828FA2F0 (#line: the asserts report lines 1081 and 1128, as in the binary)
void EmitterSystem::UpdateOrAddToVolumeList(const tEmitterVolume *pEmitterVolume, float dist, float distanceNoInner)
{
    if (pEmitterVolume->key == 0)
        return;

    // When no status has the volume, pVolumeStatus is left on the last status of the list, and that one
    // is touched below if no slot could be found for the new volume (as the binary does).
    tEmitterVolumeStatus *pVolumeStatus = NULL;
    bool found = false;
    for (eastl::list<tEmitterVolumeStatus *>::iterator it = mEmitterVolumeList.begin(); it != mEmitterVolumeList.end(); ++it)
    {
        pVolumeStatus = *it;
        if (pVolumeStatus->pVolume == pEmitterVolume)
        {
            if (pVolumeStatus->loadStatus == eEmitterLoadStatus_Unloading)
                return;
            found = true;
            break;
        }
    }

    if (!found)
    {
        const unsigned __int64 key = GetKeyFromVolume(pEmitterVolume);
        Attrib::Gen::aud_emitter emitter(key, 0);
        if (emitter.volumeType() == eVolumeType_AEMS)
        {
            if (mStatus != eEmitterSwapStatus_Enabled)
                return;

            // Another status may have the bank loaded already.
            int slot = -1;
            if (!IsKeyInList(key, slot) && emitter.GetBase().IsValid())
            {
                const unsigned int maxLength = 64;
                char temp[maxLength];
                strcpy(temp, emitter.filename());
#line 1081
                XCORE_ASSERT(strlen(temp) < maxLength);
                slot = AudioAssetManagerSingleton::Get().FindFreeSlot(mSwapBank, eSearchDirection_Backwards, temp);
                if (slot != -1)
                    AudioAssetManagerSingleton::Get().AsyncLoadToSwapSlot(temp, mSwapBank, slot, eAssetType_AEMSBank, 0);
            }

            if (slot != -1)
            {
                pVolumeStatus = new (kMemCategory_Audio, "VolumeStatus", EA::Allocator::MEM_PERM) tEmitterVolumeStatus;
                pVolumeStatus->pVolume = pEmitterVolume;
                pVolumeStatus->loadStatus = eEmitterLoadStatus_Loaded;
                pVolumeStatus->slot = slot;
                pVolumeStatus->pState = NULL;
                pVolumeStatus->key = key;
                mEmitterVolumeList.push_back(pVolumeStatus);
            }
        }
        else
        {
            // Music, reverb and notification volumes have no bank.
            pVolumeStatus = new (kMemCategory_Audio, "VolumeStatus", EA::Allocator::MEM_PERM) tEmitterVolumeStatus;
            pVolumeStatus->pVolume = pEmitterVolume;
            pVolumeStatus->loadStatus = eEmitterLoadStatus_Loaded;
            pVolumeStatus->slot = -1;
            pVolumeStatus->pState = NULL;
            pVolumeStatus->key = key;
            mEmitterVolumeList.push_back(pVolumeStatus);
        }
    }
    else
    {
#line 1128
        XCORE_ASSERT(pVolumeStatus != 0);
        Attrib::Gen::aud_emitter emitter(pVolumeStatus->key, 0);
        if (emitter.volumeType() == eVolumeType_AEMS && mStatus != eEmitterSwapStatus_Enabled)
            return;
    }

    if (pVolumeStatus != NULL)
    {
        pVolumeStatus->touched = true;
        pVolumeStatus->distance = dist;
        pVolumeStatus->distanceNoInner = distanceNoInner;
    }
}

/**
  \brief The emitter a volume plays: its own, or (when it has variations) a random one of it and its
         variations.
  \param pEmitterVolume  The volume.
  \return The aud_emitter collection key.
*/
// 0x828D1910
unsigned __int64 EmitterSystem::GetKeyFromVolume(const tEmitterVolume *pEmitterVolume)
{
    Attrib::Gen::aud_emitter emitter(pEmitterVolume->key, 0);
    unsigned __int64 key = 0;
    const int numVariations = emitter.Num_variations();
    if (numVariations > 0)
    {
        // 0 picks the volume's own emitter.
        const int variation = rw::math::Random() % (numVariations + 1);
        if (variation != 0)
            key = emitter.variations(variation - 1).GetCollectionKey();
    }

    return key != 0 ? key : pEmitterVolume->key;
}

/// Starts the AEMS volumes whose banks are in, and sets the volume of those playing from their distance.
// 0x828F0E10 (#line: the assert reports line 1201, as in the binary)
void EmitterSystem::UpdateVolumeList()
{
    for (eastl::list<tEmitterVolumeStatus *>::iterator it = mEmitterVolumeList.begin(); it != mEmitterVolumeList.end(); ++it)
    {
        tEmitterVolumeStatus *pVolumeStatus = *it;
        Attrib::Gen::aud_emitter emitter(pVolumeStatus->key, 0);
        if (emitter.volumeType() == eVolumeType_AEMS && pVolumeStatus->loadStatus == eEmitterLoadStatus_Loaded
            && AudioAssetManagerSingleton::Get().AsyncToSwapSlotStatus(mSwapBank, pVolumeStatus->slot) == eAssetStatus_Loaded)
        {
            if (pVolumeStatus->pState == NULL)
            {
                PlayVolume(pVolumeStatus);
            }
            else
            {
                tEmitterInfo *pInfo = pVolumeStatus->pState->GetEmitterInfo();
#line 1201
                XCORE_ASSERT(pInfo);
                Attrib::Gen::aud_emitter emitter(pVolumeStatus->key, 0);
                const float distanceVolume = ConvertDistanceToVolume(pVolumeStatus->distance, emitter.falloff());
                pInfo->vol = emitter.volume() * distanceVolume;
            }
        }
    }
}

/// Clears the touched flag of every volume status (SearchOctTree sets it again).
// 0x828E0298
void EmitterSystem::ResetTouched()
{
    for (eastl::list<tEmitterVolumeStatus *>::iterator it = mEmitterVolumeList.begin(); it != mEmitterVolumeList.end(); ++it)
        (*it)->touched = false;
}

/// Drops the statuses of the volumes the microphone left: AEMS ones stop and unload their bank (unless
/// another status shares it).
// 0x828FA780 (#line: the assert reports line 1251, as in the binary)
void EmitterSystem::RemoveUntouched()
{
    for (eastl::list<tEmitterVolumeStatus *>::iterator it = mEmitterVolumeList.begin(); it != mEmitterVolumeList.end();)
    {
        tEmitterVolumeStatus *pVolumeStatus = *it;
        if (!pVolumeStatus->touched)
        {
            Attrib::Gen::aud_emitter emitter(pVolumeStatus->key, 0);
            if (emitter.volumeType() == eVolumeType_AEMS)
            {
                if (pVolumeStatus->pState != NULL)
                {
                    pVolumeStatus->pState->Detach();
                    pVolumeStatus->pState = NULL;
                }

                if (KeyInListMoreThanOnce(pVolumeStatus->key, pVolumeStatus->slot))
                {
                    it = mEmitterVolumeList.erase(it);
#line 1251
                    XCORE_ASSERT(!pVolumeStatus->pState);
                    delete pVolumeStatus;
                }
                else
                {
                    // UpdateVolumeUnloads drops it once the bank is out.
                    if (pVolumeStatus->loadStatus != eEmitterLoadStatus_Unloading)
                    {
                        AudioAssetManagerSingleton::Get().UnloadFromSwapSlot(mSwapBank, pVolumeStatus->slot, false);
                        pVolumeStatus->loadStatus = eEmitterLoadStatus_Unloading;
                    }
                    ++it;
                }
            }
            else
            {
                it = mEmitterVolumeList.erase(it);
                delete pVolumeStatus;
            }
        }
        else
        {
            ++it;
        }
    }
}

/// Drops the statuses whose banks finished unloading.
// 0x828F10A0 (#line: the assert reports line 1294, as in the binary)
void EmitterSystem::UpdateVolumeUnloads()
{
    for (eastl::list<tEmitterVolumeStatus *>::iterator it = mEmitterVolumeList.begin(); it != mEmitterVolumeList.end();)
    {
        tEmitterVolumeStatus *pVolumeStatus = *it;
        if (pVolumeStatus->loadStatus == eEmitterLoadStatus_Unloading)
        {
            if (AudioAssetManagerSingleton::Get().AsyncToSwapSlotStatus(mSwapBank, pVolumeStatus->slot) == eAssetStatus_Empty)
            {
                it = mEmitterVolumeList.erase(it);
#line 1294
                XCORE_ASSERT(!pVolumeStatus->pState);
                delete pVolumeStatus;
            }
            else
            {
                ++it;
            }
        }
        else
        {
            ++it;
        }
    }
}

/**
  \brief Loads the emitter data file (a volume count, then the volumes) and adds its volumes to the oct
         tree, unless one is loaded.
  \param pFilename  The file.
*/
// 0x828E02D0 (#line: the assert reports line 1314, as in the binary)
void EmitterSystem::LoadDataFile(const char *pFilename)
{
    if (mpDataFile == NULL)
    {
        mpDataFile = static_cast<char *>(FileLoaderSingleton::Get().SyncLoad(pFilename, NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator()));
#line 1314
        XCORE_ASSERT(mpDataFile);

        // PC: the file is little-endian on disk (the converter swaps it: port/converter/src/fmt_aud_misc.cpp).

        const int numVolumes = *reinterpret_cast<int *>(mpDataFile);
        tEmitterVolume *pVolumes = reinterpret_cast<tEmitterVolume *>(mpDataFile + sizeof(int));
        for (int i = 0; i < numVolumes; ++i)
            AddEmitterVolume(&pVolumes[i]);
    }
}

/// Takes the data file's volumes (or, in dynamic mode, the editor's) out of the oct tree and frees the file.
// 0x829032E8
void EmitterSystem::UnloadDataFile()
{
    if (mpDataFile != NULL)
    {
        if (mbDynamicVolumes)
        {
            FreeDynamicAudioVolumes();
        }
        else
        {
            const int numVolumes = *reinterpret_cast<int *>(mpDataFile);
            tEmitterVolume *pVolumes = reinterpret_cast<tEmitterVolume *>(mpDataFile + sizeof(int));
            for (int i = 0; i < numVolumes; ++i)
                RemoveEmitterVolume(&pVolumes[i]);
        }

        delete[] mpDataFile;
        mpDataFile = NULL;
    }
}

/**
  \brief Whether a volume is a sphere (all three sizes equal).
  \param pEmitterVolume  The volume.
  \return                true for a sphere, false for an ellipsoid.
*/
// 0x828C7358
bool EmitterSystem::IsSphere(const tEmitterVolume *pEmitterVolume)
{
    if (pEmitterVolume->size[0] == pEmitterVolume->size[1] && pEmitterVolume->size[1] == pEmitterVolume->size[2])
        return true;
    return false;
}

/**
  \brief Starts an AEMS volume: an emitter state at the volume's position, at the emitter's volume for
         the distance.
  \param pVolumeStatus  The volume's status; gets the state.
*/
// 0x828E0408
void EmitterSystem::PlayVolume(tEmitterVolumeStatus *pVolumeStatus)
{
    tEmitterInfo *pInfo = new (kMemCategory_Audio, "tEmitterInfo", EA::Allocator::MEM_PERM) tEmitterInfo;
    pInfo->Init();

    Attrib::Gen::aud_emitter emitter(pVolumeStatus->key, 0);
    pInfo->aemsID = emitter.aemsID();
    pInfo->volState = eVolState_Volume;
    const float distanceVolume = ConvertDistanceToVolume(pVolumeStatus->distance, emitter.falloff());
    pInfo->vol = emitter.volume() * distanceVolume;
    pInfo->azimState = eAzimState_Nicotine;
    pInfo->expire = false;
    pInfo->position = rw::math::vpu::Vector3(pVolumeStatus->pVolume->pos[0], pVolumeStatus->pVolume->pos[1], pVolumeStatus->pVolume->pos[2]);

    CSTATEMGR_Base *pStateManager = AudioSystemSingleton::Get().GetStateManager(eMM_EMITTER);
    if (pStateManager != NULL)
    {
        CSTATE_Base *pState = pStateManager->GetFreeState(pInfo);
        if (pState != NULL)
        {
            pState->Attach(pInfo);
            pVolumeStatus->pState = static_cast<CSTATE_Emitter *>(pState);
            return;
        }

        delete pInfo;
    }
}

/**
  \brief The volume level at a normalized distance.
  \param distance  0 at the centre, 1 at the surface.
  \param type      The falloff curve.
  \return          The level (1 for an unknown falloff).
*/
// 0x828C7390
float EmitterSystem::ConvertDistanceToVolume(float distance, eVolumeFalloffType type)
{
    float volume = 1.0f;
    if (type == eVolumeFalloff_Quadratic)
        volume = (1.0f - distance) * (1.0f - distance);
    else if (type == eVolumeFalloff_Linear)
        volume = 1.0f - distance;
    return volume;
}

/**
  \brief Whether a volume status has an emitter, and the swap slot its bank is in.
  \param key   The aud_emitter collection key.
  \param slot  Receives the slot, or -1.
  \return      true if a status has it.
*/
// 0x828E0710
bool EmitterSystem::IsKeyInList(unsigned __int64 key, int &slot)
{
    slot = -1;
    for (eastl::list<tEmitterVolumeStatus *>::iterator it = mEmitterVolumeList.begin(); it != mEmitterVolumeList.end(); ++it)
    {
        const tEmitterVolumeStatus *pVolumeStatus = *it;
        if (pVolumeStatus->key == key)
        {
            slot = pVolumeStatus->slot;
            return true;
        }
    }

    return false;
}

/**
  \brief Whether more than one volume status plays an emitter's bank from the same slot.
  \param key   The aud_emitter collection key.
  \param slot  The swap slot.
  \return      true for two or more.
*/
// 0x828E0770
bool EmitterSystem::KeyInListMoreThanOnce(unsigned __int64 key, int slot)
{
    int count = 0;
    for (eastl::list<tEmitterVolumeStatus *>::iterator it = mEmitterVolumeList.begin(); it != mEmitterVolumeList.end(); ++it)
    {
        const tEmitterVolumeStatus *pVolumeStatus = *it;
        if (pVolumeStatus->key == key && pVolumeStatus->slot == slot)
            ++count;
    }

    if (count > 1)
        return true;
    return false;
}

/**
  \brief The first notification volume the microphone is in whose notification is one of the given ones.
  \param typeFlags  The notifications (eNotifyType flags) asked for.
  \param distance   Receives the volume's normalized distance.
  \return           The volume's notification, or eNotifyType_None.
*/
// 0x828E07E0
eNotifyType EmitterSystem::CheckForNotification(eNotifyType typeFlags, float &distance)
{
    for (eastl::list<tEmitterVolumeStatus *>::iterator it = mEmitterVolumeList.begin(); it != mEmitterVolumeList.end(); ++it)
    {
        const tEmitterVolumeStatus *pVolumeStatus = *it;
        Attrib::Gen::aud_emitter emitter(pVolumeStatus->key, 0);
        if (emitter.volumeType() == eVolumeType_Notify && (emitter.notifyValue() & typeFlags) != 0)
        {
            distance = pVolumeStatus->distance;
            return emitter.notifyValue();
        }
    }

    return eNotifyType_None;
}

/// Draws the volumes: the editor's in dynamic mode, otherwise the data file's.
// 0x828FD390
void EmitterSystem::RenderAudioVolumes()
{
    if (mbDynamicVolumes)
    {
        for (eastl::list<tEmitterVolume *>::iterator it = mDynamicVolumeList.begin(); it != mDynamicVolumeList.end(); ++it)
            RenderVolume(*it);
    }
    else
    {
        if (mpDataFile != NULL)
        {
            const int numVolumes = *reinterpret_cast<int *>(mpDataFile);
            tEmitterVolume *pVolumes = reinterpret_cast<tEmitterVolume *>(mpDataFile + sizeof(int));
            for (int i = 0; i < numVolumes; ++i)
                RenderVolume(&pVolumes[i]);
        }
    }
}

/**
  \brief Draws a volume (if its type is shown): its sphere or ellipsoid in its colour, an arrow along x
         from its centre, and, when those cvars are on, its inner radius and (music) its mid radius.
  \param pVolume  The volume.
*/
// 0x828FAA60
void EmitterSystem::RenderVolume(const tEmitterVolume *pVolume)
{
    Attrib::Gen::aud_emitter emitter(pVolume->key, 0);
    if (emitter.volumeType() == eVolumeType_AEMS)
    {
        if (!kRenderAudioSpheresAEMS)
            return;
    }
    else if (emitter.volumeType() == eVolumeType_Music)
    {
        if (!kRenderAudioSpheresMusic)
            return;
    }
    else if (emitter.volumeType() == eVolumeType_Reverb)
    {
        if (!kRenderAudioSpheresReverb)
            return;
    }

    const rw::math::vpu::Vector3 center(pVolume->pos[0], pVolume->pos[1], pVolume->pos[2]);
    if (IsSphere(pVolume))
    {
        Debug::WidgetRenderer::DrawSphere(center, pVolume->size[0], GetColor(pVolume), xcore::tRGBA::kTransparent);
    }
    else
    {
        const rw::math::vpu::Vector3 radius(pVolume->size[0], pVolume->size[1], pVolume->size[2]);
        const rw::math::vpu::Vector3 orientation(pVolume->orientation[0], pVolume->orientation[1], pVolume->orientation[2]);
        RenderEllipsoid(center, orientation, radius, GetColor(pVolume));
    }

    const rw::math::vpu::Vector3 tip = center + rw::math::vpu::Vector3(1.0f, 0.0f, 0.0f) * (pVolume->size[0] + 6.0f);
    Debug::WidgetRenderer::DrawLine3D(center, tip, xcore::tRGBA::kBlack);
    const rw::math::vpu::Vector3 arrow1(tip.GetX() - 2.0f, tip.GetY(), tip.GetZ() + 2.0f);
    const rw::math::vpu::Vector3 arrow2(tip.GetX() - 2.0f, tip.GetY(), tip.GetZ() - 2.0f);
    Debug::WidgetRenderer::DrawLine3D(tip, arrow1, xcore::tRGBA::kBlack);
    Debug::WidgetRenderer::DrawLine3D(tip, arrow2, xcore::tRGBA::kBlack);

    if (kRenderInnerRadius)
    {
        if (IsSphere(pVolume))
        {
            Debug::WidgetRenderer::DrawSphere(center, pVolume->innerRadius * pVolume->size[0], GetColor(pVolume), xcore::tRGBA::kTransparent);
        }
        else
        {
            const rw::math::vpu::Vector3 radius = rw::math::vpu::Vector3(pVolume->size[0], pVolume->size[1], pVolume->size[2]) * pVolume->innerRadius;
            const rw::math::vpu::Vector3 orientation(pVolume->orientation[0], pVolume->orientation[1], pVolume->orientation[2]);
            RenderEllipsoid(center, orientation, radius, GetColor(pVolume));
        }
    }

    if (emitter.volumeType() == eVolumeType_Music && kRenderMidRadius)
    {
        // The mid radius is a fraction of the way from the inner radius to the surface.
        const float &mid = emitter.midradius();
        if (IsSphere(pVolume))
        {
            const float innerRadius = pVolume->innerRadius * pVolume->size[0];
            Debug::WidgetRenderer::DrawSphere(center, (pVolume->size[0] - innerRadius) * mid + innerRadius, GetColor(pVolume), xcore::tRGBA::kTransparent);
        }
        else
        {
            const rw::math::vpu::Vector3 radius(pVolume->size[0], pVolume->size[1], pVolume->size[2]);
            const rw::math::vpu::Vector3 innerRadius = radius * pVolume->innerRadius;
            const rw::math::vpu::Vector3 midRadius = (radius - innerRadius) * mid + innerRadius;
            const rw::math::vpu::Vector3 orientation(pVolume->orientation[0], pVolume->orientation[1], pVolume->orientation[2]);
            RenderEllipsoid(center, orientation, midRadius, GetColor(pVolume));
        }
    }
}

/**
  \brief Draws a wire ellipsoid in the game viewport.
  \param pos          Its centre.
  \param orientation  Its x axis (the other two follow, one of them horizontal).
  \param radius       Its radii along its axes.
  \param wireRGBA     The colour.
*/
// 0x828F6C08
void EmitterSystem::RenderEllipsoid(const rw::math::vpu::Vector3 &pos, const rw::math::vpu::Vector3 &orientation, const rw::math::vpu::Vector3 &radius, xcore::tRGBA wireRGBA)
{
    const rw::math::vpu::Vector3 yVector(0.0f, 1.0f, 0.0f);
    const rw::math::vpu::Vector3 zAxis = rw::math::vpu::Normalize(rw::math::vpu::Cross(yVector, orientation));
    rw::math::vpu::Matrix44 mat;
    mat.XAxis() = rw::math::vpu::Vector4(orientation, 0.0f);
    mat.ZAxis() = rw::math::vpu::Vector4(zAxis, 0.0f);
    mat.WAxis() = rw::math::vpu::Vector4(pos, 1.0f);
    mat.YAxis() = rw::math::vpu::Vector4(rw::math::vpu::Normalize(rw::math::vpu::Cross(orientation, zAxis)), 0.0f);

    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);
    Render::Debug::WireEllipsoid wireEllipsoid(mat, radius, wireRGBA);
    wireEllipsoid.Draw();
}

/**
  \brief The colour a volume is drawn in (its emitter's color).
  \param pEmitterVolume  The volume.
  \return                The colour.
*/
// 0x828D1A60
const xcore::tRGBA EmitterSystem::GetColor(const tEmitterVolume *pEmitterVolume)
{
    Attrib::Gen::aud_emitter emitter(pEmitterVolume->key, 0);
    const eVolumeColor volumeColor = emitter.color();
    xcore::tRGBA color = xcore::tRGBA::kRed;
    switch (volumeColor)
    {
    case eVolumeColor_Red:
        color = xcore::tRGBA::kRed;
        break;
    case eVolumeColor_Blue:
        color = xcore::tRGBA::kBlue;
        break;
    case eVolumeColor_Yellow:
        color = xcore::tRGBA::kYellow;
        break;
    case eVolumeColor_Purple:
        color = xcore::tRGBA::kPurple;
        break;
    case eVolumeColor_Green:
        color = xcore::tRGBA::kGreen;
        break;
    case eVolumeColor_Orange:
        color = xcore::tRGBA::kOrange;
        break;
    default:
        color = xcore::tRGBA::kBlack;
        break;
    }

    return color;
}

/// Switches to dynamic mode for the ambience editor: the data file's volumes are replaced by copies the
/// editor can change, and the volumes are drawn.
// 0x82902188
void EmitterSystem::InitDynamicAudioVolumes()
{
    if (!mbDynamicVolumes)
    {
        if (mpDataFile != NULL)
        {
            const int numVolumes = *reinterpret_cast<int *>(mpDataFile);
            tEmitterVolume *pVolumes = reinterpret_cast<tEmitterVolume *>(mpDataFile + sizeof(int));
            for (int i = 0; i < numVolumes; ++i)
            {
                RemoveEmitterVolume(&pVolumes[i]);
                tEmitterVolume *pVolume = new (kMemCategory_Audio, "DynamicVolume", EA::Allocator::MEM_PERM) tEmitterVolume;
                *pVolume = pVolumes[i];
                mDynamicVolumeList.push_back(pVolume);
                AddEmitterVolume(pVolume);
            }
        }

        mbPreviousRenderAudioVolumes = kRenderAudioSpheres;
        kRenderAudioSpheres.Set(true);
        mbDynamicVolumes = true;
    }
}

/**
  \brief Adds a copy of a volume the editor created (its identifier must be new).
  \param pVolume  The volume.
*/
// 0x828F6E30 (#line: the assert reports line 1712, as in the binary)
void EmitterSystem::AddDynamicAudioVolume(tEmitterVolume *pVolume)
{
    for (eastl::list<tEmitterVolume *>::iterator it = mDynamicVolumeList.begin(); it != mDynamicVolumeList.end(); ++it)
    {
        if ((*it)->identifier == pVolume->identifier)
#line 1712
            XCORE_ASSERT(0);
    }

    tEmitterVolume *pNewVolume = new (kMemCategory_Audio, "DynamicVolume", EA::Allocator::MEM_PERM) tEmitterVolume;
    *pNewVolume = *pVolume;
    mDynamicVolumeList.push_back(pNewVolume);
    AddEmitterVolume(pNewVolume);
}

/**
  \brief Replaces the dynamic volume with a volume's identifier by the volume.
  \param pVolume  The changed volume.
*/
// 0x82902328
void EmitterSystem::UpdateDynamicAudioVolume(tEmitterVolume *pVolume)
{
    for (eastl::list<tEmitterVolume *>::iterator it = mDynamicVolumeList.begin(); it != mDynamicVolumeList.end(); ++it)
    {
        tEmitterVolume *pDynamicVolume = *it;
        if (pDynamicVolume->identifier == pVolume->identifier)
        {
            RemoveEmitterVolume(pDynamicVolume);
            *pDynamicVolume = *pVolume;
            AddEmitterVolume(pDynamicVolume);
            return;
        }
    }
}

/**
  \brief Deletes a dynamic volume.
  \param identifier  The volume's identifier.
*/
// 0x829023F0
void EmitterSystem::RemoveDynamicAudioVolume(unsigned int identifier)
{
    for (eastl::list<tEmitterVolume *>::iterator it = mDynamicVolumeList.begin(); it != mDynamicVolumeList.end(); ++it)
    {
        tEmitterVolume *pDynamicVolume = *it;
        if (pDynamicVolume->identifier == identifier)
        {
            RemoveEmitterVolume(pDynamicVolume);
            mDynamicVolumeList.erase(it);
            delete pDynamicVolume;
            return;
        }
    }
}

/// Leaves dynamic mode: takes the dynamic volumes out of the oct tree and the list (the volumes themselves
/// are not freed) and restores kRenderAudioSpheres.
// 0x829024B8
void EmitterSystem::FreeDynamicAudioVolumes()
{
    if (mbDynamicVolumes)
    {
        for (eastl::list<tEmitterVolume *>::iterator it = mDynamicVolumeList.begin(); it != mDynamicVolumeList.end();)
        {
            RemoveEmitterVolume(*it);
            it = mDynamicVolumeList.erase(it);
        }

        kRenderAudioSpheres.Set(mbPreviousRenderAudioVolumes);
        mbDynamicVolumes = false;
    }
}

/**
  \brief The volume the editor shows as current: the first volume status with its bank (or no bank) loaded.
  \return Its identifier, or 0.
*/
// 0x828E0978
unsigned int EmitterSystem::GetCurrentVolume()
{
    for (eastl::list<tEmitterVolumeStatus *>::iterator it = mEmitterVolumeList.begin(); it != mEmitterVolumeList.end(); ++it)
    {
        const tEmitterVolumeStatus *pVolumeStatus = *it;
        if (pVolumeStatus->loadStatus == eEmitterLoadStatus_Loaded)
            return pVolumeStatus->pVolume->identifier;
    }

    return 0;
}

/**
  \brief Where the editor puts a new volume: 2 units in front of the camera microphone.
  \return The position.
*/
// 0x828E09C8
rw::math::vpu::Vector3 EmitterSystem::GetNewVolumePosition()
{
    MicrophoneMan::Microphone &microphone = MicrophoneManSingleton::Get().GetMicrophone(eMIC_CAMERA);
    return microphone.Get3dCurPosition() + microphone.Get3dDirection() * 2.0f;
}

/**
  \brief Puts the camera (in manual mode) above a dynamic volume, looking down.
  \param identifier  The volume's identifier.
*/
// 0x828E0A98 (#line: the assert reports line 1799, as in the binary)
void EmitterSystem::FindVolume(unsigned int identifier)
{
#line 1799
    XCORE_ASSERT(mbDynamicVolumes);

    CameraPresentation &cameraPresentation = Presentation::Get()->GetCameraPresentation();
    cameraPresentation.SetManualCamMode(true);

    rw::math::vpu::Vector3 pos = rw::math::vpu::GetVector3_Zero();
    rw::math::vpu::Vector3 dir = rw::math::vpu::GetVector3_Zero();
    for (eastl::list<tEmitterVolume *>::iterator it = mDynamicVolumeList.begin(); it != mDynamicVolumeList.end(); ++it)
    {
        const tEmitterVolume *pVolume = *it;
        if (pVolume->identifier == identifier)
        {
            float maxSize = 0.0f;
            for (int i = 0; i < 3; ++i)
            {
                if (pVolume->size[i] > maxSize)
                    maxSize = pVolume->size[i];
            }

            // 5 units above the top of its bounding cube.
            pos.SetX(pVolume->pos[0]);
            const float height = maxSize + 5.0f;
            pos.SetY(height + pVolume->pos[1]);
            pos.SetZ(pVolume->pos[2]);
            dir.SetX(0.0f);
            dir.SetY(-1.0f);
            dir.SetZ(0.0f);
            cameraPresentation.SetManualCameraPos(pos, dir);
            return;
        }
    }
}

/// Finds the music volume the microphone is in (the first one) and takes its playlist, rendering and
/// levels into curMusicVolume.
// 0x828E0C88
void EmitterSystem::UpdateMusicVolumes()
{
    mAttribKeyMusicVolume = 0;
    for (eastl::list<tEmitterVolumeStatus *>::iterator it = mEmitterVolumeList.begin(); it != mEmitterVolumeList.end(); ++it)
    {
        tEmitterVolumeStatus *pVolumeStatus = *it;
        Attrib::Gen::aud_emitter emitter(pVolumeStatus->key, 0);
        if (emitter.volumeType() == eVolumeType_Music)
        {
            curMusicVolume.identifier = pVolumeStatus->pVolume->identifier;
            curMusicVolume.playlist = emitter.playlist().GetCollectionKey();
            curMusicVolume.rendering = emitter.rendering();
            curMusicVolume.channelMapType = emitter.channelmaptype();
            curMusicVolume.panSize = emitter.pansize();
            curMusicVolume.volume = emitter.volume();
            curMusicVolume.midRadius = emitter.midradius();
            curMusicVolume.innerRadius = pVolumeStatus->pVolume->innerRadius;
            curMusicVolume.pos.SetX(pVolumeStatus->pVolume->pos[0]);
            curMusicVolume.pos.SetY(pVolumeStatus->pVolume->pos[1]);
            curMusicVolume.pos.SetZ(pVolumeStatus->pVolume->pos[2]);
            mLastMusicVolume = pVolumeStatus->pVolume->identifier;
            curMusicVolume.distance = pVolumeStatus->distance;
            curMusicVolume.distanceNoInner = pVolumeStatus->distanceNoInner;
            mAttribKeyMusicVolume = pVolumeStatus->key;
            break;
        }
    }

    if (mAttribKeyMusicVolume == 0)
        mLastMusicVolume = 0;
}

/**
  \brief The music volume the microphone is in.
  \return Its information, or NULL when it is in none.
*/
// 0x828C73E0
tMusicVolumeInfo *EmitterSystem::GetCurrentMusicVolume()
{
    if (mAttribKeyMusicVolume == 0)
        return NULL;
    return &curMusicVolume;
}

/// The aud_emitter collection of the music volume the microphone is in (0 for none).
// 0x828C7408
unsigned __int64 EmitterSystem::GetCurrentMusicVolumeKey()
{
    return mAttribKeyMusicVolume;
}

/**
  \brief The reverb volume the microphone is in, other than a given one.
  \param pevs  A status to skip (the current reverb volume), or NULL.
  \return      The status, or NULL (also, after an assert, when its reverb preset is not in verbHash).
*/
// 0x828E0FF8 (#line: the assert reports line 1970, as in the binary)
tEmitterVolumeStatus *EmitterSystem::GetCurrentReverbVolume(tEmitterVolumeStatus *pevs)
{
    tEmitterVolumeStatus *pReverbVolume = NULL;
    for (eastl::list<tEmitterVolumeStatus *>::iterator it = mEmitterVolumeList.begin(); it != mEmitterVolumeList.end(); ++it)
    {
        tEmitterVolumeStatus *pVolumeStatus = *it;
        Attrib::Gen::aud_emitter emitter(pVolumeStatus->key, 0);
        if (emitter.volumeType() == eVolumeType_Reverb && pevs != pVolumeStatus)
        {
            pReverbVolume = pVolumeStatus;
            bool found = false;
            const unsigned __int64 reverbKey = emitter.reverbType().GetCollectionKey();
            for (int i = 0; i < 24; ++i)
            {
                if (reverbKey == verbHash[i])
                {
                    found = true;
                    break;
                }
            }

            if (!found)
            {
#line 1970
                XCORE_ASSERT(0);
                pReverbVolume = NULL;
            }

            break;
        }
    }

    return pReverbVolume;
}

/**
  \brief Enables or disables emitter swapping (the world painter's random emitters and the AEMS volumes).
         Disabling stops the random emitters and unloads the swap bank (UpdateEmitterSwapStatus).
  \param bEnable  true to enable.
*/
// 0x828FD440
void EmitterSystem::EnableEmitterSwap(bool bEnable)
{
    if (bEnable)
    {
        mStatus = eEmitterSwapStatus_Enabled;
    }
    else if (mStatus == eEmitterSwapStatus_Enabled)
    {
        ForceDetachOfRandomEmitters();
        ChangeEmitters(0);
        mStatus = eEmitterSwapStatus_Unloading;
    }
}

/// Whether emitter swapping is on or still shutting down.
// 0x828C7418
bool EmitterSystem::IsSwapEnabled()
{
    return mStatus != eEmitterSwapStatus_Disabled;
}

/// Steps the shutdown of emitter swapping: once every swap slot is unloaded their data is unresolved,
/// then swapping is disabled.
// 0x828E11B0
void EmitterSystem::UpdateEmitterSwapStatus()
{
    if (mStatus == eEmitterSwapStatus_Unloading)
    {
        if (AudioAssetManagerSingleton::Get().AllSwapSlotsUnloaded(mSwapBank))
        {
            AudioAssetManagerSingleton::Get().UnresolveAllSwapSlots(mSwapBank);
            mStatus = eEmitterSwapStatus_Unresolving;
        }
    }
    else if (mStatus == eEmitterSwapStatus_Unresolving)
    {
        if (AudioAssetManagerSingleton::Get().AreAllSwapSlotsUnresolved(mSwapBank))
            mStatus = eEmitterSwapStatus_Disabled;
    }
}

} // namespace Audio
} // namespace Sk8
