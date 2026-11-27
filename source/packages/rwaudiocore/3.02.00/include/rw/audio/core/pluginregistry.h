// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlugInRegistry: registry of the audio core's plug-ins and the descriptions of their parameters, events and enums.

#ifndef RW_AUDIO_CORE_PLUGINREGISTRY_H
#define RW_AUDIO_CORE_PLUGINREGISTRY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/plugins/packetplayer.h"

namespace rw {
namespace audio {
namespace core {

class System;

/// Registry of the plug-ins of the audio core: a list of PlugInDescRunTime found by guid (RegisterPlugInRunTime, the
/// standard and all plug-ins registered at start up, enumerated with EnumerateReset/EnumerateGuid) and the queries the
/// tools use on their descriptions: names, help, supported channel maps, constructor parameters, attributes, events
/// with their parameters, and enums with their members.
class PlugInRegistry
{
    typedef ParameterDescRunTime *ParameterHandle;
    typedef EnumDesc *EnumHandle;
    typedef PlugInDescRunTime *PlugInHandle;
public:
    /// Command that registers a plug-in at run time: its guid and the image (pointer and size) of its SPU ELF.
    struct RegisterPlugInRunTimeCommand : public Command
    {
        unsigned int guid;
        unsigned char *pSpuElf;
        unsigned int spuElfSize;
    };

private:
    ListQueue mPlugInDescRunTimeList;
    ListNode *mpEnumerator;
    System *mpSystem;
    unsigned char mCurrentRegistryIndex;

public:
    void RegisterStandardRunTimePlugIns();

    PlugInDescRunTime *GetPlugInHandle(unsigned int guid);

    PlugInDescRunTime *RegisterPlugInRunTime(PlugInDescRunTime *pPlugInDescRunTime);

    void RegisterAllPlugIns();

    void EnumerateReset();

    bool EnumerateGuid(unsigned int *guid);

    const char *GetPlugInName(PlugInDescRunTime *plugIn);

    const char *GetPlugInHelp(PlugInDescRunTime *plugIn);

    const ChannelMapPair *GetSupportedChannelMaps(PlugInDescRunTime *plugIn);

    bool IsChannelMapSupported(const ChannelMapPair *channelMaps, int numInputs, int numOutputs);

    bool IsVariableInputChannelsSupported(PlugInDescRunTime *plugIn);

    bool IsVariableOutputChannelsSupported(PlugInDescRunTime *plugIn);

    bool AreMultiplePlugInsOfThisTypeLegal(PlugInType type);

    int GetNumConstructorParameters(PlugInDescRunTime *plugIn);

    ParameterDescRunTime *GetConstructorParameter(PlugInDescRunTime *plugIn, int index);

    int GetNumAttributes(PlugInDescRunTime *plugIn);

    ParameterDescRunTime *GetAttribute(PlugInDescRunTime *plugIn, int index);

    int GetNumEvents(PlugInDescRunTime *plugIn);

    const char *GetEventNameSaf(PlugInDescRunTime *plugIn, int eventIndex);

    const char *GetEventNameCppEnum(PlugInDescRunTime *plugIn, int eventIndex);

    const char *GetEventNameCppStruct(PlugInDescRunTime *plugIn, int eventIndex);

    const char *GetEventHelp(PlugInDescRunTime *plugIn, int eventIndex);

    int GetNumParameters(PlugInDescRunTime *plugIn, int eventIndex);

    ParameterDescRunTime *GetEventParameter(PlugInDescRunTime *plugIn, int eventIndex, int parameterIndex);

    const char *GetParameterNameSaf(ParameterDescRunTime *parameter);

    const char *GetParameterNameCpp(ParameterDescRunTime *parameter);

    const char *GetParameterHelp(ParameterDescRunTime *parameter);

    ParameterType GetParameterType(ParameterDescRunTime *parameter);

    const char *GetParameterUnits(ParameterDescRunTime *parameter);

    ParameterDirection GetParameterDirection(ParameterDescRunTime *parameter);

    double GetParameterMinValue(ParameterDescRunTime *parameter);

    double GetParameterMaxValue(ParameterDescRunTime *parameter);

    double GetParameterMinExtremeValue(ParameterDescRunTime *parameter);

    double GetParameterMaxExtremeValue(ParameterDescRunTime *parameter);

    double GetParameterDefaultValue(ParameterDescRunTime *parameter);

    EnumDesc *GetParameterEnum(ParameterDescRunTime *parameter);

    int GetEnumNumMembers(EnumDesc *enumDesc);

    const char *GetEnumName(EnumDesc *enumDesc);

    const char *GetEnumHelp(EnumDesc *enumDesc);

    const char *GetEnumMemberNameSaf(EnumDesc *enumDesc, int memberIndex);

    const char *GetEnumMemberNameCpp(EnumDesc *enumDesc, int memberIndex);

    const char *GetEnumMemberHelp(EnumDesc *enumDesc, int memberIndex);

    int GetEnumMemberValue(EnumDesc *enumDesc, int memberIndex);

    static void RegisterParameterDescToolSide(PlugInDescRunTime *plugIn, ParameterDescToolSide *parameterDescToolSide, EventDescToolSide *eventDescToolSide);

private:
    friend class System;

    // 0x83128270
    PlugInRegistry()
    {
    }

    // not in the binary (inline, as in the rwaudiocore 2.11.00 reference)
    ~PlugInRegistry()
    {
    }

    static PlugInRegistry *CreateInstance(System *pSystem);

    void Release();

    // 0x83128288
    PlugInDescRunTime *GetPlugInDescRunTimeFromNode(ListNode *node)
    {
        // The node is the descriptor's listNode member.
        return reinterpret_cast<PlugInDescRunTime *>(reinterpret_cast<char *>(node) - offsetof(PlugInDescRunTime, listNode));
    }

    static int RegisterPlugInRunTimeHandler(Command *command);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINREGISTRY_H
