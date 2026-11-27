// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE take data: channel interval state, the packed take data, takes (playback, editing, undo) and take groups.

#include "icedata.h"

#include "icecameramover.h"
#include "icecontextmanager.h"
#include "ICE/runtime/common/interfaces/iicegenericmanager.h"
#include "ICE/runtime/common/interfaces/iicescenemanager.h"
#include "ICE/runtime/common/ui/icecontroller.h"
#include "ICE/runtime/user/plugins/iceusercontext.h"
#include "ICE/runtime/user/plugins/iceuserelements.h"
#include "ice/sk8/iceuserfile.h"
#include "xcore/impl/assert.h"

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

// Size of an edit buffer without its element data: the header and, for every channel, the key indices of the inner
// interval boundaries and the boundary parameters of ICE_MAX_EDIT_INTERVALS intervals (0x6988 bytes).
enum
{
    ICE_EDIT_BUFFER_FIXED_SIZE = sizeof(ICETakeData) + eICE_NUM_CHANNELS * ((ICE_MAX_EDIT_INTERVALS - 2) * sizeof(unsigned short)
                                                                       + (ICE_MAX_EDIT_INTERVALS - 1) * sizeof(ICEParameter))
};

static const float LagLerp0 = 0.100000001f;
static const float LagLerp1 = 1.0f;
static const float NoisePersistence = 0.5f;
const char *ICEBoolNames[2] = { "No", "Yes" };
const char *ICESpaceNames[eICE_NUM_SPACES] = { "Player", "World", "Hybrid", "Scene" };
ICEChannelDescription ICEChannelDescriptions[eICE_NUM_CHANNELS];

// The functions whose asserts pass __LINE__ sit on their lines in the original ICEData.cpp (#line).

/**
  \brief Builds the channel descriptions (tag and element lists of every channel) from the registered element
         descriptions, checks that each element's cubic/linear switch and tangent scale belong to its channel and
         initializes the element descriptions.
*/
#line 27
// 0x839376E0
void InitICEDescriptions()
{
    // The channel tags, and no elements yet.
    for (int channel = 0; channel < eICE_NUM_CHANNELS; channel++)
    {
        ICEChannelDescriptions[channel].sTag = ICEChannelNames[channel];
        ICEChannelDescriptions[channel].NumKeyElements = 0;
        ICEChannelDescriptions[channel].NumIntervalElements = 0;
    }

    // An element's cubic/linear switch and tangent scale are elements of its own channel.
    for (int i = 0; i < TheICEElementManager.GetNumElements(); i++)
    {
        ICEElementDesc *e = TheICEElementManager.GetElementDescByIndex(i);
        if (e->GetCubicLinear() != ICE_INVALID_ELEMENT)
        {
            ICEElementDesc *er = TheICEElementManager.GetElementDescByID(e->GetCubicLinear());
            XCORE_ASSERT(e->GetChannelNumber() == er->GetChannelNumber());
        }
        if (e->GetTangentScale() != ICE_INVALID_ELEMENT)
        {
            ICEElementDesc *er = TheICEElementManager.GetElementDescByID(e->GetTangentScale());
            XCORE_ASSERT(e->GetChannelNumber() == er->GetChannelNumber());
        }
    }

    for (int i = 0; i < TheICEElementManager.GetNumElements(); i++)
    {
        ICEElementDesc *e = TheICEElementManager.GetElementDescByIndex(i);
        e->Init();
        ICEChannelDescription *description = &ICEChannelDescriptions[e->GetChannelNumber()];
        if (e->GetElementType() == eICE_KEY)
            description->KeyElements[description->NumKeyElements++] = i;
        else
            description->IntervalElements[description->NumIntervalElements++] = i;
    }
}

/**
  \brief Empties the channel: no keys, no intervals, no data and no current interval.
*/
// 0x839348E8
void ICEChannel::Init()
{
    nKeys = 0;
    nIntervals = 0;
    pKeyIndices = NULL;
    pParameters = NULL;
    nCurrentInterval = ICE_INVALID_INTERVAL;
}

/**
  \brief Finds the interval holding a parameter and makes it the current interval.
  \param param  Position along the take (0..1).
  \param start  Receives the start parameter of the interval (0 when there is none).
  \param end    Receives the end parameter of the interval (1 when there is none).
  \return       Whether the current interval changed.
*/
// 0x83937870
bool ICEChannel::SetParameter(float param, float *start, float *end)
{
    ICEParameter startParam(0.0f);
    ICEParameter endParam(1.0f);
    unsigned short interval = ICE_INVALID_INTERVAL;

    if (nIntervals != 0)
    {
        ICEParameter packedParam(param);

        // Playback mostly stays in the current interval: try it first.
        if (nCurrentInterval == ICE::Clamp(nCurrentInterval, 0, nIntervals - 1))
        {
            ICEParameter intervalStart(GetIntervalParameter(nCurrentInterval));
            ICEParameter intervalEnd(GetIntervalParameter(nCurrentInterval + 1));
            // The last interval holds its end parameter as well; in the editor every interval does.
            bool closed = nCurrentInterval == nIntervals - 1 || TheICEManager.IsEditorOn();
            bool inside = closed ? intervalEnd >= packedParam : packedParam < intervalEnd;
            if (inside && packedParam >= intervalStart)
            {
                interval = nCurrentInterval;
                startParam = intervalStart;
                endParam = intervalEnd;
            }
        }

        if (interval == ICE_INVALID_INTERVAL)
        {
            // Binary search over the interval boundaries.
            unsigned short first = 0;
            unsigned short last = nIntervals - 1;
            float takeStart = GetIntervalParameter(first);
            float takeEnd = GetIntervalParameter(last + 1);
            if (param == ICE::Clamp(param, takeStart, takeEnd))
            {
                startParam.SetValue(takeStart);
                endParam.SetValue(takeEnd);
                while (first < last)
                {
                    unsigned short middle = first + ((last - first) >> 1);
                    ICEParameter middleEnd(GetIntervalParameter(middle + 1));
                    if (packedParam < middleEnd)
                    {
                        endParam = middleEnd;
                        last = middle;
                    }
                    else
                    {
                        startParam = middleEnd;
                        first = middle + 1;
                    }
                }
                interval = first;
            }
        }
    }

    *end = endParam.GetValue();
    *start = startParam.GetValue();
    if (nCurrentInterval != interval)
    {
        nCurrentInterval = interval;
        return true;
    }
    return false;
}

/**
  \brief Tells whether one end of an interval is a hard cut: the end of the take, or a boundary where the two intervals
         have keys of their own instead of sharing one.
  \param interval   The interval.
  \param which_end  0 for its start, 1 for its end.
  \return           Whether that end is a hard cut.
*/
// 0x83937BB0
bool ICEChannel::IsHardCut(unsigned short interval, int which_end) const
{
    unsigned short neighbour = interval + 2 * which_end - 1;
    if (neighbour != ICE::Clamp(neighbour, 0, nIntervals - 1))
        return true;
    return ICE::Abs(GetKeyIndex(interval) - GetKeyIndex(neighbour)) > 1;
}

/**
  \brief Returns the index of the first key of an interval.
  \param interval  The interval.
  \return          Its first key: 0 for the first interval, the second-last key for the last, else the stored index.
*/
// 0x83934908
unsigned short ICEChannel::GetKeyIndex(unsigned short interval) const
{
    if (interval < 1)
        return 0;
    if (interval + 1 >= nIntervals)
        return nKeys - 2;
    return pKeyIndices[interval - 1];
}

/**
  \brief Sets the first key of an inner interval (the first and last intervals' keys are implied).
  \param interval  The interval.
  \param key       Index of its first key.
*/
// 0x83934958
void ICEChannel::SetIntervalKey(unsigned short interval, unsigned short key)
{
    if (interval != 0 && interval < nIntervals - 1)
        pKeyIndices[interval - 1] = key;
}

/**
  \brief Returns the parameter of an interval boundary.
  \param interval  The boundary: 0 is the start of the take, nIntervals its end, n the start of interval n.
  \return          Its position along the take (0..1).
*/
// 0x83934988
float ICEChannel::GetIntervalParameter(unsigned short interval) const
{
    if (interval < 1)
        return 0.0f;
    if (interval >= nIntervals)
        return 1.0f;
    return pParameters[interval - 1].GetValue();
}

/**
  \brief Sets the parameter of an inner interval boundary (the start and end of the take stay at 0 and 1).
  \param interval  The boundary.
  \param param     Its position along the take (0..1).
*/
// 0x839349F0
void ICEChannel::SetIntervalParameter(unsigned short interval, float param)
{
    if (interval != 0 && interval < nIntervals)
        pParameters[interval - 1].SetValue(param);
}

/**
  \brief Returns the length of an interval as a fraction of the take.
  \param interval  The interval, or ICE_INVALID_INTERVAL for the whole take.
  \return          Its size.
*/
// 0x83934A20
float ICEChannel::GetIntervalSize(unsigned short interval) const
{
    if (interval == ICE_INVALID_INTERVAL)
        return 1.0f;
    return GetIntervalParameter(interval + 1) - GetIntervalParameter(interval);
}

/**
  \brief Returns the start and end parameters of an interval.
  \param interval  The interval, or ICE_INVALID_INTERVAL for the whole take.
  \param f0        Receives its start parameter.
  \param f1        Receives its end parameter.
*/
// 0x83934A80
void ICEChannel::GetIntervalBracket(unsigned short interval, float *f0, float *f1) const
{
    if (interval == ICE_INVALID_INTERVAL)
    {
        *f0 = 0.0f;
        *f1 = 1.0f;
    }
    else
    {
        *f1 = GetIntervalParameter(interval + 1);
        *f0 = GetIntervalParameter(interval);
    }
}

/**
  \brief Compares two take data byte by byte (all but the list links).
  \param rhs  The other take data.
  \return     Whether both have the same size and contents.
*/
// 0x8393B348
bool ICETakeData::operator==(const ICETakeData &rhs)
{
    unsigned int size = ComputeActualSize();
    if (size != rhs.ComputeActualSize())
        return false;
    return 0 == ICE::MemCmp(&Group, &rhs.Group, size - sizeof(ICETNode<ICETakeData>));
}

/**
  \brief Copies another take data's group, length, counts and data (not its links, nor its allocated flag).
  \param rhs  The take data to copy.
  \return     This take data.
*/
// 0x8393B3E0
ICETakeData &ICETakeData::operator=(const ICETakeData &rhs)
{
    Group = rhs.Group;
    Length = rhs.Length;
    ICE::MemCpy(ElementCounts, rhs.ElementCounts, rhs.ComputeActualSize() - offsetof(ICETakeData, ElementCounts));
    return *this;
}

/**
  \brief Byte-swaps the take data loaded from a little-endian file: header, counts, interval boundaries and key
         indices, and the values of the float elements.
*/
// 0x83941480
void ICETakeData::PlatEndianSwap()
{
    ICE::PlatEndianSwap(&Length);
    ICE::PlatEndianSwap(&Allocated);
    for (int channel = 0; channel < eICE_NUM_CHANNELS; channel++)
    {
        ICE::PlatEndianSwap(&ElementCounts[channel].nKeys);
        ICE::PlatEndianSwap(&ElementCounts[channel].nIntervals);
    }

    // A take on the data finds the arrays.
    ICETake take;
    take.SetDataPointers(this, false);
    for (int channel = 0; channel < eICE_NUM_CHANNELS; channel++)
    {
        unsigned short numKeyIndices = ICE::Max(0, take.GetNumIntervals(channel) - 2);
        unsigned short numParameters = ICE::Max(0, take.GetNumIntervals(channel) - 1);
        ICEParameter *parameters = take.GetParameterData(channel);
        for (int i = 0; i < numParameters; i++)
            ICE::PlatEndianSwap(parameters[i].GetPackedPtr());
        unsigned short *keyIndices = take.GetKeyData(channel);
        for (int i = 0; i < numKeyIndices; i++)
            ICE::PlatEndianSwap(&keyIndices[i]);
    }
    for (int element = 0; element < TheICEElementManager.GetNumElements(); element++)
    {
        ICEElementDesc *desc = TheICEElementManager.GetElementDescByIndex(element);
        if (desc->GetDataType() == eICE_FLOAT)
        {
            unsigned short numValues = (desc->GetElementType() == eICE_KEY) ? GetNumKeys(desc->GetChannelNumber())
                                                                            : GetNumIntervals(desc->GetChannelNumber());
            float *values = (float *)take.GetElementData(element);
            for (int i = 0; i < numValues; i++)
                ICE::PlatEndianSwap(&values[i]);
        }
    }
    take.SetDataPointers(NULL, false);
}

/**
  \brief Returns the size of an edit buffer: room for ICE_MAX_EDIT_KEYS keys and ICE_MAX_EDIT_INTERVALS intervals in
         every channel.
  \return  The size in bytes.
*/
// 0x83937CB0
unsigned int ICETakeData::ComputeDataSize()
{
    return TheICEElementManager.AddDataSize(ICE_EDIT_BUFFER_FIXED_SIZE);
}

/**
  \brief Returns the size of the take data with its current counts: the header, the key indices (2-byte aligned), the
         interval boundaries (4-byte aligned) and every element's packed values.
  \return  The size in bytes.
*/
// 0x83937CC0
unsigned int ICETakeData::ComputeActualSize() const
{
    int numKeyIndices = 0;
    int numParameters = 0;
    for (int channel = 0; channel < eICE_NUM_CHANNELS; channel++)
    {
        numKeyIndices += ICE::Max(0, GetNumIntervals(channel) - 2);
        numParameters += ICE::Max(0, GetNumIntervals(channel) - 1);
    }
    unsigned int size = (sizeof(ICETakeData) + numKeyIndices * sizeof(unsigned short) + 1) & ~1;
    size = (size + numParameters * sizeof(ICEParameter) + 3) & ~3;
    for (int element = 0; element < TheICEElementManager.GetNumElements(); element++)
    {
        ICEElementDesc *desc = TheICEElementManager.GetElementDescByIndex(element);
        int numValues = (desc->GetElementType() == eICE_KEY) ? GetNumKeys(desc->GetChannelNumber())
                                                            : GetNumIntervals(desc->GetChannelNumber());
        size += desc->GetDataSize(numValues);
    }
    return size;
}

/**
  \brief Makes the take data an empty, allocated edit buffer one second long, in no group.
*/
// 0x83937DD0
void ICETakeData::Init()
{
    Length = 1.0f;
    Group = NULL;
    Allocated = true;
    for (int channel = 0; channel < eICE_NUM_CHANNELS; channel++)
    {
        SetNumKeys(channel, 0);
        SetNumIntervals(channel, 0);
    }
    memset(GetVariableData(), 0, ComputeDataSize() - sizeof(ICETakeData));
}

/**
  \brief Makes a copy of the take data, just as big as its contents.
  \return  The copy (allocated with new[]), or NULL.
*/
// 0x83937E78
ICETakeData *ICETakeData::Copy()
{
    unsigned int size = ComputeActualSize();
    ICETakeData *copy = (ICETakeData *)new unsigned char[size];
    if (copy != NULL)
        ICE::MemCpy(copy, this, size);
    return copy;
}

namespace ICE {

/**
  \brief Returns how many decimals to print a value with: as many as its fraction needs, within the 7 significant
         digits of a float.
  \param value  The value.
  \return       The number of decimals (at least 1).
*/
// 0x83934AF0
int Precision(float value)
{
    int digits = 7;
    float magnitude = value;
    while (magnitude > 1.0f && digits > 1)
    {
        magnitude *= 0.1f;
        digits--;
    }

    int precision = 1;
    float fraction = value - Floor(value);
    while (precision < digits && fraction != 0.0f)
    {
        fraction *= 10.0f;
        precision++;
        fraction -= Floor(fraction);
    }
    return precision;
}

} // namespace ICE

/**
  \brief Writes the take data as text: number, length, the key and interval counts of every channel, the key indices
         and boundaries of every channel that has intervals and the values of every element that has any.
  \param file         The file.
  \param take_number  Number of the take in its group.
*/
// 0x83941728
void ICETakeData::SaveData(_iobuf *file, int take_number)
{
    ICETake take;
    take.SetDataPointers(this, false);

    ICE::User::FilePrintf(file, "\t\t\tNUMBER: %d\n", take_number);
    ICE::User::FilePrintf(file, "\t\t\tLENGTH: %f\n", Length);
    for (int channel = 0; channel < eICE_NUM_CHANNELS; channel++)
    {
        if (GetNumIntervals(channel) != 0)
        {
            ICE::User::FilePrintf(file, "\t\t\tCHANNEL:  %s\tINTERVALS: %d  KEYS: %d\n", ICEChannelDescriptions[channel].sTag,
                                  GetNumIntervals(channel), GetNumKeys(channel));
        }
    }
    ICE::User::FilePrintf(file, "\t\t\tEND_COUNTS:\n");

    for (int channel = 0; channel < eICE_NUM_CHANNELS; channel++)
    {
        unsigned short numIntervals = GetNumIntervals(channel);
        if (numIntervals != 0)
        {
            const char *tag = ICEChannelDescriptions[channel].sTag;
            ICE::User::FilePrintf(file, "\t\t\tKEY_INDICES:  %s ", tag);
            for (unsigned short interval = 0; interval < numIntervals; interval++)
                ICE::User::FilePrintf(file, " %d", take.GetIntervalKey(channel, interval));
            ICE::User::FilePrintf(file, "\n");
            ICE::User::FilePrintf(file, "\t\t\tPARAMETERS:   %s ", tag);
            for (unsigned short interval = 0; interval <= numIntervals; interval++)
            {
                float param = take.GetIntervalStart(channel, interval);
                ICE::User::FilePrintf(file, " %#.*f", ICE::Precision(param), param);
            }
            ICE::User::FilePrintf(file, "\n");
        }
    }

    for (int element = 0; element < TheICEElementManager.GetNumElements(); element++)
    {
        ICEElementDesc *desc = TheICEElementManager.GetElementDescByIndex(element);
        int numValues = (desc->GetElementType() == eICE_KEY) ? GetNumKeys(desc->GetChannelNumber())
                                                            : GetNumIntervals(desc->GetChannelNumber());
        if (numValues > 0)
        {
            const char *tag = desc->GetTag();
            ICE::User::FilePrintf(file, "\t\t\tELEMENT:  %s ", tag);
            for (int i = 0; i < numValues; i++)
            {
                if (desc->IsFloat())
                {
                    float value = take.GetValueFloat(element, i);
                    ICE::User::FilePrintf(file, " %#.*f", ICE::Precision(value), value);
                }
                else if (desc->IsHash())
                {
                    ICE::User::FilePrintf(file, " %#08x", take.GetValueInt(element, i));
                }
                else
                {
                    // Values with tokens are written by name.
                    bool written = false;
                    int value = take.GetValueInt(element, i);
                    if (desc->GetTokens() != NULL)
                    {
                        if (value < desc->GetNumTokens())
                        {
                            ICE::User::FilePrintf(file, " %s", desc->GetTokens()[value]);
                            written = true;
                        }
                        else
                        {
                            printf("WARNING: Could not find token value %d saving %s.\n", value, tag);
                        }
                    }
                    if (!written)
                        ICE::User::FilePrintf(file, " %d", value);
                }
            }
            ICE::User::FilePrintf(file, "\n");
        }
    }
    take.SetDataPointers(NULL, false);
}

/**
  \brief Creates a take with no data, at parameter 0.
*/
// 0x8393F780
ICETake::ICETake()
{
    fParameter = 0.0f;
    fSubParameter = 0.0f;
    SetDataPointers(NULL, false);
    SetParameter(0.0f, true, false);
}

/**
  \brief Frees the take's edit buffer and undo list.
*/
// 0x8393DA58
ICETake::~ICETake()
{
    if (pTakeData != NULL && pTakeData->IsAllocated())
    {
        Sk8::UserICEFree(pTakeData);
        pTakeData = NULL;
        FlushUndo();
    }
}

/**
  \brief Reads the value an element has at a key or interval of the take data.
  \param element_number  The element.
  \param index           The key (key elements) or interval (interval elements).
  \return                The value, or the element's default when its channel has no intervals.
*/
#line 531
// 0x8393B438
ICEValue ICETake::GetValue(int element_number, unsigned short index) const
{
    XCORE_ASSERT(element_number < TheICEElementManager.GetNumElements());
    ICEElementDesc *desc = TheICEElementManager.GetElementDescByIndex(element_number);
    const ICEChannel &channel = Channels[desc->GetChannelNumber()];
    if (channel.HasData())
    {
        // Key elements have a value per key, interval elements one per interval.
        bool is_key = (eICE_KEY == desc->GetElementType());
        XCORE_ASSERT(index < ( is_key ? channel.GetNumKeys() : channel.GetNumIntervals()));
        return desc->GetValue(ElementData[element_number], index);
    }
    // A channel without intervals stores no values.
    return desc->GetDefault();
}

/**
  \brief Writes the value an element has at a key or interval of the take data.
  \param element_number  The element.
  \param index           The key (key elements) or interval (interval elements).
  \param value           The value.
*/
#line 548
// 0x83937EB8
void ICETake::SetValue(int element_number, unsigned short index, ICEValue value)
{
    XCORE_ASSERT(element_number < TheICEElementManager.GetNumElements());
    ICEElementDesc *desc = TheICEElementManager.GetElementDescByIndex(element_number);
    const ICEChannel &channel = Channels[desc->GetChannelNumber()];
    bool is_key = (eICE_KEY == desc->GetElementType());
    XCORE_ASSERT(index < ( is_key ? channel.GetNumKeys() : channel.GetNumIntervals()));
    desc->SetValue(ElementData[element_number], index, value);
}

/**
  \brief Reads an element's value at a key or interval as a float.
  \param element_number  The element.
  \param index           The key or interval.
  \return                The value; an integer element's value converted.
*/
// 0x8393B530
float ICETake::GetValueFloat(int element_number, unsigned short index) const
{
    ICEValue value = GetValue(element_number, index);
    if (TheICEElementManager.GetElementDescByIndex(element_number)->IsFloat())
        return value.Float();
    return (float)value.SignedInt();
}

/**
  \brief Returns an element's current value (at the take's parameter) as a float.
  \param element_number  The element.
  \return                The value; an integer element's value converted.
*/
// 0x83937F80
float ICETake::GetValueFloat(int element_number) const
{
    const ICEValue &value = Values[element_number];
    if (TheICEElementManager.GetElementDescByIndex(element_number)->IsFloat())
        return value.Float();
    return (float)value.SignedInt();
}

/**
  \brief Reads an element's value at a key or interval as an integer.
  \param element_number  The element.
  \param index           The key or interval.
  \return                The value; a float element's value rounded.
*/
// 0x8393B5D8
int ICETake::GetValueInt(int element_number, unsigned short index) const
{
    ICEValue value = GetValue(element_number, index);
    if (TheICEElementManager.GetElementDescByIndex(element_number)->IsFloat())
        return ICE::RoundFloatToInt(value.Float());
    return value.SignedInt();
}

/**
  \brief Returns an element's current value (at the take's parameter) as an integer.
  \param element_number  The element.
  \return                The value; a float element's value rounded.
*/
// 0x83937FE8
int ICETake::GetValueInt(int element_number) const
{
    const ICEValue &value = Values[element_number];
    if (TheICEElementManager.GetElementDescByIndex(element_number)->IsFloat())
        return ICE::RoundFloatToInt(value.Float());
    return value.SignedInt();
}

/**
  \brief Gives the take a new, empty edit buffer, at parameter 0, with no undo.
*/
// 0x8393F888
void ICETake::NewEditBuffer()
{
    SetDataPointers(new ICETakeData, false);
    SetParameter(0.0f, true, false);
    FlushUndo();
}

/**
  \brief Frees the take's edit buffer (only an allocated take data; loaded data stays) and its undo list.
*/
// 0x8393B6C0
void ICETake::FreeEditBuffer()
{
    if (pTakeData != NULL && pTakeData->IsAllocated())
    {
        Sk8::UserICEFree(pTakeData);
        pTakeData = NULL;
        FlushUndo();
    }
}

/**
  \brief Plays another take data.
  \param take_data  The take data, or NULL.
  \param param      The parameter to start at.
*/
// 0x8393E960
void ICETake::SetData(ICETakeData *take_data, float param)
{
    SetDataPointers(take_data, false);
    SetParameter(param, true, false);
}

/**
  \brief Points the channels and elements at the arrays in a take data.
  \param take_data  The take data, or NULL to clear the channels and elements.
  \param sub_take   Whether it is the sub-take of an assembly take: then the assembly channel and its elements keep the
                    main take's data, and the take data becomes the sub-take data.
*/
// 0x839380D0
void ICETake::SetDataPointers(ICETakeData *take_data, bool sub_take)
{
    if (take_data == NULL)
    {
        for (int channel = 0; channel < eICE_NUM_CHANNELS; channel++)
        {
            if (!sub_take || channel != eICE_CHANNEL_ASSEMBLY)
                Channels[channel].Init();
        }
        for (int element = 0; element < TheICEElementManager.GetNumElements(); element++)
        {
            if (!sub_take || TheICEElementManager.GetElementDescByIndex(element)->GetChannelNumber() != eICE_CHANNEL_ASSEMBLY)
            {
                Values[element].Set(0);
                ElementData[element] = NULL;
            }
        }
    }
    else
    {
        // The variable data: all key indices, then (2-byte aligned) all boundary parameters, then (4-byte aligned) the
        // elements' packed values, as ComputeActualSize lays them out.
        unsigned short numKeyIndices = 0;
        unsigned short numParameters = 0;
        for (int channel = 0; channel < eICE_NUM_CHANNELS; channel++)
        {
            numKeyIndices += ICE::Max(0, take_data->GetNumIntervals(channel) - 2);
            numParameters += ICE::Max(0, take_data->GetNumIntervals(channel) - 1);
        }
        unsigned short *keyIndices = (unsigned short *)take_data->GetVariableData();
        ICEParameter *parameters = (ICEParameter *)(((unsigned int)(keyIndices + numKeyIndices) + 1) & ~1);
        unsigned char *elementData = (unsigned char *)(((unsigned int)(parameters + numParameters) + 3) & ~3);

        for (int channel = 0; channel < eICE_NUM_CHANNELS; channel++)
        {
            unsigned short numIntervals = take_data->GetNumIntervals(channel);
            unsigned short numKeys = take_data->GetNumKeys(channel);
            if (!sub_take || channel != eICE_CHANNEL_ASSEMBLY)
            {
                Channels[channel].SetParameterData(parameters);
                Channels[channel].SetNumIntervals(numIntervals);
                Channels[channel].SetKeyData(keyIndices);
                Channels[channel].SetNumKeys(numKeys);
            }
            keyIndices += ICE::Max(0, numIntervals - 2);
            parameters += ICE::Max(0, numIntervals - 1);
        }
        for (int element = 0; element < TheICEElementManager.GetNumElements(); element++)
        {
            ICEElementDesc *desc = TheICEElementManager.GetElementDescByIndex(element);
            int channel = desc->GetChannelNumber();
            if (!sub_take || channel != eICE_CHANNEL_ASSEMBLY)
                ElementData[element] = elementData;
            elementData += desc->GetDataSize((desc->GetElementType() == eICE_KEY) ? GetNumKeys(channel) : GetNumIntervals(channel));
        }
    }

    pSubTakeData = sub_take ? take_data : NULL;
    if (!sub_take)
        pTakeData = take_data;
}

/**
  \brief Deletes the undo list.
*/
// 0x839383E8
void ICETake::FlushUndo()
{
    while (!UndoList.IsEmpty())
        delete UndoList.RemoveHead();
    UndoSize = 0;
}

/**
  \brief Saves a copy of the take data at the head of the undo list, dropping the oldest copies to stay within
         ICE_MAX_UNDO_SIZE bytes.
*/
// 0x83938458
void ICETake::PushUndo()
{
    if (pTakeData != NULL)
    {
        unsigned int size = pTakeData->ComputeActualSize();
        while (!UndoList.IsEmpty() && UndoSize + size > ICE_MAX_UNDO_SIZE)
        {
            ICETakeData *oldest = UndoList.RemoveTail();
            UndoSize -= oldest->ComputeActualSize();
            delete oldest;
        }
        if (UndoSize + size <= ICE_MAX_UNDO_SIZE)
        {
            ICETakeData *copy = pTakeData->Copy();
            if (copy != NULL)
            {
                UndoList.AddHead(copy);
                UndoSize += size;
            }
            else
            {
                printf("ICE INFO: You are about to run out of memory; save your work!\n");
            }
        }
    }
}

/**
  \brief Restores the take data from the newest copy in the undo list.
  \return  Whether there was a copy to restore.
*/
#line 731
// 0x8393E990
bool ICETake::PopUndo()
{
    if (!UndoList.IsEmpty())
    {
        XCORE_ASSERT(this->IsEditable());
        ICETakeData *undoData = UndoList.RemoveHead();
        UndoSize -= undoData->ComputeActualSize();
        *pTakeData = *undoData;
        delete undoData;
        SetData(pTakeData, fParameter);
        return true;
    }
    return false;
}

/**
  \brief Deletes the newest copy in the undo list.
*/
// 0x83938560
void ICETake::DiscardUndo()
{
    if (!UndoList.IsEmpty())
    {
        ICETakeData *undoData = UndoList.RemoveHead();
        UndoSize -= undoData->ComputeActualSize();
        delete undoData;
    }
}

/**
  \brief Tells whether the take data differs from the newest copy in the undo list.
  \return  Whether it changed (false when the undo list is empty).
*/
// 0x8393B718
bool ICETake::DataChanged()
{
    return !UndoList.IsEmpty() && !(*pTakeData == *UndoList.GetHead());
}

/**
  \brief Resizes a channel to a number of keys and intervals, adding or removing them at the start.
  \param channel_number  The channel.
  \param num_keys        Its new number of keys.
  \param num_intervals   Its new number of intervals.
  \return                Whether the size could change.
*/
// 0x83941BB0
bool ICETake::SetSize(int channel_number, int num_keys, int num_intervals)
{
    const ICEChannel &channel = Channels[channel_number];
    return ChangeSize(channel_number, num_keys - channel.GetNumKeys(), 0, num_intervals - channel.GetNumIntervals(), 0, 0, 0);
}

/**
  \brief Copies the values of all key elements of a channel at some keys of another take.
  \param channel_number  The channel.
  \param dest_key        First key to write.
  \param src             The take to copy from.
  \param src_key         First key to read.
  \param num_keys        Number of keys.
*/
#line 788
// 0x8393B768
void ICETake::CopyKeys(int channel_number, unsigned short dest_key, const ICETake &src, unsigned short src_key, int num_keys)
{
    const ICEChannel &channel = Channels[channel_number];
    XCORE_ASSERT(( dest_key + num_keys) <= channel.GetNumKeys());
    const ICEChannelDescription &description = ICEChannelDescriptions[channel_number];
    int numElements = description.NumKeyElements;
    for (int i = 0; i < numElements; i++)
    {
        int element = description.KeyElements[i];
        for (int key = 0; key < num_keys; key++)
            SetValue(element, dest_key + key, src.GetValue(element, src_key + key));
    }
}

/**
  \brief Copies the value of one key element at a key of another take.
  \param channel_number  The element's channel.
  \param dest_key        Key to write.
  \param element_number  The element.
  \param src             The take to copy from.
  \param src_key         Key to read.
*/
#line 802
// 0x8393B850
void ICETake::CopyKeyElement(int channel_number, unsigned short dest_key, int element_number, const ICETake &src, unsigned short src_key)
{
    const ICEChannel &channel = Channels[channel_number];
    XCORE_ASSERT(( dest_key) <= channel.GetNumKeys());
    SetValue(element_number, dest_key, src.GetValue(element_number, src_key));
}

/**
  \brief Copies the values of all interval elements of a channel at some intervals of another take.
  \param channel_number  The channel.
  \param dest_interval   First interval to write.
  \param src             The take to copy from.
  \param src_interval    First interval to read.
  \param num_intervals   Number of intervals.
*/
#line 811
// 0x8393B8D0
void ICETake::CopyIntervals(int channel_number, unsigned short dest_interval, const ICETake &src, unsigned short src_interval, int num_intervals)
{
    const ICEChannel &channel = Channels[channel_number];
    XCORE_ASSERT(( dest_interval + num_intervals) <= channel.GetNumIntervals());
    const ICEChannelDescription &description = ICEChannelDescriptions[channel_number];
    int numElements = description.NumIntervalElements;
    for (int i = 0; i < numElements; i++)
    {
        int element = description.IntervalElements[i];
        for (int interval = 0; interval < num_intervals; interval++)
            SetValue(element, dest_interval + interval, src.GetValue(element, src_interval + interval));
    }
}

/**
  \brief Adds or removes keys and intervals of a channel: builds the resized take data in a new buffer, saves an undo
         copy and copies the new data into the edit buffer.
  \param in_channel_number  The channel.
  \param new_keys           Number of keys to add (negative: to remove) at at_key.
  \param at_key             Where the keys are added or removed.
  \param new_intervals      Number of intervals to add (negative: to remove) at at_interval.
  \param at_interval        Where the intervals are added or removed.
  \param key_gap            Keys between the first keys of two added intervals.
  \param key_offset         First key of the first added interval, after at_key.
  \return                   Whether the sizes stay within the edit buffer's limits.
*/
// 0x8393F918
bool ICETake::ChangeSize(int in_channel_number, int new_keys, unsigned short at_key, int new_intervals, unsigned short at_interval,
                         int key_gap, int key_offset)
{
    if (new_keys == 0 && new_intervals == 0)
        return true;

    const ICEChannel &channel = Channels[in_channel_number];
    int numKeys = channel.GetNumKeys() + new_keys;
    int numIntervals = channel.GetNumIntervals() + new_intervals;
    if (numKeys != ICE::Clamp(numKeys, 0, ICE_MAX_EDIT_KEYS - 1))
        return false;
    if (numIntervals != ICE::Clamp(numIntervals, 0, ICE_MAX_EDIT_INTERVALS - 1))
        return false;

    // The new data: this header with the channel's new counts, read through a second take.
    ICETakeData *newData = new ICETakeData;
    ICE::MemCpy(newData, pTakeData, sizeof(ICETakeData));
    newData->SetNumIntervals(in_channel_number, numIntervals);
    newData->SetNumKeys(in_channel_number, numKeys);
    ICETake newTake;
    newTake.SetDataPointers(newData, false);

    // The interval boundaries and key indices.
    int firstMovedInterval = at_interval + ICE::Max(0, new_intervals);
    for (int channelNumber = 0; channelNumber < eICE_NUM_CHANNELS; channelNumber++)
    {
        const ICEChannel &src = Channels[channelNumber];
        ICEChannel &dest = newTake.Channels[channelNumber];
        if (channelNumber == in_channel_number)
        {
            // The intervals before the change stay; their keys after at_key move by new_keys...
            for (int interval = 0; interval < at_interval; interval++)
            {
                unsigned short key = src.GetKeyIndex(interval);
                dest.SetIntervalParameter(interval, src.GetIntervalParameter(interval));
                dest.SetIntervalKey(interval, key + ((key >= at_key) ? new_keys : 0));
            }
            // ...the ones after it move by new_intervals...
            for (int interval = firstMovedInterval; interval < dest.GetNumIntervals(); interval++)
            {
                unsigned short srcInterval = interval - new_intervals;
                unsigned short key = src.GetKeyIndex(srcInterval);
                dest.SetIntervalParameter(interval, src.GetIntervalParameter(srcInterval));
                dest.SetIntervalKey(interval, key + ((key >= at_key) ? new_keys : 0));
            }
            // ...and the added ones start at the take's parameter.
            for (int i = 0; i < new_intervals; i++)
            {
                dest.SetIntervalParameter(at_interval + i, fParameter);
                dest.SetIntervalKey(at_interval + i, at_key + i * key_gap + key_offset);
            }
            // After removed intervals, the interval at at_interval keeps its own start unless keys were removed after it.
            if (at_interval < dest.GetNumIntervals() && new_intervals < 0)
            {
                if (at_key > src.GetKeyIndex(at_interval))
                    dest.SetIntervalParameter(at_interval, src.GetIntervalParameter(at_interval));
            }
        }
        else
        {
            for (int interval = src.GetNumIntervals() - 1; interval >= 0; interval--)
            {
                dest.SetIntervalKey(interval, src.GetKeyIndex(interval));
                dest.SetIntervalParameter(interval, src.GetIntervalParameter(interval));
            }
        }
    }

    // The element values: the channel's move like its keys or intervals, the added ones take the current value; the
    // other channels' are copied as they are.
    for (int element = 0; element < TheICEElementManager.GetNumElements(); element++)
    {
        ICEElementDesc *desc = TheICEElementManager.GetElementDescByIndex(element);
        bool isKey = (desc->GetElementType() == eICE_KEY);
        int numValues = isKey ? newData->GetNumKeys(desc->GetChannelNumber()) : newData->GetNumIntervals(desc->GetChannelNumber());
        if (desc->GetChannelNumber() == in_channel_number)
        {
            int at = isKey ? at_key : at_interval;
            int numNew = isKey ? new_keys : new_intervals;
            int firstMoved = at + ICE::Max(0, numNew);
            for (int i = 0; i < at; i++)
                newTake.SetValue(element, i, GetValue(element, i));
            for (int i = firstMoved; i < numValues; i++)
                newTake.SetValue(element, i, GetValue(element, i - numNew));
            ICEValue value = GetValue(element);
            for (int i = at; i < at + numNew; i++)
                newTake.SetValue(element, i, value);
        }
        else
        {
            ICE::MemCpy(newTake.GetElementData(element), GetElementData(element), desc->GetDataSize(numValues));
        }
    }

    PushUndo();
    ICE::MemCpy(pTakeData, newData, newData->ComputeActualSize());
    SetData(pTakeData, fParameter);
    return true;
}

/**
  \brief Splits the current interval of a channel at the take's parameter, or creates the channel's first interval(s).
  \param in_channel_number  The channel.
  \param hard_cut           Whether the new boundary is a hard cut (with a key on each side).
  \return                   Whether intervals were added (not within a frame of a boundary).
*/
#line 970
// 0x839402B8
bool ICETake::Insert(int in_channel_number, bool hard_cut)
{
    XCORE_ASSERT(IsEditable());
    const ICEChannel &channel = Channels[in_channel_number];
    bool hasData = channel.HasData();
    int atKey = 0;
    int atInterval = 0;
    int newKeys;
    int newIntervals;
    if (hasData)
    {
        // No new boundary within a frame of an existing one.
        float frame = 1.0f / (pTakeData->GetLength() * ICE::ICE_FPS);
        for (int interval = 0; interval <= channel.GetNumIntervals(); interval++)
        {
            float boundary = channel.GetIntervalParameter(interval);
            if (fParameter == ICE::Clamp(fParameter, boundary - frame, boundary + frame))
                return false;
        }
        atInterval = channel.GetCurrentInterval() + 1;
        atKey = channel.GetKeyIndex(atInterval - 1) + 1;
        newKeys = hard_cut ? 2 : 1;
        newIntervals = 1;
    }
    else
    {
        // At the start or end of the take, one interval over all of it; elsewhere two, split at the parameter.
        ICEParameter current_param(fParameter);
        if (current_param == ICEParameter(0.0f) || current_param == ICEParameter(1.0f))
        {
            newKeys = 2;
            newIntervals = 1;
        }
        else
        {
            newKeys = hard_cut ? 4 : 3;
            newIntervals = 2;
        }
    }
    return ChangeSize(in_channel_number, newKeys, atKey, newIntervals, atInterval, hard_cut ? 2 : 1, (hard_cut && hasData) ? 1 : 0);
}

/**
  \brief Deletes the current interval of a channel: removes the key at its start or end (the end when only the end is
         soft, or when both are soft and the parameter is nearer the end), or both keys between two hard cuts.
  \param in_channel_number  The channel.
  \return                   Whether the interval was deleted.
*/
#line 1029
// 0x83940550
bool ICETake::Delete(int in_channel_number)
{
    XCORE_ASSERT(IsEditable());
    const ICEChannel &channel = Channels[in_channel_number];
    if (!channel.HasData())
        return false;
    float start;
    float end;
    channel.GetIntervalBracket(&start, &end);
    unsigned short interval = channel.GetCurrentInterval();
    unsigned short key = channel.GetKeyIndex(interval);
    bool hardEnd = channel.IsHardCut(interval, 1);
    bool hardStart = channel.IsHardCut(interval, 0);
    bool nearerEnd = fabs(fParameter - end) <= fabs(fParameter - start);
    if ((!hardStart && !hardEnd && nearerEnd) || (hardStart && !hardEnd))
        key++;
    return ChangeSize(in_channel_number, (hardStart && hardEnd) ? -2 : -1, key, -1, interval, 0, 0);
}

/**
  \brief Deletes the key (both keys at a hard cut) at the start of the current interval of a channel, merging the
         interval with the one before it.
  \param in_channel_number  The channel.
  \return                   Whether the key was deleted (not at the start of the take, unless there is one interval).
*/
#line 1055
// 0x83940700
bool ICETake::DeleteLeftSideKey(int in_channel_number)
{
    XCORE_ASSERT(IsEditable());
    const ICEChannel &channel = Channels[in_channel_number];
    if (!channel.HasData())
        return false;
    unsigned short interval = channel.GetCurrentInterval();
    if (interval == 0 && channel.GetNumIntervals() > 1)
        return false;
    unsigned short key = channel.GetKeyIndex(interval);
    return ChangeSize(in_channel_number, channel.IsHardCut(interval, 0) ? -2 : -1, key, -1, interval, 0, 0);
}

/**
  \brief Deletes the assembly channel's keys (and intervals) strictly between two keys.
  \param from_key  The first key kept.
  \param to_key    The next key kept.
  \return          Whether keys were deleted.
*/
#line 1077
// 0x83940838
bool ICETake::DeleteAssemblySoftKeys(unsigned short from_key, unsigned short to_key)
{
    XCORE_ASSERT(IsEditable());
    unsigned short numKeys = GetNumKeys(eICE_CHANNEL_ASSEMBLY);
    bool deleted = false;
    if (from_key < numKeys && to_key < numKeys && to_key - from_key > 1)
    {
        int numDeleted = to_key - from_key - 1;
        deleted = ChangeSize(eICE_CHANNEL_ASSEMBLY, -numDeleted, from_key + 1, -numDeleted, from_key, 0, 0);
    }
    return deleted;
}

/**
  \brief Turns a hard cut into a soft boundary (one shared key), when the intervals on both sides use the same eye and
         look spaces.
  \param channel_number  The channel.
  \param at_interval     The interval.
  \param which_end       0 for its start, 1 for its end.
  \return                Whether the cut was softened.
*/
#line 1091
// 0x839408F8
bool ICETake::Soften(int channel_number, unsigned short at_interval, int which_end)
{
    XCORE_ASSERT(IsEditable());
    const ICEChannel &channel = Channels[channel_number];
    if (!channel.HasData())
        return false;
    if (!channel.IsHardCut(at_interval, which_end))
        return false;
    // The ends of the take stay hard.
    unsigned short neighbour = at_interval + 2 * which_end - 1;
    if (neighbour != ICE::Clamp(neighbour, 0, channel.GetNumIntervals() - 1))
        return false;
    if (GetValue(eICE_INTERVAL_SPACE_EYE, neighbour) != GetValue(eICE_INTERVAL_SPACE_EYE, at_interval))
        return false;
    if (GetValue(eICE_INTERVAL_SPACE_LOOK, neighbour) != GetValue(eICE_INTERVAL_SPACE_LOOK, at_interval))
        return false;
    return ChangeSize(channel_number, -1, channel.GetKeyIndex(neighbour) + (which_end ^ 1), 0, neighbour, 0, 0);
}

/**
  \brief Turns a soft boundary into a hard cut by giving each side its own key.
  \param channel_number  The channel.
  \param at_interval     The interval.
  \param which_end       0 for its start, 1 for its end.
  \return                Whether the boundary was hardened.
*/
#line 1112
// 0x83940AA8
bool ICETake::Harden(int channel_number, unsigned short at_interval, int which_end)
{
    XCORE_ASSERT(IsEditable());
    const ICEChannel &channel = Channels[channel_number];
    if (!channel.HasData())
        return false;
    if (channel.IsHardCut(at_interval, which_end))
        return false;
    return ChangeSize(channel_number, 1, channel.GetKeyIndex(at_interval) + which_end, 0, at_interval, 0, 0);
}

/**
  \brief Keeps the interval boundaries around one at least a minimum apart: pushes the later ones forward and the
         earlier ones back.
  \param interval  The boundary that moved.
  \param spacing   The minimum distance between boundaries.
*/
// 0x83934C18
void ICEChannel::EnforceSpacing(unsigned short interval, float spacing)
{
    int lastInterval = nIntervals - 1;
    for (int i = interval; i < lastInterval; i++)
        SetIntervalParameter(i + 1, ICE::Max(GetIntervalParameter(i + 1), GetIntervalParameter(i) + spacing));
    for (int i = interval; i > 1; i--)
        SetIntervalParameter(i - 1, ICE::Min(GetIntervalParameter(i - 1), GetIntervalParameter(i) - spacing));
}

/**
  \brief Moves an interval boundary, keeping a frame between it and the take's ends and the other boundaries.
  \param channel_number  The channel.
  \param interval        The interval.
  \param which_end       0 for its start, 1 for its end.
  \param delta_p         How far to move it.
  \return                Whether it moved.
*/
#line 1134
// 0x83934EE0
bool ICETake::MoveParameter(int channel_number, unsigned short interval, int which_end, float delta_p)
{
    XCORE_ASSERT(IsEditable());
    ICEChannel &channel = Channels[channel_number];
    if (channel.HasData())
    {
        int boundary = interval + which_end;
        if (boundary >= 0 && boundary < channel.GetNumIntervals())
        {
            float frame = 1.0f / (pTakeData->GetLength() * ICE::ICE_FPS);
            float oldParam = channel.GetIntervalParameter(boundary);
            float newParam = ICE::Clamp(oldParam + delta_p, boundary * frame, 1.0f - (channel.GetNumIntervals() - boundary) * frame);
            channel.SetIntervalParameter(boundary, newParam);
            channel.EnforceSpacing(boundary, frame);
            return oldParam != newParam;
        }
    }
    return false;
}

/**
  \brief Slips an interval boundary. Its end moves, and the later boundaries with it; at its start the contents slip
         instead (an assembly interval's sub-take start moves) and the later boundaries move the other way.
  \param channel_number  The channel.
  \param interval        The interval.
  \param which_end       0 for its start, 1 for its end.
  \param delta_p         How far to slip.
*/
#line 1156
// 0x8393DAB8
void ICETake::SlipParameter(int channel_number, unsigned short interval, int which_end, float delta_p)
{
    XCORE_ASSERT(IsEditable());
    ICEChannel &channel = Channels[channel_number];
    int numIntervals = channel.GetNumIntervals();
    if (!channel.HasData())
        return;
    int boundary = interval + which_end;
    if (boundary < 0 || boundary >= numIntervals)
        return;
    float frame = 1.0f / (pTakeData->GetLength() * ICE::ICE_FPS);
    float oldParam = channel.GetIntervalParameter(boundary);
    float newParam = ICE::Clamp(oldParam + delta_p, boundary * frame, 1.0f - (numIntervals - boundary) * frame);
    float delta = newParam - oldParam;
    if (which_end != 0)
    {
        channel.SetIntervalParameter(boundary, newParam);
        channel.EnforceSpacing(boundary, frame);
        for (int i = boundary + 1; i < numIntervals; i++)
            channel.SetIntervalParameter(i, channel.GetIntervalParameter(i) + delta);
    }
    else
    {
        // The interval keeps at least a frame.
        if (channel.GetIntervalParameter(boundary + 1) - delta < newParam + frame)
            return;
        if (GetValue(eICE_INTERVAL_CONTAINS_SUBTAKE).Bool() && pSubTakeData != NULL)
        {
            float takeStart = GetValue(eICE_INTERVAL_TAKE_START, boundary).Float()
                            + (pSubTakeData->GetLength() / pTakeData->GetLength()) * delta;
            SetValue(eICE_INTERVAL_TAKE_START, boundary, takeStart);
            SetSubParameter(takeStart);
            for (int i = 0; i < eICE_NUM_CHANNELS; i++)
            {
                if (i != eICE_CHANNEL_ASSEMBLY)
                    SetParameter(i, fSubParameter, true);
            }
        }
        for (int i = boundary + 1; i < numIntervals; i++)
            channel.SetIntervalParameter(i, channel.GetIntervalParameter(i) - delta);
    }
}

/**
  \brief Scales the parameter of an interval boundary, keeping a minimum spacing from the take's ends.
  \param channel_number   The channel.
  \param interval         The interval.
  \param which_end        0 for its start, 1 for its end.
  \param scale            The scale factor.
  \param enforce_spacing  Whether to push the other boundaries apart as well.
  \return                 Whether the boundary moved.
*/
// 0x83935090
bool ICETake::ScaleParameter(int channel_number, unsigned short interval, int which_end, float scale, bool enforce_spacing)
{
    ICEChannel &channel = Channels[channel_number];
    if (channel.HasData())
    {
        int boundary = interval + which_end;
        if (boundary >= 0 && boundary < channel.GetNumIntervals())
        {
            // As in the binary, the spacing is the scale over the take's frame count (not one frame).
            float spacing = scale / (pTakeData->GetLength() * ICE::ICE_FPS);
            float oldParam = channel.GetIntervalParameter(boundary);
            float newParam = ICE::Clamp(oldParam * scale, boundary * spacing, 1.0f - (channel.GetNumIntervals() - boundary) * spacing);
            channel.SetIntervalParameter(boundary, newParam);
            if (enforce_spacing)
                channel.EnforceSpacing(boundary, spacing);
            return oldParam != newParam;
        }
    }
    return false;
}

/**
  \brief Copies the current interval of a channel, with its two keys, into a buffer take.
  \param buffer          The buffer take (resized to one interval).
  \param channel_number  The channel.
  \return                Whether there was an interval to copy.
*/
// 0x83941C08
bool ICETake::Copy(ICETake &buffer, int channel_number) const
{
    const ICEChannel &channel = Channels[channel_number];
    if (!channel.HasData())
        return false;
    unsigned short interval = channel.GetCurrentInterval();
    if (interval == ICE_INVALID_INTERVAL)
        return false;
    if (!buffer.SetSize(channel_number, 2, 1))
        return false;
    buffer.CopyKeys(channel_number, 0, *this, GetIntervalKey(channel_number, interval), 2);
    buffer.CopyIntervals(channel_number, 0, *this, interval, 1);
    return true;
}

/**
  \brief Copies the current interval of a channel, with the key at one of its ends, into a buffer take.
  \param buffer          The buffer take (resized to one interval).
  \param channel_number  The channel.
  \param which_end       0 for the key at the interval's start, 1 for the one at its end.
  \return                Whether there was an interval to copy.
*/
// 0x83941CF0
bool ICETake::Copy(ICETake &buffer, int channel_number, int which_end) const
{
    const ICEChannel &channel = Channels[channel_number];
    if (!channel.HasData())
        return false;
    unsigned short interval = channel.GetCurrentInterval();
    if (interval == ICE_INVALID_INTERVAL)
        return false;
    if (!buffer.SetSize(channel_number, 2, 1))
        return false;
    buffer.CopyKeys(channel_number, 0, *this, GetIntervalKey(channel_number, interval) + which_end, 1);
    buffer.CopyIntervals(channel_number, 0, *this, interval, 1);
    return true;
}

/**
  \brief Copies the value of one key element at an end of the current interval of a channel into a buffer take.
  \param buffer          The buffer take (resized to one interval).
  \param channel_number  The channel.
  \param which_end       0 for the key at the interval's start, 1 for the one at its end.
  \param element_number  The element.
  \return                Whether there was an interval to copy.
*/
// 0x83941DE8
bool ICETake::CopyElement(ICETake &buffer, int channel_number, int which_end, int element_number) const
{
    const ICEChannel &channel = Channels[channel_number];
    if (!channel.HasData())
        return false;
    unsigned short interval = channel.GetCurrentInterval();
    if (interval == ICE_INVALID_INTERVAL)
        return false;
    if (!buffer.SetSize(channel_number, 2, 1))
        return false;
    buffer.CopyKeyElement(channel_number, 0, element_number, *this, GetIntervalKey(channel_number, interval) + which_end);
    return true;
}

/**
  \brief Pastes a buffer take's interval, with its two keys, over the current interval of a channel.
  \param buffer          The buffer take.
  \param channel_number  The channel.
  \return                Whether there was an interval to paste over and one in the buffer.
*/
// 0x8393B9B8
bool ICETake::Paste(const ICETake &buffer, int channel_number)
{
    const ICEChannel &channel = Channels[channel_number];
    if (!channel.HasData())
        return false;
    unsigned short interval = channel.GetCurrentInterval();
    if (interval == ICE_INVALID_INTERVAL)
        return false;
    if (buffer.GetNumKeys(channel_number) < 2 || buffer.GetNumIntervals(channel_number) < 1)
        return false;
    CopyKeys(channel_number, GetIntervalKey(channel_number, interval), buffer, 0, 2);
    CopyIntervals(channel_number, interval, buffer, 0, 1);
    return true;
}

/**
  \brief Pastes a buffer take's first key over the key at one end of the current interval of a channel.
  \param buffer          The buffer take.
  \param channel_number  The channel.
  \param which_end       0 for the key at the interval's start, 1 for the one at its end.
  \return                Whether there was an interval to paste over and a key in the buffer.
*/
// 0x8393BA88
bool ICETake::Paste(const ICETake &buffer, int channel_number, int which_end)
{
    const ICEChannel &channel = Channels[channel_number];
    if (!channel.HasData())
        return false;
    unsigned short interval = channel.GetCurrentInterval();
    if (interval == ICE_INVALID_INTERVAL)
        return false;
    if (buffer.GetNumKeys(channel_number) < 1 || buffer.GetNumIntervals(channel_number) < 1)
        return false;
    CopyKeys(channel_number, GetIntervalKey(channel_number, interval) + which_end, buffer, 0, 1);
    return true;
}

/**
  \brief Pastes the value of one key element from a buffer take's first key over the key at one end of the current
         interval of a channel.
  \param buffer          The buffer take.
  \param channel_number  The channel.
  \param which_end       0 for the key at the interval's start, 1 for the one at its end.
  \param element_number  The element.
  \return                Whether there was an interval to paste over and a key in the buffer.
*/
// 0x8393BB40
bool ICETake::PasteElement(const ICETake &buffer, int channel_number, int which_end, int element_number)
{
    const ICEChannel &channel = Channels[channel_number];
    if (!channel.HasData())
        return false;
    unsigned short interval = channel.GetCurrentInterval();
    if (interval == ICE_INVALID_INTERVAL)
        return false;
    if (buffer.GetNumKeys(channel_number) < 1 || buffer.GetNumIntervals(channel_number) < 1)
        return false;
    CopyKeyElement(channel_number, GetIntervalKey(channel_number, interval) + which_end, element_number, buffer, 0);
    return true;
}

/**
  \brief Returns the slope of a key element's cubic at one key of the current interval: the change across the interval,
         blended for a cubic element with the neighbour's slope when the two share the key, times the tangent scale.
  \param element    The key element.
  \param channel    Its channel.
  \param interval   The interval.
  \param which_key  0 for its first key, 1 for its second.
  \return           The slope.
*/
// 0x8393BC00
float ICETake::GetSlope(int element, int channel, unsigned short interval, int which_key) const
{
    float slope = Cubics[element].GetValDesired() - Cubics[element].GetVal();
    bool cubic = false;
    int cubicLinear = TheICEElementManager.GetElementDescByIndex(element)->GetCubicLinear();
    if (cubicLinear != ICE_INVALID_ELEMENT)
        cubic = GetValue(cubicLinear, interval).Bool();
    if (cubic)
    {
        const ICEChannel &intervals = Channels[channel];
        unsigned short neighbour = interval + (which_key ? 1 : -1);
        unsigned short key = intervals.GetKeyIndex(interval) + which_key;
        if (neighbour == ICE::Clamp(neighbour, 0, intervals.GetNumIntervals() - 1))
        {
            unsigned short neighbourKey = intervals.GetKeyIndex(neighbour);
            if (key == neighbourKey + (which_key ^ 1))
            {
                // A neighbour sharing the key: blend in its slope, weighted by the interval sizes and scaled to this
                // interval's size.
                float neighbourSlope = GetValueFloat(element, neighbourKey + 1) - GetValueFloat(element, neighbourKey);
                float weight = 1.0f;
                float neighbourWeight = 0.0f;
                float size = intervals.GetIntervalSize(interval);
                float neighbourSize = intervals.GetIntervalSize(neighbour);
                float totalSize = neighbourSize + size;
                if (totalSize > ICE::ICE_SMALL_FLOAT)
                {
                    weight = neighbourSize / totalSize;
                    neighbourWeight = 1.0f - weight;
                }
                if (neighbourSize > ICE::ICE_SMALL_FLOAT)
                    neighbourWeight = (size / neighbourSize) * neighbourWeight;
                slope = neighbourSlope * neighbourWeight + weight * slope;
            }
        }
        float tangentScale = 1.0f;
        int tangentScaleElement = TheICEElementManager.GetElementDescByIndex(element)->GetTangentScale();
        if (tangentScaleElement != ICE_INVALID_ELEMENT)
            tangentScale = GetValueFloat(tangentScaleElement, key);
        return tangentScale * slope;
    }
    return slope;
}

/**
  \brief Moves one channel to a parameter: finds its interval, rebuilds the cubics of its key elements and the values of
         its interval elements when the interval changed (or when forced), and evaluates the key elements.
  \param channel_number  The channel.
  \param param           Position along the take (0..1).
  \param force_refresh   Whether to rebuild even when the interval did not change.
  \return                Whether the interval changed.
*/
// 0x8393BE80
bool ICETake::SetParameter(int channel_number, float param, bool force_refresh)
{
    ICEChannel &channel = Channels[channel_number];
    const ICEChannelDescription &description = ICEChannelDescriptions[channel_number];
    float start;
    float end;
    bool changed = channel.SetParameter(param, &start, &end);
    if (changed || force_refresh)
    {
        int numKeyElements = description.NumKeyElements;
        if (channel.HasData())
        {
            // Each key element's cubic runs between its values at the interval's two keys, with the slopes there.
            unsigned short interval = channel.GetCurrentInterval();
            unsigned short key = channel.GetKeyIndex(interval);
            for (int i = 0; i < numKeyElements; i++)
            {
                int element = description.KeyElements[i];
                Cubics[element].SetVal(GetValueFloat(element, key));
                Cubics[element].SetValDesired(GetValueFloat(element, key + 1));
                Cubics[element].SetDVal(GetSlope(element, channel_number, interval, 0));
                Cubics[element].SetDValDesired(GetSlope(element, channel_number, interval, 1));
                Cubics[element].MakeCoeffs();
            }
        }
        else
        {
            // No intervals: the key elements rest on their defaults.
            for (int i = 0; i < numKeyElements; i++)
            {
                int element = description.KeyElements[i];
                float value = TheICEElementManager.GetElementDescByIndex(element)->GetDefaultFloat();
                Cubics[element].SetValDesired(value);
                Cubics[element].SetVal(value);
                Cubics[element].SetDValDesired(0.0f);
                Cubics[element].SetDVal(0.0f);
                Cubics[element].MakeCoeffs();
            }
        }
        int numIntervalElements = description.NumIntervalElements;
        for (int i = 0; i < numIntervalElements; i++)
        {
            int element = description.IntervalElements[i];
            Values[element] = GetValue(element, channel.GetCurrentInterval());
        }
    }

    // The key elements' values at the parameter's position in the interval.
    float size = end - start;
#line 1505
    XCORE_ASSERT(size > ICE::ICE_SMALL_FLOAT);
    float t = (param - start) / size;
    for (int i = 0; i < description.NumKeyElements; i++)
    {
        int element = description.KeyElements[i];
        float value = Cubics[element].GetVal(t);
        if (TheICEElementManager.GetElementDescByIndex(element)->IsFloat())
            Values[element].Set(value);
        else
            Values[element].Set(ICE::RoundFloatToInt(value));
    }
    return changed;
}

/**
  \brief Moves the take to a parameter. An assembly take moves its assembly channel there, plays the sub-take of the
         current assembly interval from that interval's start position in it, and moves the other channels to the
         sub-take's parameter.
  \param param                    Position along the take (clamped to 0..1).
  \param force_refresh            Whether to update even when the parameter did not change.
  \param ignore_assembly_channel  Whether to play the take's own channels even when it has an assembly channel.
  \return                         Whether the assembly interval changed.
*/
// 0x8393DDD8
bool ICETake::SetParameter(float param, bool force_refresh, bool ignore_assembly_channel)
{
    bool changed = false;
    param = ICE::Clamp(param, 0.0f, 1.0f);
    if (force_refresh || fParameter != param)
    {
        fParameter = param;
        if (Channels[eICE_CHANNEL_ASSEMBLY].HasData() && !ignore_assembly_channel)
        {
            changed = SetParameter(eICE_CHANNEL_ASSEMBLY, param, force_refresh);
            if (GetValue(eICE_INTERVAL_CONTAINS_SUBTAKE).Bool())
            {
                // The sub-take plays from the interval's start position in it, at its own speed.
                SetSubTake(GetValue(eICE_INTERVAL_TAKE_NUMBER).SignedInt(), false);
                if (pSubTakeData != NULL)
                {
                    ICEValue takeStart = GetValue(eICE_INTERVAL_TAKE_START);
                    param = (param - Channels[eICE_CHANNEL_ASSEMBLY].GetIntervalStart()) * (pTakeData->GetLength() / pSubTakeData->GetLength())
                          + takeStart.Float();
                }
                SetSubParameter(param);
                for (int channel = 0; channel < eICE_NUM_CHANNELS; channel++)
                {
                    if (channel != eICE_CHANNEL_ASSEMBLY)
                        SetParameter(channel, fSubParameter, changed || force_refresh);
                }
            }
            else
            {
                // Nothing playing: no shake.
                Values[eICE_KEY_SHAKE_AMPLITUDE].Set(0.0f);
                Values[eICE_KEY_SHAKE_FREQUENCY].Set(0.0f);
            }
        }
        else
        {
            for (int channel = 0; channel < eICE_NUM_CHANNELS; channel++)
                SetParameter(channel, param, force_refresh);
        }
    }
    return changed;
}

/**
  \brief Plays another take of the take's group as the sub-take of the assembly channel.
  \param sub_take_number  Number of the take in the group.
  \param force_reset      Whether to move the sub-take's channels to its start when it changes.
*/
// 0x8393C338
void ICETake::SetSubTake(int sub_take_number, bool force_reset)
{
    ICEGroup *group = pTakeData->GetGroup();
    if (group != NULL && group->GetTakeNumber(pSubTakeData) != sub_take_number)
    {
        ICETakeData *subTake = group->GetTake(sub_take_number);
        if (subTake != NULL)
            SetDataPointers(subTake, true);
        if (force_reset)
            SetParameter(0.0f, true, true);
    }
}

/**
  \brief Finds a take of the group by number.
  \param n  The number.
  \return   The take data, or NULL.
*/
// 0x839385D0
ICETakeData *ICEGroup::GetTake(int n)
{
    ICETakeData *takeData = TakeList.GetNode(n);
    if (takeData != TakeList.EndOfList())
        return takeData;
    return NULL;
}

/**
  \brief Finds an assembly take of the group by number.
  \param n  The number.
  \return   The take data, or NULL.
*/
// 0x83938610
ICETakeData *ICEGroup::GetAssembly(int n)
{
    ICETakeData *takeData = AssemblyList.GetNode(n);
    if (takeData != AssemblyList.EndOfList())
        return takeData;
    return NULL;
}

/**
  \brief Returns the number of a take in the group.
  \param take_data  The take data.
  \return           Its number, or -1.
*/
// 0x83938650
int ICEGroup::GetTakeNumber(ICETakeData *take_data)
{
    int number = 0;
    for (ICETakeData *takeData = TakeList.GetHead(); takeData != TakeList.EndOfList(); takeData = takeData->GetNext())
    {
        if (takeData == take_data)
            return number;
        number++;
    }
    return -1;
}

/**
  \brief Returns the number of an assembly take in the group.
  \param assembly_take_data  The take data.
  \return                    Its number, or -1.
*/
// 0x83938688
int ICEGroup::GetAssemblyNumber(ICETakeData *assembly_take_data)
{
    int number = 0;
    for (ICETakeData *takeData = AssemblyList.GetHead(); takeData != AssemblyList.EndOfList(); takeData = takeData->GetNext())
    {
        if (takeData == assembly_take_data)
            return number;
        number++;
    }
    return -1;
}

/**
  \brief Adds a take data at the end of the group's takes.
  \param take_data  The take data.
*/
// 0x839386C0
void ICEGroup::AddTake(ICETakeData *take_data)
{
    take_data->SetGroup(this);
    TakeList.AddTail(take_data);
    NumTakes++;
}

/**
  \brief Adds a take data at the end of the group's assembly takes.
  \param assembly_take_data  The take data.
*/
// 0x839386F0
void ICEGroup::AddAssembly(ICETakeData *assembly_take_data)
{
    assembly_take_data->SetGroup(this);
    AssemblyList.AddTail(assembly_take_data);
    NumAssemblyTakes++;
}

/**
  \brief Writes the name of the group: its scene's (or generic group's) name, after its context's name.
  \param group_name            Receives the name.
  \param include_context_name  Whether to start with the context's name.
*/
// 0x8393C410
void ICEGroup::GetName(char *group_name, bool include_context_name)
{
    ICEContext *context = TheICEContextManager.GetContextByID(Context);
    if (context == NULL)
        return;
    if (include_context_name)
    {
        sprintf(group_name, "%s ", context->GetName());
        group_name += ICE::StrLen(group_name);
    }
    else
    {
        group_name[0] = '\0';
    }
    char sceneName[64];
    if (context->GetSceneBased())
    {
        TheICESceneManager->GetNameOfSceneHash(Handle, sceneName);
        sprintf(group_name, "%s", sceneName);
    }
    else
    {
        TheICEGenericManager->GetNameOfSceneHash(Handle, sceneName);
        sprintf(group_name, "%s", sceneName);
    }
}

/**
  \brief Writes the group's takes, then its assembly takes, as text (numbered on from the takes).
  \param file  The file.
*/
// 0x83941EC8
void ICEGroup::SaveData(_iobuf *file)
{
    int takeNumber = 0;
    for (ICETakeData *takeData = TakeList.GetHead(); takeData != TakeList.EndOfList(); takeData = takeData->GetNext())
    {
        ICE::User::FilePrintf(file, "\t\tTAKE:\n");
        takeData->SaveData(file, takeNumber);
        takeNumber++;
        ICE::User::FilePrintf(file, "\t\tENDTAKE:\n");
    }
    for (ICETakeData *takeData = AssemblyList.GetHead(); takeData != AssemblyList.EndOfList(); takeData = takeData->GetNext())
    {
        ICE::User::FilePrintf(file, "\t\tTAKE:\n");
        takeData->SaveData(file, takeNumber);
        takeNumber++;
        ICE::User::FilePrintf(file, "\t\tENDTAKE:\n");
    }
}

/**
  \brief Adds a copy of a take's data to the group's takes.
  \param take  The take.
*/
// 0x8393C530
void ICEGroup::AddTake(ICETake *take)
{
    ICETakeData *takeData = new ICETakeData(this);
    *takeData = *take->GetData();
    AddTake(takeData);
}

/**
  \brief Copies a take data over one of the group's takes. A take in loaded data cannot grow: when the new data is
         bigger, an allocated take data replaces it in the list.
  \param dest  The group's take.
  \param src   The data to copy.
*/
// 0x8393C5D8
void ICEGroup::SetTakeData(ICETakeData *dest, ICETakeData *src)
{
    if (!dest->IsAllocated() && dest->ComputeActualSize() < src->ComputeActualSize())
    {
        ICETakeData *takeData = new ICETakeData(this);
        TakeList.AddAfter(dest, takeData);
        TakeList.Remove(dest);
        dest = takeData;
    }
    *dest = *src;
}

/**
  \brief Copies a take data over one of the group's assembly takes. A take in loaded data cannot grow: when the new data
         is bigger, an allocated take data replaces it in the list.
  \param dest  The group's assembly take.
  \param src   The data to copy.
*/
// 0x8393C6B0
void ICEGroup::SetAssemblyData(ICETakeData *dest, ICETakeData *src)
{
    if (!dest->IsAllocated() && dest->ComputeActualSize() < src->ComputeActualSize())
    {
        ICETakeData *takeData = new ICETakeData(this);
        AssemblyList.AddAfter(dest, takeData);
        AssemblyList.Remove(dest);
        dest = takeData;
    }
    *dest = *src;
}

/**
  \brief Removes a take from the group (without freeing it), or removes all takes.
  \param take_data  The take data, or NULL for all (FlushTakes).
*/
// 0x8393C788
void ICEGroup::FlushTake(ICETakeData *take_data)
{
    if (take_data != NULL)
    {
        TakeList.Remove(take_data);
        NumTakes--;
    }
    else
    {
        FlushTakes();
    }
}

/**
  \brief Removes all takes from the group, freeing the allocated ones.
*/
// 0x83938720
void ICEGroup::FlushTakes()
{
    while (!TakeList.IsEmpty())
    {
        ICETakeData *takeData = TakeList.RemoveHead();
        if (takeData->IsAllocated())
            delete takeData;
    }
    NumTakes = 0;
}

/**
  \brief Removes and frees the group's allocated takes (the ones in loaded data stay).
*/
// 0x83938798
void ICEGroup::FlushAllocatedTakes()
{
    ICETakeData *takeData = TakeList.GetHead();
    while (takeData != TakeList.EndOfList())
    {
        ICETakeData *next = takeData->GetNext();
        if (takeData->IsAllocated())
        {
            TakeList.Remove(takeData);
            delete takeData;
            NumTakes--;
        }
        takeData = next;
    }
}

/**
  \brief Removes an assembly take from the group (without freeing it), or removes all assembly takes.
  \param assembly_take_data  The take data, or NULL for all (FlushAssemblyTakes).
*/
// 0x8393C7B8
void ICEGroup::FlushAssembly(ICETakeData *assembly_take_data)
{
    if (assembly_take_data != NULL)
    {
        AssemblyList.Remove(assembly_take_data);
        NumAssemblyTakes--;
    }
    else
    {
        FlushAssemblyTakes();
    }
}

/**
  \brief Removes all assembly takes from the group, freeing the allocated ones.
*/
// 0x839387F8
void ICEGroup::FlushAssemblyTakes()
{
    while (!AssemblyList.IsEmpty())
    {
        ICETakeData *takeData = AssemblyList.RemoveHead();
        if (takeData->IsAllocated())
            delete takeData;
    }
    NumAssemblyTakes = 0;
}

/**
  \brief Removes and frees the group's allocated assembly takes (the ones in loaded data stay).
*/
// 0x83938870
void ICEGroup::FlushAllocatedAssemblyTakes()
{
    ICETakeData *takeData = AssemblyList.GetHead();
    while (takeData != AssemblyList.EndOfList())
    {
        ICETakeData *next = takeData->GetNext();
        if (takeData->IsAllocated())
        {
            AssemblyList.Remove(takeData);
            delete takeData;
            NumAssemblyTakes--;
        }
        takeData = next;
    }
}
