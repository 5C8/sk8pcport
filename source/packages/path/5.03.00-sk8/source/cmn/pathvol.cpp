// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Track levels: gain, volume, effects send and dry levels, pitch and stretch multipliers, channel set
/// volume and panning, set at once or faded over time (PATHFADESTATS), and the fade service.

#include "pathi.h"
#include "path/ipathtrack.h"

// A tracks argument selects tracks as PATHI_switchproject does: the project bits (0xFF000000) must
// match a project's idflags (a zero top nibble matches any project), and bits 0-23 pick the tracks of
// each matching project. -1 selects every track.

/**
  \brief Sets the gain of tracks; a running volume fade keeps setting the volume itself.
  \param tracks  Tracks to change; -1 also sets the master gain.
  \param gain    Gain, clamped to 0..1.
  \return        0 if a track was set, kPathErrorNoTrack if none matched, kPathErrorLocked if the lock failed.
*/
// 0x837548A8
int PATH_gain(int tracks, float gain)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = kPathErrorNoTrack;

    if (gain > 1.0f)
        gain = 1.0f;
    else if (gain < 0.0f)
        gain = 0.0f;

    if (tracks == -1)
        Path::mastergain = gain;

    for (int project = 0; project < kPathMaxProjects; ++project)
    {
        if (!PATHI_switchproject(project, tracks))
            continue;

        for (int trackIndex = 0; trackIndex < kPathMaxTracks; ++trackIndex)
        {
            PATHTRACK *track = Path::pfstate->track[trackIndex];
            if (track == NULL || ((1U << trackIndex) & tracks) == 0)
                continue;

            track->gain = gain;
            if (track->trackimp != NULL)
            {
                track->trackimp->SetGain(gain);

                // The volume depends on the gain; a running volume fade sets it on its next update.
                PATHFADESTATS *fadestats = PATHI_getfadestats(track, PATH_FADE_VOLUME, -1);
                if (fadestats == NULL || fadestats->fadewhat == PATH_FADE_INVALID)
                    track->trackimp->SetVolume(track->volume);
            }

            result = 0;
        }
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Sets the volume of tracks; a running volume fade keeps setting the volume itself.
  \param tracks  Tracks to change.
  \param volume  Volume, 0..127 (negative values become 0).
  \return        0 if a track was set, kPathErrorNoTrack if none matched, kPathErrorLocked if the lock failed.
*/
// 0x83754AB0
int PATH_setvolume(int tracks, signed char volume)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = kPathErrorNoTrack;

    if (volume < 0)
        volume = 0;

    for (int project = 0; project < kPathMaxProjects; ++project)
    {
        if (!PATHI_switchproject(project, tracks))
            continue;

        for (int trackIndex = 0; trackIndex < kPathMaxTracks; ++trackIndex)
        {
            PATHTRACK *track = Path::pfstate->track[trackIndex];
            if (track == NULL || ((1U << trackIndex) & tracks) == 0)
                continue;

            track->volume = volume;
            if (track->trackimp != NULL)
            {
                PATHFADESTATS *fadestats = PATHI_getfadestats(track, PATH_FADE_VOLUME, -1);
                if (fadestats == NULL || fadestats->fadewhat == PATH_FADE_INVALID)
                    track->trackimp->SetVolume(track->volume);
            }

            result = 0;
        }
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Starts a fade of one property on tracks (the PATH_*fade functions).
  \param tracks    Tracks to fade.
  \param fadebus   Channel set for the channel volume and panning fades, -1 for the others.
  \param fadeto    Target value.
  \param fadetime  Duration in milliseconds.
  \param fadenum   Curve of the fade (PATHFADETYPE); negative keeps the curve of the fade slot.
  \param fadewhat  Property to fade.
  \return          0 if a fade was started, kPathErrorNoTrack if no track matched, kPathErrorLocked if the lock failed.
*/
// 0x8375B588
int PATHI_rampfunc(int tracks, short fadebus, int fadeto, int fadetime, int fadenum, PATHFADEWHAT fadewhat)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = kPathErrorNoTrack;

    for (int project = 0; project < kPathMaxProjects; ++project)
    {
        if (!PATHI_switchproject(project, tracks))
            continue;

        for (int trackIndex = 0; trackIndex < kPathMaxTracks; ++trackIndex)
        {
            PATHTRACK *track = Path::pfstate->track[trackIndex];
            if (track != NULL && ((1U << trackIndex) & tracks) != 0 && track->trackimp != NULL)
            {
                PATHI_startfade(track, fadewhat, fadebus, fadeto, fadetime, fadenum);
                result = 0;
            }
        }
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Fades the volume of tracks.
  \param tracks    Tracks to fade.
  \param fadeto    Target volume, 0..127.
  \param fadetime  Duration in milliseconds.
  \param fadenum   Curve of the fade (PATHFADETYPE); negative keeps the previous curve.
  \return          As PATHI_rampfunc.
*/
// 0x8375B720
int PATH_volumefade(int tracks, int fadeto, int fadetime, int fadenum)
{
    return PATHI_rampfunc(tracks, -1, fadeto, fadetime, fadenum, PATH_FADE_VOLUME);
}

/**
  \brief Fades the volume of tracks (same as PATH_volumefade).
  \param tracks    Tracks to fade.
  \param fadeto    Target volume, 0..127.
  \param fadetime  Duration in milliseconds.
  \param fadenum   Curve of the fade (PATHFADETYPE); negative keeps the previous curve.
  \return          As PATHI_rampfunc.
*/
// 0x8375B738
int PATH_fade(int tracks, int fadeto, int fadetime, int fadenum)
{
    return PATHI_rampfunc(tracks, -1, fadeto, fadetime, fadenum, PATH_FADE_VOLUME);
}

/**
  \brief Fades the effects send level of tracks.
  \param tracks    Tracks to fade.
  \param fadeto    Target level, 0..127.
  \param fadetime  Duration in milliseconds.
  \param fadenum   Curve of the fade (PATHFADETYPE); negative keeps the previous curve.
  \return          As PATHI_rampfunc.
*/
// 0x8375B750
int PATH_sfxsendfade(int tracks, int fadeto, int fadetime, int fadenum)
{
    return PATHI_rampfunc(tracks, -1, fadeto, fadetime, fadenum, PATH_FADE_SFXSENDLEVEL);
}

/**
  \brief Fades the dry level of tracks.
  \param tracks    Tracks to fade.
  \param fadeto    Target level, 0..127.
  \param fadetime  Duration in milliseconds.
  \param fadenum   Curve of the fade (PATHFADETYPE); negative keeps the previous curve.
  \return          As PATHI_rampfunc.
*/
// 0x8375B768
int PATH_drylevelfade(int tracks, int fadeto, int fadetime, int fadenum)
{
    return PATHI_rampfunc(tracks, -1, fadeto, fadetime, fadenum, PATH_FADE_DRYLEVEL);
}

/**
  \brief Fades the pitch multiplier of tracks.
  \param tracks    Tracks to fade.
  \param fadeto    Target multiplier, 0..0x4000.
  \param fadetime  Duration in milliseconds.
  \param fadenum   Curve of the fade (PATHFADETYPE); negative keeps the previous curve.
  \return          As PATHI_rampfunc.
*/
// 0x8375B780
int PATH_pitchmultfade(int tracks, int fadeto, int fadetime, int fadenum)
{
    return PATHI_rampfunc(tracks, -1, fadeto, fadetime, fadenum, PATH_FADE_PITCHMULT);
}

/**
  \brief Fades the time stretch multiplier of tracks.
  \param tracks    Tracks to fade.
  \param fadeto    Target multiplier, 0x800..0x2000.
  \param fadetime  Duration in milliseconds.
  \param fadenum   Curve of the fade (PATHFADETYPE); negative keeps the previous curve.
  \return          As PATHI_rampfunc.
*/
// 0x8375B798
int PATH_timestretchfade(int tracks, int fadeto, int fadetime, int fadenum)
{
    return PATHI_rampfunc(tracks, -1, fadeto, fadetime, fadenum, PATH_FADE_STRETCHMULT);
}

/**
  \brief Fades the volume of a channel set of tracks.
  \param tracks      Tracks to fade.
  \param channelset  Channel set.
  \param fadeto      Target volume, 0..127.
  \param fadetime    Duration in milliseconds.
  \param fadenum     Curve of the fade (PATHFADETYPE); negative keeps the previous curve.
  \return            As PATHI_rampfunc.
*/
// 0x8375B7B0
int PATH_channelsvolumefade(int tracks, short channelset, int fadeto, int fadetime, int fadenum)
{
    return PATHI_rampfunc(tracks, channelset, fadeto, fadetime, fadenum, PATH_FADE_CHANNELVOL);
}

/**
  \brief Fades the pan angle of a channel set of tracks.
  \param tracks      Tracks to fade.
  \param channelset  Channel set.
  \param fadeto      Target angle, 0..0x7FFF.
  \param fadetime    Duration in milliseconds.
  \param fadenum     Curve of the fade (PATHFADETYPE); negative keeps the previous curve.
  \return            As PATHI_rampfunc.
*/
// 0x8375B7B8
int PATH_pananglefade(int tracks, short channelset, int fadeto, int fadetime, int fadenum)
{
    return PATHI_rampfunc(tracks, channelset, fadeto, fadetime, fadenum, PATH_FADE_PANANGLE);
}

/**
  \brief Fades the pan distance of a channel set of tracks.
  \param tracks      Tracks to fade.
  \param channelset  Channel set.
  \param fadeto      Target distance, 0..0x4000.
  \param fadetime    Duration in milliseconds.
  \param fadenum     Curve of the fade (PATHFADETYPE); negative keeps the previous curve.
  \return            As PATHI_rampfunc.
*/
// 0x8375B7C0
int PATH_pandistancefade(int tracks, short channelset, int fadeto, int fadetime, int fadenum)
{
    return PATHI_rampfunc(tracks, channelset, fadeto, fadetime, fadenum, PATH_FADE_PANDISTANCE);
}

/**
  \brief Fades the pan size of a channel set of tracks.
  \param tracks      Tracks to fade.
  \param channelset  Channel set.
  \param fadeto      Target size, 0..0x4000.
  \param fadetime    Duration in milliseconds.
  \param fadenum     Curve of the fade (PATHFADETYPE); negative keeps the previous curve.
  \return            As PATHI_rampfunc.
*/
// 0x8375B7C8
int PATH_pansizefade(int tracks, short channelset, int fadeto, int fadetime, int fadenum)
{
    return PATHI_rampfunc(tracks, channelset, fadeto, fadetime, fadenum, PATH_FADE_PANSIZE);
}

/**
  \brief Fades the pan twist of a channel set of tracks.
  \param tracks      Tracks to fade.
  \param channelset  Channel set.
  \param fadeto      Target twist, 0..0x4000.
  \param fadetime    Duration in milliseconds.
  \param fadenum     Curve of the fade (PATHFADETYPE); negative keeps the previous curve.
  \return            As PATHI_rampfunc.
*/
// 0x8375B7D0
int PATH_pantwistfade(int tracks, short channelset, int fadeto, int fadetime, int fadenum)
{
    return PATHI_rampfunc(tracks, channelset, fadeto, fadetime, fadenum, PATH_FADE_PANTWIST);
}

/**
  \brief Sets the effects send level of tracks for one effects bus.
  \param tracks   Tracks to change.
  \param fxbus    Effects bus.
  \param fxlevel  Send level.
  \return         The last track implementation's result, kPathErrorNoTrack if no track was set,
                  kPathErrorLocked if the lock failed.
*/
// 0x83754C78
int PATH_fxsendlevel(int tracks, int fxbus, int fxlevel)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = kPathErrorNoTrack;

    for (int project = 0; project < kPathMaxProjects; ++project)
    {
        if (!PATHI_switchproject(project, tracks))
            continue;

        for (int trackIndex = 0; trackIndex < kPathMaxTracks; ++trackIndex)
        {
            PATHTRACK *track = Path::pfstate->track[trackIndex];
            if (track != NULL && ((1U << trackIndex) & tracks) != 0 && track->trackimp != NULL)
                result = track->trackimp->SetFXSendLevel(fxbus, fxlevel);
        }
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Sets the dry (direct) level of tracks.
  \param tracks    Tracks to change.
  \param drylevel  Dry level.
  \return          The last track implementation's result, kPathErrorNoTrack if no track was set,
                   kPathErrorLocked if the lock failed.
*/
// 0x83754E08
int PATH_drylevel(int tracks, int drylevel)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = kPathErrorNoTrack;

    for (int project = 0; project < kPathMaxProjects; ++project)
    {
        if (!PATHI_switchproject(project, tracks))
            continue;

        for (int trackIndex = 0; trackIndex < kPathMaxTracks; ++trackIndex)
        {
            PATHTRACK *track = Path::pfstate->track[trackIndex];
            if (track != NULL && ((1U << trackIndex) & tracks) != 0 && track->trackimp != NULL)
                result = track->trackimp->SetDryLevel(drylevel);
        }
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Sets the pitch multiplier of tracks.
  \param tracks     Tracks to change.
  \param pitchmult  Pitch multiplier.
  \return           The last track implementation's result, kPathErrorNoTrack if no track was set,
                    kPathErrorLocked if the lock failed.
*/
// 0x83754F90
int PATH_pitchmult(int tracks, int pitchmult)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = kPathErrorNoTrack;

    for (int project = 0; project < kPathMaxProjects; ++project)
    {
        if (!PATHI_switchproject(project, tracks))
            continue;

        for (int trackIndex = 0; trackIndex < kPathMaxTracks; ++trackIndex)
        {
            PATHTRACK *track = Path::pfstate->track[trackIndex];
            if (track != NULL && ((1U << trackIndex) & tracks) != 0 && track->trackimp != NULL)
                result = track->trackimp->SetPitchMult(pitchmult);
        }
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Sets the time stretch multiplier of tracks.
  \param tracks       Tracks to change.
  \param timestretch  Stretch multiplier.
  \return             The last track implementation's result, kPathErrorNoTrack if no track was set,
                      kPathErrorLocked if the lock failed.
*/
// 0x83755118
int PATH_timestretch(int tracks, int timestretch)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = kPathErrorNoTrack;

    for (int project = 0; project < kPathMaxProjects; ++project)
    {
        if (!PATHI_switchproject(project, tracks))
            continue;

        for (int trackIndex = 0; trackIndex < kPathMaxTracks; ++trackIndex)
        {
            PATHTRACK *track = Path::pfstate->track[trackIndex];
            if (track != NULL && ((1U << trackIndex) & tracks) != 0 && track->trackimp != NULL)
                result = track->trackimp->SetStretchMult(timestretch);
        }
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Sets the volume of a channel set of tracks (its send volume; the other levels are kept).
  \param tracks      Tracks to change.
  \param channelset  Channel set.
  \param volume      Volume.
  \return            The last track implementation's result, kPathErrorNoTrack if no track was set,
                     kPathErrorLocked if the lock failed.
*/
// 0x837552A0
int PATH_channelsvolume(int tracks, short channelset, int volume)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = kPathErrorNoTrack;

    for (int project = 0; project < kPathMaxProjects; ++project)
    {
        if (!PATHI_switchproject(project, tracks))
            continue;

        for (int trackIndex = 0; trackIndex < kPathMaxTracks; ++trackIndex)
        {
            PATHTRACK *track = Path::pfstate->track[trackIndex];
            if (track != NULL && ((1U << trackIndex) & tracks) != 0 && track->trackimp != NULL)
            {
                // -1: main, centre and LFE levels unchanged.
                result = track->trackimp->SetChannelsVolume(channelset, volume, -1, -1, -1);
            }
        }
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Sets the pan angle of a channel set of tracks.
  \param tracks      Tracks to change.
  \param channelset  Channel set.
  \param panangle    Pan angle.
  \return            As PATHI_channelsposition.
*/
// 0x8375B7D8
int PATH_panangle(int tracks, short channelset, int panangle)
{
    return PATHI_channelsposition(tracks, channelset, panangle, -1, -1, -1);
}

/**
  \brief Sets the pan distance of a channel set of tracks.
  \param tracks       Tracks to change.
  \param channelset   Channel set.
  \param pandistance  Pan distance.
  \return             As PATHI_channelsposition.
*/
// 0x8375B7E8
int PATH_pandistance(int tracks, short channelset, int pandistance)
{
    return PATHI_channelsposition(tracks, channelset, -1, pandistance, -1, -1);
}

/**
  \brief Sets the pan size of a channel set of tracks.
  \param tracks      Tracks to change.
  \param channelset  Channel set.
  \param pansize     Pan size.
  \return            As PATHI_channelsposition.
*/
// 0x8375B800
int PATH_pansize(int tracks, short channelset, int pansize)
{
    return PATHI_channelsposition(tracks, channelset, -1, -1, pansize, -1);
}

/**
  \brief Sets the pan twist of a channel set of tracks.
  \param tracks      Tracks to change.
  \param channelset  Channel set.
  \param pantwist    Pan twist.
  \return            As PATHI_channelsposition.
*/
// 0x8375B818
int PATH_pantwist(int tracks, short channelset, int pantwist)
{
    return PATHI_channelsposition(tracks, channelset, -1, -1, -1, pantwist);
}

/**
  \brief Sets the panning of a channel set of tracks; -1 keeps a value.
  \param tracks      Tracks to change.
  \param channelset  Channel set.
  \param angle       Pan angle, or -1.
  \param distance    Pan distance, or -1.
  \param pansize     Pan size, or -1.
  \param pantwist    Pan twist, or -1.
  \return            The last track implementation's result, kPathErrorNoTrack if no track was set,
                     kPathErrorLocked if the lock failed.
*/
// 0x83755438
int PATHI_channelsposition(int tracks, short channelset, int angle, int distance, int pansize, int pantwist)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = kPathErrorNoTrack;

    for (int project = 0; project < kPathMaxProjects; ++project)
    {
        if (!PATHI_switchproject(project, tracks))
            continue;

        for (int trackIndex = 0; trackIndex < kPathMaxTracks; ++trackIndex)
        {
            PATHTRACK *track = Path::pfstate->track[trackIndex];
            if (track != NULL && ((1U << trackIndex) & tracks) != 0 && track->trackimp != NULL)
                result = track->trackimp->SetChannelsPosition(channelset, angle, distance, pansize, pantwist);
        }
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Sets the volume of one track at once, ending a running volume fade.
  \param track   The track.
  \param volume  Volume, 0..127.
*/
// 0x837555E0
void PATHI_volume(PATHTRACK *track, signed char volume)
{
    track->volume = volume;
    if (track->trackimp != NULL)
        track->trackimp->SetVolume(track->volume);

    PATHFADESTATS *fadestats = PATHI_getfadestats(track, PATH_FADE_VOLUME, -1);
    if (fadestats != NULL)
        fadestats->Reset();
}

/**
  \brief Computes the current value of a fade; a fade whose time is up gives its target and frees its slot.
  \param fadestats  The fade.
  \return           The value now, or -1 for a curve that gives no value (unknown curve, or a level outside 0..1).
*/
// 0x83755670
int PATHI_calcfade(PATHFADESTATS &fadestats)
{
    int setvol = -1;
    float level = -1.0f;
    int fadeto = fadestats.fadeto;
    int fadefrom = fadestats.fadefrom;
    unsigned int fadetype = fadestats.fadenum;
    unsigned int fadetime = fadestats.fadetime;
    float range = (float)fadeto - (float)fadefrom;
    unsigned int rising = 0;
    if (range >= 0.0f)
        rising = 1;
    float progress = (float)(Path::milliseconds - fadestats.fadestart) / (float)fadetime;

    if (progress >= 1.0f)
    {
        // Done: the target is the value, and the slot is free again.
        fadestats.Reset();
        setvol = fadeto;
    }
    else
    {
        // The curves fall from 1 to 0; a rising fade runs them backwards.
        if (rising)
            progress = 1.0f - progress;

        switch (fadetype)
        {
            case PATH_FADE_LINEAR:
                level = 1.0f - progress;
                break;
            case PATH_FADE_EQPOWER:
                level = 1.0f - progress * progress;
                break;
            case PATH_FADE_EXPONENTIAL:
                level = 0.04f * (1.0f / progress);
                break;
            default:
                break;
        }

        // The level scales the distance above the lower end of the fade.
        float base = (float)fadefrom;
        if (fadeto < fadefrom)
            base = (float)fadeto;
        if (range < 0.0f)
            range = -range;
        if (level >= 0.0f && level <= 1.0f)
            setvol = (int)(level * range + base);
    }

    return setvol;
}

/**
  \brief Starts a fade of one property of a track from its current value, in the track's fade slot for
         that property and channel set (or a free slot); targets outside the property's range are clamped.
  \param track     The track; its implementation must exist.
  \param fadewhat  Property to fade.
  \param fadebus   Channel set for the channel volume and panning fades, -1 for the others.
  \param fadeto    Target value.
  \param fadetime  Duration in milliseconds.
  \param fadenum   Curve of the fade (PATHFADETYPE); negative keeps the curve of the slot.
*/
// 0x837557F0
void PATHI_startfade(PATHTRACK *track, PATHFADEWHAT fadewhat, short fadebus, int fadeto, int fadetime, int fadenum)
{
    static char *fadetypes[PATH_FADE_MAXTYPES] =
    {
        "invalid", "volume", "sfxsendlevel", "drylevel", "pitchmult", "stretchmult",
        "channelvol", "panangle", "pandistance", "pansize", "pantwist"
    };

    PATHFADESTATS *fadestats = PATHI_getfadestats(track, fadewhat, fadebus);
    if (fadestats == NULL)
        return;

    fadestats->fadewhat = fadewhat;
    fadestats->fadebus = fadebus;
    fadestats->fadestart = Path::milliseconds;
    fadestats->fadetime = fadetime;
    fadestats->fadeto = fadeto;
    if (fadenum >= 0)
        fadestats->fadenum = fadenum;

    // Debug channel of the property's trace messages and the range of its values.
    int debugchannel = 0;
    short minlevel = 0;
    short maxlevel = 127;
    int sendvolume, mainlevel, centrelevel, lfelevel;
    int angle, distance, pansize, pantwist;

    switch (fadewhat)
    {
        case PATH_FADE_VOLUME:
            fadestats->fadefrom = track->trackimp->GetVolume();
            // The track's volume is the target already.
            track->volume = fadeto;
            break;
        case PATH_FADE_SFXSENDLEVEL:
            fadestats->fadefrom = track->trackimp->GetFXSendLevel(0);
            debugchannel = kPathDebugLevels;
            break;
        case PATH_FADE_DRYLEVEL:
            fadestats->fadefrom = track->trackimp->GetDryLevel();
            debugchannel = kPathDebugLevels;
            break;
        case PATH_FADE_PITCHMULT:
            fadestats->fadefrom = track->trackimp->GetPitchMult();
            maxlevel = 0x4000;
            debugchannel = kPathDebugLevels;
            break;
        case PATH_FADE_STRETCHMULT:
            fadestats->fadefrom = track->trackimp->GetStretchMult();
            minlevel = 0x800;
            maxlevel = 0x2000;
            debugchannel = kPathDebugLevels;
            break;
        case PATH_FADE_CHANNELVOL:
            track->trackimp->GetChannelsVolume(fadebus, sendvolume, mainlevel, centrelevel, lfelevel);
            fadestats->fadefrom = sendvolume;
            debugchannel = kPathDebugLevels;
            break;
        case PATH_FADE_PANANGLE:
            track->trackimp->GetChannelsPosition(fadebus, angle, distance, pansize, pantwist);
            minlevel = 0;
            maxlevel = 0x7FFF;
            fadestats->fadefrom = angle;
            debugchannel = kPathDebugLevels;
            break;
        case PATH_FADE_PANDISTANCE:
            track->trackimp->GetChannelsPosition(fadebus, angle, distance, pansize, pantwist);
            minlevel = 0;
            fadestats->fadefrom = distance;
            maxlevel = 0x4000;
            debugchannel = kPathDebugLevels;
            break;
        case PATH_FADE_PANSIZE:
            track->trackimp->GetChannelsPosition(fadebus, angle, distance, pansize, pantwist);
            minlevel = 0;
            fadestats->fadefrom = pansize;
            maxlevel = 0x4000;
            debugchannel = kPathDebugLevels;
            break;
        case PATH_FADE_PANTWIST:
            track->trackimp->GetChannelsPosition(fadebus, angle, distance, pansize, pantwist);
            minlevel = 0;
            fadestats->fadefrom = pantwist;
            maxlevel = 0x4000;
            debugchannel = kPathDebugLevels;
            break;
        default:
            break;
    }

    if (fadeto < minlevel || fadeto > maxlevel)
    {
        if (fadeto < minlevel)
            fadestats->fadeto = minlevel;
        if (fadeto >= maxlevel)
            fadestats->fadeto = maxlevel;
        if ((debugchannel | kPathDebugFades | kPathDebugWarnings) & Path::debugchannels)
        {
            PATHI_printf("( %.8s )  PATHI_startfade %s invalid fade %d, changing to %d\n",
                         track->trackname, fadetypes[fadewhat], fadeto, fadestats->fadeto);
        }
    }

    if ((debugchannel | kPathDebugFades) & Path::debugchannels)
    {
        PATHI_printf("( %.8s )  PATHI_fade %s fadebus %d fadenum %d fadefrom %d fadeto %d\n",
                     track->trackname, fadetypes[fadewhat], fadebus, fadenum, fadestats->fadefrom, fadeto);
    }
}

/**
  \brief Advances one fade of a track: computes its value now and passes it to the track implementation
         when it differs from the current one.
  \param track      The track.
  \param fadeindex  Slot of the fade in track->fades.
*/
// 0x83755B10
void PATHI_updatefade(PATHTRACK *track, int fadeindex)
{
    static char *fadetypes[PATH_FADE_MAXTYPES] =
    {
        "invalid", "volume", "sfxsendlevel", "drylevel", "pitchmult", "stretchmult",
        "channelvol", "panangle", "pandistance", "pansize", "pantwist"
    };

    // A copy from before the update: PATHI_calcfade frees the slot of a finished fade. (The completion
    // message below therefore only shows for a negative target.)
    PATHFADESTATS fadestats = track->fades[fadeindex];
    int newlevel = PATHI_calcfade(track->fades[fadeindex]);
    Path::IPathTrack *trackimp = track->trackimp;
    int curlevel = -1;
    int debugchannel = 0;
    int sendvolume, mainlevel, centrelevel, lfelevel;
    int angle, distance, pansize, pantwist;

    if (newlevel < 0)
        return;

    switch (fadestats.fadewhat)
    {
        case PATH_FADE_VOLUME:
            curlevel = trackimp->GetVolume();
            debugchannel = kPathDebugVolume;
            break;
        case PATH_FADE_SFXSENDLEVEL:
            curlevel = trackimp->GetFXSendLevel(0);
            debugchannel = kPathDebugLevels;
            break;
        case PATH_FADE_DRYLEVEL:
            curlevel = trackimp->GetDryLevel();
            debugchannel = kPathDebugLevels;
            break;
        case PATH_FADE_PITCHMULT:
            curlevel = trackimp->GetPitchMult();
            debugchannel = kPathDebugLevels;
            break;
        case PATH_FADE_STRETCHMULT:
            curlevel = trackimp->GetStretchMult();
            debugchannel = kPathDebugLevels;
            break;
        case PATH_FADE_CHANNELVOL:
            track->trackimp->GetChannelsVolume(fadestats.fadebus, sendvolume, mainlevel, centrelevel, lfelevel);
            curlevel = sendvolume;
            debugchannel = kPathDebugVolume | kPathDebugChannelVolume;
            break;
        case PATH_FADE_PANANGLE:
            track->trackimp->GetChannelsPosition(fadestats.fadebus, angle, distance, pansize, pantwist);
            curlevel = angle;
            debugchannel = kPathDebugPanning;
            break;
        case PATH_FADE_PANDISTANCE:
            track->trackimp->GetChannelsPosition(fadestats.fadebus, angle, distance, pansize, pantwist);
            curlevel = distance;
            debugchannel = kPathDebugPanning;
            break;
        case PATH_FADE_PANSIZE:
            track->trackimp->GetChannelsPosition(fadestats.fadebus, angle, distance, pansize, pantwist);
            curlevel = pansize;
            debugchannel = kPathDebugPanning;
            break;
        case PATH_FADE_PANTWIST:
            track->trackimp->GetChannelsPosition(fadestats.fadebus, angle, distance, pansize, pantwist);
            curlevel = pantwist;
            debugchannel = kPathDebugPanning;
            break;
        default:
            break;
    }

    bool changed = curlevel != newlevel;

    if (fadestats.fadeto < 0)
    {
        if ((debugchannel | kPathDebugFades) & Path::debugchannels)
        {
            PATHI_printf("( %.8s )  PATHI_updatefade %s fadebus %d: complete, new level = %d\n",
                         track->trackname, fadetypes[fadestats.fadewhat], fadestats.fadebus, newlevel);
        }
    }
    else if (changed && track->node >= 0 && ((debugchannel | kPathDebugFades) & Path::debugchannels))
    {
        PATHI_printf("( %.8s )  PATHI_updatefade %s fadebus %d: now %d fadefrom %d fadeto %d\n",
                     track->trackname, fadetypes[fadestats.fadewhat], fadestats.fadebus, newlevel,
                     fadestats.fadefrom, fadestats.fadeto);
    }

    if (!changed)
        return;

    // -1 keeps the other channel set values.
    switch (fadestats.fadewhat)
    {
        case PATH_FADE_VOLUME:
            trackimp->SetVolume(newlevel);
            break;
        case PATH_FADE_SFXSENDLEVEL:
            trackimp->SetFXSendLevel(track->sfxbus, newlevel);
            break;
        case PATH_FADE_DRYLEVEL:
            trackimp->SetDryLevel(newlevel);
            break;
        case PATH_FADE_PITCHMULT:
            trackimp->SetPitchMult(newlevel);
            break;
        case PATH_FADE_STRETCHMULT:
            trackimp->SetStretchMult(newlevel);
            break;
        case PATH_FADE_CHANNELVOL:
            trackimp->SetChannelsVolume(fadestats.fadebus, newlevel, -1, -1, -1);
            break;
        case PATH_FADE_PANANGLE:
            trackimp->SetChannelsPosition(fadestats.fadebus, newlevel, -1, -1, -1);
            break;
        case PATH_FADE_PANDISTANCE:
            trackimp->SetChannelsPosition(fadestats.fadebus, -1, newlevel, -1, -1);
            break;
        case PATH_FADE_PANSIZE:
            trackimp->SetChannelsPosition(fadestats.fadebus, -1, -1, newlevel, -1);
            break;
        case PATH_FADE_PANTWIST:
            trackimp->SetChannelsPosition(fadestats.fadebus, -1, -1, -1, newlevel);
            break;
        default:
            break;
    }
}

/**
  \brief Marks the fade slot unused.
*/
// 0x8374FA68
void PATHFADESTATS::Reset()
{
    fadebus = -1;
    fadewhat = PATH_FADE_INVALID;
    fadefrom = -1;
    fadeto = -1;
    fadenum = -1;
    fadestart = 0;
}

/**
  \brief Finds the fade slot of a track for one property and channel set.
  \param track     The track.
  \param fadewhat  Property.
  \param fadebus   Channel set, -1 for the properties without one.
  \return          The slot of that fade, else the first unused slot, else NULL.
*/
// 0x8374FA90
PATHFADESTATS *PATHI_getfadestats(PATHTRACK *track, PATHFADEWHAT fadewhat, short fadebus)
{
    PATHFADESTATS *freefade = NULL;

    for (int fadeindex = 0; fadeindex < kPathMaxFades; ++fadeindex)
    {
        if (track->fades[fadeindex].fadewhat == fadewhat && track->fades[fadeindex].fadebus == fadebus)
            return &track->fades[fadeindex];
        if (track->fades[fadeindex].fadewhat == PATH_FADE_INVALID && freefade == NULL)
            freefade = &track->fades[fadeindex];
    }

    return freefade;
}
