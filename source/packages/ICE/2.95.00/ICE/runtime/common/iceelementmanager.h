// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE element manager: the registry of element descriptions and the editor's per-element value and
/// copy-mask table.

#ifndef ICE_RUNTIME_COMMON_ICEELEMENTMANAGER_H
#define ICE_RUNTIME_COMMON_ICEELEMENTMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/icelist.h"
#include "ICE/runtime/common/iceelement.h"

class ICETake;

/// One entry of the editor's element table: element ID, the element's value at the current key
/// (ICEElementManager::UpdateValues) and whether key copies include the element (copy mask).
class ICEElementValue
{
    int mID;
    float mValue;
    bool mMask;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEElementValue");
    }

    static void operator delete[](void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    ICEElementValue()
    : mID(0xFFFF),
          mValue(0.0f),
          mMask(true)
    {
    }

    ICEElementValue(int id, float value, bool mask);

    ~ICEElementValue()
    {
    }

    int GetID()
    {
        return mID;
    }

    float GetValue()
    {
        return mValue;
    }

    bool GetMask()
    {
        return mMask;
    }

    void SetID(int id)
    {
        mID = id;
    }

    void SetValue(float value)
    {
        mValue = value;
    }

    void SetMask(bool mask)
    {
        mMask = mask;
    }
};

/// Registry of the ICE element descriptions (ICEElementDesc, indexed by ICEElement ID) with the
/// number of key and interval elements, and the editor's element value / copy-mask table.
class ICEElementManager
{
    int mNumElements;
    int mNumIntervalElements;
    int mNumKeyElements;
    ICEElementDesc *mElementDescs[eICE_NUM_ELEMENTS];
    ICEElementValue *mElementValues;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEElementManager();

    virtual ~ICEElementManager();

    void Init();

    void RegisterElementDesc(int elementID, ICEElementDesc *elementDesc);

    ICEElementDesc *GetElementDescByIndex(int index);

    ICEElementDesc *GetElementDescByID(int id);

    int AddDataSize(unsigned int size);

    int GetActualSize(int numKeys);

    int GetNumElements()
    {
        return mNumElements;
    }

    int GetElementIndexByDisplayName(int channel, const char *displayName);

    void UpdateValues(int elementType, int channelID, int currentKeyIndex, ICETake *take);

    void ResetCopyMask();

    bool IsCopyMaskSet(int elementID);

    void SetCopyMask(int elementID, bool isSet);

    void ToggleCopyMask(int elementID);

    ICEElementValue *GetElementValueByID(int elementID);
};

#endif // ICE_RUNTIME_COMMON_ICEELEMENTMANAGER_H
