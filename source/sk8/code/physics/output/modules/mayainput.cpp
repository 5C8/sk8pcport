// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysOutModule_MayaInput: while recording, writes the local skater's deck position with teleport, ollie, landing
/// and pumping markers as text lines into a buffer, saved to mayaplaydata.txt when the recording stops.

#include "mayainput.h"

#include <stdio.h>
#include <string.h>

#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_ground.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_state.h"
#include "rw/core/filesys/async.h"
#include "sim/sim.h"

/// Size of the buffer one token is printed into.
static const int kTokenBufferSize = 1024;
/// Size of the recording buffer (one more byte is allocated for the terminating 0).
static const int kMaxMayaFileBytes = 256 * 1024;

/// One token (word, number, vector, space or newline) before it is copied to the recording buffer.
static char tokenBuffer[kTokenBufferSize];

namespace Sk8 {
namespace Physics {

/**
  \brief Constructs the module, not recording.
*/
// 0x82D565B8
#line 26
PhysOutModule_MayaInput::PhysOutModule_MayaInput()
    : mIsRecording(false), mFileBuffer(NULL), mLastPhysicsCategory(PHYSICS_CATEGORY_INVALID)
{
}

/**
  \brief Drops the recording buffer of a recording that was not stopped (nothing is saved).
*/
// 0x82D565E0
#line 31
PhysOutModule_MayaInput::~PhysOutModule_MayaInput()
{
    // A recording still running is dropped without saving.
    if (mIsRecording)
    {
        XCORE_ASSERT(mFileBuffer != NULL);
        delete[] mFileBuffer;
        mFileBuffer = NULL;
        mIsRecording = false;
    }
}

/**
  \brief Whether a recording is running with room left for one more token.
*/
// 0x82D56688
#line 46
bool PhysOutModule_MayaInput::IsOkToWrite() const
{
    return mIsRecording && mWriteCursorByteOffset < kMaxMayaFileBytes - kTokenBufferSize;
}

/**
  \brief Appends the token in tokenBuffer, with its terminating 0, to the recording buffer.
  \param bytes  The length of the token (sprintf's return value).
*/
// 0x82D566C8
#line 54
void PhysOutModule_MayaInput::WriteBufferToBuffer(const int bytes)
{
    XCORE_ASSERT(bytes < kTokenBufferSize - 1);
    XCORE_ASSERT(mWriteCursorByteOffset + bytes < kMaxMayaFileBytes - 1);
    memcpy(mFileBuffer + mWriteCursorByteOffset, tokenBuffer, bytes + 1);
    mWriteCursorByteOffset += bytes;
}

/**
  \brief Writes a space.
*/
// 0x82D56788
#line 65
void PhysOutModule_MayaInput::WriteSpace()
{
    const int bytes = sprintf(tokenBuffer, " ");
    WriteBufferToBuffer(bytes);
}

/**
  \brief Writes a word.
  \param s  The word.
*/
// 0x82D567E8
#line 74
void PhysOutModule_MayaInput::WriteWord(const char *s)
{
    const int bytes = sprintf(tokenBuffer, "%s", s);
    WriteBufferToBuffer(bytes);
}

/**
  \brief Writes a number.
  \param f  The number.
*/
// 0x82D56848
#line 83
void PhysOutModule_MayaInput::WriteFloat(const float f)
{
    const int bytes = sprintf(tokenBuffer, "%f", f);
    WriteBufferToBuffer(bytes);
}

/**
  \brief Writes a vector as three numbers separated by spaces.
  \param v  The vector.
*/
// 0x82D5B0A0
#line 92
void PhysOutModule_MayaInput::WriteVector3(const rw::math::vpu::Vector3 &v)
{
    // The components are read in x, y, z order (as the binary does) before the call.
    const float x = v.GetX(), y = v.GetY(), z = v.GetZ();
    const int bytes = sprintf(tokenBuffer, "%f %f %f", x, y, z);
    WriteBufferToBuffer(bytes);
}

/**
  \brief Writes a line break.
*/
// 0x82D568B0
#line 104
void PhysOutModule_MayaInput::WriteNewline()
{
    const int bytes = sprintf(tokenBuffer, "\n");
    WriteBufferToBuffer(bytes);
}

/**
  \brief While recording, writes the local skater's deck position ("DeckPos x y z"), preceded by a "Teleport" line
         after a teleport, and followed by "OlliePos", "Landing" (the first update out of the air) and "Pumping"
         lines with the same position when those apply.
  \param updateMask  The simulation flags of the actors to update (not used).
*/
// 0x82D5F448
#line 114
void PhysOutModule_MayaInput::Update(Sk8::SimulationFlags updateMask)
{
    // The recording follows the local skater. Tokens stop once the buffer is nearly full
    // (IsOkToWrite); each line is a marker word, a space, the deck position and a newline
    // (a "Teleport" line has only the word).

    if (IsOkToWrite())
    {
        // The local skater is the one recorded.
        const Actor *actor0 = TheSimulation::Get().GetSkaterManager().GetLocal();
        XCORE_ASSERT(actor0);
        const PhysOut *physOut = actor0->GetPhysOut();
        const rw::math::vpu::Vector3 deckPos = GetPhysOutVar(physOut, SkateboardReckoning, DeckPosition);
        const ePhysicsCategory physicsCategory = GetPhysOutVar(physOut, State, PhysicsStateCategory);

        if (GetPhysOutVar(physOut, SkateboardMotion, DidTeleport))
        {
            WriteWord("Teleport");
            WriteNewline();
        }

        WriteWord("DeckPos");
        WriteSpace();
        WriteVector3(deckPos);
        WriteNewline();

        if (GetPhysOutVar(physOut, Air, IsPreparingToJump))
        {
            WriteWord("OlliePos");
            WriteSpace();
            WriteVector3(deckPos);
            WriteNewline();
        }

        if (mLastPhysicsCategory == PHYSICS_CATEGORY_AIR && physicsCategory != PHYSICS_CATEGORY_AIR)
        {
            WriteWord("Landing");
            WriteSpace();
            WriteVector3(deckPos);
            WriteNewline();
        }

        if (GetPhysOutVar(physOut, Ground, PumpingAcceleration) > 0.0f)
        {
            WriteWord("Pumping");
            WriteSpace();
            WriteVector3(deckPos);
            WriteNewline();
        }

        mLastPhysicsCategory = physicsCategory;
    }
}

/**
  \brief Starts a recording into a new buffer.
*/
// 0x82D56910
#line 191
void PhysOutModule_MayaInput::BeginRecording()
{
    XCORE_ASSERT(!mIsRecording && mFileBuffer == NULL);

    mIsRecording = true;
    mWriteCursorByteOffset = 0;
    mFileBuffer = new (kMemCategory_Debug, "MayaRecordBuffer", EA::Allocator::MEM_PERM) char[kMaxMayaFileBytes + 1];
    mFileBuffer[0] = 0;
}

/**
  \brief Stops the recording: writes the buffer (with its terminating 0) to mayaplaydata.txt, waiting for each
         file operation, and frees it.
*/
// 0x82D569B0
#line 204
void PhysOutModule_MayaInput::StopRecording()
{
    XCORE_ASSERT(mIsRecording && mFileBuffer != NULL);

    rw::core::filesys::AsyncOp fileSystem;

    fileSystem.Open("mayaplaydata.txt", rw::core::filesys::AsyncOp::FOPEN_READWRITE | rw::core::filesys::AsyncOp::FOPEN_CREATE | rw::core::filesys::AsyncOp::FOPEN_OVERWRITE, NULL, NULL, 0);
    fileSystem.Wait();

    rw::core::filesys::Handle *fileHandle = fileSystem.GetResultHandle();
    fileSystem.Wait();

    fileSystem.Write(fileHandle, mFileBuffer, 0, mWriteCursorByteOffset + 1, NULL, NULL, 0);
    fileSystem.Wait();

    fileSystem.Close(fileHandle, NULL, NULL, 0);
    fileSystem.Wait();

    mIsRecording = false;
    delete[] mFileBuffer;
    mFileBuffer = NULL;
}

} // namespace Physics
} // namespace Sk8
