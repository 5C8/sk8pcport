// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Console variables: the variable records (tVarLabel and the tVarX types, kept by cVarMan's
/// sections) and the references code declares to them (cVarXRef), which find or create their
/// record when cVarMan exists; plus the parser of enum tag lists ("A, B = 4, C").
///
/// The asserts pass __LINE__ and the binary has those numbers: the #line directives put them on
/// their lines of the original file.

#include "consolevar.h"

#include "consolevarman.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/assert.h"

#include <string.h>

typedef SingletonHolder<cVarMan, DynamicMemorySingletonTypeTraits<cVarMan> > cVarManHolder;

cVarRef *cVarRef::sReferenceList;

/**
  \brief Whether c is a blank: space, tab, carriage return or line feed.
*/
// 0x837344C0
bool isSpace(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

/**
  \brief Whether c is a decimal digit.
*/
// 0x837344F8
bool isDigit(char c)
{
    return c >= '0' && c <= '9';
}

/**
  \brief Moves p past the blanks it points at.
  \param p  Parse position.
*/
// 0x83734520
void skipWhite(const char *&p)
{
    if (isSpace(*p))
    {
        ++p;
        skipWhite(p);
    }
}

/**
  \brief Moves p over an identifier, up to the next ',' or '=' or the end of the string, and leaves
         it after the identifier's last non-blank character.
  \param p  Parse position.
*/
// 0x83734570
void skipIdent(const char *&p)
{
    const char *identEnd = p;
    while (*p != ',' && *p != '=' && *p != 0)
    {
        const char c = *p++;
        if (!isSpace(c))
        {
            identEnd = p;
        }
    }
    p = identEnd;
}

/**
  \brief Moves p over an integer: an optional sign and the digits.
  \param p  Parse position.
*/
// 0x83734600
void skipInt(const char *&p)
{
    if (*p == '+' || *p == '-')
    {
        ++p;
    }
    while (isDigit(*p))
    {
        ++p;
    }
}

/**
  \brief Adds the reference to the list of references, and links it to its variable when cVarMan
         exists (otherwise cVarMan::Init links it).
  \param type     The variable's type.
  \param section  Path of the variable's section.
  \param label    The variable's name in its section.
  \param title    The variable's description.
  \param update   Called when the variable changes (may be NULL).
*/
// 0x8374C980
cVarRef::cVarRef(eVarType type, const char *section, const char *label, const char *title, void (*update)())
    : mConVarType(type)
    , mSection(section)
    , mLabel(label)
    , mTitle(title)
    , mUpdateFn(update)
{
    mNext = sReferenceList;
    sReferenceList = this;
    if (cVarManHolder::IsValid())
    {
        Link();
    }
}

/**
  \brief Removes the reference from the list of references.
*/
// 0x83734660
cVarRef::~cVarRef()
{
    cVarRef **link = &sReferenceList;
    if (*link != NULL)
    {
        cVarRef *next;
        do
        {
            next = (*link)->mNext;
            if (*link == this)
            {
                *link = next;
                return;
            }
            link = &(*link)->mNext;
        } while (next != NULL);
    }
    // Every reference is in the list.
    DebugBreak();
}

/**
  \brief Calls the update function, if there is one.
*/
// 0x837346B0
void cVarRef::ExecUpdate()
{
    if (mUpdateFn != NULL)
    {
        mUpdateFn();
    }
}

/**
  \brief Links the reference to its variable through the Link of its type's class.
*/
// 0x8374C760
void cVarRef::Link()
{
    switch (mConVarType)
    {
        case kVarTypeByte:
            static_cast<cVarByteRef *>(this)->Link();
            break;
        case kVarTypeBool:
            static_cast<cVarBoolRef *>(this)->Link();
            break;
        case kVarTypeInt:
            static_cast<cVarIntRef *>(this)->Link();
            break;
        case kVarTypeByte4:
            static_cast<cVarByte4Ref *>(this)->Link();
            break;
        case kVarTypeFloat:
            static_cast<cVarFloatRef *>(this)->Link();
            break;
        case kVarTypeRgba:
            static_cast<cVarRgbaRef *>(this)->Link();
            break;
        case kVarTypeEnum:
            static_cast<cVarEnumRef *>(this)->Link();
            break;
        case kVarTypeVector2:
            static_cast<cVarVector2Ref *>(this)->Link();
            break;
        case kVarTypeVector3:
            static_cast<cVarVector3Ref *>(this)->Link();
            break;
        case kVarTypeVector4:
            static_cast<cVarVector4Ref *>(this)->Link();
            break;
        case kVarTypeCallback:
            static_cast<cVarCallbackRef *>(this)->Link();
            break;
        default:
            DebugBreak();
            break;
    }
}

/**
  \brief A variable record: copies the label (at most 63 characters) and the title (at most 125).
  \param type    The variable's type.
  \param label   The variable's name.
  \param title   The variable's description.
  \param update  Called when the variable changes (may be NULL).
*/
#line 133
// 0x837346C8
tVarLabel::tVarLabel(eVarType type, const char *label, const char *title, void (*update)())
    : mType(type), mNext(NULL), mUpdateFn(update)
{
    XCORE_ASSERT(strlen(label) < sizeof(mLabel));
    strcpy(mLabel, label);
    XCORE_ASSERT(strlen(title) < sizeof(mTitle));
    strcpy(mTitle, title);
}

/// A bool variable set to its default.
// 0x837347C8
tVarBool::tVarBool(const char *label, const char *title, bool defv, void (*update)())
    : tVarLabel(kVarTypeBool, label, title, update)
    , mDefault(defv)
    , mValue(defv)
{
}

/// A reference to a bool variable (default defv); see cVarRef.
// 0x8374C9F0
cVarBoolRef::cVarBoolRef(const char *section, const char *label, const char *title, bool defv, void (*update)())
    : cVarRef(kVarTypeBool, section, label, title, update)
    , mDefault(defv)
    , mTarget(NULL)
{
}

/// Sets the variable through cVarMan (which checks its type).
// 0x8374BA80
void cVarBoolRef::Set(bool value)
{
    cVarManHolder::Get().SetBool(mSection, mLabel, value);
}

/// Finds the variable, or creates it with the reference's default.
// 0x8374BB18
void cVarBoolRef::Link()
{
    mTarget = cVarManHolder::Get().GetBoolRef(mSection, mLabel, mTitle, mDefault, mUpdateFn);
}

/// A byte variable set to its default.
// 0x83734818
tVarByte::tVarByte(const char *label, const char *title, unsigned char defv, void (*update)())
    : tVarLabel(kVarTypeByte, label, title, update)
    , mDefault(defv)
    , mValue(defv)
{
}

/// A reference to a byte variable (default defv); see cVarRef.
// 0x8374CA88
cVarByteRef::cVarByteRef(const char *section, const char *label, const char *title, unsigned char defv, void (*update)())
    : cVarRef(kVarTypeByte, section, label, title, update)
    , mDefault(defv)
    , mTarget(NULL)
{
}

/// Sets the variable through cVarMan (which checks its type).
// 0x8374BBA8
void cVarByteRef::Set(unsigned char value)
{
    cVarManHolder::Get().SetByte(mSection, mLabel, value);
}

/// Finds the variable, or creates it with the reference's default.
// 0x8374BC40
void cVarByteRef::Link()
{
    mTarget = cVarManHolder::Get().GetByteRef(mSection, mLabel, mTitle, mDefault, mUpdateFn);
}

/// An int variable limited to [minv, maxv], set to its default.
// 0x83734868
tVarInt::tVarInt(const char *label, const char *title, int defv, int minv, int maxv, void (*update)())
    : tVarLabel(kVarTypeInt, label, title, update)
    , mDefault(defv)
    , mMinValue(minv)
    , mMaxValue(maxv)
    , mValue(defv)
{
}

/// A reference to an int variable (default defv, limited to [minv, maxv]); see cVarRef.
// 0x8374CB80
cVarIntRef::cVarIntRef(const char *section, const char *label, const char *title, int defv, int minv, int maxv, void (*update)())
    : cVarRef(kVarTypeInt, section, label, title, update)
    , mDefault(defv)
    , mMinValue(minv)
    , mMaxValue(maxv)
    , mTarget(NULL)
{
}

/// Sets the variable through cVarMan (which checks its type).
// 0x8374BCD0
void cVarIntRef::Set(int value)
{
    cVarManHolder::Get().SetInt(mSection, mLabel, value);
}

/// Finds the variable, or creates it with the reference's default and limits.
// 0x8374BD68
void cVarIntRef::Link()
{
    mTarget = cVarManHolder::Get().GetIntRef(mSection, mLabel, mTitle, mDefault, mMinValue, mMaxValue, mUpdateFn);
}

/// A 4-byte variable set to its default.
// 0x837348B8
tVarByte4::tVarByte4(const char *label, const char *title, unsigned int defv, void (*update)())
    : tVarLabel(kVarTypeByte4, label, title, update)
    , mDefault(defv)
    , mValue(defv)
{
}

/// A reference to a 4-byte variable (default defv); see cVarRef.
// 0x8374CC10
cVarByte4Ref::cVarByte4Ref(const char *section, const char *label, const char *title, unsigned int defv, void (*update)())
    : cVarRef(kVarTypeByte4, section, label, title, update)
    , mDefault(defv)
    , mTarget(NULL)
{
}

/// Sets the variable through cVarMan (which checks its type).
// 0x8374BE08
void cVarByte4Ref::Set(unsigned int value)
{
    cVarManHolder::Get().SetByte4(mSection, mLabel, value);
}

/// Finds the variable, or creates it with the reference's default.
// 0x8374BEA0
void cVarByte4Ref::Link()
{
    mTarget = cVarManHolder::Get().GetByte4Ref(mSection, mLabel, mTitle, mDefault, mUpdateFn);
}

/// A float variable limited to [minv, maxv], set to its default.
// 0x83734908
tVarFloat::tVarFloat(const char *label, const char *title, float defv, float minv, float maxv, void (*update)())
    : tVarLabel(kVarTypeFloat, label, title, update)
    , mDefault(defv)
    , mMinValue(minv)
    , mMaxValue(maxv)
    , mValue(defv)
{
}

/// A reference to a float variable (default defv, limited to [minv, maxv]); see cVarRef.
// 0x8374CD20
cVarFloatRef::cVarFloatRef(const char *section, const char *label, const char *title, float defv, float minv, float maxv, void (*update)())
    : cVarRef(kVarTypeFloat, section, label, title, update)
    , mDefault(defv)
    , mMinValue(minv)
    , mMaxValue(maxv)
    , mTarget(NULL)
{
}

/// Sets the variable through cVarMan (which checks its type).
// 0x8374BF30
void cVarFloatRef::Set(float value)
{
    cVarManHolder::Get().SetFloat(mSection, mLabel, value);
}

/// Finds the variable, or creates it with the reference's default and limits.
// 0x8374BFE8
void cVarFloatRef::Link()
{
    mTarget = cVarManHolder::Get().GetFloatRef(mSection, mLabel, mTitle, mDefault, mMinValue, mMaxValue, mUpdateFn);
}

/// A colour variable set to its default.
// 0x83734980
tVarRgba::tVarRgba(const char *label, const char *title, const rw::RGBA &defv, void (*update)())
    : tVarLabel(kVarTypeRgba, label, title, update)
    , mDefault(defv)
    , mValue(defv)
{
}

/// A reference to a colour variable (default defv); see cVarRef.
// 0x8374CDD8
cVarRgbaRef::cVarRgbaRef(const char *section, const char *label, const char *title, const rw::RGBA &defv, void (*update)())
    : cVarRef(kVarTypeRgba, section, label, title, update)
    , mDefault(defv)
    , mTarget(NULL)
{
}

/// Sets the variable through cVarMan (which checks its type).
// 0x8374C0A0
void cVarRgbaRef::Set(const rw::RGBA &value)
{
    cVarManHolder::Get().SetRgba(mSection, mLabel, value);
}

/// Finds the variable, or creates it with the reference's default.
// 0x8374C138
void cVarRgbaRef::Link()
{
    mTarget = cVarManHolder::Get().GetRgbaRef(mSection, mLabel, mTitle, mDefault, mUpdateFn);
}

/// An enum variable set to its default; values is its tag list (see ParseEnumTags), or NULL.
// 0x8374A5B8
tVarEnum::tVarEnum(const char *label, const char *title, int defv, const char *values, void (*update)())
    : tVarLabel(kVarTypeEnum, label, title, update)
    , mDefault(defv)
    , mValue(defv)
    , mNumEnumTags(0)
    , mEnumTags(NULL)
    , mIdentSpace(NULL)
{
    if (values != NULL)
    {
        ParseEnumTags(values);
    }
}

/// Frees the tags and their names (both with scalar delete).
// 0x837349D8
tVarEnum::~tVarEnum()
{
    delete mEnumTags;
    mEnumTags = NULL;
    delete mIdentSpace;
    mIdentSpace = NULL;
}

/**
  \brief Makes the enum's tags from a list "name [= value], ...": a tag without a value has the
         previous tag's value + 1 (the first one 0).
  \param values  The tag list.

  Two passes: the first counts the tags and the space their names need, the second copies each
  name into mIdentSpace and reads the values. mIdentSpace is used as the write position and is
  left pointing past the last name.
*/
#line 326
// 0x83749360
void tVarEnum::ParseEnumTags(const char *values)
{
    XCORE_ASSERT(mEnumTags == 0);

    const char *p = values;
    int numTags = 0;
    int identSpaceSize = 0;
    skipWhite(p);
    while (*p != 0)
    {
        const char *srcident = p;
        skipIdent(p);
        XCORE_ASSERT(p > srcident);
        identSpaceSize += p - srcident + 1;
        skipWhite(p);
        if (*p == '=')
        {
            ++p;
            skipWhite(p);
            skipInt(p);
            skipWhite(p);
        }
#line 351
        XCORE_ASSERT(*p == ',' || *p == 0);
        if (*p == ',')
        {
            ++p;
            skipWhite(p);
        }
        ++numTags;
    }

    if (numTags == 0)
    {
        return;
    }

    mNumEnumTags = numTags;
    mEnumTags = new ("Debug", EA::Allocator::MEM_PERM) tCFMEnumTag[numTags];
    mIdentSpace = new ("Debug", EA::Allocator::MEM_PERM) char[identSpaceSize];

    p = values;
    skipWhite(p);
    int nextValue = 0;
    int tagIndex = 0;
    while (*p != 0)
    {
        const char *srcident = p;
        skipIdent(p);
#line 377
        XCORE_ASSERT(p > srcident);
        char *ident = mIdentSpace;
        mIdentSpace += p - srcident + 1;
        rw::core::stdc::MemCopy(ident, srcident, p - srcident);
        ident[p - srcident] = 0;

        int value = nextValue;
        skipWhite(p);
        if (*p == '=')
        {
            ++p;
            skipWhite(p);
            bool negative = false;
            if (*p == '+')
            {
                ++p;
            }
            else if (*p == '-')
            {
                negative = true;
                ++p;
            }
            value = 0;
#line 403
            XCORE_ASSERT(isDigit(*p));
            while (isDigit(*p))
            {
                value = value * 10 + (*p - '0');
                ++p;
            }
            if (negative)
            {
                value = -value;
            }
            skipWhite(p);
        }
#line 414
        XCORE_ASSERT(*p == ',' || *p == 0);
        if (*p == ',')
        {
            ++p;
            skipWhite(p);
        }

        nextValue = value + 1;
        mEnumTags[tagIndex].Text = ident;
        mEnumTags[tagIndex].Value = value;
        ++tagIndex;
    }
}

/// A reference to an enum variable (default defv, tags from values); see cVarRef.
// 0x8374CEF0
cVarEnumRef::cVarEnumRef(const char *section, const char *label, const char *title, int defv, const char *values, void (*update)())
    : cVarRef(kVarTypeEnum, section, label, title, update)
    , mDefault(defv)
    , mValues(values)
    , mTarget(NULL)
{
}

/// Sets the variable through cVarMan (which checks its type).
// 0x8374C1C0
void cVarEnumRef::Set(int value)
{
    cVarManHolder::Get().SetEnum(mSection, mLabel, value);
}

/// Finds the variable, or creates it with the reference's default and tags.
// 0x8374C258
void cVarEnumRef::Link()
{
    mTarget = cVarManHolder::Get().GetEnumRef(mSection, mLabel, mTitle, mDefault, mValues, mUpdateFn);
}

/// A 2D vector variable limited to [minv, maxv], set to its default.
// 0x83734A28
tVarVector2::tVarVector2(const char *label, const char *title, const rw::math::vpu::Vector2 &defv, const rw::math::vpu::Vector2 &minv, const rw::math::vpu::Vector2 &maxv, void (*update)())
    : tVarLabel(kVarTypeVector2, label, title, update)
    , mDefault(defv)
    , mMinValue(minv)
    , mMaxValue(maxv)
    , mValue(defv)
{
}

/// A reference to a 2D vector variable (default defv, limited to [minv, maxv]); see cVarRef.
// 0x8374CF78
cVarVector2Ref::cVarVector2Ref(const char *section, const char *label, const char *title, const rw::math::vpu::Vector2 &defv, const rw::math::vpu::Vector2 &minv, const rw::math::vpu::Vector2 &maxv, void (*update)())
    : cVarRef(kVarTypeVector2, section, label, title, update)
    , mDefault(defv)
    , mMinValue(minv)
    , mMaxValue(maxv)
    , mTarget(NULL)
{
}

/// Sets the variable through cVarMan (which checks its type).
// 0x8374C2F0
void cVarVector2Ref::Set(const rw::math::vpu::Vector2 &value)
{
    cVarManHolder::Get().SetVector2(mSection, mLabel, value);
}

/// Finds the variable, or creates it with the reference's default and limits.
// 0x8374C350
void cVarVector2Ref::Link()
{
    mTarget = cVarManHolder::Get().GetVector2Ref(mSection, mLabel, mTitle, mDefault, mMinValue, mMaxValue, mUpdateFn);
}

/// A 3D vector variable limited to [minv, maxv], set to its default.
// 0x83734A98
tVarVector3::tVarVector3(const char *label, const char *title, const rw::math::vpu::Vector3 &defv, const rw::math::vpu::Vector3 &minv, const rw::math::vpu::Vector3 &maxv, void (*update)())
    : tVarLabel(kVarTypeVector3, label, title, update)
    , mDefault(defv)
    , mMinValue(minv)
    , mMaxValue(maxv)
    , mValue(defv)
{
}

/// A reference to a 3D vector variable (default defv, limited to [minv, maxv]); see cVarRef.
// 0x8374D020
cVarVector3Ref::cVarVector3Ref(const char *section, const char *label, const char *title, const rw::math::vpu::Vector3 &defv, const rw::math::vpu::Vector3 &minv, const rw::math::vpu::Vector3 &maxv, void (*update)())
    : cVarRef(kVarTypeVector3, section, label, title, update)
    , mDefault(defv)
    , mMinValue(minv)
    , mMaxValue(maxv)
    , mTarget(NULL)
{
}

/// Sets the variable through cVarMan (which checks its type).
// 0x8374C3E0
void cVarVector3Ref::Set(const rw::math::vpu::Vector3 &value)
{
    cVarManHolder::Get().SetVector3(mSection, mLabel, value);
}

/// Finds the variable, or creates it with the reference's default and limits.
// 0x8374C440
void cVarVector3Ref::Link()
{
    mTarget = cVarManHolder::Get().GetVector3Ref(mSection, mLabel, mTitle, mDefault, mMinValue, mMaxValue, mUpdateFn);
}

/// A 4D vector variable limited to [minv, maxv], set to its default.
// 0x83734B08
tVarVector4::tVarVector4(const char *label, const char *title, const rw::math::vpu::Vector4 &defv, const rw::math::vpu::Vector4 &minv, const rw::math::vpu::Vector4 &maxv, void (*update)())
    : tVarLabel(kVarTypeVector4, label, title, update)
    , mDefault(defv)
    , mMinValue(minv)
    , mMaxValue(maxv)
    , mValue(defv)
{
}

/// A reference to a 4D vector variable (default defv, limited to [minv, maxv]); see cVarRef.
// 0x8374D140
cVarVector4Ref::cVarVector4Ref(const char *section, const char *label, const char *title, const rw::math::vpu::Vector4 &defv, const rw::math::vpu::Vector4 &minv, const rw::math::vpu::Vector4 &maxv, void (*update)())
    : cVarRef(kVarTypeVector4, section, label, title, update)
    , mDefault(defv)
    , mMinValue(minv)
    , mMaxValue(maxv)
    , mTarget(NULL)
{
}

/// Sets the variable through cVarMan (which checks its type).
// 0x8374C4D0
void cVarVector4Ref::Set(const rw::math::vpu::Vector4 &value)
{
    cVarManHolder::Get().SetVector4(mSection, mLabel, value);
}

/// Finds the variable, or creates it with the reference's default and limits.
// 0x8374C530
void cVarVector4Ref::Link()
{
    mTarget = cVarManHolder::Get().GetVector4Ref(mSection, mLabel, mTitle, mDefault, mMinValue, mMaxValue, mUpdateFn);
}

/// A callback variable: the function the console calls.
// 0x83734B78
tVarCallback::tVarCallback(const char *label, const char *title, void (*callback)(void *), void (*update)())
    : tVarLabel(kVarTypeCallback, label, title, update)
    , mValue(callback)
{
}

/// A reference to a callback variable (default callback); see cVarRef.
// 0x8374D260
cVarCallbackRef::cVarCallbackRef(const char *section, const char *label, const char *title, void (*callback)(void *), void (*update)())
    : cVarRef(kVarTypeCallback, section, label, title, update)
    , mCallbackFn(callback)
    , mTarget(NULL)
{
}

/// Sets the variable through cVarMan (which checks its type).
// 0x8374C5C0
void cVarCallbackRef::Set(void (*value)(void *))
{
    cVarManHolder::Get().SetCallback(mSection, mLabel, value);
}

/// Finds the variable, or creates it with the reference's callback.
// 0x8374C658
void cVarCallbackRef::Link()
{
    mTarget = cVarManHolder::Get().GetCallbackRef(mSection, mLabel, mTitle, mCallbackFn, mUpdateFn);
}
