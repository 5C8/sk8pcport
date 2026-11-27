// (c) Electronic Arts. All Rights Reserved.
/// \file
/// GameInputManager: the players' game inputs (fed by input commands), the stick gesture recognizer
/// run on them and the input messages it posts.

#include "gameinputman.h"

#include "inputman.h"

#include "recognizer.h"
#include "command/commanddata.h"
#include "command/commandmanager.h"
#include "command/commandtypes.h"
#include "debug/debugoverlay.h"
#include "entity/Entity.h"
#include "entity/SkaterManager.h"
#include "generated/eventsys/messages/cmsginputevent.h"
#include "generated/eventsys/messages/cmsginputpattern.h"
#include "generated/eventsys/messages/cmsginputpatternheld.h"
#include "interfaces/icommandreceiver.h"
#include "main/sk8appman.h"
#include "rw/math/vpu/trig.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "Command/Command.h"
#include "util/synclog.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/print.h"
#include "xcore/impl/util.h"

#include <math.h>

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

/// The buttons a game input ignores after gaining focus until they have been released: the bit
/// numbers of XINPUT_GAMEPAD_A, _B, _X and _Y in XINPUT_GAMEPAD::wButtons, which are their indices in
/// InputDevices::CacheLine::Buttons.
static const int kBouncedButtonIndices[4] = { 12, 13, 14, 15 };

enum
{
    /// The number of player inputs: one per simulated player, the last one the ghost's.
    kNumPlayerInputs = 7,
    /// The ghost's player input (its command receiver is CommandID_GameInput_Ghost).
    kGhostPlayerInput = Sk8::CommandID_GameInput_Ghost - Sk8::CommandID_GameInput_0,
};

namespace Sk8 {
namespace Input {

const char *mInputEventName[kInputEvent_Num] = { "DebugPrev", "DebugNext", "DebugPause", "DebugReplaceSkateboard", "DebugResetWorld" };

} // namespace Input
} // namespace Sk8

namespace {

/// A player's game input as the simulation sees it: its pad is updated by the player's input
/// commands (receiver CommandID_GameInput_0 + index). After gaining focus it ignores the A, B, X and
/// Y buttons until each has been released, so the press that gave it focus does not act again.
class GameInputSK8 : public Sk8::Input::InputSK8, public Sk8::ICommandReceiver
{
    unsigned int mIndex;
    bool mBouncedButtons[4];

public:
    /**
      \brief Creates the input and registers it as a command receiver.
      \param index  The player input's index.
    */
    // 0x82A81010
#line 65
    GameInputSK8(cInputPad *pad, cInputMap *map, unsigned int index)
        : InputSK8(pad, map), mIndex(index)
    {
        rw::core::stdc::MemClear(mBouncedButtons, sizeof(mBouncedButtons));
        Sk8::TheSimulation::Get().GetCommandManager().RegisterReceiver(this);
    }

    // 0x82A817C0
#line 72
    virtual ~GameInputSK8()
    {
        Sk8::TheSimulation::Get().GetCommandManager().UnregisterReceiver(this);
    }

    /**
      \brief Adds the input to the sync log: at the medium and high levels the pad's button values and
             the bounced buttons.
    */
    // 0x82A818A0
#line 77
    virtual void GetSyncLog(Sk8::SyncLog &log)
    {
        log.AddToken(Sk8::MakeTableToken(log, "GameInputSK8", Sk8::TableSyncToken::PUSH));

        switch (log.GetSyncLevel())
        {
        case Sk8::SyncLog::SL_Med:
        case Sk8::SyncLog::SL_High:
            {
                log.AddToken(Sk8::MakeTableToken(log, "Buttons", Sk8::TableSyncToken::PUSH));

                const cInputPad *pad = GetPad();

                for (int i = 0; i < pad->GetNumButtons(); ++i)
                {
                    Sk8::DoCRC(log, pad->GetButtonValue(i));
                    log.AddToken(Sk8::MakeValueToken(log, "ButtonValue", pad->GetButtonValue(i)));
                }

                log.AddToken(Sk8::MakeTableToken(log, NULL, Sk8::TableSyncToken::POP));

                for (unsigned int i = 0; i < arraysize(mBouncedButtons); ++i)
                {
                    Sk8::DoCRC(log, mBouncedButtons[i]);
                    log.AddToken(Sk8::MakeValueArrayToken(log, "BouncedButtson", mBouncedButtons[i], i));
                }
            }
            break;
        default:
            break;
        }

        log.AddToken(Sk8::MakeTableToken(log, NULL, Sk8::TableSyncToken::POP));
    }

protected:
    // 0x82A81258
#line 107
    virtual unsigned int GetReceiverID() const
    {
        return mIndex + Sk8::CommandID_GameInput_0;
    }

    /**
      \brief Carries out an input command: a player input command updates the pad (the bounced buttons
             read as released until they have been released once); gaining focus bounces the buttons.
    */
    // 0x82A81440
#line 111
    virtual void OnCommand(const Sk8::Command &command)
    {
        switch (command.GetType())
        {
        case Sk8::Command_PlayerInputGainFocus:
            {
                // The press that gave the input focus must not act again in the game.
                XCORE_SPAM("GameInputSK8: Input %d gained focus, bouncing buttons\n", mIndex);
                rw::core::stdc::MemClear(mBouncedButtons, sizeof(mBouncedButtons));
            }
            break;
        case Sk8::Command_PlayerInput:
            {
                Sk8::PlayerInputData data;
                command.GetData(data);

                // A bounced button reads released until the player lets go of it.
                for (int i = 0; i < arraysize(kBouncedButtonIndices); ++i)
                {
                    float &buttonValue = data.mCacheLine.Buttons[kBouncedButtonIndices[i]];
                    if (!mBouncedButtons[i])
                        mBouncedButtons[i] = buttonValue == 0.0f;
                    buttonValue = mBouncedButtons[i] ? buttonValue : 0.0f;
                }


                GetPad()->Update(data.mCacheLine.Buttons, InputDevices::kMaxButtons);
            }
            break;

        default:
            XCORE_ASSERT(0);
        }
    }
};

} // namespace

namespace Sk8 {
namespace Input {

/**
  \brief Creates the input of player input index: the history of each stick and the game input
         reading the pad through the simulation's input map.
  \param index  The player input's index (kGhostPlayerInput is the ghost's, a visual-only input).
*/
// 0x82A87C58
#line 162
GameInputManager::PlayerInput::PlayerInput(int index)
: mInput(NULL), mFlags(index == kGhostPlayerInput ? FLAG_Visual : FLAG_Simulation)
{
    cInputMap *map = Sk8::SK8App->GetSimInput(0)->GetMap();

    for (int stick = 0; stick < kNumRecognizerInputTypes; ++stick)
    {
        mSticksInputHistory[stick] = new (kMemCategory_Sim, "PlayerInput::tInputHistoryContainer", EA::Allocator::MEM_PERM) tInputHistoryContainer(200);
    }

    mInput = new (kMemCategory_Sim, "GameInputSK8", EA::Allocator::MEM_PERM) GameInputSK8(&mPad, map, index);
}

// 0x82A85170
#line 176
GameInputManager::PlayerInput::~PlayerInput()
{
    for (int stick = 0; stick < kNumRecognizerInputTypes; ++stick)
    {
        delete mSticksInputHistory[stick];

        for (tMatcherContainer::iterator it = mMatchers[stick].begin(), end = mMatchers[stick].end(); it != end; ++it)
        {
            delete *it;
        }
    }

    delete mInput;
}

/// The recognizer attribute collection of each stick (eRecognizerInputType).
static const unsigned __int64 RecognizerKeys[GameInputManager::kNumRecognizerInputTypes] = { 0x0CAF1482A6101FA3ull, 0xEDFAD6A73A279045ull };

/**
  \brief Adds a matcher for a set of known patterns on one stick's history.
  \param inputtype  The stick.
  \param patterns   The known patterns.
*/
// 0x82A891A0
#line 207
void GameInputManager::PlayerInput::AddPatterns(GameInputManager::eRecognizerInputType inputtype, const Recognizer::KnownPatterns *patterns)
{
    Recognizer::Matcher *pMatcher = new (kMemCategory_Sim, "Recognizer::Matcher", EA::Allocator::MEM_PERM) Recognizer::Matcher(patterns, RecognizerKeys[inputtype], *mSticksInputHistory[inputtype]);

    mMatchers[inputtype].push_back(pMatcher);
}

/**
  \brief Creates the manager and loads the known patterns; Reset creates the player inputs.
*/
// 0x82A89B58
#line 216
GameInputManager::GameInputManager()
: mUIInputIndex(-1)
{
    Load();
}

// 0x82A877B0
#line 225
GameInputManager::~GameInputManager()
{
    Unload();
}

/**
  \brief Loads the known patterns of the right stick (tricks, in the plain, 90 and -90 degree
         variants and in the air) and of the left stick.
*/
// 0x82A89AB0
#line 232
void GameInputManager::Load()
{
    LoadDataFile(kRecognizerInputType_RightStickGesture, "skater.pat");
    LoadDataFile(kRecognizerInputType_RightStickGesture, "skater90.pat");
    LoadDataFile(kRecognizerInputType_RightStickGesture, "skaterN90.pat");
    LoadDataFile(kRecognizerInputType_RightStickGesture, "skater_air.pat");

    LoadDataFile(kRecognizerInputType_LeftStickGestures, "skaterls.pat");
}

/**
  \brief Deletes the known patterns.
*/
// 0x82A86D88
#line 246
void GameInputManager::Unload()
{
    for (int type = 0; type < kNumRecognizerInputTypes; ++type)
    {
        for (tKnownPatterns::iterator it = mKnownPatterns[type].begin(), end = mKnownPatterns[type].end(); it != end; ++it)
        {
            delete *it;
        }

        mKnownPatterns[type].clear();
    }
}

/**
  \brief Deletes the player inputs.
*/
// 0x82A87D98
#line 258
void GameInputManager::Purge()
{
    eastl::for_each(mInputs.begin(), mInputs.end(), xcore::DeleteItem());
    mInputs.clear();
}

/**
  \brief Recreates the player inputs, each with a matcher for every set of known patterns.
*/
// 0x82A89280
#line 266
void GameInputManager::Reset()
{
    Purge();

    for (int i = 0; i < kNumPlayerInputs; ++i)
    {
        mInputs.push_back(new (kMemCategory_System, "PlayerInput", EA::Allocator::MEM_PERM) PlayerInput(i));

        for (int type = 0; type < kNumRecognizerInputTypes; ++type)
        {
            for (tKnownPatterns::iterator it = mKnownPatterns[type].begin(), end = mKnownPatterns[type].end(); it != end; ++it)
            {
                mInputs.back()->AddPatterns(static_cast<eRecognizerInputType>(type), *it);
            }
        }
    }
}

/**
  \brief Picks the first connected simulation input as the UI input, runs the recognizer and
         generates the input events of every connected player input of the updated kind, then
         delivers the posted messages.
  \param updateMask  The kinds of player input to update (FLAG_Simulation, FLAG_Visual).
*/
// 0x82A88E38
#line 290
void GameInputManager::Update(Sk8::SimulationFlags updateMask)
{
    Sk8::Debug::DebugOverlayScope scope(this, Sk8::Debug::DebugOverlayScope::ET_Always);

    mUIInputIndex = -1;
    for (int i = 0; i < kNumInputs; ++i)
    {
        if (Sk8::SK8App->GetSimInput(i)->IsActive())
        {
            mUIInputIndex = i;
            break;
        }
    }

    unsigned int idx = 0;
    for (tPlayerInputContainer::iterator it = mInputs.begin(), end = mInputs.end(); it != end; ++it, ++idx)
    {
        if ((*it)->mInput->IsActive() && ((*it)->mFlags & updateMask))
        {
            UpdateRecognizer(idx);
            GenerateGameInputEvents(idx);
        }
    }

    mBroadcaster.Dispatch();
}

/**
  \brief Loads a file of known patterns for one stick.
  \param inputtype  The stick.
  \param filename   The file's name in the data\state folder.
*/
// 0x82A89998
#line 327
void GameInputManager::LoadDataFile(GameInputManager::eRecognizerInputType inputtype, const char *filename)
{
    char szTempFile[256];
    char szFullPath[256];
    rw::core::stdc::Sprintf(szTempFile, "data\\state/%s", filename);
    xcore::ConvertSlashes(szTempFile, szFullPath);

    Recognizer::KnownPatterns *pPatterns = new (kMemCategory_System, "Recognizer::Patterns", EA::Allocator::MEM_PERM) Recognizer::KnownPatterns;
    pPatterns->Load(szFullPath);
    pPatterns->ResetPatternCaches();

    mKnownPatterns[inputtype].push_back(pPatterns);
}

} // namespace Input
} // namespace Sk8

/**
  \brief Debug text of a stick's input: its position, and its magnitude and angle.
  \param pos     Where the stick's input is drawn.
  \param offset  Half the size of the drawing (the text goes below its left corner).
  \param x       The stick's x.
  \param y       The stick's y.
*/
// 0x82A81D00
#line 349
static void DisplayTextStickInput(const rw::math::vpu::Vector2 &pos, float offset, float x, float y)
{
    const bool hasInput = x != 0.0f || y != 0.0f;
    const float angle = hasInput ? static_cast<float>(rw::math::vpu::ATan2(rw::math::vpu::VecFloat(x), rw::math::vpu::VecFloat(-y))) : 0.0f;
    const float magnitude = hasInput ? static_cast<float>(rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(x * x + y * y))) : 0.0f;

    rw::math::vpu::Vector2 drawAt(pos);
    drawAt.Y() += offset + 20.0f;
    drawAt.X() -= offset;

    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
    overlay.DrawText2D(static_cast<int>(drawAt.GetX()), static_cast<int>(drawAt.GetY()), xcore::tRGBA::kWhite, true, "Pos: (%+.3f, %+.3f)", x, y);
    drawAt.Y() += 20.0f;
    overlay.DrawText2D(static_cast<int>(drawAt.GetX()), static_cast<int>(drawAt.GetY()), xcore::tRGBA::kWhite, true, "Mag Angle: (%+.3f, %+.3f)", magnitude, angle);
}

static cVarBoolRef kDisplayLeftStickInput("Input", "kDisplayLeftStickInput", "Display Left Stick Input", false, NULL);
static cVarBoolRef kDisplayRightStickInput("Input", "kDisplayRightStickInput", "Display Right Stick Input", false, NULL);
static cVarBoolRef kDisplayLeftStickGestures("Input", "kDisplayLeftStickGestures", "Display Left Stick Gesture", false, NULL);
static cVarBoolRef kDisplayRightStickGestures("Input", "kDisplayRightStickGestures", "Display Right Stick Gesture", false, NULL);

/// Stick input inside the dead zone (per axis) is recorded as 0.
static cVarVector2Ref kInputHistoryDeadZone("Input", "kInputHistoryDeadZone", "Dead Zone", rw::math::vpu::Vector2(0.1f, 0.1f), rw::math::vpu::Vector2(0.0f, 0.0f), rw::math::vpu::Vector2(1.0f, 1.0f), NULL);

namespace Sk8 {
namespace Input {

/// An attribute colour (ARGB) as an RGBA colour; reads the attribute once per component.
#define SK8_ATTRIB_RGBA(colour) xcore::tRGBA((colour).r, (colour).g, (colour).b, (colour).a)

/**
  \brief Records a stick's input in its history (inside the dead zone as 0), then posts a
         cMsgInputPatternHeld for each matcher holding its last pattern and a cMsgInputPattern for
         each pattern recognized (drawn when the stick's gesture display is on for the local skater).
  \param index        The player input's index.
  \param inputtype    The stick.
  \param x            The stick's x.
  \param y            The stick's y.
  \param Broadcaster  Where the messages are posted.
*/
// 0x82A87DF8
#line 375
void GameInputManager::PlayerInput::UpdateInput(int index, GameInputManager::eRecognizerInputType inputtype, float x, float y, GameInputBroadcaster &Broadcaster)
{
    // Each axis inside the dead zone counts as no input.
    const rw::math::vpu::Vector2 dead_zone_vector = kInputHistoryDeadZone;
    if (fabsf(x) < dead_zone_vector.GetX())
        x = 0.0f;
    if (fabsf(y) < dead_zone_vector.GetY())
        y = 0.0f;

    // The newest input goes to the front of the stick's history.
    mSticksInputHistory[inputtype]->push_front(rw::math::vpu::Vector2(x, y));
    tMatcherContainer &matchers = mMatchers[inputtype];

    // Patterns the input keeps holding at its end.
    for (tMatcherContainer::iterator it = matchers.begin(), end = matchers.end(); it != end; ++it)
    {
        Recognizer::Matcher::HeldPattern heldpattern;
        if ((*it)->IsHoldingLastMatchedPattern(heldpattern))
        {
            const char *heldName = heldpattern.heldpatternname;
            XCORE_PRINT("Input", "Held %s\n", heldName);
            cMsgInputPatternHeld msg(heldName, index);
            Broadcaster.SendMsg(msg);
        }
    }

    // Patterns the input has just traced.
    for (tMatcherContainer::iterator matcherit = matchers.begin(), matcherend = matchers.end(); matcherit != matcherend; ++matcherit)
    {
        Recognizer::Pattern::Match match;
        if ((*matcherit)->FindMatch(match))
        {
            // The gesture display switch of each stick (a copy made on the first
            // recognized pattern).

            static cVarBoolRef kDisplayGestures[kNumRecognizerInputTypes] = {
                kDisplayLeftStickGestures,
                kDisplayRightStickGestures,
            };

            XCORE_ASSERT(match.pattern);
            XCORE_PRINT("Input", "recognized %s\n", match.pattern->GetName());

            if (kDisplayGestures[inputtype])
            {
                if (index == Sk8::TheSimulation::Get().GetSkaterManager().GetLocalIndex())
                {
                    TheDebugOverlay::Get().DestroyBlock(this);

                    Attrib::Gen::recognizer _Attribs(RecognizerKeys[inputtype], 0);

                    // Drawn a little below the configured centre.
                    rw::math::vpu::Vector2 _debug_centre = _Attribs.debug_draw_centre();
                    _debug_centre.SetY(static_cast<float>(_debug_centre.GetY()) + 50.0f);

                    DebugDrawBackground(inputtype, _debug_centre, _Attribs.lifetime());

                    Recognizer::Matcher::DebugDrawInfo debuginfo;
                    debuginfo._MatchedPattern = &match;
                    debuginfo._Centre = _debug_centre;
                    debuginfo._LifeTime = _Attribs.lifetime();
                    debuginfo._DrawUserInput = _Attribs.do_draw_user_input();
                    debuginfo._MatchedPatternColour = SK8_ATTRIB_RGBA(_Attribs.matched_pattern_colour());
                    debuginfo._UserInputColour = SK8_ATTRIB_RGBA(_Attribs.user_input_colour());
                    debuginfo._PixelsInScale = _Attribs.pixels_in_scale();

                    (*matcherit)->DebugDrawMatchedPattern(debuginfo);
                }
            }

            cMsgInputPattern msg(mInput, match, index);
            Broadcaster.SendMsg(msg);
        }
    }
}

/**
  \brief Draws the background of a stick's debug drawing: a rectangle and the two axes.
  \param inputtype  The stick.
  \param centre     The centre of the drawing.
  \param lifetime   How long the shapes stay.
*/
// 0x82A820B0
#line 461
void GameInputManager::PlayerInput::DebugDrawBackground(GameInputManager::eRecognizerInputType inputtype, const rw::math::vpu::Vector2 &centre, int lifetime) const
{
    Attrib::Gen::recognizer _Attribs(RecognizerKeys[inputtype], 0);

    const float halfSize = _Attribs.pixels_in_scale();
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

    const xcore::tRGBA backgroundColour = SK8_ATTRIB_RGBA(_Attribs.background_colour());
    const rw::math::vpu::Vector2 topLeft = centre - rw::math::vpu::Vector2(halfSize, halfSize);
    const rw::math::vpu::Vector2 bottomRight = centre + rw::math::vpu::Vector2(halfSize, halfSize);
    overlay.DrawRectangle(topLeft, bottomRight, xcore::tRGBA::kBlack, backgroundColour, lifetime);

    const xcore::tRGBA gridColour = SK8_ATTRIB_RGBA(_Attribs.grid_colour());
    overlay.DrawLine2D(centre, (_Attribs.grid_pixel_scale()) * rw::math::vpu::GetVector2_XAxis() + centre, 1, gridColour, lifetime);
    overlay.DrawLine2D(centre, (_Attribs.grid_pixel_scale() * -1.0f) * rw::math::vpu::GetVector2_XAxis() + centre, 1, gridColour, lifetime);
    overlay.DrawLine2D(centre, (_Attribs.grid_pixel_scale()) * rw::math::vpu::GetVector2_YAxis() + centre, 1, gridColour, lifetime);
    overlay.DrawLine2D(centre, (_Attribs.grid_pixel_scale() * -1.0f) * rw::math::vpu::GetVector2_YAxis() + centre, 1, gridColour, lifetime);
}

/**
  \brief Draws a stick's recent input history over the background: older segments in the user input
         colour, the newest in the last user input colour.
  \param inputtype  The stick.
*/
// 0x82A85268
#line 488
void GameInputManager::PlayerInput::DebugDrawUserInput(GameInputManager::eRecognizerInputType inputtype) const
{
    Attrib::Gen::recognizer _Attribs(RecognizerKeys[inputtype], 0);

    const rw::math::vpu::Vector2 centre = _Attribs.userinput_draw_centre();
    DebugDrawBackground(inputtype, centre, 1);

    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
    const float scale = _Attribs.pixels_in_scale();
    const xcore::tRGBA colour = SK8_ATTRIB_RGBA(_Attribs.user_input_colour());

    // At most num_inputs_to_draw of the newest inputs.
    int count = mSticksInputHistory[inputtype]->size();
    const int maxCount = _Attribs.num_inputs_to_draw();
    if (count >= maxCount)
        count = maxCount;

    for (int i = 2; i < count; ++i)
    {
        const rw::math::vpu::Vector2 line_start = centre + (*mSticksInputHistory[inputtype])[i - 1] * scale;
        const rw::math::vpu::Vector2 line_end = centre + (*mSticksInputHistory[inputtype])[i] * scale;
        overlay.DrawLine2D(line_start, line_end, 1, colour, 1);
    }

    const xcore::tRGBA lastColour = SK8_ATTRIB_RGBA(_Attribs.last_userinput_colour());
    const rw::math::vpu::Vector2 line_start = (*mSticksInputHistory[inputtype])[0] * scale + centre;
    const rw::math::vpu::Vector2 line_end = (*mSticksInputHistory[inputtype])[1] * scale + centre;
    overlay.DrawLine2D(line_start, line_end, 1, lastColour, 1);
}

/**
  \brief Feeds both sticks of a player input to the recognizer (y up), and draws the stick input when
         its display is on.
  \param idx  The player input's index.
*/
// 0x82A88960
#line 526
void GameInputManager::UpdateRecognizer(unsigned int idx)
{
    PlayerInput *playerInput = mInputs.at(idx);
    InputSK8 *input = playerInput->mInput;

    playerInput->UpdateInput(idx, kRecognizerInputType_RightStickGesture, input->getGP_RStickXValue(), -input->getGP_RStickYValue(), mBroadcaster);
    playerInput->UpdateInput(idx, kRecognizerInputType_LeftStickGestures, input->getGP_LStickXValue(), -input->getGP_LStickYValue(), mBroadcaster);

    if (kDisplayRightStickInput)
    {
        playerInput->DebugDrawUserInput(kRecognizerInputType_RightStickGesture);

        Attrib::Gen::recognizer _Attribs(RecognizerKeys[kRecognizerInputType_RightStickGesture], 0);
        const rw::math::vpu::Vector2 drawAt = _Attribs.userinput_draw_centre();
        const float offset = _Attribs.pixels_in_scale();
        DisplayTextStickInput(drawAt, offset, input->getGP_RStickXValue(), input->getGP_RStickYValue());
    }

    if (kDisplayLeftStickInput)
    {
        playerInput->DebugDrawUserInput(kRecognizerInputType_LeftStickGestures);

        Attrib::Gen::recognizer _Attribs(RecognizerKeys[kRecognizerInputType_LeftStickGestures], 0);
        const rw::math::vpu::Vector2 drawAt = _Attribs.userinput_draw_centre();
        const float offset = _Attribs.pixels_in_scale();
        DisplayTextStickInput(drawAt, offset, input->getGP_LStickXValue(), input->getGP_LStickYValue());
    }
}

/**
  \brief Posts a cMsgInputEvent for each debug input event of a player input that is on.
  \param idx  The player input's index.
*/
// 0x82A827A0
#line 560
void GameInputManager::GenerateGameInputEvents(unsigned int idx)
{
    XCORE_ASSERT(idx < mInputs.size());

    InputSK8 *input = GetInput(idx);

#define SK8_GENERATE_INPUT_EVENT(name) \
    if (input->get##name##State() == true) \
    { \
        cMsgInputEvent msg(input, kInputEvent_##name, idx); \
        mBroadcaster.SendMsg(msg); \
    }
    SK8_GENERATE_INPUT_EVENT(DebugPrev) SK8_GENERATE_INPUT_EVENT(DebugNext) SK8_GENERATE_INPUT_EVENT(DebugPause) SK8_GENERATE_INPUT_EVENT(DebugReplaceSkateboard) SK8_GENERATE_INPUT_EVENT(DebugResetWorld)
#undef SK8_GENERATE_INPUT_EVENT
}

/**
  \brief The input of the first connected controller (the UI's), or NULL when none is connected.
*/
// 0x82A7C1E0
#line 578
InputSK8 *GameInputManager::GetUIInput()
{
    if (mUIInputIndex < 0)
    {
        return NULL;
    }

    return Sk8::SK8App->GetSimInput(mUIInputIndex);
}

} // namespace Input
} // namespace Sk8
