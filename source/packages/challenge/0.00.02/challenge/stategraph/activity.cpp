// (c) Electronic Arts. All Rights Reserved.
/// \file
/// ChallengeRuntime::cActivity: a challenge activity, its state graph, message dispatch and saved Lua variables.
#include "activity.h"

#include "activitystateallocator.h"
#include "messagehandler.h"
#include "state.h"
#include "challenge/challengedebugdumper.h"
#include "challenge/challengesystem.h"
#include "challenge/lua/luabindutil.h"
#include "challenge/lua/luamessagedeliveryinfo.h"
#include "challenge/lua/luapostoffice.h"
#include "eventsys/runtime/hermes.h"
#include "generated/eventsys/Events/ceventchangestate.h"
#include "generated/eventsys/messages/cmsgdebugkill.h"
#include "generated/eventsys/messages/cmsgdebuglose.h"
#include "generated/eventsys/messages/cmsgdebugwin.h"
#include "generated/eventsys/messages/cmsgrestartchallenge.h"
#include "generated/eventsys/messages/cmsgstateenter.h"
#include "generated/eventsys/messages/cmsgstateexit.h"
#include "generated/eventsys/messages/cmsgterminatechallenge.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/stringhash.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"
#include <string.h>
#if defined(SK8_PC)
#include "sk8pc/log.h"
#endif

namespace ChallengeRuntime {

#line 17
static cVarBoolRef kActivityVerbose("Challenge_ChallengeRuntime_Activity", "kActivityVerbose", "Verbose", false, NULL);

typedef eastl::fixed_map<unsigned __int64,cState *,512,1,eastl::less<unsigned __int64>,eastl::allocator> tStateMap;
typedef eastl::fixed_map<unsigned __int64,cMessageHandler *,512,1,eastl::less<unsigned __int64>,eastl::allocator> tMessageHandlerMap;

// The #line directives put the __LINE__ of the asserts and prints (and each function) on the original lines. Lua type
// checks are written expanded where an assert stringizes them (lua_upvalueindex(1) is -10003, LUA_TLIGHTUSERDATA 2), so
// that the assert text is the binary's.

/**
  \brief Binds the activity to its collection and builds its state graph from the shared state and handler maps.
  \param activityKey             Collection key of the activity (class challenges).
  \param stateHolder             Holder of the Lua state the scripts run in.
  \param activityStateAllocator  Store of the saved activity state blocks.
  \param updater                 Told when local messages are delivered.
  \param stateMap                States shared by all activities, by collection key.
  \param messageHandlerMap       Message handlers shared by all activities, by collection key.
*/
// 0x83786510
cActivity::cActivity(const unsigned __int64 &activityKey, ILuaStateHolder &stateHolder, IActivityStateAllocator &activityStateAllocator, IMessageDeliveryUpdater &updater, eastl::fixed_map<unsigned __int64,cState *,512,1,eastl::less<unsigned __int64>,eastl::allocator> &stateMap, eastl::fixed_map<unsigned __int64,cMessageHandler *,512,1,eastl::less<unsigned __int64>,eastl::allocator> &messageHandlerMap)
: Attrib::Gen::challenges(activityKey, 0)
, CurrentState(NULL)
, RegisteredState(NULL)
, VarsInLuaVM(false)
, Running(false)
, LuaStateHolder(stateHolder)
, ActivityStateAllocator(activityStateAllocator)
, Updater(updater)
#line 34
{

    XCORE_ASSERT(this->LuaStateHolder.GetLuaState() != 0);
    GatherStatesAndHandlers(stateMap, messageHandlerMap);
}

/**
  \brief Saves the variables of a persistent activity, then drops its handler registrations and state graph.
*/
// 0x83786670
cActivity::~cActivity()
#line 41
{
    if (Persistent())
    {
        SerializeVars(true);
    }

#line 46
    UnregisterMessageHandlers();
    RemoveStatesAndHandlers();
}

/**
  \brief Builds the state graph: every state of the activity's StateNodes and the message handlers of each state, taken
         from the shared maps or created and added to them.
  \param stateMap           States shared by all activities, by collection key.
  \param messageHandlerMap  Message handlers shared by all activities, by collection key.
*/
// 0x83785B98
void cActivity::GatherStatesAndHandlers(eastl::fixed_map<unsigned __int64,cState *,512,1,eastl::less<unsigned __int64>,eastl::allocator> &stateMap, eastl::fixed_map<unsigned __int64,cMessageHandler *,512,1,eastl::less<unsigned __int64>,eastl::allocator> &messageHandlerMap)
#line 52
{

    if (kActivityVerbose)
    {
        XCORE_PRINT("Challenge", "Gathering States for %s\n", Name());
    }


    RemoveStatesAndHandlers();


    for (unsigned int stateIndex = 0; stateIndex < Num_StateNodes(); ++stateIndex)
    {
        const Attrib::RefSpec &stateRef = StateNodes(stateIndex);
        cState *state;


        tStateMap::iterator stateIt = stateMap.find(stateRef.GetCollectionKey());
        if (stateIt != stateMap.end())
        {
            state = stateIt->second;
        }
        else
        {
            state = new cState(stateRef);
            stateMap[stateRef.GetCollectionKey()] = state;
        }

        XCORE_ASSERT(state != 0);
        XCORE_ASSERT_MSG(state->Name() != 0, "State index %d in Activity %s does not have a name", stateIndex, Name());


        if (kActivityVerbose)
        {
            XCORE_PRINT("Challenge", "---Adding State: %s\n", state->Name());
        }

        // The activity's handler list of the state: the state's MessageHandlers, in order.

        tMessageHandlerVector &stateHandlers = StateHandlerMapping[state];

        stateHandlers.clear();

        stateHandlers.reserve(state->Num_MessageHandlers());


        for (unsigned int handlerIndex = 0; handlerIndex < state->Num_MessageHandlers(); ++handlerIndex)
        {
            const Attrib::RefSpec &handlerRef = state->MessageHandlers(handlerIndex);
            cMessageHandler *messageHandler;

            tMessageHandlerMap::iterator handlerIt = messageHandlerMap.find(handlerRef.GetCollectionKey());
            if (handlerIt != messageHandlerMap.end())
            {
                messageHandler = handlerIt->second;
            }
            else
            {
                messageHandler = new cMessageHandler(handlerRef, LuaStateHolder, IgnoreHandlerExecuteDump());
                messageHandlerMap[handlerRef.GetCollectionKey()] = messageHandler;
            }

            XCORE_ASSERT(messageHandler != 0);


            if (kActivityVerbose)
            {
                XCORE_PRINT("Challenge", "-----Adding Handler: %s\n", messageHandler->Name());
            }


            stateHandlers.push_back(messageHandler);
        }
    }
}

/**
  \brief Empties the state graph (the states and handlers stay in the shared maps).
*/
// 0x83783100
void cActivity::RemoveStatesAndHandlers()
#line 130
{
    for (tStateToHandlers::iterator it = StateHandlerMapping.begin(); it != StateHandlerMapping.end(); ++it)
    {
        it->second.clear();
    }




    StateHandlerMapping.clear();
}

/**
  \brief Subscribes the activity, at the post office, to the messages the handlers of a state take (once per state).
  \param state  The state whose handlers to register.
*/
// 0x83786728
void cActivity::RegisterMessageHandlers(cState *state)
#line 144
{

    if (RegisteredState != state)
    {
#line 152
        if (RegisteredState != NULL)
        {
            UnregisterMessageHandlers();
        }

        XCORE_ASSERT(this->RegisteredState == 0);

        tStateToHandlers::iterator iterState;

#line 159
        iterState = StateHandlerMapping.find(state);
        XCORE_ASSERT(iterState != this->StateHandlerMapping.end());

        tMessageHandlerVector &stateHandlers = iterState->second;


        for (tMessageHandlerVector::iterator it = stateHandlers.begin(); it != stateHandlers.end(); ++it)
        {
            cMessageHandler *messageHandler = *it;
            cChallengeSystem::GetLuaPostOffice().RegisterHandler(messageHandler->MessageID(), this);
        }

        RegisteredState = state;
    }
}

/**
  \brief Unsubscribes the activity from the messages of the registered state's handlers.
*/
// 0x83786208
void cActivity::UnregisterMessageHandlers()
#line 176
{
    if (RegisteredState != NULL)
    {



        tStateToHandlers::iterator iterState;



#line 182
        iterState = StateHandlerMapping.find(RegisteredState);
        XCORE_ASSERT(iterState != this->StateHandlerMapping.end());

        tMessageHandlerVector &stateHandlers = iterState->second;


        for (tMessageHandlerVector::iterator it = stateHandlers.begin(); it != stateHandlers.end(); ++it)
        {
            cMessageHandler *messageHandler = *it;
            cChallengeSystem::GetLuaPostOffice().UnregisterHandler(messageHandler->MessageID(), this);
        }

        RegisteredState = NULL;
    }
}

/**
  \brief Finds a state of the graph by name.
  \param stateName  The state's Name.
  \return           The state, or NULL.
*/
// 0x8377F710
cState *cActivity::GetStateByName(const char *stateName)
#line 199
{
    XCORE_ASSERT(stateName != 0);
    unsigned int stateNameHash = stringhash32(stateName);
    return GetStateByName(stateNameHash);
}

/**
  \brief Finds a state of the graph by the stringhash32 of its name.
  \param stateNameHash  Hash of the state's Name.
  \return               The state, or NULL.
*/
// 0x8377E0E8
cState *cActivity::GetStateByName(unsigned int stateNameHash)
#line 207
{

    for (tStateToHandlers::iterator it = StateHandlerMapping.begin(); it != StateHandlerMapping.end(); ++it)
    {
        cState *state = it->first;
        const char *currentName = state->Name();

#line 213
        XCORE_ASSERT(currentName != 0);


        if (stateNameHash == stringhash32(currentName))
        {
            return state;
        }
    }

    return NULL;
}

/**
  \brief Enters the state of the graph with the given name.
  \param stateName  The state's Name.
*/
// 0x83786C08
void cActivity::EnterStateByName(const char *stateName)
#line 227
{
    cState *state = GetStateByName(stateName);
    XCORE_ASSERT(state != 0);
    EnterState(state);
}

/**
  \brief Leaves the current state (cMsgStateExit to the activity's handlers) and enters newState (handler
         registration, cMsgStateEnter); only while the activity runs.
  \param newState  The state to enter, or NULL to clear the state.
*/
// 0x83786830
void cActivity::EnterState(cState *newState)
#line 236
{
    SK8_ONLINE(if (newState != NULL && !Sk8Online::ScriptStateAllowed(*this, newState->Name())) return;)   // PC: online, a watcher's own timer changes no state
    if (Running)
    {





#line 244
        if (!VarsInLuaVM)
        {
            DeserializeVars();
        }



#line 250
        if (newState != CurrentState)
        {





#line 256
            if (CurrentState != NULL)
            {

                HandleLocalMessage(cMsgStateExit(CurrentState->Name()), cMsgStateExit_BuildMessageTable);
            }

            UnregisterMessageHandlers();

            // The exit message's handlers may have flushed the Lua state.

            if (!VarsInLuaVM)
            {
                DeserializeVars();
            }



#line 272
            if (kActivityVerbose)
            {
                if (CurrentState != NULL && newState != NULL)
                {
                    XCORE_PRINT("Challenge", "Activity %s: Entering \"%s\" from \"%s\"\n", Name(), newState->Name(), CurrentState->Name());
                }
                else if (newState != NULL)
                {
                    XCORE_PRINT("Challenge", "Activity %s: Entering \"%s\"\n", Name(), newState->Name());
                }
                else
                {
                    XCORE_PRINT("Challenge", "Clearing State\n");
                }
            }









#line 295
            CurrentState = newState;
            if (newState != NULL)
            {
#if defined(SK8_PC)
                if (sk8pc::ScriptTrace())
                    sk8pc::Logf("[script] %s enters %s\n", Name(), newState->Name());
#endif
                SK8_ONLINE(Sk8Online::ScriptStateEntered(*this, newState->Name());)
                RegisterMessageHandlers(newState);
                HandleLocalMessage(cMsgStateEnter(CurrentState->Name()), cMsgStateEnter_BuildMessageTable);
            }
        }
    }
}

/**
  \brief Delivers a message the activity makes itself (state changes, debug win/lose) to its own handlers only.
  \param message                 The message.
  \param buildMessageTableFunc  Pushes the message as a Lua table.
*/
// 0x837840E8
void cActivity::HandleLocalMessage(const Hermes::Message &message, void (*buildMessageTableFunc)(lua_State *, const Hermes::Message &))

{
    cLuaMessageDeliveryInfo deliveryInfo(message, buildMessageTableFunc, Updater);
    deliveryInfo.SetLuaState(LuaStateHolder.GetLuaState());

    HandleMessage(deliveryInfo);
}

/**
  \brief Runs the handlers of the current state that take the message: builds the message table and (once) the
         activity tables, then each handler's script.
  \param deliveryInfo  The message being delivered.
*/
// 0x83783650
void cActivity::HandleMessage(cLuaMessageDeliveryInfo &deliveryInfo)
#line 323
{
    lua_State *luaState = deliveryInfo.GetLuaState();
    int savedTop = 0;
    bool activityTablesBuilt = false;



#line 329
    XCORE_ASSERT(this->CurrentState != 0);
    if (CurrentState != NULL)
    {
        tStateToHandlers::iterator iterState;
#line 332
        iterState = StateHandlerMapping.find(CurrentState);
        XCORE_ASSERT(iterState != this->StateHandlerMapping.end());
        if (iterState != StateHandlerMapping.end())
        {
            tMessageHandlerVector &stateHandlers = iterState->second;

            for (tMessageHandlerVector::iterator it = stateHandlers.begin(); it != stateHandlers.end(); ++it)
            {
                cMessageHandler *messageHandler = *it;



                unsigned int messageKind = deliveryInfo.GetMessage().GetKind().Value;
#line 343
                if (messageHandler->MessageID() == messageKind)
                {
                    // The handler finds the activity and itself in the delivery info; the message table is pushed once
                    // per delivery, the activity tables once per call.



                    deliveryInfo.SetActivityContext(this);
                    deliveryInfo.SetHandlerContext(messageHandler);
                    deliveryInfo.BuildMessageTable();

#line 353
                    if (!activityTablesBuilt)
                    {
                        savedTop = BuildActivityTables(luaState);
                        activityTablesBuilt = true;
                    }



#line 360
                    messageHandler->ExecuteScriptedHandler(deliveryInfo);
                }
            }








#line 369
            if (activityTablesBuilt)
            {
                lua_settop(luaState, savedTop);
            }
        }
        else
        {
            XCORE_PRINT("Challenge", "Challenge NOT found in MAP!");
        }
    }
    else
    {

#line 381
        XCORE_PRINT("Challenge", "this->CurrentState Is NULL!");
    }
}

/**
  \brief Pushes the tables a handler script sees: the activity userdata (metatable "cActivity"), the activity's
         variable table, and sets the global ChangeState (a closure over the activity).
  \param luaState  The Lua state.
  \return          The stack top before the pushes (HandleMessage restores it).
*/
// 0x83780260
int cActivity::BuildActivityTables(lua_State *luaState)
#line 391
{

    int savedTop = lua_gettop(luaState);


    *static_cast<cActivity **>(lua_newuserdata(luaState, sizeof(cActivity *))) = this;


    LuaBindUtil::AttachMetatable(luaState, "cActivity");


    PushActivityVars(luaState);




    lua_pushstring(luaState, "ChangeState");
    lua_pushlightuserdata(luaState, this);
    lua_pushcclosure(luaState, cActivity::ChangeStateFromScript, 1);
    lua_settable(luaState, LUA_GLOBALSINDEX);



    return savedTop;
}

/**
  \brief Pushes the activity's variable table (registry[Name()]), creating it with kActivityID when it does not exist.
  \param luaState  The Lua state.
*/
// 0x8377F778
void cActivity::PushActivityVars(lua_State *luaState)
#line 422
{


    if (!VarsInLuaVM)
    {
        DeserializeVars();
    }


    const char *activityName = Name();

    lua_pushstring(luaState, activityName);
    lua_gettable(luaState, LUA_REGISTRYINDEX);

    if (lua_type(luaState, -1) == LUA_TNIL)
    {
        // No table yet: make one, with the activity's collection key as kActivityID, and store it in the registry.


#line 440
        lua_pop(luaState, 1);
        lua_newtable(luaState);


        int varsTable = lua_gettop(luaState);
        lua_pushstring(luaState, "kActivityID");
        lua_pushnumber(luaState, static_cast<lua_Number>(GetBase().GetCollection()));
        lua_settable(luaState, varsTable);

        lua_pushstring(luaState, activityName);
        lua_pushvalue(luaState, -2);
        lua_settable(luaState, LUA_REGISTRYINDEX);
    }

    VarsInLuaVM = true;
}

/**
  \brief Removes the activity's variable table from the registry.
  \param luaState  The Lua state.
*/
// 0x8377A0D0
void cActivity::ClearActivityVars(lua_State *luaState)
{


    lua_pushstring(luaState, Name());
    lua_pushnil(luaState);
    lua_settable(luaState, LUA_REGISTRYINDEX);

    VarsInLuaVM = false;
}

/**
  \brief Starts the activity: re-registers the current state's handlers, or posts the change to the state "initial".
*/
// 0x83786A48
void cActivity::Run()
#line 477
{

    XCORE_ASSERT(this->Running == false);


    if (kActivityVerbose)
    {
        XCORE_PRINT("Challenge", "\nRunning Activity: \"%s\"\n", Name());
    }



    XCORE_ASSERT(this->StateHandlerMapping.empty() == false);




#line 493
    Running = true;
#if defined(SK8_PC)
    // PC: SK8_TRACE_SCRIPTS lists the activity's state graph once it runs: each state's handlers (message handler
    // name and its chunk, h_<collection key>).
    if (sk8pc::ScriptTrace())
    {
        for (tStateToHandlers::iterator it = StateHandlerMapping.begin(); it != StateHandlerMapping.end(); ++it)
        {
            for (tMessageHandlerVector::iterator handler = it->second.begin(); handler != it->second.end(); ++handler)
            {
                sk8pc::Logf("[script] %s graph: %s: %s (h_%016llX)\n", Name(), it->first->Name(), (*handler)->Name(),
                            static_cast<unsigned long long>((*handler)->GetBase().GetCollection()));
            }
        }
    }
#endif
    if (CurrentState == NULL)
    {
        unsigned int stateNameHash = stringhash32("initial");
        XCORE_ASSERT(this->GetStateByName( stateNameHash ) != 0);
        new cEventChangeState(this, stateNameHash);
    }
    else
    {



#line 503
        RegisterMessageHandlers(CurrentState);
    }
}

/**
  \brief Stops the activity: no more messages reach its handlers.
*/
// 0x83786348
void cActivity::Suspend()
{
    XCORE_ASSERT(this->Running == true);

    Running = false;

    UnregisterMessageHandlers();


    if (kActivityVerbose)
    {
        XCORE_PRINT("Challenge", "\nSuspending Activity: \"%s\"\n", Name());
    }
}

/**
  \brief Stops the activity and forgets its variables, saved state and current state.
*/
// 0x83786428
void cActivity::Reset()

{
    Suspend();
    ClearActivityVars(LuaStateHolder.GetLuaState());
    ActivityStateAllocator.ClearActivityStateBlock(GetBase().GetCollection());

    CurrentState = NULL;


    if (kActivityVerbose)
    {
        XCORE_PRINT("Challenge", "\nResetting Activity: \"%s\"\n", Name());
    }
}

/**
  \brief Sends cMsgRestartChallenge to the activity's handlers.
  \param playerID  Player that restarts.
*/
// 0x837841A0
void cActivity::RestartMission(int playerID)
#line 551
{

    HandleLocalMessage(cMsgRestartChallenge(playerID), cMsgRestartChallenge_BuildMessageTable);
}

/**
  \brief Sends cMsgTerminateChallenge to the activity's handlers.
*/
// 0x837841F8
void cActivity::TerminateMission()
#line 560
{

    HandleLocalMessage(cMsgTerminateChallenge(), cMsgTerminateChallenge_BuildMessageTable);
}

/**
  \brief Sends cMsgDebugWin to the activity's handlers.
  \param playerID  Player that wins.
*/
// 0x83784248
void cActivity::DebugWinAcitivity(int playerID)
#line 569
{

    HandleLocalMessage(cMsgDebugWin(playerID), cMsgDebugWin_BuildMessageTable);
}

/**
  \brief Sends cMsgDebugLose to the activity's handlers.
  \param playerID  Player that loses.
*/
// 0x837842A0
void cActivity::DebugLoseAcitivity(int playerID)
#line 578
{

    HandleLocalMessage(cMsgDebugLose(playerID), cMsgDebugLose_BuildMessageTable);
}

/**
  \brief Sends cMsgDebugKill to the activity's handlers.
*/
// 0x837842F8
void cActivity::DebugKillActivity()
#line 587
{

    HandleLocalMessage(cMsgDebugKill(), cMsgDebugKill_BuildMessageTable);
}

/**
  \brief Lua ChangeState(name) (a closure with the activity as light userdata upvalue): posts cEventChangeState for
         the named state.
  \param luaState  Lua state (1: the state name).
  \return          0.
*/
// 0x8377E1A0
int cActivity::ChangeStateFromScript(lua_State *luaState)
#line 598
{
    XCORE_ASSERT(lua_gettop( luaState ) == 1);
    XCORE_ASSERT(lua_isstring( luaState, 1 ));
    XCORE_ASSERT((lua_type(luaState, (((-10002)-(1)))) == 2));

    cActivity *activity = static_cast<cActivity *>(lua_touserdata(luaState, lua_upvalueindex(1)));
    XCORE_ASSERT(activity);

    const char *stateName = lua_tostring(luaState, 1);
    XCORE_ASSERT(stateName);

    unsigned int stateNameHash = stringhash32(stateName);
    XCORE_ASSERT(activity->GetStateByName( stateNameHash ) != 0);
    SK8_ONLINE(Sk8Online::ScriptChangeStateAsked(activity, stateNameHash);) new cEventChangeState(activity, stateNameHash);

    return 0;
}

/**
  \brief Saves the activity to its state block: header (current state's name hash, running and terminated flags,
         table size) followed by the serialized variable table (not for a termination state).
  \param abandonLuaTable  Also remove the variable table from the Lua state.
*/
// 0x8377C248
void cActivity::SerializeVars(bool abandonLuaTable)
#line 620
{

    if (VarsInLuaVM)
    {





        const char *currentStateName = "";
        if (CurrentState != NULL)
        {
            currentStateName = CurrentState->Name();
        }

#line 634
        unsigned int nameLength = strlen(currentStateName);




        bool isTerminationState = false;
        if (CurrentState != NULL && CurrentState->IsTerminationState())
        {
            isTerminationState = true;
        }



        tSerializedHeader header;
#line 647
        header.StateNameHash = nameLength != 0 ? currentStateName : NULL;



        header.Flags = 0;
        header.TableSize = 0;
        if (Running)
        {
            header.Flags = tSerializedHeader::kFlag_Running;
        }
#line 656
        if (isTerminationState)
        {
            header.Flags |= tSerializedHeader::kFlag_Terminated;
        }



#line 662
        lua_State *luaState = LuaStateHolder.GetLuaState();
        XCORE_ASSERT(luaState);
        int savedTop = lua_gettop(luaState);

        // A terminated activity keeps no variables.
#line 666
        if (!isTerminationState)
        {
            lua_pushstring(luaState, Name());
            lua_gettable(luaState, LUA_REGISTRYINDEX);

            if (lua_type(luaState, -1) == LUA_TTABLE)
            {
                header.TableSize = LuaBindUtil::SerializeTable(luaState, NULL, !Persistent());
            }
        }

        // First pass above (NULL buffer) measured the table; allocate the block and write it.




#line 680
        unsigned char *stateBlock = ActivityStateAllocator.AllocActivityStateBlock(GetBase().GetCollection(), sizeof(tSerializedHeader) + header.TableSize, Persistent());

        XCORE_ASSERT_MSG(stateBlock != NULL, "Not enough storage for activity: data will be lost!");

        if (stateBlock != NULL)
        {

            if (kActivityVerbose)
            {
                XCORE_PRINT("Challenge", "Serializing activity %s\n", Name());
                XCORE_PRINT("Challenge", "  current state : \"%s\"\n", currentStateName);
            }



#line 694
            memcpy(stateBlock, &header, sizeof(tSerializedHeader));


            if (header.TableSize != 0)
            {

#line 699
                bool allowUserData = !Persistent();
                XCORE_ASSERT_MSG(LuaBindUtil::SerializeTable(luaState, stateBlock + sizeof(tSerializedHeader), allowUserData) == header.TableSize, "Serialized table has a different footprint than expected. This is not possible.");


                if (kActivityVerbose)
                {
                    XCORE_PRINT("Challenge", "  vars table    : ");
                    LuaBindUtil::DebugPrintTable(luaState, "\n");
                }
            }
        }





#line 713
        lua_settop(luaState, savedTop);

        if (abandonLuaTable)
        {
            ClearActivityVars(luaState);
        }
    }
}

/**
  \brief Restores the activity from its state block: the current state (by name hash) and the variable table.
*/
// 0x8377E2E8
void cActivity::DeserializeVars()
#line 726
{

    unsigned char *stateBlock = ActivityStateAllocator.GetActivityStateBlock(GetBase().GetCollection());

    if (stateBlock != NULL)
    {







#line 738
        tSerializedHeader header;
        memcpy(&header, stateBlock, sizeof(tSerializedHeader));
        unsigned char *tableData = stateBlock + sizeof(tSerializedHeader);



#line 743
        if (header.StateNameHash != static_cast<const char *>(NULL))
        {
            for (tStateToHandlers::iterator it = StateHandlerMapping.begin(); it != StateHandlerMapping.end(); ++it)
            {
                cState *state = it->first;

                if (header.StateNameHash == UCrc32(state->Name()))
                {


#line 752
                    CurrentState = state;
                    break;
                }
            }



#line 757
            XCORE_ASSERT_MSG(CurrentState != NULL, "Unable to find activity state after deserializing");
        }



#line 761
        if (kActivityVerbose)
        {
            XCORE_PRINT("Challenge", "Deserializing activity %s\n", Name());
            if (CurrentState != NULL)
            {
                XCORE_PRINT("Challenge", "  current state : \"%s\"\n", CurrentState->Name());
            }
        }





#line 772
        if (header.TableSize != 0)
        {
            lua_State *luaState = LuaStateHolder.GetLuaState();
            unsigned int bytesLoaded = LuaBindUtil::DeserializeTable(luaState, tableData, !Persistent());

            XCORE_ASSERT(bytesLoaded == header.TableSize);

            if (bytesLoaded != 0)
            {

                if (kActivityVerbose)
                {
                    XCORE_PRINT("Challenge", "  vars table    : ");
                    LuaBindUtil::DebugPrintTable(luaState, "\n");
                }

                // The restored table is at the top of the stack: registry[Name()] = table.



#line 791
                lua_pushstring(luaState, Name());
                lua_pushvalue(luaState, -2);
                lua_settable(luaState, LUA_REGISTRYINDEX);
                lua_pop(luaState, 1);

                VarsInLuaVM = true;
            }
        }
    }
}

/**
  \brief The Lua heap is about to be reset: saves the variables and drops every handler's attached script.
*/
// 0x8377E618
void cActivity::NofityLuaStateFlushed()
#line 803
{
    SerializeVars(true);
    for (tStateToHandlers::iterator it = StateHandlerMapping.begin(); it != StateHandlerMapping.end(); ++it)
    {
        tMessageHandlerVector &stateHandlers = it->second;

        for (unsigned int handlerIndex = 0; handlerIndex < stateHandlers.size(); ++handlerIndex)
        {
            cMessageHandler *messageHandler = stateHandlers[handlerIndex];
            messageHandler->NotifyCodeFlushed();
        }
    }
}

/**
  \brief Prints the activity to a debug dumper: name and status, the current state, and (full verbosity) the variables.
  \param indentLevel  Nesting depth of the activity's line.
  \param dumper       The output.
*/
// 0x8377E6D8
void cActivity::DebugDump(int indentLevel, cChallengeDebugDumper &dumper)
#line 819
{
    XCORE_ASSERT(this->Name() != 0);

    switch (dumper.GetVerbosityLevel())
    {
        case cChallengeDebugDumper::eChallengeDebugDumperVerbosityLevel_Minimal:
        {
            dumper.DrawText(indentLevel, "%s (%s)", Name(), Running ? "Running" : "Inactive");
            break;
        }

        case cChallengeDebugDumper::eChallengeDebugDumperVerbosityLevel_State:
        {
            if (CurrentState != NULL)
            {
                XCORE_ASSERT(this->CurrentState->Name() != 0);
                dumper.DrawText(indentLevel + 1, "State: %s", CurrentState->Name());
            }
            else
            {
                dumper.DrawText(indentLevel + 1, "No Active State");
            }
            break;
        }

        case cChallengeDebugDumper::eChallengeDebugDumperVerbosityLevel_Full:
        {

            if (CurrentState != NULL)
            {
                XCORE_ASSERT(this->CurrentState->Name() != 0);
                dumper.DrawText(indentLevel + 1, "State: %s", CurrentState->Name());

                // Make sure the variables are in the Lua state before printing them.


                if (!VarsInLuaVM)
                {
                    DeserializeVars();
                }

                dumper.DrawText(indentLevel + 2, "Vars:");


                lua_State *luaState = LuaStateHolder.GetLuaState();

                lua_pushstring(luaState, Name());
                lua_gettable(luaState, LUA_REGISTRYINDEX);

                if (lua_type(luaState, -1) != LUA_TNIL)
                {
                    LuaBindUtil::DebugPrintTableDumper(luaState, indentLevel + 3, dumper);
                }


                lua_pop(luaState, 1);
            }
            else
            {
                dumper.DrawText(indentLevel + 1, "No Active State");
            }
            break;
        }
    }
}

} // namespace ChallengeRuntime
