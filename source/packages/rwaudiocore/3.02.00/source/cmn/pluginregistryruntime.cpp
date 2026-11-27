// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::PlugInRegistry: queries on a registered plug-in type's run-time and tool-side descriptions
/// (event parameters, parameter types, names, help, ranges and enums) and the registration of its tool-side data.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// Skate It's line info puts GetEventParameter in pluginregistryruntime.cpp (rwaudiocore 4.04.00); the other
/// functions follow it in one address run (UNPROVEN: EAAudioCore splits the tool-side getters into
/// pluginregistrytoolside.cpp, which neither 3.02 file list names). Definitions are in address order; the tool-side
/// getters of this version do not check for missing tool-side data.

#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Finds the description of a parameter of a plug-in event. A plug-in's parameter descriptions are its
         constructor parameters, then its attributes, then each event's parameters in event order.
  \param plugInHandle  The plug-in type.
  \param event         Index of the event.
  \param parameter     Index of the parameter within the event.
  \return              The parameter's run-time description.
*/
// 0x83146520
ParameterDescRunTime *PlugInRegistry::GetEventParameter(PlugInDescRunTime *plugInHandle, int event, int parameter)
{
    int eventParamDescIndex = 0;

    for (int i = 0; i < event; i++)
    {
        eventParamDescIndex += plugInHandle->pEventDescRunTime[i].numParameters;
    }

    eventParamDescIndex += (parameter + plugInHandle->numConstructorParameters + plugInHandle->numAttributes);

    return &plugInHandle->pParameterDescRunTime[eventParamDescIndex];
}

/**
  \brief Gets whether a parameter is an input or an output of the plug-in.
  \param parameterHandle  The parameter.
  \return                 Its direction.
*/
// 0x83146570
ParameterDirection PlugInRegistry::GetParameterDirection(ParameterDescRunTime *parameterHandle)
{
    return parameterHandle->parameterDirection;
}

/**
  \brief Gets the value type of a parameter.
  \param parameterHandle  The parameter.
  \return                 Its type.
*/
// 0x83146578
ParameterType PlugInRegistry::GetParameterType(ParameterDescRunTime *parameterHandle)
{
    return parameterHandle->parameterType;
}

/**
  \brief Gets the lowest value a parameter can ever take (its run-time limit).
  \param parameterHandle  The parameter.
  \return                 The minimum extreme value.
*/
// 0x83146580
double PlugInRegistry::GetParameterMinExtremeValue(ParameterDescRunTime *parameterHandle)
{
    return parameterHandle->minExtremeValue;
}

/**
  \brief Gets the highest value a parameter can ever take (its run-time limit).
  \param parameterHandle  The parameter.
  \return                 The maximum extreme value.
*/
// 0x83146588
double PlugInRegistry::GetParameterMaxExtremeValue(ParameterDescRunTime *parameterHandle)
{
    return parameterHandle->maxExtremeValue;
}

/**
  \brief Gets whether instances of a plug-in type accept any number of input channels.
  \param plugInHandle  The plug-in type.
  \return              True when the input channel count is variable.
*/
// 0x83146590
bool PlugInRegistry::IsVariableInputChannelsSupported(PlugInDescRunTime *plugInHandle)
{
    if (plugInHandle->isVariableInputChannels)
        return true;

    return false;
}

/**
  \brief Gets whether instances of a plug-in type can produce any number of output channels.
  \param plugInHandle  The plug-in type.
  \return              True when the output channel count is variable.
*/
// 0x831465A8
bool PlugInRegistry::IsVariableOutputChannelsSupported(PlugInDescRunTime *plugInHandle)
{
    if (plugInHandle->isVariableOutputChannels)
        return true;

    return false;
}

/**
  \brief Gets whether a voice may hold more than one plug-in of a type: only processing and standard plug-ins may
         repeat; a voice has one source, one rechannel and one resample stage.
  \param type  The plug-in type.
  \return      True when several plug-ins of the type are legal in one voice.
*/
// 0x831465C0
bool PlugInRegistry::AreMultiplePlugInsOfThisTypeLegal(PlugInType type)
{
    if ((type == PLUGINTYPE_INPUT_PROCESS) || (type == PLUGINTYPE_STANDARD))
    {
        return true;
    }

    return false;
}

/**
  \brief Restarts the enumeration of registered plug-in types at the head of the registry list.
*/
// 0x831465E0
void PlugInRegistry::EnumerateReset()
{
    mpEnumerator = mPlugInDescRunTimeList.GetHead();
}

/**
  \brief Gets the guid of the next registered plug-in type of the enumeration.
  \param pGuid  Receives the guid.
  \return       False when every plug-in type has been enumerated.
*/
// 0x831465F0
bool PlugInRegistry::EnumerateGuid(unsigned int *pGuid)
{
    // There are no more plug-ins to enumerate if we are at the end of the list.
    if (!mpEnumerator)
        return false;

    // Get the plug-in descriptor back from the list node pointer.
    PlugInDescRunTime *pPlugInDescRunTime = GetPlugInDescRunTimeFromNode(mpEnumerator);

    *pGuid = pPlugInDescRunTime->guid;

    // Advance to the next plug-in.
    mpEnumerator = mpEnumerator->GetNext();

    return true;
}

/**
  \brief Gets the help text of a plug-in type.
  \param plugInHandle  The plug-in type (its tool-side description must be registered).
  \return              The help text.
*/
// 0x83146628
const char *PlugInRegistry::GetPlugInHelp(PlugInDescRunTime *plugInHandle)
{
    return plugInHandle->pPlugInDescToolSide->help;
}

/**
  \brief Gets the C++ enumerator name of a plug-in event.
  \param plugInHandle  The plug-in type (its tool-side description must be registered).
  \param event         Index of the event.
  \return              The name.
*/
// 0x83146638
const char *PlugInRegistry::GetEventNameCppEnum(PlugInDescRunTime *plugInHandle, int event)
{
    return plugInHandle->pEventDescRunTime[event].pEventDescToolSide->pNameCppEnum;
}

/**
  \brief Gets the C++ name of the parameter struct of a plug-in event.
  \param plugInHandle  The plug-in type (its tool-side description must be registered).
  \param event         Index of the event.
  \return              The name.
*/
// 0x83146650
const char *PlugInRegistry::GetEventNameCppStruct(PlugInDescRunTime *plugInHandle, int event)
{
    return plugInHandle->pEventDescRunTime[event].pEventDescToolSide->pNameCppStruct;
}

/**
  \brief Gets the tool (SAF) name of a plug-in event.
  \param plugInHandle  The plug-in type (its tool-side description must be registered).
  \param event         Index of the event.
  \return              The name.
*/
// 0x83146668
const char *PlugInRegistry::GetEventNameSaf(PlugInDescRunTime *plugInHandle, int event)
{
    return plugInHandle->pEventDescRunTime[event].pEventDescToolSide->pNameSaf;
}

/**
  \brief Gets the help text of a plug-in event.
  \param plugInHandle  The plug-in type (its tool-side description must be registered).
  \param event         Index of the event.
  \return              The help text.
*/
// 0x83146680
const char *PlugInRegistry::GetEventHelp(PlugInDescRunTime *plugInHandle, int event)
{
    return plugInHandle->pEventDescRunTime[event].pEventDescToolSide->help;
}

/**
  \brief Gets the C++ name of a parameter.
  \param parameterHandle  The parameter (its tool-side description must be registered).
  \return                 The name.
*/
// 0x83146698
const char *PlugInRegistry::GetParameterNameCpp(ParameterDescRunTime *parameterHandle)
{
    return parameterHandle->pParameterDescToolSide->pNameCpp;
}

/**
  \brief Gets the tool (SAF) name of a parameter.
  \param parameterHandle  The parameter (its tool-side description must be registered).
  \return                 The name.
*/
// 0x831466A8
const char *PlugInRegistry::GetParameterNameSaf(ParameterDescRunTime *parameterHandle)
{
    return parameterHandle->pParameterDescToolSide->pNameSaf;
}

/**
  \brief Gets the help text of a parameter.
  \param parameterHandle  The parameter (its tool-side description must be registered).
  \return                 The help text.
*/
// 0x831466B8
const char *PlugInRegistry::GetParameterHelp(ParameterDescRunTime *parameterHandle)
{
    return parameterHandle->pParameterDescToolSide->help;
}

/**
  \brief Gets the units text of a parameter (this version stores it; EAAudioCore derives it from a unit enum).
  \param parameterHandle  The parameter (its tool-side description must be registered).
  \return                 The units text.
*/
// 0x831466C8
const char *PlugInRegistry::GetParameterUnits(ParameterDescRunTime *parameterHandle)
{
    return parameterHandle->pParameterDescToolSide->units;
}

/**
  \brief Gets the lowest value the tools offer for a parameter.
  \param parameterHandle  The parameter (its tool-side description must be registered).
  \return                 The minimum value.
*/
// 0x831466D8
double PlugInRegistry::GetParameterMinValue(ParameterDescRunTime *parameterHandle)
{
    return parameterHandle->pParameterDescToolSide->minValue;
}

/**
  \brief Gets the highest value the tools offer for a parameter.
  \param parameterHandle  The parameter (its tool-side description must be registered).
  \return                 The maximum value.
*/
// 0x831466E8
double PlugInRegistry::GetParameterMaxValue(ParameterDescRunTime *parameterHandle)
{
    return parameterHandle->pParameterDescToolSide->maxValue;
}

/**
  \brief Gets the default value of a parameter.
  \param parameterHandle  The parameter (its tool-side description must be registered).
  \return                 The default value.
*/
// 0x831466F8
double PlugInRegistry::GetParameterDefaultValue(ParameterDescRunTime *parameterHandle)
{
    return parameterHandle->pParameterDescToolSide->defaultValue;
}

/**
  \brief Gets the enum description of an enumerated parameter.
  \param parameterHandle  The parameter (its tool-side description must be registered).
  \return                 The enum description (0 for a parameter that is not an enum).
*/
// 0x83146708
EnumDesc *PlugInRegistry::GetParameterEnum(ParameterDescRunTime *parameterHandle)
{
    return parameterHandle->pParameterDescToolSide->pEnumDesc;
}

/**
  \brief Gets the number of members of an enum.
  \param enumHandle  The enum description.
  \return            The member count.
*/
// 0x83146718
int PlugInRegistry::GetEnumNumMembers(EnumDesc *enumHandle)
{
    return enumHandle->numMembers;
}

/**
  \brief Gets the name of an enum.
  \param enumHandle  The enum description.
  \return            The name.
*/
// 0x83146720
const char *PlugInRegistry::GetEnumName(EnumDesc *enumHandle)
{
    return enumHandle->name;
}

/**
  \brief Gets the help text of an enum.
  \param enumHandle  The enum description.
  \return            The help text.
*/
// 0x83146728
const char *PlugInRegistry::GetEnumHelp(EnumDesc *enumHandle)
{
    return enumHandle->help;
}

/**
  \brief Gets the tool (SAF) name of an enum member.
  \param enumHandle  The enum description.
  \param enumMember  Index of the member.
  \return            The name.
*/
// 0x83146730
const char *PlugInRegistry::GetEnumMemberNameSaf(EnumDesc *enumHandle, int enumMember)
{
    return enumHandle->pEnumMemberDesc[enumMember].pNameSaf;
}

/**
  \brief Gets the C++ name of an enum member.
  \param enumHandle  The enum description.
  \param enumMember  Index of the member.
  \return            The name.
*/
// 0x83146748
const char *PlugInRegistry::GetEnumMemberNameCpp(EnumDesc *enumHandle, int enumMember)
{
    return enumHandle->pEnumMemberDesc[enumMember].pNameCpp;
}

/**
  \brief Gets the help text of an enum member.
  \param enumHandle  The enum description.
  \param enumMember  Index of the member.
  \return            The help text.
*/
// 0x83146758
const char *PlugInRegistry::GetEnumMemberHelp(EnumDesc *enumHandle, int enumMember)
{
    return enumHandle->pEnumMemberDesc[enumMember].help;
}

/**
  \brief Gets the value of an enum member.
  \param enumHandle  The enum description.
  \param enumMember  Index of the member.
  \return            The value.
*/
// 0x83146770
int PlugInRegistry::GetEnumMemberValue(EnumDesc *enumHandle, int enumMember)
{
    return enumHandle->pEnumMemberDesc[enumMember].value;
}

/**
  \brief Links a plug-in type's tool-side descriptions to its run-time ones. The tool-side parameter array is in
         the run-time order: constructor parameters, attributes, then each event's parameters.
  \param pPlugInDescRunTime     The plug-in type.
  \param pParameterDescToolSide Its tool-side parameter descriptions.
  \param pEventDescToolSide     Its tool-side event descriptions, one per event.
*/
// 0x83146788
void PlugInRegistry::RegisterParameterDescToolSide(PlugInDescRunTime *pPlugInDescRunTime,
    ParameterDescToolSide *pParameterDescToolSide, EventDescToolSide *pEventDescToolSide)
{
    int paramIndex = 0;

    for (int i = 0; i < pPlugInDescRunTime->numConstructorParameters; i++)
    {
        pPlugInDescRunTime->pParameterDescRunTime[paramIndex].pParameterDescToolSide =
            &pParameterDescToolSide[paramIndex];
        paramIndex++;
    }

    for (int i = 0; i < pPlugInDescRunTime->numAttributes; i++)
    {
        pPlugInDescRunTime->pParameterDescRunTime[paramIndex].pParameterDescToolSide =
            &pParameterDescToolSide[paramIndex];
        paramIndex++;
    }

    for (int i = 0; i < pPlugInDescRunTime->numEvents; i++)
    {
        pPlugInDescRunTime->pEventDescRunTime[i].pEventDescToolSide = &pEventDescToolSide[i];

        for (int j = 0; j < pPlugInDescRunTime->pEventDescRunTime[i].numParameters; j++)
        {
            pPlugInDescRunTime->pParameterDescRunTime[paramIndex].pParameterDescToolSide =
                &pParameterDescToolSide[paramIndex];
            paramIndex++;
        }
    }
}

} // namespace core
} // namespace audio
} // namespace rw
