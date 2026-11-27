// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GameInputManager: the players' game inputs, their stick gesture recognition and input events.

#ifndef INPUT_GAMEINPUTMAN_H
#define INPUT_GAMEINPUTMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xvector.h"
#include "gameinputbroadcaster.h"
#include "inputsk8.h"
#include "EASTL/array.h"
#include "EASTL/fixed_vector.h"
#include "EASTL/bonus/ring_buffer.h"
#include "rw/math/vpu/vector2.h"
#include "scaffold/core/input/inputpad.h"
#include "xcore/impl/assert.h"

#include <string.h>

namespace Recognizer {

class KnownPatterns;
class Matcher;

} // namespace Recognizer

namespace Sk8 {

enum SimulationFlags : int;   // entity/Entity.h

namespace Input {

/// Runs the stick gesture recognizer on every player's input (left stick and right stick
/// separately) and posts the recognized and held patterns and the debug input events on its
/// broadcaster.
class GameInputManager
{
public:
    enum eRecognizerInputType
    {
        kRecognizerInputType_LeftStickGestures = 0,
        kRecognizerInputType_RightStickGesture = 1,
        kNumRecognizerInputTypes = 2,
    };

    /// One player's input: the pad its commands update, the game input reading it, the history of
    /// each stick and a matcher per known pattern set and stick.
    struct PlayerInput
    {
        typedef xcore::xvector<Recognizer::Matcher *,46,1> tMatcherContainer;
        typedef eastl::array<xcore::xvector<Recognizer::Matcher *,46,1>,2> tAllMatchersContainer;
        typedef eastl::ring_buffer<rw::math::vpu::Vector2,eastl::vector<rw::math::vpu::Vector2,eastl::allocator> > tInputHistoryContainer;
        typedef eastl::array<eastl::ring_buffer<rw::math::vpu::Vector2,eastl::vector<rw::math::vpu::Vector2,eastl::allocator> > *,2> tSticksInputHistoryContainer;
        eastl::array<xcore::xvector<Recognizer::Matcher *,46,1>,2> mMatchers;
        eastl::array<eastl::ring_buffer<rw::math::vpu::Vector2,eastl::vector<rw::math::vpu::Vector2,eastl::allocator> > *,2> mSticksInputHistory;
        cInputPad mPad;
        InputSK8 *mInput;
        Sk8::SimulationFlags mFlags;

        PlayerInput(int index);

        ~PlayerInput();

        void UpdateInput(int index, GameInputManager::eRecognizerInputType inputtype, float x, float y, GameInputBroadcaster &Broadcaster);

        void AddPatterns(GameInputManager::eRecognizerInputType inputtype, const Recognizer::KnownPatterns *patterns);

        void DebugDrawBackground(GameInputManager::eRecognizerInputType inputtype, const rw::math::vpu::Vector2 &centre, int lifetime) const;

        void DebugDrawUserInput(GameInputManager::eRecognizerInputType inputtype) const;
    };

    typedef eastl::fixed_vector<GameInputManager::PlayerInput *,7,1,eastl::allocator> tPlayerInputContainer;
    typedef xcore::xvector<Recognizer::KnownPatterns *,46,1> tKnownPatterns;
    typedef eastl::array<xcore::xvector<Recognizer::KnownPatterns *,46,1>,2> tAllKnownPatternsContainer;
private:
    int mUIInputIndex;
    eastl::fixed_vector<GameInputManager::PlayerInput *,7,1,eastl::allocator> mInputs;
    GameInputBroadcaster mBroadcaster;
    eastl::array<xcore::xvector<Recognizer::KnownPatterns *,46,1>,2> mKnownPatterns;

public:
    GameInputManager();

    ~GameInputManager();

    void Update(Sk8::SimulationFlags updateMask);

    void Purge();

    void Reset();

    // The two accessors sit on the original header's lines.
    // 0x82A3F038
#line 52
    InputSK8 *GetInput(unsigned int idx) { return mInputs[idx]->mInput; }
    // 0x82A39FA8
#line 53
    GameInputBroadcaster &GetBroadcaster() { return mBroadcaster; }

    const GameInputBroadcaster &GetBroadcaster() const;

    InputSK8 *GetUIInput();

private:
    void Load();

    void Unload();

    void LoadDataFile(GameInputManager::eRecognizerInputType inputtype, const char *filename);

    void UpdateRecognizer(unsigned int idx);

    void GenerateGameInputEvents(unsigned int idx);
};

/// The names of the eInputEvent values, in enumerator order (defined in gameinputman.cpp).
extern const char *mInputEventName[kInputEvent_Num];

/// Conversion of an enum to and from the names of its values.
template <typename T>
struct EnumTraits;

/// The names of the debug input events (mInputEventName).
template <>
struct EnumTraits<eInputEvent>
{
    enum
    {
        Count = 5,
    };

    // The members sit on the original header's lines (FromString's asserts pass them).
    // 0x82A39FB8
#line 123
    static const char *GetString(eInputEvent input_event) { return mInputEventName[input_event]; }

    /**
      \brief The event named str; asserts and returns kInputEvent_Num when there is none.
    */
    // 0x82A39FD8
#line 127
    static eInputEvent FromString(const char *str)
    {
        XCORE_ASSERT(str);
        for (int i = 0; i < Count; ++i)
        {
            if (strcmp(mInputEventName[i], str) == 0)
                return static_cast<eInputEvent>(i);
        }

        XCORE_ASSERT(0);
        return kInputEvent_Num;
    }
};

} // namespace Input
} // namespace Sk8

#endif // INPUT_GAMEINPUTMAN_H
