// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE channel manager: event forwarding to the registered channel handlers and the editor's current channel.

#include "icechannelmanager.h"

#include "icedata.h"
#include "ICE/runtime/common/interfaces/iicechannelhandler.h"
#include "ICE/runtime/common/ui/widgets/icewidgetmenu.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"

/**
  \brief Creates an empty channel manager.
*/
// 0x8393D3D8
ICEChannelManager::ICEChannelManager()
: mCurrentChannel(NULL),
  mNumChannels(0)
{
}

/**
  \brief Deletes all registered channel handlers (the manager owns them).
*/
// 0x8393D408
ICEChannelManager::~ICEChannelManager()
{
    while (!mChannels.IsEmpty())
        delete mChannels.RemoveHead();
}

/**
  \brief Adds a channel handler to the end of the channel list; the manager takes ownership.
  \param c  The channel handler; NULL is ignored.
*/
// 0x83939610
void ICEChannelManager::RegisterChannel(ICEChannelHandler *c)
{
    if (c != NULL)
    {
        mChannels.AddTail(c);
        mNumChannels++;
    }
}

/**
  \brief Initializes every channel handler and makes the first channel the current one.
*/
// 0x83939648
void ICEChannelManager::Init()
{
    for (ICEChannelHandler *channel = mChannels.GetHead(); channel != mChannels.EndOfList(); channel = channel->GetNext())
        channel->Init();

    mCurrentChannel = mChannels.GetHead();
}

/**
  \brief Tells every channel handler that a take is being set up.
*/
// 0x839396D0
void ICEChannelManager::OnTakeSetup()
{
    for (ICEChannelHandler *channel = mChannels.GetHead(); channel != mChannels.EndOfList(); channel = channel->GetNext())
        channel->OnTakeSetup();
}

/**
  \brief Tells every channel handler that a take starts.
*/
// 0x83939758
void ICEChannelManager::OnTakeStart()
{
    for (ICEChannelHandler *channel = mChannels.GetHead(); channel != mChannels.EndOfList(); channel = channel->GetNext())
        channel->OnTakeStart();
}

/**
  \brief Tells every channel handler that the current take changed.
*/
// 0x839397E0
void ICEChannelManager::OnTakeChange()
{
    for (ICEChannelHandler *channel = mChannels.GetHead(); channel != mChannels.EndOfList(); channel = channel->GetNext())
        channel->OnTakeChange();
}

/**
  \brief Tells every channel handler that the scene time was set.
  \param time  The new scene time.
*/
// 0x83939868
void ICEChannelManager::OnSceneSetTime(float time)
{
    for (ICEChannelHandler *channel = mChannels.GetHead(); channel != mChannels.EndOfList(); channel = channel->GetNext())
        channel->OnSceneSetTime(time);
}

/**
  \brief Tells every channel handler that the scene is released.
*/
// 0x83939900
void ICEChannelManager::OnRelease()
{
    for (ICEChannelHandler *channel = mChannels.GetHead(); channel != mChannels.EndOfList(); channel = channel->GetNext())
        channel->OnRelease();
}

/**
  \brief Runs every channel handler's start-of-frame update for a take.
  \param t   The take being played; nothing is done without one.
  \param dt  Frame time in seconds.
*/
// 0x83939988
void ICEChannelManager::UpdateFrameBegin(ICETake *t, float dt)
{
    if (t != NULL)
    {
        for (ICEChannelHandler *channel = mChannels.GetHead(); channel != mChannels.EndOfList(); channel = channel->GetNext())
            channel->UpdateFrameBegin(t, dt);
    }
}

/**
  \brief Runs every channel handler's end-of-frame update for a take.
  \param t   The take being played; nothing is done without one.
  \param dt  Frame time in seconds.
*/
// 0x83939A18
void ICEChannelManager::UpdateFrameEnd(ICETake *t, float dt)
{
    if (t != NULL)
    {
        for (ICEChannelHandler *channel = mChannels.GetHead(); channel != mChannels.EndOfList(); channel = channel->GetNext())
            channel->UpdateFrameEnd(t, dt);
    }
}

/**
  \brief Makes the next visible channel the current one (wrapping from the last channel to the first).
*/
// 0x83939AA8
void ICEChannelManager::FlipChannelDown()
{
    mCurrentChannel = mChannels.GetNextCircular(mCurrentChannel);
    while (mCurrentChannel != NULL && !mCurrentChannel->IsVisible())
        mCurrentChannel = mChannels.GetNextCircular(mCurrentChannel);
}

/**
  \brief Makes the previous visible channel the current one (wrapping from the first channel to the last).
*/
// 0x83939B80
void ICEChannelManager::FlipChannelUp()
{
    mCurrentChannel = mChannels.GetPrevCircular(mCurrentChannel);
    while (mCurrentChannel != NULL && !mCurrentChannel->IsVisible())
        mCurrentChannel = mChannels.GetPrevCircular(mCurrentChannel);
}

/**
  \brief Gets the type ID of the current channel.
  \return  The current channel's type ID (an ICEChannels value), 0 when there is no current channel.
*/
// 0x839359B0
int ICEChannelManager::GetCurrentChannelID()
{
    int id = 0;
    if (mCurrentChannel != NULL)
        id = mCurrentChannel->GetTypeID();
    return id;
}

/**
  \brief Makes the channel with a type ID the current one.
  \param id  Type ID of the channel (an ICEChannels value); the current channel is kept when none matches.
*/
// 0x83939C58
void ICEChannelManager::SetCurrentChannel(int id)
{
    for (ICEChannelHandler *channel = mChannels.GetHead(); channel != mChannels.EndOfList(); channel = channel->GetNext())
    {
        if (channel->GetTypeID() == id)
        {
            mCurrentChannel = channel;
            return;
        }
    }
}

/**
  \brief Gets the timeline fill colour of an interval for a channel.
  \param id           Type ID of the channel.
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             The colour, NULL when no channel has that type ID.
*/
// 0x83939CD8
const ICE::Vector4 *ICEChannelManager::GetFillColorByID(int id, ICETake *t, unsigned short interval, bool highlighted)
{
    for (ICEChannelHandler *channel = mChannels.GetHead(); channel != mChannels.EndOfList(); channel = channel->GetNext())
    {
        // The binary asks the current channel for the colour, not the channel that matched the ID.
        if (channel->GetTypeID() == id)
            return mCurrentChannel->GetFillColor(t, interval, highlighted);
    }

    return NULL;
}

/**
  \brief Steps an interval value of the current channel.
  \param sceneHash     Hash of the scene.
  \param elementIndex  Element being edited.
  \param currentValue  Current value.
  \param inc           Step direction.
  \return              The new value.
*/
// 0x839359E0
unsigned int ICEChannelManager::GetCurrentRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return mCurrentChannel->GetRelativeValue(sceneHash, elementIndex, currentValue, inc);
}

/**
  \brief Gets the display label of an interval value of the current channel.
  \param sceneHash      Hash of the scene.
  \param elementIndex   Element being shown.
  \param intervalValue  Value of the interval.
  \return               The label.
*/
// 0x839359F8
const char *ICEChannelManager::GetCurrentLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return mCurrentChannel->GetLabel(sceneHash, elementIndex, intervalValue);
}

/**
  \brief Gets the display label of an interval value from the channel at a position in the channel list.
  \param elementIndex   Position of the channel in the list; also passed on as the element index.
  \param sceneHash      Hash of the scene.
  \param intervalValue  Value of the interval.
  \return               The label, NULL when the list is shorter.
*/
// 0x83939D90
const char *ICEChannelManager::GetLabelByIndex(int elementIndex, unsigned int sceneHash, unsigned int intervalValue)
{
    ICEChannelHandler *channel = mChannels.GetNode(elementIndex);
    if (channel != mChannels.EndOfList())
        return channel->GetLabel(sceneHash, elementIndex, intervalValue);
    return NULL;
}

/**
  \brief Shows the channels that have keys in a take and hides the others.
  \param data  Data of the take; NULL hides every channel.
*/
// 0x83939E08
void ICEChannelManager::InitVisibility(ICETakeData *data)
{
    for (ICEChannelHandler *channel = mChannels.GetHead(); channel != mChannels.EndOfList(); channel = channel->GetNext())
        channel->SetVisible(data != NULL && data->GetNumKeys(channel->GetTypeID()) != 0);
}

/**
  \brief Fills the channel visibility menu: one line per selectable channel with its label and "Yes"/"No".
  \param menu  The menu to fill.
*/
// 0x83939EB0
void ICEChannelManager::PopulateMenu(ICEWidgetMenu *menu)
{
    menu->ClearMenuContent();

    int line = 0;
    for (ICEChannelHandler *channel = mChannels.GetHead(); channel != mChannels.EndOfList(); channel = channel->GetNext())
    {
        if (channel->IsSelectable())
        {
            menu->SetValueAt(line, 0, channel->GetIconLabel());
            if (channel->IsVisible())
                menu->SetValueAt(line, 1, "Yes");
            else
                menu->SetValueAt(line, 1, "No");
            line++;
        }
    }
}

/**
  \brief Shows or hides a channel picked from the visibility menu.
  \param index  Line of the menu: the position of the channel among the selectable channels.
*/
// 0x83939FB0
void ICEChannelManager::ToggleVisibilityByIndex(int index)
{
    int line = 0;
    for (ICEChannelHandler *channel = mChannels.GetHead(); channel != mChannels.EndOfList(); channel = channel->GetNext())
    {
        if (channel->IsSelectable())
        {
            if (index == line)
                channel->SetVisible(!channel->IsVisible());
            line++;
        }
    }
}

/**
  \brief Puts the current channel's icon and label on a timeline bar.
  \param timebar  The timeline bar; NULL is ignored.
*/
// 0x83935A10
void ICEChannelManager::SetCurrentIcon(ICEWidgetTimeBar *timebar)
{
    if (timebar != NULL)
        mCurrentChannel->SetIcon(timebar);
}

/**
  \brief Draws the current channel's editor info list.
  \param t  The take being edited.
*/
// 0x83935A30
void ICEChannelManager::RenderCurrentUI(ICETake *t)
{
    mCurrentChannel->RenderUI(t);
}
