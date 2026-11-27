// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::TransitMapCmdTranslator: Apt command translator of the transit (train) map: stations and the current one.

#include "transitmapcmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/bestates/trainstation/bestate_transitmap.h"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the HUD back-end states).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

AptNativeFunction *TransitMapCmdTranslator::psMethod_GetCurrentStation;
AptNativeFunction *TransitMapCmdTranslator::psMethod_GetNumStations;
AptNativeFunction *TransitMapCmdTranslator::psMethod_GetStationName;
AptNativeFunction *TransitMapCmdTranslator::psMethod_GetStationDescription;
AptNativeFunction *TransitMapCmdTranslator::psMethod_GetStationDistrict;

// 0x837F33E8
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void TransitMapCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(GetCurrentStation);
    APT_REGISTER_METHOD(GetNumStations);

    APT_REGISTER_METHOD(GetStationName);
    APT_REGISTER_METHOD(GetStationDescription);
    APT_REGISTER_METHOD(GetStationDistrict);
}

// 0x837F3510
/**
  \brief The station the player is at.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The station index as an integer.
*/
AptValue *TransitMapCmdTranslator::sMethod_GetCurrentStation(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_TransitMap *map = static_cast<Sk8::BackEndState_TransitMap *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_TransitMap));
    return AptValueFactory::CreateInteger(map->GetCurrentStation());
}

// 0x837F3550
/**
  \brief The number of stations.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *TransitMapCmdTranslator::sMethod_GetNumStations(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_TransitMap *map = static_cast<Sk8::BackEndState_TransitMap *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_TransitMap));
    return AptValueFactory::CreateInteger(map->GetNumStations());
}

// 0x837F3590
/**
  \brief A station's name.
  \param pThis    Unused.
  \param nParams  One: the station index (parameter 0).
  \return         The text as a string.
*/
AptValue *TransitMapCmdTranslator::sMethod_GetStationName(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_TransitMap *map = static_cast<Sk8::BackEndState_TransitMap *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_TransitMap));

    return AptValueFactory::CreateString(map->GetStationName(index));
}

// 0x837F35E0
/**
  \brief A station's description.
  \param pThis    Unused.
  \param nParams  One: the station index (parameter 0).
  \return         The text as a string.
*/
AptValue *TransitMapCmdTranslator::sMethod_GetStationDescription(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_TransitMap *map = static_cast<Sk8::BackEndState_TransitMap *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_TransitMap));

    return AptValueFactory::CreateString(map->GetStationDescription(index));
}

// 0x837F3630
/**
  \brief A station's district.
  \param pThis    Unused.
  \param nParams  One: the station index (parameter 0).
  \return         The text as a string.
*/
AptValue *TransitMapCmdTranslator::sMethod_GetStationDistrict(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_TransitMap *map = static_cast<Sk8::BackEndState_TransitMap *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_TransitMap));

    return AptValueFactory::CreateString(map->GetStationDistrict(index));
}

} // namespace FE
} // namespace Sk8
