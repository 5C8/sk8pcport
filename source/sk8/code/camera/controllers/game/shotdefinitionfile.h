// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The writer of the camera shot database file (shots and shot groups as text, one parameter per line).

#ifndef CAMERA_CONTROLLERS_GAME_SHOTDEFINITIONFILE_H
#define CAMERA_CONTROLLERS_GAME_SHOTDEFINITIONFILE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "shotparameterdefinitions.h"

namespace Sk8 {
namespace Camera {

class ShotDatabase;
class ShotDefinition;
class ShotGroup;
class ShotManager;

/// Writes a shot database back to a shot definition file (the shot editor's save); the platform subclass opens
/// the file and writes the lines.
class ShotDefinitionFile
{
    ShotManager *mShotManager;
    const char *mFilename;

public:
    ShotDefinitionFile(const char *filename);

    // 0x8296A6D0
    virtual ~ShotDefinitionFile()
    {
    }

    bool Write(ShotDatabase *shotDatabase);

protected:
    virtual bool OpenFile(const char *) = 0;

    virtual void CloseFile() = 0;

    virtual void WriteLine(const char *) = 0;

private:
    void Printf(const char *fmt, ...);

    void WriteIndent(int indent);

    void WriteShotChoiceShotParameter(ShotDefinition *shot, const char paramName[], ShotParameterID shotParameterID);

    void WriteFloatShotParameter(ShotDefinition *shot, const char paramName[], ShotParameterID shotParameterID, const char fmt[], InterpolationStyle interpolationStyle);

    void WriteAngleShotParameter(ShotDefinition *shot, const char paramName[], ShotParameterID shotParameterID, InterpolationStyle interpolationStyle);

    void WriteToggleShotParameter(ShotDefinition *shot, const char paramName[], ShotParameterID shotParameterID);

    // (A member template: not in the PDB's method list; the binary has its ShotTypeID, CollisionHint, SubjectList,
    // AnchorID, CompassNorthID and BlendTypeID instances.)
    template <typename T>
    void WriteDiscreteShotParameter(ShotDefinition *shot, const char *paramName, ShotParameterID shotParameterID, InterpolationStyle interpolationStyle);

    void WriteShot(ShotDefinition *shot, int indent);

    void WriteShotGroup(ShotGroup *group, int indent);
};

/// The Xbox 360 shot definition file: written through the platform file API.
class ShotDefinitionFileXbox2 : public ShotDefinitionFile
{
    void *mFile;

public:
    ShotDefinitionFileXbox2(const char *filename);

protected:
    virtual bool OpenFile(const char *filename);

    virtual void CloseFile();

    virtual void WriteLine(const char *line);
};

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_SHOTDEFINITIONFILE_H
