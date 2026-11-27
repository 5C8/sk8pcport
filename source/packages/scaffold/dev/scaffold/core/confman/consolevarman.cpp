// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The console variable manager: console variables (tVarLabel and its typed subclasses) kept by
/// name in a tree of sections (cVarSection) below one root section, found or created on demand
/// from underscore-separated section paths.
///
/// The asserts pass __LINE__ to xcore::FailAssert and the binary has those numbers: the #line
/// directives put each assert on its line of the original file.

#include "consolevarman.h"

#include "consolevar.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"

#include <string.h>

/**
  \brief Creates the manager: makes the root section "/" (in the Debug memory category), then
         links every console variable reference declared so far to its variable (Init).
*/
// 0x8374D2F8
cVarMan::cVarMan()
{
    mRootSection = new ("Debug", EA::Allocator::MEM_PERM) cVarSection("/", NULL);
    Init();
}

/**
  \brief Destroys the manager. The sections and variables stay allocated.
*/
// 0x8373AF50
cVarMan::~cVarMan()
{
}

/**
  \brief Links every console variable reference (the cVarRef objects, which put themselves on
         cVarRef::sReferenceList when constructed) to its variable, creating the variable in its
         section when it does not exist yet.
*/
// 0x8374C7E0
void cVarMan::Init()
{
    for (cVarRef *ref = cVarRef::sReferenceList; ref != NULL; ref = ref->mNext)
    {
        ref->Link();
    }
}

/**
  \brief Does nothing: the sections and variables are never freed.
*/
// 0x83734BC8
void cVarMan::Purge()
{
}

/**
  \brief Finds a section by path, creating it (and every missing section on the way) when it
         does not exist yet.
  \param section  Section path: "/" for the root section, otherwise underscore-separated section
                  names below the root.
  \return         The section.
*/
// 0x8374B048
cVarSection *cVarMan::FindSection(const char *section)
{
    cVarSection *p;
    if (strcmp(section, mRootSection->GetName()) == 0)
    {
        p = mRootSection;
    }
    else
    {
        p = mRootSection->FindSection(section);
    }
#line 46
    XCORE_ASSERT(p);
    return p;
}

/**
  \brief Finds the byte variable label in a section, creating it when it does not exist yet.
  \param section  Section path (see FindSection).
  \param label    Name of the variable in the section.
  \param title    Title of a new variable (variables are listed sorted by title).
  \param def      Default value of a new variable, which is also its first value.
  \param update   Function a new variable calls when its value is changed, or NULL.
  \return         The variable.
*/
// 0x8374B0D0
tVarByte *cVarMan::GetByteRef(const char *section, const char *label, const char *title, unsigned char def, void (*update)())
{
    return FindSection(section)->GetByteRef(label, title, def, update);
}

/**
  \brief Sets the value of the byte variable label of a section, which must exist.
  \param section  Section path (see FindSection).
  \param label    Name of the variable in the section.
  \param value    New value.
*/
// 0x8374B120
void cVarMan::SetByte(const char *section, const char *label, unsigned char value)
{
    FindSection(section)->SetByte(label, value);
}

/**
  \brief As GetByteRef, for a bool variable.
*/
// 0x8374B198
tVarBool *cVarMan::GetBoolRef(const char *section, const char *label, const char *title, bool def, void (*update)())
{
    return FindSection(section)->GetBoolRef(label, title, def, update);
}

/**
  \brief As SetByte, for a bool variable.
*/
// 0x8374B1E8
void cVarMan::SetBool(const char *section, const char *label, bool value)
{
    FindSection(section)->SetBool(label, value);
}

/**
  \brief As GetByteRef, for an int variable limited to [minv, maxv].
*/
// 0x8374B260
tVarInt *cVarMan::GetIntRef(const char *section, const char *label, const char *title, int def, int minv, int maxv, void (*update)())
{
    return FindSection(section)->GetIntRef(label, title, def, minv, maxv, update);
}

/**
  \brief As SetByte, for an int variable.
*/
// 0x8374B2C0
void cVarMan::SetInt(const char *section, const char *label, int value)
{
    FindSection(section)->SetInt(label, value);
}

/**
  \brief As GetByteRef, for a 4-byte (unsigned int) variable.
*/
// 0x8374B338
tVarByte4 *cVarMan::GetByte4Ref(const char *section, const char *label, const char *title, unsigned int def, void (*update)())
{
    return FindSection(section)->GetByte4Ref(label, title, def, update);
}

/**
  \brief As SetByte, for a 4-byte (unsigned int) variable.
*/
// 0x8374B388
void cVarMan::SetByte4(const char *section, const char *label, unsigned int value)
{
    FindSection(section)->SetByte4(label, value);
}

/**
  \brief As GetByteRef, for a float variable limited to [minv, maxv].
*/
// 0x8374B400
tVarFloat *cVarMan::GetFloatRef(const char *section, const char *label, const char *title, float def, float minv, float maxv, void (*update)())
{
    return FindSection(section)->GetFloatRef(label, title, def, minv, maxv, update);
}

/**
  \brief As SetByte, for a float variable.
*/
// 0x8374B478
void cVarMan::SetFloat(const char *section, const char *label, float value)
{
    FindSection(section)->SetFloat(label, value);
}

/**
  \brief As GetByteRef, for a colour variable.
*/
// 0x8374B4F0
tVarRgba *cVarMan::GetRgbaRef(const char *section, const char *label, const char *title, const rw::RGBA &def, void (*update)())
{
    return FindSection(section)->GetRgbaRef(label, title, def, update);
}

/**
  \brief As SetByte, for a colour variable.
*/
// 0x8374B540
void cVarMan::SetRgba(const char *section, const char *label, const rw::RGBA &value)
{
    FindSection(section)->SetRgba(label, value);
}

/**
  \brief As GetByteRef, for an enumeration variable; values lists the enumerators of a new
         variable (parsed by tVarEnum::ParseEnumTags), or is NULL.
*/
// 0x8374B5B8
tVarEnum *cVarMan::GetEnumRef(const char *section, const char *label, const char *title, int def, const char *values, void (*update)())
{
    return FindSection(section)->GetEnumRef(label, title, def, values, update);
}

/**
  \brief As SetByte, for an enumeration variable.
*/
// 0x8374B610
void cVarMan::SetEnum(const char *section, const char *label, int value)
{
    FindSection(section)->SetEnum(label, value);
}

/**
  \brief As GetByteRef, for a 2D vector variable limited to [minv, maxv].
*/
// 0x8374B688
tVarVector2 *cVarMan::GetVector2Ref(const char *section, const char *label, const char *title, const rw::math::vpu::Vector2 &def, const rw::math::vpu::Vector2 &minv, const rw::math::vpu::Vector2 &maxv, void (*update)())
{
    return FindSection(section)->GetVector2Ref(label, title, def, minv, maxv, update);
}

/**
  \brief As SetByte, for a 2D vector variable.
*/
// 0x8374B6E8
void cVarMan::SetVector2(const char *section, const char *label, const rw::math::vpu::Vector2 &value)
{
    FindSection(section)->SetVector2(label, value);
}

/**
  \brief As GetByteRef, for a 3D vector variable limited to [minv, maxv].
*/
// 0x8374B768
tVarVector3 *cVarMan::GetVector3Ref(const char *section, const char *label, const char *title, const rw::math::vpu::Vector3 &def, const rw::math::vpu::Vector3 &minv, const rw::math::vpu::Vector3 &maxv, void (*update)())
{
    return FindSection(section)->GetVector3Ref(label, title, def, minv, maxv, update);
}

/**
  \brief As SetByte, for a 3D vector variable.
*/
// 0x8374B7C8
void cVarMan::SetVector3(const char *section, const char *label, const rw::math::vpu::Vector3 &value)
{
    FindSection(section)->SetVector3(label, value);
}

/**
  \brief As GetByteRef, for a 4D vector variable limited to [minv, maxv].
*/
// 0x8374B848
tVarVector4 *cVarMan::GetVector4Ref(const char *section, const char *label, const char *title, const rw::math::vpu::Vector4 &def, const rw::math::vpu::Vector4 &minv, const rw::math::vpu::Vector4 &maxv, void (*update)())
{
    return FindSection(section)->GetVector4Ref(label, title, def, minv, maxv, update);
}

/**
  \brief As SetByte, for a 4D vector variable.
*/
// 0x8374B8A8
void cVarMan::SetVector4(const char *section, const char *label, const rw::math::vpu::Vector4 &value)
{
    FindSection(section)->SetVector4(label, value);
}

/**
  \brief As GetByteRef, for a callback variable: fn is the function a new variable holds.
*/
// 0x8374B928
tVarCallback *cVarMan::GetCallbackRef(const char *section, const char *label, const char *title, void (*fn)(void *), void (*update)())
{
    return FindSection(section)->GetCallbackRef(label, title, fn, update);
}

/**
  \brief As SetByte, for a callback variable.
*/
// 0x8374B978
void cVarMan::SetCallback(const char *section, const char *label, void (*value)(void *))
{
    FindSection(section)->SetCallback(label, value);
}

/**
  \brief Creates an empty section below parent. The name is not set: the caller copies it in.
  \param parent  Section the new one is a child of.
*/
// 0x83734BD0
cVarSection::cVarSection(cVarSection *parent)
    : mParent(parent)
    , mNext(NULL)
    , mLabels(NULL)
    , mSections(NULL)
{
}

/**
  \brief Creates an empty section.
  \param name    Name of the section, shorter than 127 characters.
  \param parent  Section the new one is a child of, NULL for the root section.
*/
// 0x83734BF8
cVarSection::cVarSection(const char *name, cVarSection *parent)
    : mParent(parent)
    , mNext(NULL)
    , mLabels(NULL)
    , mSections(NULL)
{
#line 176
    XCORE_ASSERT(strlen(name) < sizeof(mName) - 1);
    strcpy(mName, name);
}

/**
  \brief Destroys the section. Its child sections and variables stay allocated.
*/
// 0x83734CB8
cVarSection::~cVarSection()
{
}

/**
  \brief Finds a section by path below this one, creating it (and every missing section on the
         way) when it does not exist yet.
  \param section  Section path: section names separated by underscores; leading and trailing
                  underscores are ignored.
  \return         The section.
*/
// 0x8374AC00
cVarSection *cVarSection::FindSection(const char *section)
{
    char buf[256];

    // Copy the path without its leading underscores, then cut the trailing ones off.
    while (*section == '_')
    {
        ++section;
    }
    strcpy(buf, section);
    for (char *last = buf + strlen(buf) - 1; *last == '_'; --last)
    {
        *last = '\0';
    }

    return _FindSection(buf);
}

/**
  \brief Finds a section by path below this one, creating what is missing (FindSection without
         the trimming of underscores).
  \param section  Section path: section names separated by underscores.
  \return         The section.
*/
// 0x8374A620
cVarSection *cVarSection::_FindSection(const char *section)
{
    const char *separator = strchr(section, '_');
    if (separator != NULL)
    {
        // A path: find the child section named by the first component, then the rest of the
        // path below that child.
        char buf[256];
        memcpy(buf, section, separator - section);
        buf[separator - section] = '\0';

        cVarSection *s = FindSection(buf);
#line 205
        XCORE_ASSERT(s);
        s = s->FindSection(separator + 1);
        XCORE_ASSERT(s);
        return s;
    }

    // A single name: one of the child sections, or a new one.
    for (cVarSection *s = mSections; s != NULL; s = s->mNext)
    {
        if (strcmp(section, s->mName) == 0)
        {
            return s;
        }
    }
    return CreateSection(section);
}

/**
  \brief Creates a child section (in the Debug memory category).
  \param section  Name of the new section.
  \return         The new section.
*/
// 0x83749710
cVarSection *cVarSection::CreateSection(const char *section)
{
    cVarSection *p = new ("Debug", EA::Allocator::MEM_PERM) cVarSection(this);
    strcpy(p->mName, section);
    AddSortedSection(p);
    return p;
}

/**
  \brief Adds a child section to the list of child sections, which is kept sorted by name.
  \param p  The section.
*/
// 0x83734CC8
void cVarSection::AddSortedSection(cVarSection *p)
{
    // Insert p before the first section whose name sorts after its own.
    cVarSection **link = &mSections;
    while (*link != NULL && strcmp(p->mName, (*link)->mName) >= 0)
    {
        link = &(*link)->mNext;
    }
    p->mNext = *link;
    *link = p;
}

/**
  \brief Finds a variable of this section by name.
  \param label  Name of the variable.
  \return       The variable, or NULL when the section has none of that name.
*/
// 0x83734D38
tVarLabel *cVarSection::FindLabel(const char *label)
{
    for (tVarLabel *p = mLabels; p != NULL; p = p->mNext)
    {
        if (strcmp(label, p->mLabel) == 0)
        {
            return p;
        }
    }
    return NULL;
}

/**
  \brief Orders two variables by title.
  \return  Less than, equal to or greater than zero as a's title sorts before, with or after b's.
*/
// 0x83734D90
static int CompareLabels(const tVarLabel *a, const tVarLabel *b)
{
    return strcmp(a->mTitle, b->mTitle);
}

/**
  \brief Adds a variable to the section's list of variables, which is kept sorted by title.
  \param p  The variable.
*/
// 0x83734DC0
void cVarSection::AddSortedLabel(tVarLabel *p)
{
    // Insert p before the first variable whose title sorts after its own.
    tVarLabel **link = &mLabels;
    while (*link != NULL && CompareLabels(p, *link) >= 0)
    {
        link = &(*link)->mNext;
    }
    p->mNext = *link;
    *link = p;
}

/**
  \brief Creates a byte variable in this section (in the Debug memory category).
  \param label   Name of the variable.
  \param title   Title of the variable (variables are listed sorted by title).
  \param def     Default value, which is also the first value.
  \param update  Function the variable calls when its value is changed, or NULL.
  \return        The new variable.
*/
// 0x837497B8
tVarByte *cVarSection::CreateByteRef(const char *label, const char *title, unsigned char def, void (*update)())
{
    tVarByte *p = new ("Debug", EA::Allocator::MEM_PERM) tVarByte(label, title, def, update);
    AddSortedLabel(p);
    return p;
}

/**
  \brief As CreateByteRef, for a bool variable.
*/
// 0x83749848
tVarBool *cVarSection::CreateBoolRef(const char *label, const char *title, bool def, void (*update)())
{
    tVarBool *p = new ("Debug", EA::Allocator::MEM_PERM) tVarBool(label, title, def, update);
    AddSortedLabel(p);
    return p;
}

/**
  \brief As CreateByteRef, for an int variable limited to [minv, maxv].
*/
// 0x837498F0
tVarInt *cVarSection::CreateIntRef(const char *label, const char *title, int def, int minv, int maxv, void (*update)())
{
    tVarInt *p = new ("Debug", EA::Allocator::MEM_PERM) tVarInt(label, title, def, minv, maxv, update);
    AddSortedLabel(p);
    return p;
}

/**
  \brief As CreateByteRef, for a 4-byte (unsigned int) variable.
*/
// 0x837499A8
tVarByte4 *cVarSection::CreateByte4Ref(const char *label, const char *title, unsigned int def, void (*update)())
{
    tVarByte4 *p = new ("Debug", EA::Allocator::MEM_PERM) tVarByte4(label, title, def, update);
    AddSortedLabel(p);
    return p;
}

/**
  \brief As CreateByteRef, for a float variable limited to [minv, maxv].
*/
// 0x83749A50
tVarFloat *cVarSection::CreateFloatRef(const char *label, const char *title, float def, float minv, float maxv, void (*update)())
{
    tVarFloat *p = new ("Debug", EA::Allocator::MEM_PERM) tVarFloat(label, title, def, minv, maxv, update);
    AddSortedLabel(p);
    return p;
}

/**
  \brief As CreateByteRef, for a colour variable.
*/
// 0x83749B10
tVarRgba *cVarSection::CreateRgbaRef(const char *label, const char *title, const rw::RGBA &def, void (*update)())
{
    tVarRgba *p = new ("Debug", EA::Allocator::MEM_PERM) tVarRgba(label, title, def, update);
    AddSortedLabel(p);
    return p;
}

/**
  \brief As CreateByteRef, for an enumeration variable; values lists its enumerators (parsed by
         tVarEnum::ParseEnumTags), or is NULL.
*/
// 0x8374A738
tVarEnum *cVarSection::CreateEnumRef(const char *label, const char *title, int def, const char *values, void (*update)())
{
    tVarEnum *p = new ("Debug", EA::Allocator::MEM_PERM) tVarEnum(label, title, def, values, update);
    AddSortedLabel(p);
    return p;
}

/**
  \brief As CreateByteRef, for a 2D vector variable limited to [minv, maxv].
*/
// 0x83749BC0
tVarVector2 *cVarSection::CreateVector2Ref(const char *label, const char *title, const rw::math::vpu::Vector2 &def, const rw::math::vpu::Vector2 &minv, const rw::math::vpu::Vector2 &maxv, void (*update)())
{
    tVarVector2 *p = new ("Debug", EA::Allocator::MEM_PERM) tVarVector2(label, title, def, minv, maxv, update);
    AddSortedLabel(p);
    return p;
}

/**
  \brief As CreateByteRef, for a 3D vector variable limited to [minv, maxv].
*/
// 0x83749C98
tVarVector3 *cVarSection::CreateVector3Ref(const char *label, const char *title, const rw::math::vpu::Vector3 &def, const rw::math::vpu::Vector3 &minv, const rw::math::vpu::Vector3 &maxv, void (*update)())
{
    tVarVector3 *p = new ("Debug", EA::Allocator::MEM_PERM) tVarVector3(label, title, def, minv, maxv, update);
    AddSortedLabel(p);
    return p;
}

/**
  \brief As CreateByteRef, for a 4D vector variable limited to [minv, maxv].
*/
// 0x83749D70
tVarVector4 *cVarSection::CreateVector4Ref(const char *label, const char *title, const rw::math::vpu::Vector4 &def, const rw::math::vpu::Vector4 &minv, const rw::math::vpu::Vector4 &maxv, void (*update)())
{
    tVarVector4 *p = new ("Debug", EA::Allocator::MEM_PERM) tVarVector4(label, title, def, minv, maxv, update);
    AddSortedLabel(p);
    return p;
}

/**
  \brief As CreateByteRef, for a callback variable holding the function fn.
*/
// 0x83749E48
tVarCallback *cVarSection::CreateCallbackRef(const char *label, const char *title, void (*fn)(void *), void (*update)())
{
    tVarCallback *p = new ("Debug", EA::Allocator::MEM_PERM) tVarCallback(label, title, fn, update);
    AddSortedLabel(p);
    return p;
}

/**
  \brief Finds the byte variable label of this section, creating it when it does not exist yet.
  \param label   Name of the variable.
  \param title   Title of a new variable.
  \param def     Default value of a new variable, which is also its first value.
  \param update  Function a new variable calls when its value is changed, or NULL.
  \return        The variable.
*/
// 0x83749EE8
tVarByte *cVarSection::GetByteRef(const char *label, const char *title, unsigned char def, void (*update)())
{
    tVarByte *p = static_cast<tVarByte *>(FindLabel(label));
    if (p == NULL)
    {
        p = CreateByteRef(label, title, def, update);
    }
    return p;
}

/**
  \brief Sets the value of the byte variable label of this section, which must exist.
  \param label  Name of the variable.
  \param value  New value.
*/
// 0x83734E30
void cVarSection::SetByte(const char *label, unsigned char value)
{
    tVarByte *p = static_cast<tVarByte *>(FindLabel(label));
#line 380
    XCORE_ASSERT(p && p->mType == kVarTypeByte);
    p->mValue = value;
}

/**
  \brief As GetByteRef, for a bool variable.
*/
// 0x83749F28
tVarBool *cVarSection::GetBoolRef(const char *label, const char *title, bool def, void (*update)())
{
    tVarBool *p = static_cast<tVarBool *>(FindLabel(label));
    if (p == NULL)
    {
        p = CreateBoolRef(label, title, def, update);
    }
    return p;
}

/**
  \brief As SetByte, for a bool variable.
*/
// 0x83734E98
void cVarSection::SetBool(const char *label, bool value)
{
    tVarBool *p = static_cast<tVarBool *>(FindLabel(label));
#line 397
    XCORE_ASSERT(p && p->mType == kVarTypeBool);
    p->mValue = value;
}

/**
  \brief As GetByteRef, for an int variable limited to [minv, maxv].
*/
// 0x83749F68
tVarInt *cVarSection::GetIntRef(const char *label, const char *title, int def, int minv, int maxv, void (*update)())
{
    tVarInt *p = static_cast<tVarInt *>(FindLabel(label));
    if (p == NULL)
    {
        p = CreateIntRef(label, title, def, minv, maxv, update);
    }
    return p;
}

/**
  \brief As SetByte, for an int variable.
*/
// 0x83734F00
void cVarSection::SetInt(const char *label, int value)
{
    tVarInt *p = static_cast<tVarInt *>(FindLabel(label));
#line 414
    XCORE_ASSERT(p && p->mType == kVarTypeInt);
    p->mValue = value;
}

/**
  \brief As GetByteRef, for a 4-byte (unsigned int) variable.
*/
// 0x83749FA8
tVarByte4 *cVarSection::GetByte4Ref(const char *label, const char *title, unsigned int def, void (*update)())
{
    tVarByte4 *p = static_cast<tVarByte4 *>(FindLabel(label));
    if (p == NULL)
    {
        p = CreateByte4Ref(label, title, def, update);
    }
    return p;
}

/**
  \brief As SetByte, for a 4-byte (unsigned int) variable.
*/
// 0x83734F68
void cVarSection::SetByte4(const char *label, unsigned int value)
{
    tVarByte4 *p = static_cast<tVarByte4 *>(FindLabel(label));
#line 431
    XCORE_ASSERT(p && p->mType == kVarTypeByte4);
    p->mValue = value;
}

/**
  \brief As GetByteRef, for a float variable limited to [minv, maxv].
*/
// 0x83749FE8
tVarFloat *cVarSection::GetFloatRef(const char *label, const char *title, float def, float minv, float maxv, void (*update)())
{
    tVarFloat *p = static_cast<tVarFloat *>(FindLabel(label));
    if (p == NULL)
    {
        p = CreateFloatRef(label, title, def, minv, maxv, update);
    }
    return p;
}

/**
  \brief As SetByte, for a float variable.
*/
// 0x83734FD0
void cVarSection::SetFloat(const char *label, float value)
{
    tVarFloat *p = static_cast<tVarFloat *>(FindLabel(label));
#line 448
    XCORE_ASSERT(p && p->mType == kVarTypeFloat);
    p->mValue = value;
}

/**
  \brief As GetByteRef, for a colour variable.
*/
// 0x8374A028
tVarRgba *cVarSection::GetRgbaRef(const char *label, const char *title, const rw::RGBA &def, void (*update)())
{
    tVarRgba *p = static_cast<tVarRgba *>(FindLabel(label));
    if (p == NULL)
    {
        p = CreateRgbaRef(label, title, def, update);
    }
    return p;
}

/**
  \brief As SetByte, for a colour variable.
*/
// 0x83735038
void cVarSection::SetRgba(const char *label, const rw::RGBA &value)
{
    tVarRgba *p = static_cast<tVarRgba *>(FindLabel(label));
#line 465
    XCORE_ASSERT(p && p->mType == kVarTypeRgba);
    p->mValue = value;
}

/**
  \brief As GetByteRef, for an enumeration variable; values lists the enumerators of a new
         variable (parsed by tVarEnum::ParseEnumTags), or is NULL.
*/
// 0x8374A808
tVarEnum *cVarSection::GetEnumRef(const char *label, const char *title, int def, const char *values, void (*update)())
{
    tVarEnum *p = static_cast<tVarEnum *>(FindLabel(label));
    if (p == NULL)
    {
        p = CreateEnumRef(label, title, def, values, update);
    }
    return p;
}

/**
  \brief As SetByte, for an enumeration variable.
*/
// 0x837350A8
void cVarSection::SetEnum(const char *label, int value)
{
    tVarEnum *p = static_cast<tVarEnum *>(FindLabel(label));
#line 482
    XCORE_ASSERT(p && p->mType == kVarTypeEnum);
    p->mValue = value;
}

/**
  \brief As GetByteRef, for a 2D vector variable limited to [minv, maxv].
*/
// 0x8374A068
tVarVector2 *cVarSection::GetVector2Ref(const char *label, const char *title, const rw::math::vpu::Vector2 &def, const rw::math::vpu::Vector2 &minv, const rw::math::vpu::Vector2 &maxv, void (*update)())
{
    tVarVector2 *p = static_cast<tVarVector2 *>(FindLabel(label));
    if (p == NULL)
    {
        p = CreateVector2Ref(label, title, def, minv, maxv, update);
    }
    return p;
}

/**
  \brief As SetByte, for a 2D vector variable.
*/
// 0x83735110
void cVarSection::SetVector2(const char *label, const rw::math::vpu::Vector2 &value)
{
    tVarVector2 *p = static_cast<tVarVector2 *>(FindLabel(label));
#line 499
    XCORE_ASSERT(p && p->mType == kVarTypeVector2);
    p->mValue = value;
}

/**
  \brief As GetByteRef, for a 3D vector variable limited to [minv, maxv].
*/
// 0x8374A0A8
tVarVector3 *cVarSection::GetVector3Ref(const char *label, const char *title, const rw::math::vpu::Vector3 &def, const rw::math::vpu::Vector3 &minv, const rw::math::vpu::Vector3 &maxv, void (*update)())
{
    tVarVector3 *p = static_cast<tVarVector3 *>(FindLabel(label));
    if (p == NULL)
    {
        p = CreateVector3Ref(label, title, def, minv, maxv, update);
    }
    return p;
}

/**
  \brief As SetByte, for a 3D vector variable.
*/
// 0x83735180
void cVarSection::SetVector3(const char *label, const rw::math::vpu::Vector3 &value)
{
    tVarVector3 *p = static_cast<tVarVector3 *>(FindLabel(label));
#line 516
    XCORE_ASSERT(p && p->mType == kVarTypeVector3);
    p->mValue = value;
}

/**
  \brief As GetByteRef, for a 4D vector variable limited to [minv, maxv].
*/
// 0x8374A0E8
tVarVector4 *cVarSection::GetVector4Ref(const char *label, const char *title, const rw::math::vpu::Vector4 &def, const rw::math::vpu::Vector4 &minv, const rw::math::vpu::Vector4 &maxv, void (*update)())
{
    tVarVector4 *p = static_cast<tVarVector4 *>(FindLabel(label));
    if (p == NULL)
    {
        p = CreateVector4Ref(label, title, def, minv, maxv, update);
    }
    return p;
}

/**
  \brief As SetByte, for a 4D vector variable.
*/
// 0x837351F0
void cVarSection::SetVector4(const char *label, const rw::math::vpu::Vector4 &value)
{
    tVarVector4 *p = static_cast<tVarVector4 *>(FindLabel(label));
#line 533
    XCORE_ASSERT(p && p->mType == kVarTypeVector4);
    p->mValue = value;
}

/**
  \brief As GetByteRef, for a callback variable: fn is the function a new variable holds.
*/
// 0x8374A128
tVarCallback *cVarSection::GetCallbackRef(const char *label, const char *title, void (*fn)(void *), void (*update)())
{
    tVarCallback *p = static_cast<tVarCallback *>(FindLabel(label));
    if (p == NULL)
    {
        p = CreateCallbackRef(label, title, fn, update);
    }
    return p;
}

/**
  \brief As SetByte, for a callback variable.
*/
// 0x83735260
void cVarSection::SetCallback(const char *label, void (*value)(void *))
{
    tVarCallback *p = static_cast<tVarCallback *>(FindLabel(label));
#line 550
    XCORE_ASSERT(p && p->mType == kVarTypeCallback);
    p->mValue = value;
}
