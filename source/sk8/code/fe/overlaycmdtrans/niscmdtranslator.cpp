// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::NISCmdTranslator: Apt command translator of the in-game cinematic (NIS) overlay: the pro's bio card (name,
/// hometown, stance) and the sponsor logos to load.

#include "niscmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/be_nis.h"
#include "be/bestates/bestate_manager.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "be/bestates/common/bestate_nis.h"
#include "sim/sim.h"
#include "challenge/stategraph/activity.h"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the HUD back-end states).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

AptNativeFunction *NISCmdTranslator::psMethod_GetProInfo;
AptNativeFunction *NISCmdTranslator::psMethod_GetLogosToLoad;
AptNativeFunction *NISCmdTranslator::psMethod_LogosReady;

// 0x837F3988
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void NISCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(GetProInfo);
    APT_REGISTER_METHOD(GetLogosToLoad);
    APT_REGISTER_METHOD(LogosReady);
}

// 0x837F3A48
/**
  \brief The bio card of the pro the cinematic introduces: the tutorial's pro (by challenge name) or the pro challenge's pro.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An array of name, hometown and stance strings; debug placeholders outside tutorial and pro challenges.
*/
#line 17
AptValue *NISCmdTranslator::sMethod_GetProInfo(AptValue *pThis, int nParams)
{
    Sk8::Challenge::eChallengeTypes challengeType = Sk8::BE::MissionBackEndManager::GetActiveMissionType();
    Sk8::BE::NISBackEnd *be_nis = static_cast<Sk8::BE::NISBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_NIS));
    Sk8::Challenge::eProChallengePros pro = Sk8::Challenge::eProChallengePros_Count;
    AptValue *values[3];

    if (challengeType == Sk8::Challenge::eChallengeTypes_Tutorial)
    {
        unsigned __int64 key = Sk8::BE::MissionBackEndManager::GetActiveMissionKey();
        ChallengeRuntime::cActivity *pActivity = TheSimulation::Get().GetChallengeSys().GetActivityManager().GetChallenge(key);
        XCORE_ASSERT(pActivity);

        // Each tutorial challenge is hosted by its own pro.
        if (rw::core::stdc::StringCompare(pActivity->Name(), "fp_u3_tutorial03") == 0)
        {
            pro = Sk8::Challenge::eProChallengePro_Way;
        }
        else if (rw::core::stdc::StringCompare(pActivity->Name(), "fp_u3_tutorial04") == 0)
        {
            pro = Sk8::Challenge::eProChallengePro_Haslam;
        }
        else if (rw::core::stdc::StringCompare(pActivity->Name(), "fp_u3_tutorial01") == 0)
        {
            pro = Sk8::Challenge::eProChallengePro_Dill;
        }
        else if (rw::core::stdc::StringCompare(pActivity->Name(), "fp_u3_tutorial02") == 0)
        {
            pro = Sk8::Challenge::eProChallengePro_Rodriquez;
        }
        else
        {
            pro = Sk8::Challenge::eProChallengePro_Caroll;
        }
    }
    else if (challengeType == Sk8::Challenge::eChallengeTypes_Pro)
    {
        unsigned __int64 key = Sk8::BE::MissionBackEndManager::GetActiveMissionKey();

        ChallengeRuntime::cActivity *pActivity = TheSimulation::Get().GetChallengeSys().GetActivityManager().GetChallenge(key);
        XCORE_ASSERT(pActivity);

        pro = pActivity->ProChallengePros();

        // Dyrdek challenge: the second bio shown is Boykin.
        Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Get();
        Sk8::BackEndState_NIS *bestateNIS = static_cast<Sk8::BackEndState_NIS *>(be.GetBackEndState(eSk8HUDState_NIS));
        if (pro == Sk8::Challenge::eProChallengePro_Dyrdek && bestateNIS->GetNumBiosShown() == 1)
        {
            pro = Sk8::Challenge::eProChallengePro_Boykin;
        }
    }
    else
    {
        values[0] = AptValueFactory::CreateString("#Bad Pro");
        values[1] = AptValueFactory::CreateString("#Brooklyn, NY");
        values[2] = AptValueFactory::CreateString("#Goofy");
        return AptValueFactory::CreateArray(3, values);
    }

    values[0] = AptValueFactory::CreateString(be_nis->GetProName(pro));
    values[1] = AptValueFactory::CreateString(be_nis->GetHometown(pro));
    if (be_nis->GetIsGoofy(pro))
        values[2] = AptValueFactory::CreateString("ID_CHEAT_PRODETAIL_GOOFY");
    else
        values[2] = AptValueFactory::CreateString("ID_CHEAT_PRODETAIL_REGULAR");

    return AptValueFactory::CreateArray(3, values);
}

// 0x837F3D58
/**
  \brief The sponsor logos the cinematic needs.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An array of the sponsor ids; undefined when there are none.
*/
AptValue *NISCmdTranslator::sMethod_GetLogosToLoad(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Get();
    Sk8::BackEndState_NIS *beNIS = static_cast<Sk8::BackEndState_NIS *>(be.GetBackEndState(eSk8HUDState_NIS));

    const eastl::vector<int> &sponsorIds = beNIS->GetSponsorIds();

    const int size = sponsorIds.size();
    AptValue **pValues = NULL;
    AptValue *retVal = NULL;

    if (size > 0)
    {
        pValues = new (kMemCategory_FE, "Apt-Param", EA::Allocator::MEM_PERM) AptValue *[size];
        int i = 0;
        for (const int *iter = sponsorIds.begin(); iter != sponsorIds.end(); ++iter)
        {
            pValues[i++] = AptValueFactory::CreateInteger(*iter);
        }
        retVal = AptValueFactory::CreateArray(size, pValues);
        delete[] pValues;
    }
    else
    {
        retVal = AptValueFactory::CreateUndefined();
    }

    return retVal;
}

// 0x837F3EC0
/**
  \brief Tells the NIS state that the sponsor logos are loaded.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *NISCmdTranslator::sMethod_LogosReady(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Get();
    Sk8::BackEndState_NIS *beNIS = static_cast<Sk8::BackEndState_NIS *>(be.GetBackEndState(eSk8HUDState_NIS));

    beNIS->SponsorReady();

    return AptValueFactory::CreateUndefined();
}

} // namespace FE
} // namespace Sk8
