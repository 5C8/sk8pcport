// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cVarSerializer: saves the console variables to an ini file and loads them from one, and the two
/// console commands that do it with console.ini.
///
/// The asserts pass __LINE__ and the binary has those numbers: the #line directives put them on
/// their lines of the original file.

#include "consolevarserializer.h"

#include "consolevar.h"
#include "consolevarman.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/assert.h"

typedef SingletonHolder<cVarMan, DynamicMemorySingletonTypeTraits<cVarMan> > cVarManHolder;

// The console commands (callback variables in the root section).
static cVarCallbackRef __SerializeFn("/", "SerializeFn", ". Save", SerializeFn, NULL);
static cVarCallbackRef __DeserializeFn("/", "DeserializeFn", ".. Load", DeserializeFn, NULL);

/**
  \brief Console command: saves the console variables to console.ini.
  \param dummy  Not used.
*/
// 0x8374C8F8
void SerializeFn(void *dummy)
{
    cVarSerializer serializer;
    serializer.Serialize("console.ini");
}

/**
  \brief Console command: loads the console variables from console.ini.
  \param dummy  Not used.
*/
// 0x8374ACB0
void DeserializeFn(void *dummy)
{
    cVarSerializer serializer;
    serializer.Deserialize("console.ini");
}

/// A serializer with an empty ini file.
// 0x837405D8
cVarSerializer::cVarSerializer()
{
}

/// Flushes the ini file (its destructor flushes it again).
// 0x83740618
cVarSerializer::~cVarSerializer()
{
    mIniFile.Flush();
}

/**
  \brief Writes every console variable to the ini file, one ini section per variable section.
  \param filename  The file to write (cIniFile::Write is a stub here and writes nothing).
*/
// 0x8374C6E8
void cVarSerializer::Serialize(const char *filename)
{
    WriteSection(cVarManHolder::Get().GetRootSection());
    // Reconstructed: the binary has no trace of this call, because cIniFile::Write (0x83735748) only
    // returns false and is inlined to nothing. The PDB line table puts the WriteSection call on line 40
    // and the Flush call on line 42 of the original file, leaving line 41 a statement without code, and
    // filename is otherwise unused.
    mIniFile.Write(filename);
    mIniFile.Flush();
}

/**
  \brief Writes the variables of a section and of its non-empty subsections, subsections first.
  \param section  The section (may be NULL).
*/
// 0x8374B9F0
void cVarSerializer::WriteSection(cVarSection *section)
{
    if (section != NULL)
    {
        for (cVarSection *child = section->GetFirstSection(); child != NULL; child = section->GetNextSection(child))
        {
            if (child->HasLabels() || child->HasSections())
            {
                WriteSection(child);
            }
        }

        for (tVarLabel *label = section->GetFirstLabel(); label != NULL; label = section->GetNextLabel(label))
        {
            WriteLabel(section->GetName(), label);
        }
    }
}

/**
  \brief Writes one variable as a key of the ini section: colours as four ints, vectors as their
         components; callbacks are not written.
  \param section  The ini section (the variable section's name).
  \param label    The variable.
*/
// 0x8374AD38
void cVarSerializer::WriteLabel(const char *section, tVarLabel *label)
{
    switch (label->mType)
    {
        case kVarTypeByte:
            mIniFile.WriteByte(section, label->mLabel, static_cast<tVarByte *>(label)->mValue);
            break;
        case kVarTypeBool:
            mIniFile.WriteBool(section, label->mLabel, static_cast<tVarBool *>(label)->mValue);
            break;
        case kVarTypeInt:
            mIniFile.WriteInt(section, label->mLabel, static_cast<tVarInt *>(label)->mValue);
            break;
        case kVarTypeByte4:
            mIniFile.WriteByte4(section, label->mLabel, static_cast<tVarByte4 *>(label)->mValue);
            break;
        case kVarTypeFloat:
            mIniFile.WriteFloat(section, label->mLabel, static_cast<tVarFloat *>(label)->mValue);
            break;
        case kVarTypeRgba:
        {
            const rw::RGBA &colour = static_cast<tVarRgba *>(label)->mValue;
            mIniFile.WriteVector4(section, label->mLabel, (int)colour.GetRed(), (int)colour.GetGreen(),
                                  (int)colour.GetBlue(), (int)colour.GetAlpha());
            break;
        }
        case kVarTypeEnum:
            mIniFile.WriteInt(section, label->mLabel, static_cast<tVarEnum *>(label)->mValue);
            break;
        case kVarTypeVector2:
        {
            tVarVector2 *var = static_cast<tVarVector2 *>(label);
            mIniFile.WriteVector2(section, label->mLabel, var->mValue.GetX(), var->mValue.GetY());
            break;
        }
        case kVarTypeVector3:
        {
            tVarVector3 *var = static_cast<tVarVector3 *>(label);
            mIniFile.WriteVector3(section, label->mLabel, var->mValue.GetX(), var->mValue.GetY(), var->mValue.GetZ());
            break;
        }
        case kVarTypeVector4:
        {
            tVarVector4 *var = static_cast<tVarVector4 *>(label);
            mIniFile.WriteVector4(section, label->mLabel, var->mValue.GetX(), var->mValue.GetY(), var->mValue.GetZ(),
                                  var->mValue.GetW());
            break;
        }
        case kVarTypeCallback:
            break;
        default:
#line 133
            XCORE_ASSERT_MSG(false, "Unknown Var Type");
            break;
    }
}

/**
  \brief Reads the ini file and sets the console variables from it.
  \param filename  The file to read; nothing is set when it cannot be read.
*/
// 0x8374A858
void cVarSerializer::Deserialize(const char *filename)
{
    if (mIniFile.Read(filename))
    {
        ReadSection(cVarManHolder::Get().GetRootSection());
        mIniFile.Flush();
    }
}

/**
  \brief Sets the variables of a section and of its non-empty subsections, subsections first.
  \param section  The section (may be NULL).
*/
// 0x83741E90
void cVarSerializer::ReadSection(cVarSection *section)
{
    if (section != NULL)
    {
        for (cVarSection *child = section->GetFirstSection(); child != NULL; child = section->GetNextSection(child))
        {
            if (child->HasLabels() || child->HasSections())
            {
                ReadSection(child);
            }
        }

        // Every variable is read from the "Config" section, whatever section WriteSection put it in.
        for (tVarLabel *label = section->GetFirstLabel(); label != NULL; label = section->GetNextLabel(label))
        {
            ReadLabel("Config", label);
        }
    }
}

/**
  \brief Sets one variable from its key in the ini section, when the key is there; callbacks are
         not read.
  \param section  The ini section.
  \param label    The variable.
*/
// 0x83740668
void cVarSerializer::ReadLabel(const char *section, tVarLabel *label)
{
    switch (label->mType)
    {
        case kVarTypeByte:
            mIniFile.GetByte(section, label->mLabel, static_cast<tVarByte *>(label)->mValue);
            break;
        case kVarTypeBool:
            mIniFile.GetBool(section, label->mLabel, static_cast<tVarBool *>(label)->mValue);
            break;
        case kVarTypeInt:
        {
            int i;
            if (mIniFile.GetInt(section, label->mLabel, i))
            {
                static_cast<tVarInt *>(label)->mValue = i;
            }
            break;
        }
        case kVarTypeByte4:
        {
            unsigned int i;
            if (mIniFile.GetByte4(section, label->mLabel, i))
            {
                static_cast<tVarByte4 *>(label)->mValue = i;
            }
            break;
        }
        case kVarTypeFloat:
        {
            float f;
            if (mIniFile.GetFloat(section, label->mLabel, f))
            {
                static_cast<tVarFloat *>(label)->mValue = f;
            }
            break;
        }
        case kVarTypeRgba:
        {
            int r, g, b, a;
            if (mIniFile.GetVector4(section, label->mLabel, r, g, b, a))
            {
                rw::RGBA &colour = static_cast<tVarRgba *>(label)->mValue;
                colour.SetRed((unsigned char)r);
                colour.SetGreen((unsigned char)g);
                colour.SetBlue((unsigned char)b);
                colour.SetAlpha((unsigned char)a);
            }
            break;
        }
        case kVarTypeEnum:
        {
            int i;
            if (mIniFile.GetInt(section, label->mLabel, i))
            {
                static_cast<tVarEnum *>(label)->mValue = i;
            }
            break;
        }
        case kVarTypeVector2:
        {
            float x, y;
            if (mIniFile.GetVector2(section, label->mLabel, x, y))
            {
                rw::math::vpu::Vector2 &value = static_cast<tVarVector2 *>(label)->mValue;
                value.SetX(x);
                value.SetY(y);
            }
            break;
        }
        case kVarTypeVector3:
        {
            float x, y, z;
            if (mIniFile.GetVector3(section, label->mLabel, x, y, z))
            {
                rw::math::vpu::Vector3 &value = static_cast<tVarVector3 *>(label)->mValue;
                value.SetX(x);
                value.SetY(y);
                value.SetZ(z);
            }
            break;
        }
        case kVarTypeVector4:
        {
            float x, y, z, w;
            if (mIniFile.GetVector4(section, label->mLabel, x, y, z, w))
            {
                rw::math::vpu::Vector4 &value = static_cast<tVarVector4 *>(label)->mValue;
                value.SetX(x);
                value.SetY(y);
                value.SetZ(z);
                value.SetW(w);
            }
            break;
        }
        case kVarTypeCallback:
            break;
        default:
#line 270
            XCORE_ASSERT_MSG(false, "Unknown Var Type", section);
            break;
    }
}
