// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysOutModule_MayaInput: records physics output as Maya input.

#ifndef PHYSICS_OUTPUT_MODULES_MAYAINPUT_H
#define PHYSICS_OUTPUT_MODULES_MAYAINPUT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysoutmodule.h"
#include "physics/physdata.h"

namespace Sk8 {
namespace Physics {

/// Physics output module that records the skater's physics output into a text buffer for Maya.
class PhysOutModule_MayaInput : public IPhysOutModule
{
    bool mIsRecording;
    char *mFileBuffer;
    int mWriteCursorByteOffset;
    ePhysicsCategory mLastPhysicsCategory;

public:
    PhysOutModule_MayaInput();

    virtual ~PhysOutModule_MayaInput();

    virtual void Update(Sk8::SimulationFlags updateMask);

    void BeginRecording();

    void StopRecording();

    bool IsRecording() const
    {
        return mIsRecording;
    }

private:
    bool IsOkToWrite() const;

    void WriteBufferToBuffer(const int bytes);

    void WriteWord(const char *s);

    void WriteFloat(const float f);

    void WriteVector3(const rw::math::vpu::Vector3 &v);

    void WriteSpace();

    void WriteNewline();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_MODULES_MAYAINPUT_H
