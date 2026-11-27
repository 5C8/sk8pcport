// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE take data: packed interval parameters, per-channel interval state, takes, take data and take groups.

#ifndef ICE_RUNTIME_COMMON_ICEDATA_H
#define ICE_RUNTIME_COMMON_ICEDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iceelement.h"
#include "iceelementmanager.h"
#include "icemanager.h"
#include "icemath.h"
#include "icepoint.h"

#include <stdio.h>

class ICEGroup;

/// Largest packed ICEParameter value: the packed form of the parameter 1.0.
enum
{
    ICE_PARAMETER_MAX = 0xFFFF
};

/// Sentinels and limits of the take data (the names of the Burnout ICE's ICEData.hpp, the values this binary uses).
enum
{
    ICE_INVALID_INTERVAL = 0xFFFF,                  // a channel with no current interval
    ICE_INVALID_ELEMENT = 0xFFFF,                   // no cubic/linear switch or tangent scale element
    ICE_MAX_EDIT_KEYS = 200,                        // keys per channel an edit buffer has room for
    ICE_MAX_EDIT_INTERVALS = ICE_MAX_EDIT_KEYS - 1,
    ICE_MAX_UNDO_SIZE = 100 * 1024                  // bytes of take data copies the undo list keeps
};

/// A parameter (position along a take, 0..1) packed into 16 bits as a fraction of ICE_PARAMETER_MAX;
/// used for the interval boundaries of a channel.
class ICEParameter
{
    unsigned short packed;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEParameter(float param)
    {
        SetValue(param);
    }

    float GetValue()
    {
        return ICE::IntToFloat(packed) / ICE::IntToFloat(ICE_PARAMETER_MAX);
    }

    void SetValue(float param)
    {
        packed = ICE::RoundFloatToInt(ICE::Clamp(param, 0.0f, 1.0f) * ICE::IntToFloat(ICE_PARAMETER_MAX));
    }

    unsigned short *GetPackedPtr()
    {
        return &packed;
    }

    bool operator<(const ICEParameter &rhs) const;

    bool operator>(const ICEParameter &) const;

    bool operator>=(const ICEParameter &rhs) const
    {
        return packed >= rhs.packed;
    }

    bool operator<=(const ICEParameter &rhs) const;

    bool operator==(const ICEParameter &rhs) const
    {
        return packed == rhs.packed;
    }

    bool operator!=(const ICEParameter &) const;

    ICEParameter &operator=(const ICEParameter &rhs)
    {
        packed = rhs.packed;
        return *this;
    }
};

/// One channel of a take (main, lens, focus, shake, audio, ...): its key and interval counts, the
/// interval being played, and pointers into the take data for the key index and the end parameter
/// of each interval.
class ICEChannel
{
    unsigned short nKeys;
    unsigned short nIntervals;
    unsigned short nCurrentInterval;
    unsigned short *pKeyIndices;
    ICEParameter *pParameters;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEChannel()
    {
        Init();
    }

    ~ICEChannel()
    {
    }

    void Init();

    unsigned short GetNumKeys() const
    {
        return nKeys;
    }

    void SetNumKeys(unsigned short num_keys)
    {
        nKeys = num_keys;
    }

    unsigned short GetNumIntervals() const
    {
        return nIntervals;
    }

    void SetNumIntervals(unsigned short num_intervals)
    {
        nIntervals = num_intervals;
    }

    unsigned short GetCurrentInterval() const
    {
        return nCurrentInterval;
    }

    void SetCurrentInterval(unsigned short);

    unsigned short GetKeyIndex(unsigned short interval) const;

    void SetIntervalKey(unsigned short interval, unsigned short key);

    float GetIntervalParameter(unsigned short interval) const;

    void SetIntervalParameter(unsigned short interval, float param);

    bool IsHardCut(int which_end) const
    {
        return IsHardCut(nCurrentInterval, which_end);
    }

    bool IsHardCut(unsigned short interval, int which_end) const;

    float GetIntervalSize() const;

    float GetIntervalSize(unsigned short interval) const;

    void GetIntervalBracket(float *f0, float *f1) const
    {
        GetIntervalBracket(nCurrentInterval, f0, f1);
    }

    void GetIntervalBracket(unsigned short interval, float *f0, float *f1) const;

    float GetIntervalEnd(unsigned short) const;

    float GetIntervalEnd() const;

    float GetIntervalStart(unsigned short interval) const
    {
        return GetIntervalParameter(interval);
    }

    float GetIntervalStart() const
    {
        return GetIntervalStart(nCurrentInterval);
    }

    bool HasData() const
    {
        return 0 < GetNumIntervals();
    }

    bool SetParameter(float param, float *start, float *end);

    void EnforceSpacing(unsigned short interval, float spacing);

    void SetKeyData(unsigned short *key_indices)
    {
        pKeyIndices = key_indices;
    }

    unsigned short *GetKeyData() const
    {
        return pKeyIndices;
    }

    void SetParameterData(ICEParameter *parameters)
    {
        pParameters = parameters;
    }

    ICEParameter *GetParameterData() const
    {
        return pParameters;
    }
};

/// Number of intervals and keys one channel has in a take.
struct ICEElementCount
{
    unsigned short nIntervals;
    unsigned short nKeys;
};

/// Header of the data of one take (one recorded camera sequence): the group it belongs to, its
/// length, whether it is an allocated (editable) copy, and the key and interval count of every
/// channel. The variable-size key and interval data follow the header in memory.
class ICETakeData : public ICETNode<ICETakeData>
{
    ICEGroup *Group;
    float Length;
    unsigned int Allocated;
    ICEElementCount ElementCounts[eICE_NUM_CHANNELS];

public:
    static void *operator new(unsigned int, void *);

    // The size the compiler passes is only the header's: a take is allocated with room for the
    // largest variable data behind it.
    static void *operator new(unsigned int wrong_size)
    {
        return Sk8::UserICEAlloc(ComputeDataSize(), "ICETakeData");
    }

    static void operator delete(void *, void *);

    static void operator delete(void *ptr, unsigned int)
    {
        Sk8::UserICEFree(ptr);
    }

    ICETakeData(ICEGroup *group)
    {
        Init();
        SetGroup(group);
    }

    ICETakeData()
    {
        Init();
    }

    ~ICETakeData()
    {
    }

    ICETakeData &operator=(const ICETakeData &rhs);

    bool operator==(const ICETakeData &rhs);

    ICETakeData *Copy();

    void SaveData(_iobuf *file, int take_number);

    static unsigned int ComputeDataSize();

    unsigned int ComputeActualSize() const;

    ICEGroup *GetGroup() const
    {
        return Group;
    }

    void SetGroup(ICEGroup *group)
    {
        Group = group;
    }

    bool IsAllocated() const
    {
        return 0 != Allocated;
    }

    void ResetAllocated();

    const ICEElementCount *GetElementCounts() const;

    unsigned short GetNumKeys(int channel) const
    {
        return ElementCounts[channel].nKeys;
    }

    unsigned short GetNumIntervals(int channel) const
    {
        return ElementCounts[channel].nIntervals;
    }

    unsigned int GetVariableDataSize() const
    {
        return ComputeActualSize() - sizeof(*this);
    }

    unsigned char *GetVariableData() const
    {
        return (unsigned char *)(this + 1);
    }

    void SetNumKeys(int channel, int num)
    {
        ElementCounts[channel].nKeys = num;
    }

    void SetNumIntervals(int channel, int num)
    {
        ElementCounts[channel].nIntervals = num;
    }

    void PlatEndianSwap();

    float GetLength() const
    {
        return Length;
    }

    void SetLength(float length)
    {
        Length = length;
    }

private:
    void Init();
};

/// A take being played or edited: its take data (and the data of the current sub-take), the
/// current parameter, the value of every element, the interval state of every channel, a cubic
/// curve per key element, pointers to each element's data, and an undo list of take data copies.
class ICETake
{
    ICETakeData *pTakeData;
    float fParameter;
    float fSubParameter;
    ICETakeData *pSubTakeData;
    ICEValue Values[eICE_NUM_ELEMENTS];
    ICEChannel Channels[eICE_NUM_CHANNELS];
    ICE::Cubic1D Cubics[eICE_NUM_KEY_ELEMENTS];
    unsigned char *ElementData[eICE_NUM_ELEMENTS];
    ICETList<ICETakeData> UndoList;
    unsigned int UndoSize;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICETake");
    }

    static void operator delete(void *, void *);

    static void operator delete(void *ptr, unsigned int)
    {
        Sk8::UserICEFree(ptr);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICETake();

    ~ICETake();

    void NewEditBuffer();

    void FreeEditBuffer();

    bool IsAllocated() const
    {
        return (0 != pTakeData) && pTakeData->IsAllocated();
    }

    ICETakeData *GetData() const
    {
        return pTakeData;
    }

    void SetData(ICETakeData *take_data, float param);

    void SetDataPointers(ICETakeData *take_data, bool sub_take);

    float GetParameter() const
    {
        return fParameter;
    }

private:
    bool SetParameter(int channel_number, float param, bool force_refresh);

public:
    bool SetParameter(float param, bool force_refresh, bool ignore_assembly_channel);

    float GetSubParameter() const
    {
        return fSubParameter;
    }

    void SetSubParameter(float param)
    {
        fSubParameter = ICE::Clamp(param, 0.0f, 1.0f);
    }

    void SetSubTake(int sub_take_number, bool force_reset);

    void SetLength(float length)
    {
        if (0 != pTakeData)
            pTakeData->SetLength(length);
    }

    float GetLength() const
    {
        return (0 == pTakeData) ? 0.0f : pTakeData->GetLength();
    }

    float GetSubTakeLength() const
    {
        return (0 == pSubTakeData) ? 0.0f : pSubTakeData->GetLength();
    }

    ICEValue GetValue(int element_number) const
    {
        return Values[element_number];
    }

    ICEValue GetValue(int element_number, unsigned short index) const;

    void SetValue(int element_number, unsigned short index, ICEValue value);

    float GetValueFloat(int element_number) const;

    float GetValueFloat(int element_number, unsigned short index) const;

    int GetValueInt(int element_number) const;

    int GetValueInt(int element_number, unsigned short index) const;

    bool IsHardCut(int channel_number, unsigned short interval, int which_end) const
    {
        return Channels[channel_number].IsHardCut(interval, which_end);
    }

    bool IsHardCut(int channel_number, int which_end) const
    {
        return Channels[channel_number].IsHardCut(which_end);
    }

    ICEParameter *GetParameterData(int channel_number) const
    {
        return Channels[channel_number].GetParameterData();
    }

    unsigned short *GetKeyData(int channel_number) const
    {
        return Channels[channel_number].GetKeyData();
    }

    unsigned char *GetElementData(int element_number) const
    {
        return ElementData[element_number];
    }

    unsigned short GetNumKeys(int channel_number) const
    {
        return Channels[channel_number].GetNumKeys();
    }

    unsigned short GetNumIntervals(int channel_number) const
    {
        return Channels[channel_number].GetNumIntervals();
    }

    unsigned short GetCurrentInterval(int channel_number) const
    {
        return Channels[channel_number].GetCurrentInterval();
    }

    unsigned short GetIntervalKey(int channel_number, unsigned short interval_number) const
    {
        return Channels[channel_number].GetKeyIndex(interval_number);
    }

    float GetIntervalEnd(int channel_number, unsigned short interval_number) const
    {
        return Channels[channel_number].GetIntervalParameter(interval_number + 1);
    }

    float GetIntervalSize(int, unsigned short) const;

    float GetIntervalStart(int channel_number, unsigned short interval_number) const
    {
        return Channels[channel_number].GetIntervalParameter(interval_number);
    }

    void GetIntervalBracket(int channel_number, unsigned short interval_number, float *f0, float *f1) const
    {
        Channels[channel_number].GetIntervalBracket(interval_number, f0, f1);
    }

    float GetIntervalParameter(int channel_number, unsigned short interval_number, int which_end) const
    {
        return Channels[channel_number].GetIntervalParameter(interval_number + which_end);
    }

    bool PopUndo();

    void PushUndo();

    void DiscardUndo();

    bool DataChanged();

    bool Undo();

    bool Copy(ICETake &buffer, int channel_number, int which_end) const;

    bool Copy(ICETake &buffer, int channel_number) const;

    bool CopyElement(ICETake &buffer, int channel_number, int which_end, int element_number) const;

    bool Paste(const ICETake &buffer, int channel_number, int which_end);

    bool Paste(const ICETake &buffer, int channel_number);

    bool PasteElement(const ICETake &buffer, int channel_number, int which_end, int element_number);

    bool Delete(int in_channel_number);

    bool DeleteLeftSideKey(int in_channel_number);

    bool DeleteAssemblySoftKeys(unsigned short from_key, unsigned short to_key);

    bool Insert(int in_channel_number, bool hard_cut);

    bool Soften(int channel_number, unsigned short at_interval, int which_end);

    bool Harden(int channel_number, unsigned short at_interval, int which_end);

    bool MoveParameter(int channel_number, unsigned short interval, int which_end, float delta_p);

    void SlipParameter(int channel_number, unsigned short interval, int which_end, float delta_p);

    bool ScaleParameter(int channel_number, unsigned short interval, int which_end, float scale, bool enforce_spacing);

    void SetIntervalKey(int, unsigned short, unsigned short);

    void SetIntervalParameter(int, unsigned short, float);

private:
    float GetSlope(int element, int channel, unsigned short interval, int which_key) const;

    bool SetSize(int channel_number, int num_keys, int num_intervals);

    void CopyKeys(int channel_number, unsigned short dest_key, const ICETake &src, unsigned short src_key, int num_keys);

    void CopyKeyElement(int channel_number, unsigned short dest_key, int element_number, const ICETake &src, unsigned short src_key);

    void CopyIntervals(int channel_number, unsigned short dest_interval, const ICETake &src, unsigned short src_interval, int num_intervals);

    bool ChangeSize(int in_channel_number, int new_keys, unsigned short at_key, int new_intervals, unsigned short at_interval, int key_gap, int key_offset);

    // Only an allocated copy of the take data may be edited.
    bool IsEditable() const
    {
        return (0 != pTakeData) && pTakeData->IsAllocated();
    }

    void FlushUndo();
};

/// A group of takes: the takes and assembly takes of one ICE context, identified by a handle.
class ICEGroup : public ICETNode<ICEGroup>
{
    unsigned int Handle;
    int Context;
    int NumTakes;
    ICETList<ICETakeData> TakeList;
    int NumAssemblyTakes;
    ICETList<ICETakeData> AssemblyList;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEGroup");
    }

    static void operator delete(void *, void *);

    static void operator delete(void *ptr, unsigned int)
    {
        Sk8::UserICEFree(ptr);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEGroup()
    : Handle(0),
      Context(0),
      NumTakes(0),
      NumAssemblyTakes(0)
    {
    }

    ~ICEGroup()
    {
    }

    void GetName(char *group_name, bool include_context_name);

    unsigned int GetHandle()
    {
        return Handle;
    }

    int GetContext();

    void SetHandle(unsigned int n)
    {
        Handle = n;
    }

    void SetContext(int context)
    {
        Context = context;
    }

    int GetNumTakes()
    {
        return NumTakes;
    }

    int GetNumAssemblyTakes()
    {
        return NumAssemblyTakes;
    }

    void SaveData(_iobuf *file);

    ICETakeData *GetTake(int n);

    int GetTakeNumber(ICETakeData *take_data);

    void AddTake(ICETake *take);

    void AddTake(ICETakeData *take_data);

    ICETakeData *GetAssembly(int n);

    int GetAssemblyNumber(ICETakeData *assembly_take_data);

    void AddAssembly(ICETakeData *assembly_take_data);

    void SetTakeData(ICETakeData *dest, ICETakeData *src);

    void SetAssemblyData(ICETakeData *dest, ICETakeData *src);

    void FlushTake(ICETakeData *take_data);

    void FlushTakes();

    void FlushAllocatedTakes();

    ICETList<ICETakeData> *GetTakeList();

    void FlushAssembly(ICETakeData *assembly_take_data);

    void FlushAssemblyTakes();

    void FlushAllocatedAssemblyTakes();

    ICETList<ICETakeData> *GetAssemblyList();
};

void InitICEDescriptions();

namespace ICE {

int Precision(float value);

} // namespace ICE

/// Coordinate space a camera position is given in: relative to the player, the world, a mix of
/// both, or the scene.
enum eICESpace
{
    eICE_PLAYER_SPACE = 0,
    eICE_WORLD_SPACE = 1,
    eICE_HYBRID_SPACE = 2,
    eICE_SCENE_SPACE = 3,
    eICE_NUM_SPACES = 4,
};

/// Description of one channel: its tag and the elements it owns (key elements and interval
/// elements, as ICEElement identifiers).
struct ICEChannelDescription
{
    const char *sTag;
    int NumKeyElements;
    int KeyElements[eICE_NUM_KEY_ELEMENTS];
    int NumIntervalElements;
    int IntervalElements[eICE_NUM_INTERVAL_ELEMENTS];
};

extern ICEChannelDescription ICEChannelDescriptions[eICE_NUM_CHANNELS];
extern const char *ICEBoolNames[2];
extern const char *ICESpaceNames[eICE_NUM_SPACES];

// 0x839345C0
inline bool ICEParameter::operator<(const ICEParameter &rhs) const
{
    return packed < rhs.packed;
}

// 0x839345F8
inline bool ICEParameter::operator<=(const ICEParameter &rhs) const
{
    return packed <= rhs.packed;
}

#endif // ICE_RUNTIME_COMMON_ICEDATA_H
