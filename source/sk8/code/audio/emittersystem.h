// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Ambient audio emitters: the emitter system that swaps the emitter banks of the area the player
/// is in, plays random-trigger emitters, and tracks the audio volumes (music, reverb) around him.

#ifndef AUDIO_EMITTERSYSTEM_H
#define AUDIO_EMITTERSYSTEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "audio/music/musictasks.h"
#include "EASTL/list.h"
#include "trigger/managedocttree.h"
#include "audio/sk8_emitters_project.h"
#include "audio/States/state_emitter.hpp"
namespace Csis {

class C_emitter_utility;

} // namespace Csis

namespace EA {
namespace GameTalk {

class GameTalkMessage;

} // namespace GameTalk
} // namespace EA

namespace Sk8 {
namespace Audio {

class CSTATE_Emitter;
struct tEmitterStatus;

/// The music volume the listener is in: playlist, rendering (the place the music plays from),
/// channel map and the distances and levels computed for it (EmitterSystem::GetCurrentMusicVolume).
struct tMusicVolumeInfo
{
    unsigned int identifier;
    unsigned __int64 playlist;
    eRendering rendering;
    eChannelMapPreset channelMapType;
    float panSize;
    float volume;
    float midRadius;
    float innerRadius;
    float distance;
    float distanceNoInner;
    rw::math::vpu::Vector3 pos;

    // No music volume (pos is left unset).
    // 0x828CCF90
    tMusicVolumeInfo()
        : identifier(0), playlist(0), rendering(RENDERING_NORMAL), channelMapType(STEREO_NORMAL), panSize(0.0f),
          volume(0.0f), midRadius(0.0f), innerRadius(0.0f), distance(0.0f), distanceNoInner(0.0f)
    {
    }
};

/// The ambient audio emitter system: loads the emitter bank of the player's area into the swap
/// space, schedules and plays its random-trigger emitters, and finds the audio volumes (static ones
/// in an octree, dynamic ones added at run time) around the listener to play their sounds and
/// pick the music and reverb volumes.
class EmitterSystem
{
    typedef Sk8::cManagedOctTree<tEmitterVolume *,512> EmitterVolumeTree;
    int mSwapBank;
    Csis::C_emitter_utility *pEmitterUtility;
    eEmitterSwapStatus mStatus;
    unsigned __int64 mEmitterKey;
    eastl::list<tEmitterStatus *,eastl::allocator> mEmitterStatusList;
    int maxRandomTriggers;
    int numRamdomTriggersLoaded;
    float mTimeSinceLast;
    float mNextRandomTime;
    Sk8::cManagedOctTree<tEmitterVolume *,512> mEmitterVolumeTree;
    bool mbInGamePlay;
    char *mpDataFile;
    eastl::list<tEmitterVolumeStatus *,eastl::allocator> mEmitterVolumeList;
    bool mbDynamicVolumes;
    bool mbPreviousRenderAudioVolumes;
    eastl::list<tEmitterVolume *,eastl::allocator> mDynamicVolumeList;
    unsigned __int64 mAttribKeyMusicVolume;
    tMusicVolumeInfo curMusicVolume;
    unsigned int mLastMusicVolume;

public:
    EmitterSystem(char *pSwapSpace, int swapSize, int slotSize, int numSlots);

    ~EmitterSystem();

    void Update(float deltaTime);

    void EnterGamePlay();

    void ExitGamePlay();

    void RenderAudioVolumes();

    void InitDynamicAudioVolumes();

    void AddDynamicAudioVolume(tEmitterVolume *pVolume);

    void UpdateDynamicAudioVolume(tEmitterVolume *pVolume);

    void RemoveDynamicAudioVolume(unsigned int identifier);

    void FreeDynamicAudioVolumes();

    // 0x828BBD30
    bool InDynamicMode()
    {
        return mbDynamicVolumes;
    }

    unsigned int GetCurrentVolume();

    rw::math::vpu::Vector3 GetNewVolumePosition();

    void FindVolume(unsigned int identifier);

    eNotifyType CheckForNotification(eNotifyType typeFlags, float &distance);

    tMusicVolumeInfo *GetCurrentMusicVolume();

    unsigned __int64 GetCurrentMusicVolumeKey();

    tEmitterVolumeStatus *GetCurrentReverbVolume(tEmitterVolumeStatus *pevs);

    void EnableEmitterSwap(bool bEnable);

    bool IsSwapEnabled();

private:
    void CheckWorldPainter();

    void UpdateLoadedAndPlayingEmitters();

    void TryToLoadRandomTrigger();

    void TryToPlayRandomTrigger(float deltaTime);

    unsigned __int64 GetEmitterKey();

    void ChangeEmitters(unsigned __int64);

    tEmitterStatus *FindRandomEmitter();

    void LoadRandomEmitter(tEmitterStatus *pEmitterStatus);

    void UnloadRandomEmitter(tEmitterStatus *pEmitterStatus);

    void UpdateUnloadRandomEmitter();

    void ChooseTimeForNextRandomEmitter();

    tEmitterStatus *FindLoadedEmitterToPlay();

    void PlayEmitter(tEmitterStatus *pEmitterStatus);

    void ForceDetachOfRandomEmitters();

    void AddEmitterVolume(tEmitterVolume *volume);

    void RemoveEmitterVolume(tEmitterVolume *volume);

    void SearchOctTree();

    void CheckVolume(const tEmitterVolume *pEmitterVolume);

    void UpdateOrAddToVolumeList(const tEmitterVolume *pEmitterVolume, float dist, float distanceNoInner);

    void LoadDataFile(const char *pFilename);

    void UnloadDataFile();

    bool IsSphere(const tEmitterVolume *pEmitterVolume);

    void ResetTouched();

    void RemoveUntouched();

    void UpdateVolumeUnloads();

    void UpdateVolumeList();

    void PlayVolume(tEmitterVolumeStatus *pVolumeStatus);

    float ConvertDistanceToVolume(float distance, eVolumeFalloffType type);

    bool IsKeyInList(unsigned __int64, int &key);

    bool KeyInListMoreThanOnce(unsigned __int64, int);

    unsigned __int64 GetKeyFromVolume(const tEmitterVolume *pEmitterVolume);

    void UpdateMusicVolumes();

    void CreateTestFile();

    void RenderVolume(const tEmitterVolume *pVolume);

    const xcore::tRGBA GetColor(const tEmitterVolume *pEmitterVolume);

    void RenderEllipsoid(const rw::math::vpu::Vector3 &pos, const rw::math::vpu::Vector3 &orientation, const rw::math::vpu::Vector3 &radius, xcore::tRGBA wireRGBA);

    void UpdateEmitterSwapStatus();
};

/// One emitter of the loaded bank: its key and weight for the random choice, load state, swap
/// slot and the state machine that plays it.
struct tEmitterStatus
{
    unsigned __int64 key;
    int weight;
    eEmitterLoadStatus loadStatus;
    int tick;
    int slot;
    bool remove;
    CSTATE_Emitter *pState;

    /// No emitter: key 0, not loaded, no slot (-1), no state.
    // 0x828BBCF8
    void Reset()
    {
        key = 0;
        weight = 0;
        loadStatus = eEmitterLoadStatus_NotLoaded;
        tick = 0;
        slot = -1;
        remove = false;
        pState = NULL;
    }
};

namespace Internal {

void ClearInputBuffer();

void EmitterReceiveGameTalkMessage(EA::GameTalk::GameTalkMessage *message);

} // namespace Internal

extern unsigned __int64 verbHash[24];

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_EMITTERSYSTEM_H
