// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::OnlineFreeSkateMissionBackEnd: the online free skate mission back end; in a network game its
/// race HUD title and icon name the online challenge being played.

#include "be_onlinefreeskatemission.h"

#include "netattributes.h"
#include "netchallenge.h"
#include "be/be_game.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "Localizer/localizer.hpp"
#include "net/NetUtil.h"

enum
{
    kOnlineFreeSkateLocIdChallengeTitle = 0xDBB3EF87,  ///< Race HUD title format around an online challenge's name (label unknown).
    kOnlineFreeSkateTitleSize = 64                     ///< Buffer for the localized challenge name.
};

namespace Sk8 {
namespace BE {

#line 9
// 0x83898708
OnlineFreeSkateMissionBackEnd::OnlineFreeSkateMissionBackEnd() : BaseMissionBackEnd(Sk8::Challenge::eChallengeTypes_OnlineFreeSkate)
{
}



// 0x83898748
OnlineFreeSkateMissionBackEnd::~OnlineFreeSkateMissionBackEnd()
{
}

// 0x83898780
void OnlineFreeSkateMissionBackEnd::GrabDataFromDatabase()
{
}

// 0x83898788
const char *OnlineFreeSkateMissionBackEnd::GetRaceHUDTitle()
{
    GameBackEnd *gameBackEnd = static_cast<GameBackEnd *>(BackEndManager::GetInterface(BE_MODULE_GAME));
    if (gameBackEnd->GetIsNetworkGame())
    {
        Net::ChallengeType challengeType = Net::GetChallengeType(Net::GetAttributeValue(Net::Attribute_ChallengeType));

        unsigned int hash = EA::Localizer::LocalizerManager::StringHash(GetOnlineChallengeName(challengeType));

        // Localized strings start with a marker character: the texts passed on skip it.
        if (challengeType != Net::Challenge_OnlineFreeSkate)
        {
            char title[kOnlineFreeSkateTitleSize];
            EA::Localizer::LocalizerManager::FormatString(title, hash);
            unsigned int loc_id = kOnlineFreeSkateLocIdChallengeTitle;
            EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, loc_id, &title[1]);
        }
        else
        {
            EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, hash);
        }


        return &mScratchBuffer[1];
    }
    else
    {
        return BaseMissionBackEnd::GetRaceHUDTitle();
    }
}
// 0x83898850
const char *OnlineFreeSkateMissionBackEnd::GetIconString()
{
    GameBackEnd *gameBackEnd = static_cast<GameBackEnd *>(BackEndManager::GetInterface(BE_MODULE_GAME));
    if (gameBackEnd->GetIsNetworkGame())
    {
        Net::ChallengeType challengeType = Net::GetChallengeType(Net::GetAttributeValue(Net::Attribute_ChallengeType));
        Sk8::Challenge::eChallengeTypes eventType = Net::GetSk8ChallengeType(challengeType);


        if (eventType != Sk8::Challenge::eChallengeTypes_OnlineFreeSkate)
        {
            return Sk8::Challenge::gChallengeTemplate[eventType].mNoPathIcon;
        }
        else
        {
            return BaseMissionBackEnd::GetIconString();
        }
    }
    else
    {
        return BaseMissionBackEnd::GetIconString();
    }
}

} // namespace BE
} // namespace Sk8
