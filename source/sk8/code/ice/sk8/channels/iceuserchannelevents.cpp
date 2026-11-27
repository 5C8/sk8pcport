// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelEvents: the ICE channel of event tags (scene-specific event sequencer tags named per interval) and
/// the scene -> event tag table the editor steps through.

#include "iceuserchannelevents.h"

#include "iceuserchanneloverlays.h"
#include "eventsys/runtime/eventsequencer.h"
#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/icemath.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"

#include <stdio.h>
#include <string.h>

/// Every event tag a scene can fire: { scene hash, event tag hash }, grouped by scene.
tICEEventTagMap gEventTagMap[958] = {
#include "iceusereventlist.hxx"
};

/// Number of rows in gEventTagMap (a signed count: the loops compare signed).
enum { kNumEventTags = sizeof(gEventTagMap) / sizeof(gEventTagMap[0]) };

/**
  \brief Creates the event tag channel handler (hidden) with no tag seen yet, its info list line format and its
         editor info list.
*/
// 0x82A71D88
ICEUserChannelEvents::ICEUserChannelEvents()
: mOldTagInterval(0xFFFF),
  mOldTag(0),
  mTypeID(eICE_CHANNEL_TAG),
  mFormat("Tag  %s"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("Event"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A71EA0
ICEUserChannelEvents::~ICEUserChannelEvents()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Nothing to set up.
*/
// 0x82A6B178
void ICEUserChannelEvents::Init()
{
}

/**
  \brief Scene time jumps need no handling.
  \param startTime  New scene time.
*/
// 0x82A6B180
void ICEUserChannelEvents::OnSceneSetTime(float startTime)
{
}

/**
  \brief A new take starts from no interval.
*/
// 0x82A6B188
void ICEUserChannelEvents::OnTakeChange()
{
    mOldTagInterval = 0xFFFF;
}

/**
  \brief Nothing to release.
*/
// 0x82A6B198
void ICEUserChannelEvents::OnRelease()
{
}

/**
  \brief Nothing to do at take start.
*/
// 0x82A6B1A0
void ICEUserChannelEvents::OnTakeStart()
{
}

/**
  \brief Start of a frame: remembers the event tag of the last interval reached. At the take's start (parameter not
         past 0) the remembered interval and tag are cleared; then every interval from the remembered one up to
         the current one is walked and the last tag kept.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A71F08
void ICEUserChannelEvents::UpdateFrameBegin(ICETake *t, float dT)
{
    if (t != NULL)
    {
        if (t->GetParameter() <= 0.0f)
        {
            mOldTagInterval = 0xFFFF;
            mOldTag = 0;
        }

        unsigned short currentInterval = t->GetCurrentInterval(eICE_CHANNEL_TAG);
        if (currentInterval != 0xFFFF)
        {
            if (mOldTagInterval == 0xFFFF)
                mOldTagInterval = currentInterval;

            for (unsigned short interval = mOldTagInterval; interval <= currentInterval; ++interval)
                mOldTag = t->GetValueInt(eICE_INTERVAL_EVENT_TAG, interval);

            mOldTagInterval = currentInterval;
        }
    }
}

/**
  \brief End of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6B1A8
void ICEUserChannelEvents::UpdateFrameEnd(ICETake *t, float dT)
{
}

/**
  \brief Timeline fill colour of an interval: orange when it has an event tag.
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             OrangeBright or OrangeDark, NULL for no take, no interval or no tag.
*/
// 0x82A6B1B0
const ICE::Vector4 *ICEUserChannelEvents::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_EVENT_TAG, interval) == 0)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval's event tag to the scene's next or previous one.
  \param sceneHash     Hash of the scene; 0 for none.
  \param elementIndex  Element being edited.
  \param currentValue  Current event tag hash.
  \param inc           Step (+1 / -1).
  \return              The new event tag hash, 0 without a scene.
*/
// 0x82A71FD0
unsigned int ICEUserChannelEvents::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    if (sceneHash == 0)
        return 0;
    return GetRelativeEventTag(sceneHash, currentValue, inc);
}

/**
  \brief Display label of an interval value: the event tag's name.
  \param sceneHash      Hash of the scene; 0 matches any scene.
  \param elementIndex   Element shown.
  \param intervalValue  Event tag hash.
  \return               The tag's name (see GetNameOfEventTag).
*/
// 0x82A71FF8
const char *ICEUserChannelEvents::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return GetNameOfEventTag(sceneHash, intervalValue);
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6B270
void ICEUserChannelEvents::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the name of the take's current event tag.
  \param t  The take.
*/
// 0x82A6B290
void ICEUserChannelEvents::RenderUI(ICETake *t)
{
    mInfoList->Clear();
    unsigned int tag = t->GetValueInt(eICE_INTERVAL_EVENT_TAG);
    const char *label = GetLabel(0, eICE_INTERVAL_EVENT_TAG, tag);
    mInfoList->AddFormattedItem(mFormat, label);
    mInfoList->Render();
}

/**
  \brief Fires an event tag: does nothing in this build.
  \param tag  Event tag hash.
*/
// 0x82A6B328
void ICEUserChannelEvents::FireEventTag(unsigned int tag)
{
}

/**
  \brief Number of event tags a scene has in gEventTagMap.
  \param scene_hash  Hash of the scene.
  \return            The count.
*/
// 0x82A6B330
int ICEUserChannelEvents::GetEventTagCount(unsigned int scene_hash)
{
    int count = 0;
    for (int i = 0; i < kNumEventTags; ++i)
    {
        if (scene_hash == gEventTagMap[i].Key)
            ++count;
    }
    return count;
}

/**
  \brief Index of an event tag among its scene's tags.
  \param scene_hash  Hash of the scene.
  \param tag_hash    Event tag hash.
  \return            The index, or the scene's tag count when the scene has no such tag.
*/
// 0x82A6B388
int ICEUserChannelEvents::GetEventTagIndex(unsigned int scene_hash, unsigned int tag_hash)
{
    int index = 0;
    for (int i = 0; i < kNumEventTags; ++i)
    {
        if (scene_hash == gEventTagMap[i].Key)
        {
            if (tag_hash == gEventTagMap[i].Hash)
                break;
            ++index;
        }
    }
    return index;
}

/**
  \brief Name of a scene's event tag by index.
  \param scene_hash  Hash of the scene.
  \param index       Index among the scene's tags.
  \return            The event sequencer's name of the tag; its hash as "%#08x" text when the dictionary does not
                     know it; "<NONE>" when the scene has no tag of that index.
*/
// 0x82A6B400
const char *ICEUserChannelEvents::GetNameOfEventTagIndex(unsigned int scene_hash, int index)
{
    static char hash_string[16];

    int sceneIndex = 0;
    for (int i = 0; i < kNumEventTags; ++i)
    {
        if (scene_hash == gEventTagMap[i].Key)
        {
            if (index == sceneIndex)
            {
                unsigned int tag_hash = gEventTagMap[i].Hash;
                const char *name = EventSequencer::DictionaryLookup(EventSys::Hash32(tag_hash));
                if (strcmp("<unknown>", name) == 0)
                {
                    sprintf(hash_string, "%#08x", tag_hash);
                    return hash_string;
                }
                return name;
            }
            ++sceneIndex;
        }
    }
    return "<NONE>";
}

/**
  \brief Name of an event tag.
  \param scene_hash  Hash of the scene the tag must belong to; 0 for any scene.
  \param tag_hash    Event tag hash.
  \return            The event sequencer's name of the tag; its hash as "%#08x" text when the dictionary does not
                     know it; "<NONE>" when the tag is not in gEventTagMap (for that scene).
*/
// 0x82A6B528
const char *ICEUserChannelEvents::GetNameOfEventTag(unsigned int scene_hash, unsigned int tag_hash)
{
    static char hash_string[16];

    for (int i = 0; i < kNumEventTags; ++i)
    {
        if ((scene_hash == 0 || scene_hash == gEventTagMap[i].Key) && tag_hash == gEventTagMap[i].Hash)
        {
            const char *name = EventSequencer::DictionaryLookup(EventSys::Hash32(tag_hash));
            if (strcmp("<unknown>", name) == 0)
            {
                sprintf(hash_string, "%#08x", tag_hash);
                return hash_string;
            }
            return name;
        }
    }
    return "<NONE>";
}

/**
  \brief Steps from an event tag to the scene's next or previous one, wrapping through "no tag" (the index one past
         the last tag).
  \param scene_hash  Hash of the scene.
  \param tag_hash    Current event tag hash.
  \param inc         Step (+1 / -1).
  \return            Hash of the new tag's name (of "<NONE>" for the no-tag index).
*/
// 0x82A6B640
unsigned int ICEUserChannelEvents::GetRelativeEventTag(unsigned int scene_hash, unsigned int tag_hash, int inc)
{
    int index = GetEventTagIndex(scene_hash, tag_hash);
    int newIndex = ICE::SignedMod(index + inc, GetEventTagCount(scene_hash) + 1);
    return EventSys::Hash32(GetNameOfEventTagIndex(scene_hash, newIndex)).Value;
}
