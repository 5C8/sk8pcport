// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::PlugInRegistry: the registry of run-time plug-in types (a list of PlugInDescRunTime keyed by
/// guid) and the queries on a plug-in type's constructor parameters, attributes and events.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the rwaudiocore 4.04.00 line numbers of the Skate 2 PDB and the Skate It DWARF
/// where they exist and the binary's emission runs otherwise, and the names of locals are reconstructions.

#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Creates the plug-in registry of a system.
  \param pSystem  The audio system.
  \return         The registry, or 0 when the allocation failed.
*/
// 0x8316D910
PlugInRegistry *PlugInRegistry::CreateInstance(System *pSystem)
{
    PlugInRegistry *pThis;
    pSystem->New2(&pThis, 0);
    if (!pThis)
        return 0;

    pThis->mpSystem = pSystem;
    pThis->mpEnumerator = 0;
    pThis->mCurrentRegistryIndex = 0;
    return pThis;
}

/**
  \brief Frees the registry. The registered descriptors are static data of the plug-ins and stay as they are.
*/
// 0x8316D9A0
void PlugInRegistry::Release()
{
    mpSystem->Delete(this);
}

/**
  \brief Finds a registered plug-in type.
  \param guid  The plug-in type's guid.
  \return      Its descriptor, or 0 when no type with that guid is registered.
*/
// 0x83146418
PlugInDescRunTime *PlugInRegistry::GetPlugInHandle(unsigned int guid)
{
    ListNode *pNext = mPlugInDescRunTimeList.GetHead();
    while (pNext)
    {
        PlugInDescRunTime *pPlugInDescRunTime = GetPlugInDescRunTimeFromNode(pNext);
        pNext = pNext->GetNext();
        if (pPlugInDescRunTime->guid == guid)
            return pPlugInDescRunTime;
    }
    return 0;
}

/**
  \brief Registers a plug-in type, unless one with the same guid is registered already.
  \param pPlugInDescRunTime  The plug-in type's descriptor; it gets the next registry index.
  \return                    The registered descriptor with that guid (pPlugInDescRunTime, or the one
                            registered before).
*/
// 0x83146448
PlugInDescRunTime *PlugInRegistry::RegisterPlugInRunTime(PlugInDescRunTime *pPlugInDescRunTime)
{
    PlugInDescRunTime *pRegistered = GetPlugInHandle(pPlugInDescRunTime->guid);
    if (pRegistered)
        return pRegistered;

    mPlugInDescRunTimeList.Push(reinterpret_cast<ListNode *>(&pPlugInDescRunTime->listNode));
    pPlugInDescRunTime->registryIndex = mCurrentRegistryIndex++;
    return pPlugInDescRunTime;
}

/**
  \brief Name of a plug-in type.
  \param plugIn  The plug-in type.
  \return        Its name.
*/
// 0x831464C8
const char *PlugInRegistry::GetPlugInName(PlugInDescRunTime *plugIn)
{
    return plugIn->name;
}

/**
  \brief Number of constructor parameters of a plug-in type.
  \param plugIn  The plug-in type.
  \return        The number of constructor parameters.
*/
// 0x831464D0
int PlugInRegistry::GetNumConstructorParameters(PlugInDescRunTime *plugIn)
{
    return plugIn->numConstructorParameters;
}

/**
  \brief A constructor parameter of a plug-in type: the first entries of its parameter descriptions.
  \param plugIn  The plug-in type.
  \param index   The constructor parameter.
  \return        Its description.
*/
// 0x831464D8
ParameterDescRunTime *PlugInRegistry::GetConstructorParameter(PlugInDescRunTime *plugIn, int index)
{
    return &plugIn->pParameterDescRunTime[index];
}

/**
  \brief Number of attributes of a plug-in type.
  \param plugIn  The plug-in type.
  \return        The number of attributes.
*/
// 0x831464E8
int PlugInRegistry::GetNumAttributes(PlugInDescRunTime *plugIn)
{
    return plugIn->numAttributes;
}

/**
  \brief An attribute of a plug-in type: its parameter descriptions follow the constructor parameters.
  \param plugIn  The plug-in type.
  \param index   The attribute.
  \return        Its description.
*/
// 0x831464F0
ParameterDescRunTime *PlugInRegistry::GetAttribute(PlugInDescRunTime *plugIn, int index)
{
    return &plugIn->pParameterDescRunTime[plugIn->numConstructorParameters + index];
}

/**
  \brief Number of events of a plug-in type.
  \param plugIn  The plug-in type.
  \return        The number of events.
*/
// 0x83146508
int PlugInRegistry::GetNumEvents(PlugInDescRunTime *plugIn)
{
    return plugIn->numEvents;
}

/**
  \brief Number of parameters of an event of a plug-in type.
  \param plugIn      The plug-in type.
  \param eventIndex  The event.
  \return            The number of parameters.
*/
// 0x83146510
int PlugInRegistry::GetNumParameters(PlugInDescRunTime *plugIn, int eventIndex)
{
    return plugIn->pEventDescRunTime[eventIndex].numParameters;
}

} // namespace core
} // namespace audio
} // namespace rw
