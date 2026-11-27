// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The shot definition file writer: saves a shot database as the Lua shot file it is loaded from (one Group block per
/// shot group, one Shot line per shot with every parameter), and its Xbox 360 file output.

#include "shotdefinitionfile.h"

#include "shotdatabase.h"
#include "shotdefinition.h"
#include "rw/core/stdc/string.h"
#include "scaffold/util/fixfilepath.h"   // FIXFOPEN_PATH (PC port)

#include <stdio.h>
#include <xtl.h>

namespace Sk8 {
namespace Camera {

/**
  \brief A writer for a file.
  \param filename  The file name (kept, not copied).
*/
// 0x8296A748
ShotDefinitionFile::ShotDefinitionFile(const char *filename)
: mFilename(filename)
{
}

/**
  \brief Writes the shot file: the header, the groups under the root (with their shots) and the root's shots.
  \param shotDatabase  The shot database.
  \return              The file could be opened.
*/
// 0x829A53F8
bool ShotDefinitionFile::Write(ShotDatabase *shotDatabase)
{
    if (!OpenFile(mFilename))
    {
        return false;
    }

    Printf("-------------------------------------------------------------------------------------------------------------------------------------------------------------------------\n");
    Printf("-- xx_definitions.lua - shot definitions\n");
    Printf("-------------------------------------------------------------------------------------------------------------------------------------------------------------------------\n");
    Printf("\n");
    Printf("dofile(\"script/camera/system/functions.lua\")\n");
    Printf("\n");
    // The file format version: a date, 2006-11-27, and a revision.
    Printf("Version( %02d%02d%02d%02d )\n", 6, 11, 27, 0);
    Printf("\n");
    Printf("-- You can organize your shots into groups using Group( \"groupname\" ) and EndGroup().\n");
    Printf("-- To add a new shot, add a new line to the correct group: Shot{ name = \"NewShot\" }\n");
    Printf("\n");

    ShotGroup *rootGroup = shotDatabase->GetRootGroup();
    for (int i = 0; i < rootGroup->GetChildGroupCount(); ++i)
    {
        WriteShotGroup(rootGroup->GetChildGroup(i), 0);
    }
    for (int i = 0; i < rootGroup->GetShotCount(); ++i)
    {
        WriteShot(rootGroup->GetShot(i), 0);
    }

    CloseFile();
    return true;
}

/**
  \brief Writes formatted text (at most 1024 characters) as a line.
  \param fmt  The printf format.
*/
// 0x8296A768
void ShotDefinitionFile::Printf(const char *fmt, ...)
{
    char tmp[1024];
    va_list args;
    va_start(args, fmt);
    rw::core::stdc::Vsprintf(tmp, fmt, args);
    WriteLine(tmp);
}

/**
  \brief Writes indent levels of four spaces.
  \param indent  The indent level.
*/
// 0x8296A7F8
void ShotDefinitionFile::WriteIndent(int indent)
{
    for (int i = 0; i < indent; ++i)
    {
        Printf("    ");
    }
}

/**
  \brief Writes a shot choice parameter as name = "shot name" (nothing when no shot is chosen).
  \param shot             The shot.
  \param paramName        The parameter name.
  \param shotParameterID  The parameter.
*/
// 0x82992628
void ShotDefinitionFile::WriteShotChoiceShotParameter(ShotDefinition *shot, const char paramName[], ShotParameterID shotParameterID)
{
    if (shot->GetShotChoiceParameterValue(shotParameterID) != NULL)
    {
        Printf("%s = \"%s\", ", paramName, shot->GetShotChoiceParameterValue(shotParameterID)->GetName());
    }
}

/**
  \brief Writes a float parameter as name = value.
  \param shot                The shot.
  \param paramName           The parameter name.
  \param shotParameterID     The parameter.
  \param fmt                 The printf format of the value.
  \param interpolationStyle  Unused.
*/
// 0x829926B0
void ShotDefinitionFile::WriteFloatShotParameter(ShotDefinition *shot, const char paramName[], ShotParameterID shotParameterID, const char fmt[], InterpolationStyle interpolationStyle)
{
    char fmt2[64];
    sprintf(fmt2, "%s = %s, ", paramName, fmt);
    Printf(fmt2, shot->GetFloatParameterValue(shotParameterID));
}

/**
  \brief Writes an angle parameter as name = value (radians).
  \param shot                The shot.
  \param paramName           The parameter name.
  \param shotParameterID     The parameter.
  \param interpolationStyle  Unused.
*/
// 0x82992720
void ShotDefinitionFile::WriteAngleShotParameter(ShotDefinition *shot, const char paramName[], ShotParameterID shotParameterID, InterpolationStyle interpolationStyle)
{
    Printf("%s = %f, ", paramName, shot->GetAngleParameterValue(shotParameterID));
}

/**
  \brief Writes a toggle parameter as name = true or false.
  \param shot             The shot.
  \param paramName        The parameter name.
  \param shotParameterID  The parameter.
*/
// 0x82992798
void ShotDefinitionFile::WriteToggleShotParameter(ShotDefinition *shot, const char paramName[], ShotParameterID shotParameterID)
{
    Printf("%s = %s, ", paramName, shot->GetToggleParameterValue(shotParameterID) ? "true" : "false");
}

/**
  \brief Writes a discrete parameter as name = value (the enumerator's number).
  \param shot                The shot.
  \param paramName           The parameter name.
  \param shotParameterID     The parameter.
  \param interpolationStyle  Unused.
*/
// 0x8299F1B0: WriteDiscreteShotParameter<ShotTypeID>
// 0x8299F220: WriteDiscreteShotParameter<CollisionHint>
// 0x8299F290: WriteDiscreteShotParameter<SubjectList>
// 0x8299F300: WriteDiscreteShotParameter<AnchorID>
// 0x8299F370: WriteDiscreteShotParameter<CompassNorthID>
// 0x8299F3E0: WriteDiscreteShotParameter<BlendTypeID>
template <typename T>
void ShotDefinitionFile::WriteDiscreteShotParameter(ShotDefinition *shot, const char *paramName, ShotParameterID shotParameterID, InterpolationStyle interpolationStyle)
{
    Printf("%s = %d, ", paramName, shot->GetDiscreteParameterValue<T>(shotParameterID));
}

// The writer of each kind of shot parameter (Quaternion parameters are not written).
#define SHOT_PARAMETER_WRITE_Float(name, valueType, format, interpolationStyle)      WriteFloatShotParameter(shot, #name, name, format, interpolationStyle);
#define SHOT_PARAMETER_WRITE_Angle(name, valueType, format, interpolationStyle)      WriteAngleShotParameter(shot, #name, name, interpolationStyle);
#define SHOT_PARAMETER_WRITE_Toggle(name, valueType, format, interpolationStyle)     WriteToggleShotParameter(shot, #name, name);
#define SHOT_PARAMETER_WRITE_Discrete(name, valueType, format, interpolationStyle)   WriteDiscreteShotParameter<valueType>(shot, #name, name, interpolationStyle);
#define SHOT_PARAMETER_WRITE_ShotChoice(name, valueType, format, interpolationStyle) WriteShotChoiceShotParameter(shot, #name, name);
#define SHOT_PARAMETER_WRITE_Quaternion(name, valueType, format, interpolationStyle)

/**
  \brief Writes a shot as a Shot{ name = "...", parameter = value, ... } line.
  \param shot    The shot.
  \param indent  The indent level.
*/
// 0x829A2538
void ShotDefinitionFile::WriteShot(ShotDefinition *shot, int indent)
{
    const char *name = shot->GetName();
    WriteIndent(indent);
    Printf("Shot{ ");
    Printf("name = \"%s\", ", name);

#define SHOT_PARAMETER(name, kind, valueType, format, interpolationStyle, label, units, description) \
    SHOT_PARAMETER_WRITE_##kind(name, valueType, format, interpolationStyle)
#include "shotparameterdefinitions.h"
#undef SHOT_PARAMETER

    Printf("}\n");
}

/**
  \brief Writes a shot group as a Group( "name" ) ... EndGroup() block: its child groups, then its shots.
  \param group   The group.
  \param indent  The indent level.
*/
// 0x829A3098
void ShotDefinitionFile::WriteShotGroup(ShotGroup *group, int indent)
{
    WriteIndent(indent);
    Printf("Group( \"%s\" )\n", group->GetName());

    for (int i = 0; i < group->GetChildGroupCount(); ++i)
    {
        WriteShotGroup(group->GetChildGroup(i), indent + 1);
    }
    for (int i = 0; i < group->GetShotCount(); ++i)
    {
        WriteShot(group->GetShot(i), indent + 1);
    }

    WriteIndent(indent);
    Printf("EndGroup()\n\n");
}

/**
  \brief A writer for a file.
  \param filename  The file name (kept, not copied).
*/
// 0x8296A850
ShotDefinitionFileXbox2::ShotDefinitionFileXbox2(const char *filename)
: ShotDefinitionFile(filename)
{
}

/**
  \brief Creates the file (replacing an existing one) for writing.
  \param filename  The file name.
  \return          The file could be created.
*/
// 0x8296A888
bool ShotDefinitionFileXbox2::OpenFile(const char *filename)
{
    mFile = CreateFileA(FIXFOPEN_PATH(filename), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    return mFile != INVALID_HANDLE_VALUE;
}

// 0x8296A900
void ShotDefinitionFileXbox2::CloseFile()
{
    CloseHandle(mFile);
}

/**
  \brief Writes text to the file.
  \param line  The text.
*/
// 0x8296A910
void ShotDefinitionFileXbox2::WriteLine(const char *line)
{
    DWORD bytesWritten;
    WriteFile(mFile, line, strlen(line), &bytesWritten, NULL);
}

} // namespace Camera
} // namespace Sk8
