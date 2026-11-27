// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE element manager: registration of the element descriptions, the size of their edit data, and the
/// editor's element value and copy-mask table.

#include "iceelementmanager.h"

#include "icedata.h"
#include "icemath.h"
#include "ICE/runtime/user/plugins/iceuserelements.h"

/**
  \brief Registers the elements (ICE::RegisterElements calls RegisterElementDesc for each one) and builds
         the editor's value table: one entry per element, with the element's ID and the copy mask set.
*/
// 0x839361A8
ICEElementManager::ICEElementManager()
    : mNumElements(0),
      mNumIntervalElements(0),
      mNumKeyElements(0)
{
    ICE::RegisterElements();

    mElementValues = new ICEElementValue[mNumElements];
    for (int i = 0; i < mNumElements; i++)
        mElementValues[i].SetID(i);
}

/**
  \brief Frees the registered element descriptions. The value table is not freed.
*/
// 0x8393D708
ICEElementManager::~ICEElementManager()
{
    for (int i = 0; i < mNumElements; i++)
        delete mElementDescs[i];

    mNumElements = 0;
    mNumIntervalElements = 0;
    mNumKeyElements = 0;
}

/**
  \brief Registers an element description and counts it as a key or an interval element.
  \param elementID    ID of the element (ICEElement).
  \param elementDesc  Its description; NULL is ignored.
*/
// 0x83936310
void ICEElementManager::RegisterElementDesc(int elementID, ICEElementDesc *elementDesc)
{
    if (elementDesc != NULL)
    {
        mElementDescs[elementID] = elementDesc;
        mNumElements++;
        if (elementDesc->GetElementType() == eICE_KEY)
            mNumKeyElements++;
        else
            mNumIntervalElements++;
    }
}

/**
  \brief Returns the description of the index-th element.
*/
// 0x83936360
ICEElementDesc *ICEElementManager::GetElementDescByIndex(int index)
{
    return mElementDescs[index];
}

/**
  \brief Finds an element of a channel by its display name.
  \param channel      Channel of the element (ICEChannels).
  \param displayName  Display name of the element.
  \return             Index of the element, -1 if the channel has no element of that name.
*/
// 0x83936370
int ICEElementManager::GetElementIndexByDisplayName(int channel, const char *displayName)
{
    for (int i = 0; i < mNumElements; i++)
    {
        if ((mElementDescs[i]->GetChannelNumber() == channel) && (ICE::StrCmp(mElementDescs[i]->GetDisplayName(), displayName) == 0))
            return i;
    }

    return -1;
}

/**
  \brief Returns the description of an element.
  \param id  ID of the element (ICEElement).
*/
// 0x839363E8
ICEElementDesc *ICEElementManager::GetElementDescByID(int id)
{
    return mElementDescs[id];
}

/**
  \brief Adds the size of the element data of an edit buffer: for every element, its packed values for
         ICE_MAX_EDIT_KEYS keys (key elements) or ICE_MAX_EDIT_INTERVALS intervals (interval elements),
         each element's data starting on a 4-byte boundary.
  \param size  Size of the rest of the edit buffer, in bytes.
  \return      The size with the element data added.
*/
// 0x839363F8
int ICEElementManager::AddDataSize(unsigned int size)
{
    for (int i = 0; i < mNumElements; i++)
    {
        ICEElementDesc *elementDesc = mElementDescs[i];
        int numValues = (elementDesc->GetElementType() == eICE_KEY) ? ICE_MAX_EDIT_KEYS : ICE_MAX_EDIT_INTERVALS;
        size = (size + ((numValues * elementDesc->GetDataBits() + 7) >> 3) + 3) & ~3;
    }

    return size;
}

/**
  \brief Unused: always 0.
*/
// 0x83936450
int ICEElementManager::GetActualSize(int numKeys)
{
    return 0;
}

/**
  \brief Finds the value table entry of an element.
  \param elementID  ID of the element (ICEElement).
  \return           The entry, NULL if there is none.
*/
// 0x83936458
ICEElementValue *ICEElementManager::GetElementValueByID(int elementID)
{
    for (int i = 0; i < mNumElements; i++)
    {
        if (mElementValues[i].GetID() == elementID)
            return &mElementValues[i];
    }

    return NULL;
}

/**
  \brief Updates the value table entries of a channel's key or interval elements with their values at a
         key of a take.
  \param elementType      eICE_KEY or eICE_INTERVAL.
  \param channelID        Channel of the elements (ICEChannels).
  \param currentKeyIndex  Key (or interval) to read the values at.
  \param take             The take.
*/
// 0x8393D778
void ICEElementManager::UpdateValues(int elementType, int channelID, int currentKeyIndex, ICETake *take)
{
    for (int i = 0; i < mNumElements; i++)
    {
        if ((mElementDescs[i]->GetElementType() == elementType) && (mElementDescs[i]->GetChannelNumber() == channelID))
            mElementValues[i].SetValue(take->GetValueFloat(i, currentKeyIndex));
    }
}

/**
  \brief Sets the copy mask of every element.
*/
// 0x839364A8
void ICEElementManager::ResetCopyMask()
{
    for (int i = 0; i < mNumElements; i++)
        mElementValues[i].SetMask(true);
}

/**
  \brief Tells whether key copies include an element.
  \param elementID  ID of the element (ICEElement).
  \return           Its copy mask; false for an unknown element.
*/
// 0x839364E8
bool ICEElementManager::IsCopyMaskSet(int elementID)
{
    for (int i = 0; i < mNumElements; i++)
    {
        if (mElementValues[i].GetID() == elementID)
            return mElementValues[i].GetMask();
    }

    return false;
}

/**
  \brief Sets or clears the copy mask of an element.
  \param elementID  ID of the element (ICEElement).
  \param isSet      New copy mask.
*/
// 0x83936540
void ICEElementManager::SetCopyMask(int elementID, bool isSet)
{
    for (int i = 0; i < mNumElements; i++)
    {
        if (mElementValues[i].GetID() == elementID)
            mElementValues[i].SetMask(isSet);
    }
}

/**
  \brief Toggles the copy mask of an element.
  \param elementID  ID of the element (ICEElement).
*/
// 0x83936588
void ICEElementManager::ToggleCopyMask(int elementID)
{
    for (int i = 0; i < mNumElements; i++)
    {
        if (mElementValues[i].GetID() == elementID)
            mElementValues[i].SetMask(!mElementValues[i].GetMask());
    }
}
