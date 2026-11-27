// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Online challenges: lookup of the challenges by type and world file, and the network event listener.

#include "challengeonlinemanager.h"

#include "be/be_players.h"
#include "challenge/locationmanager.h"
#include "challenge/sk8challengesystem.h"
#include "EASTL/algorithm.h"
#include "generated/attribsys/classes/challenges.h"
#include "net/net.h"
#include "net/netoutputevent.h"
#include "net/NetUtil.h"
#include "scaffold/attrib/attribsysutils.h"
#include "util/menu/enumtagparser.h"
#include "xcore/impl/print.h"
#include "xcore/impl/util.h"

namespace Sk8 {
namespace Challenge {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;
typedef SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> > NetworkSingleton;

// 0x829EB298
ChallengeOnlineManager::ChallengeOnlineManager()
{
}

/**
  \brief Starts listening to the network's output events.
*/
// 0x829F08B8
void ChallengeOnlineManager::Init()
{
    NetworkSingleton::Get().RegisterListener(this);
}

/**
  \brief Stops listening to the network's output events.
*/
// 0x829F0940
void ChallengeOnlineManager::DeInit()
{
    NetworkSingleton::Get().UnregisterListener(this);
}

/**
  \brief Lists the challenges of a type that can be played online.
  \param challengeType  The challenge type wanted.
  \param challengeKeys  Filled with the collection keys of the matching challenges.
  \return               The number of matching challenges.
*/
// 0x829FB448
const int ChallengeOnlineManager::GetOnlineChallengesByType(eChallengeTypes challengeType, eastl::vector<unsigned __int64,eastl::allocator> &challengeKeys)
{
    AttribSysUtils::GetLeafCollections(Attrib::Gen::challenges::ClassKey(), challengeKeys);

    eastl::vector<unsigned __int64,eastl::allocator>::iterator it = challengeKeys.begin();
    while (it != challengeKeys.end())
    {
        Attrib::Gen::challenges challenge(*it, 0);
        if (challenge.AvailableOnline() && challenge.ChallengeType() == challengeType)
            ++it;
        else
            it = challengeKeys.erase(it);
    }

    return challengeKeys.size();
}

/**
  \brief Creates the predicate.
  \param location  The location name to look for.
*/
// 0x829E75F8
FindLocation::FindLocation(const char *location)
    : mLocation(location)
{
}

/**
  \brief Tells whether a location name is the one looked for.
  \param loc  The location name.
  \return     true when it equals the name the predicate was made with.
*/
// 0x829F09C8
bool FindLocation::operator()(const eastl::basic_string<char,eastl::allocator> *loc) const
{
    return *loc == mLocation;
}

/**
  \brief Keeps only the challenges whose start location is in a world file's location table.
  \param challengesKeys  The collection keys of the challenges; the others are erased (the order is not kept).
  \param worldFile       The world file whose locations are allowed.
  \return                The number of challenges kept.
*/
// 0x82A021E0
const int ChallengeOnlineManager::FilterChallengesByWorldFile(eastl::vector<unsigned __int64,eastl::allocator> &challengesKeys, const char *worldFile)
{
    eastl::basic_string<char,eastl::allocator> locationFile;
    Sk8::cLocationManager::GenerateLocationFileName(locationFile, worldFile);

    // the location names of the world file
    eastl::vector<eastl::basic_string<char,eastl::allocator> *,eastl::allocator> locations;
    Sk8::MenuUtil::cEnumTagParser<eastl::basic_string<char,eastl::allocator> > parser(locationFile.c_str(), "LocationTable", "Location", locations);

    eastl::vector<unsigned __int64,eastl::allocator>::iterator it = challengesKeys.begin();
    while (it != challengesKeys.end())
    {
        Attrib::Gen::challenges challenge(*it, 0);
        if (eastl::find_if(locations.begin(), locations.end(), FindLocation(challenge.Location().LocationName)) == locations.end())
            it = xcore::vector_eraseback(challengesKeys, it);
        else
            ++it;
    }

    eastl::for_each(locations.begin(), locations.end(), xcore::DeleteItem());
    return challengesKeys.size();
}

/**
  \brief Finds the local player's slot in an online game.
  \return  The player index whose peer id is the local user's, 0 when not online or not found.
*/
// 0x829F09E0
const int ChallengeOnlineManager::GetLocalPlayerIndex()
{
    // the back end's player slots (the ghost skater's slot is not one of them)
    enum { kPlayerSlotCount = 6 };

    int localPlayerIndex = 0;
    if (GetIsOnlineMode())
    {
        const BE::PlayersBackEnd *players = static_cast<const BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
        for (int playerIndex = 0; playerIndex < kPlayerSlotCount; ++playerIndex)
        {
            if (players->GetPlayerType(playerIndex) == BE::PT_Human && players->GetPlayerPeerID(playerIndex) == Sk8::Net::GetLocalPeerID())
            {
                localPlayerIndex = playerIndex;
                break;
            }
        }
    }

    return localPlayerIndex;
}

/**
  \brief Tells whether a challenge type is a race.
  \param challengeType  The challenge type.
  \return               true for the spot race and the death race.
*/
// 0x829E7608
const bool GetIsRaceTypeChallege(eChallengeTypes challengeType)
{
    static eChallengeTypes RaceChallengeTypes[] = { eChallengeTypes_SpotRace, eChallengeTypes_DeathRace };

    bool isRace = false;
    for (int i = 0; i < (int)(sizeof(RaceChallengeTypes) / sizeof(RaceChallengeTypes[0])); ++i)
    {
        if (challengeType == RaceChallengeTypes[i])
        {
            isRace = true;
            break;
        }
    }

    return isRace;
}

// 0x829E7658
void ChallengeOnlineManager::Update()
{
}

/**
  \brief Network output event listener: updates the online challenge status when players join or
         leave the game, or when the local player is disconnected.
  \param event  The network event.
*/
// 0x829F0AF0
void ChallengeOnlineManager::OnEvent(const Sk8::Net::OutputEvent &event)
#line 151
{
    switch (event.mType)
    {
    case Sk8::Net::OE_PlayerLeave:
        {
            // a remote player left the game: its challenge slot is freed
            const Sk8::Net::OutputEvent_PlayerLeave &leaveEvent = static_cast<const Sk8::Net::OutputEvent_PlayerLeave &>(event);
            const BE::PlayersBackEnd *players = static_cast<const BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
            const int playerIndex = players->GetPlayerIndexByPeerID(leaveEvent.mPlayer.userId);

            XCORE_PRINT("Challenge", "player %i left game!\n", playerIndex);
            if (playerIndex >= 0)
            {
                SimulationSingleton::Get().GetChallengeSys().GetChallengeStatus().SkaterLeaveOnlineGame(playerIndex);
            }
        }
        break;

    case Sk8::Net::OE_PlayerJoin:
        {
            // a remote player joined the game: it takes part in the challenge
            const Sk8::Net::OutputEvent_PlayerJoin &joinEvent = static_cast<const Sk8::Net::OutputEvent_PlayerJoin &>(event);
            const BE::PlayersBackEnd *players = static_cast<const BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
            const int playerIndex = players->GetPlayerIndexByPeerID(joinEvent.mPlayer.userId);

#line 178
            XCORE_PRINT("Challenge", "player %i join game!\n", playerIndex);
            if (playerIndex >= 0)
            {
                SimulationSingleton::Get().GetChallengeSys().GetChallengeStatus().SkaterJoinOnlineGame(playerIndex);
            }
        }
        break;

    case Sk8::Net::OE_Disconnected:
        {
            // the local player lost the connection: the online challenge is over for this
            // machine
            XCORE_PRINT("Challenge", "local player discconected game!\n");
            SimulationSingleton::Get().GetChallengeSys().GetChallengeStatus().PlayerDisconnectOnlineGame();
        }
        break;

    default:
        break;
    }
}

// 0x829E7660
void ChallengeOnlineManager::OnMessage(const Sk8::Net::Ptr<Sk8::Net::Message> &message, __int64 srcId)
{
}

} // namespace Challenge
} // namespace Sk8
