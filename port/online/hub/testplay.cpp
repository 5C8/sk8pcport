// port/online/hub/testplay.cpp - TEST ONLY: SK8_ONLINE_TEST_PLAY=<challenge type>[:private][@<n>] enters an online game
// once signed in, as the debug front end's Play Now does (DebugOnlineMenu::onCommand): the type's first (or n-th, from 0)
// online challenge in BAM, public or private; SK8_ONLINE_TEST_PLAY=quick as its Quick Match does (StateOnlinePlayNow::DoQuickMatch, the
// Sidekick's Quick Match). For runs without a pad (docs/online/README.md, "Testing").

#include "hub_internal.h"

#include "challenge/online/challengeonlinemanager.h"
#include "fe/fe.h"
#include "generated/attribsys/classes/challenge_messagehandlers.h"
#include "generated/attribsys/classes/challenge_states.h"
#include "generated/attribsys/classes/challenges.h"
#include "fe/systemhud.hpp"
#include "main/flow/flowman.h"
#include "main/flow/flowmessages.h"
#include "main/sk8appman.h"
#include "net/NetUtil.h"
#include "netchallenge.h"
#include "sk8pc/log.h"

#include <stdlib.h>
#include <string.h>

namespace Sk8Online {

namespace {

const char *Text(const char *text)
{
    return text != NULL ? text : "-";
}

// TEST ONLY: SK8_ONLINE_TEST_GRAPHS=<file> writes every online challenge's state graph there, a line a handler:
// "<net type> <challenge> <key> <world> | <state> | <message> h_<handler key>".
void DumpOnlineGraphs()
{
    char path[260] = { 0 };
    const DWORD n = GetEnvironmentVariableA("SK8_ONLINE_TEST_GRAPHS", path, sizeof(path));
    if (n == 0 || n >= sizeof(path))
        return;
    FILE *out = fopen(path, "w");
    if (out == NULL)
        return;
    unsigned int challenges = 0;
    for (int netType = 0; netType < Sk8::Net::Challenge_Count; ++netType)
    {
        eastl::vector<unsigned __int64> keys;
        Sk8::Challenge::ChallengeOnlineManager::GetOnlineChallengesByType(
            Sk8::Net::GetSk8ChallengeType(static_cast<Sk8::Net::ChallengeType>(netType)), keys);
        for (size_t k = 0; k < keys.size(); ++k)
        {
            Attrib::Gen::challenges challenge(keys[k], 0);
            ++challenges;
            for (unsigned int s = 0; s < challenge.Num_StateNodes(); ++s)
            {
                Attrib::Gen::challenge_states state(challenge.StateNodes(s), 0);
                for (unsigned int h = 0; h < state.Num_MessageHandlers(); ++h)
                {
                    Attrib::Gen::challenge_messagehandlers handler(state.MessageHandlers(h), 0);
                    fprintf(out, "%d %s %llu %s | %s | %s h_%016llX\n", netType, Text(challenge.Name()), keys[k], Text(challenge.LocationID()),
                            Text(state.Name()), Text(handler.Name()), handler.GetBase().GetCollection());
                }
            }
        }
    }
    fclose(out);
    sk8pc::Logf("[online] test graphs: %u online challenges written to %s\n", challenges, path);
}

} // namespace

void TestPlay()
{
    static bool graphsDumped = false;
    if (!graphsDumped)
    {
        graphsDumped = true;
        DumpOnlineGraphs();
    }
    static bool done = false;
    if (done)
        return;
    char value[32] = { 0 };
    const DWORD n = GetEnvironmentVariableA("SK8_ONLINE_TEST_PLAY", value, sizeof(value));
    if (n == 0 || n >= sizeof(value))
    {
        done = true;
        return;
    }
    done = true;

    const bool quickMatch = strcmp(value, "quick") == 0;
    const Sk8::Net::ChallengeType type = quickMatch ? Sk8::Net::Challenge_OnlineFreeSkate : static_cast<Sk8::Net::ChallengeType>(atoi(value));
    const bool isPrivate = strstr(value, ":private") != NULL;
    eastl::vector<unsigned __int64> keys;
    Sk8::Challenge::ChallengeOnlineManager::GetOnlineChallengesByType(Sk8::Net::GetSk8ChallengeType(type), keys);
    Sk8::Challenge::ChallengeOnlineManager::FilterChallengesByWorldFile(keys, "BAM");
    if (keys.empty())
    {
        sk8pc::Logf("[online] test play: no online challenge of type %d in BAM\n", static_cast<int>(type));
        return;
    }
    // "@<n>": the type's n-th online challenge in BAM (from 0) instead of its first.
    const char *at = strchr(value, '@');
    const unsigned int pick = at != NULL ? static_cast<unsigned int>(atoi(at + 1)) : 0u;
    for (unsigned int i = 0; i < keys.size(); ++i)
    {
        Attrib::Gen::challenges challenge(keys[i], 0);
        sk8pc::Logf("[online] test play: challenge %u of the type: %s (%llu)%s\n", i, Text(challenge.Name()), keys[i], i == pick ? ", played" : "");
    }
    if (pick >= keys.size())
    {
        sk8pc::Logf("[online] test play: the type has no challenge %u in BAM\n", pick);
        return;
    }
    if (pick != 0)
        keys[0] = keys[pick];

    SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> >::Get().LoadCoreComponents();
    XenonSystemHudMonitor::SetUserIndex(0);
    Sk8::Flow::StateMessage_EnterOnlineGame *enter = new (kMemCategory_System, "FlowMessage", 1) Sk8::Flow::StateMessage_EnterOnlineGame();
    enter->mChallengeKey = keys[0];
    enter->mChallengeType = type;
    enter->mDevVersion = false;
    enter->mWorldFile = "BAM";
    enter->mIsQuickMatch = quickMatch;
    enter->mIsPrivate = isPrivate;
    enter->mIsRanked = false;
    Sk8::SK8App->GetFlowMan().SendMessage(enter);
    if (quickMatch)
        sk8pc::Logf("[online] test play: quick match\n");
    else
        sk8pc::Logf("[online] test play: challenge type %d, %s game\n", static_cast<int>(type), isPrivate ? "private" : "public");
}

} // namespace Sk8Online
