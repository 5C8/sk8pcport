// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sync tokens: printing a sync log's token list as an indented tree of named values, and the
/// value printers of each logged type (the value, then its raw bits in hex).

#include "SyncToken.h"

#include "rw/math/fpu/vector3.h"
#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/vector4.h"
#include "scaffold/util/FastString.h"

namespace {

/// A float and its bit pattern (the PDB has the type in an anonymous namespace of utility_lib without a
/// source line; it is here for the float tokens, which print their value with its bits).
union FloatHelper
{
    float f;
    unsigned int x;
};

}

/// One level of table indentation.
static const char *sIndent = "     ";

namespace Sk8 {

int SyncToken::msIndentLevel;

/**
  \brief Prints this token and every token after it in the list, starting at indent level 0.
  \param file  The log file to write to.
*/
// 0x830A2AD0
void SyncToken::Print(ILogfile *file) const
{
    msIndentLevel = 0;
    for (const SyncToken *token = this; token != NULL; token = token->mNext)
        token->PrintImpl(file);
}

/**
  \brief Writes the indentation of the current table level.
  \param file  The log file to write to.
*/
// 0x830B2018
void SyncToken::PrintIndent(ILogfile *file) const
{
    for (int level = 0; level < msIndentLevel; ++level)
        file->Log("%s", sIndent);
}

/**
  \brief Opens a named table (its name and a brace, then one level deeper) or closes the current one.
  \param file  The log file to write to.
*/
// 0x830B2088
void TableSyncToken::PrintImpl(ILogfile *file) const
{
    if (mMode == PUSH)
    {
        PrintIndent(file);
        file->Log("%s =\n", mName);
        PrintIndent(file);
        file->Log("{\n");
        ++msIndentLevel;
    }
    else
    {
        --msIndentLevel;
        PrintIndent(file);
        file->Log("}\n");
    }
}

// The value printers: the value, then its bits in hex.

// 0x830B2148
template <>
void ValueSyncToken<bool>::PrintValue(ILogfile *file) const
{
    file->Log("%s\n", mValue ? "true" : "false");
}

// 0x830B21A0
template <>
void ValueSyncToken<signed char>::PrintValue(ILogfile *file) const
{
    file->Log("%c [0x%08x]\n", mValue, mValue);
}

// 0x830B21F0
template <>
void ValueSyncToken<unsigned char>::PrintValue(ILogfile *file) const
{
    file->Log("%c [0x%08x]\n", mValue, mValue);
}

// 0x830B2238
template <>
void ValueSyncToken<short>::PrintValue(ILogfile *file) const
{
    file->Log("%d [0x%08x]\n", mValue, mValue);
}

// 0x830B2288
template <>
void ValueSyncToken<unsigned short>::PrintValue(ILogfile *file) const
{
    file->Log("%u [0x%08x]\n", mValue, mValue);
}

// 0x830B22D0
template <>
void ValueSyncToken<int>::PrintValue(ILogfile *file) const
{
    file->Log("%d [0x%08x]\n", mValue, mValue);
}

// 0x830B2318
template <>
void ValueSyncToken<unsigned int>::PrintValue(ILogfile *file) const
{
    file->Log("%u [0x%08x]\n", mValue, mValue);
}

// 0x830B2360
template <>
void ValueSyncToken<__int64>::PrintValue(ILogfile *file) const
{
    file->Log("%I64d [%#I64x]\n", mValue, mValue);
}

// 0x830B23A8
template <>
void ValueSyncToken<unsigned __int64>::PrintValue(ILogfile *file) const
{
    file->Log("%I64u [%#I64x]\n", mValue, mValue);
}

// 0x830B23F0
template <>
void ValueSyncToken<float>::PrintValue(ILogfile *file) const
{
    file->Log("%f [0x%08x]\n", mValue, *reinterpret_cast<const unsigned int *>(&mValue));
}

// 0x830B2440
template <>
void ValueSyncToken<double>::PrintValue(ILogfile *file) const
{
    file->Log("%f [%#I64x]\n", mValue, *reinterpret_cast<const unsigned __int64 *>(&mValue));
}

// 0x830B2490
template <>
void ValueSyncToken<rw::math::vpu::Vector3>::PrintValue(ILogfile *file) const
{
    const float x = mValue.GetX();
    const float y = mValue.GetY();
    const float z = mValue.GetZ();
    file->Log("(%f, %f, %f), [0x%08x, 0x%08x, 0x%08x]\n",
              x, y, z,
              *reinterpret_cast<const unsigned int *>(&x),
              *reinterpret_cast<const unsigned int *>(&y),
              *reinterpret_cast<const unsigned int *>(&z));
}

// 0x830B2548
template <>
void ValueSyncToken<rw::math::fpu::Vector3Template<float> >::PrintValue(ILogfile *file) const
{
    const float x = mValue.x;
    const float y = mValue.y;
    const float z = mValue.z;
    file->Log("(%f, %f, %f), [0x%08x, 0x%08x, 0x%08x]\n",
              x, y, z,
              *reinterpret_cast<const unsigned int *>(&x),
              *reinterpret_cast<const unsigned int *>(&y),
              *reinterpret_cast<const unsigned int *>(&z));
}

// 0x830B25D0
template <>
void ValueSyncToken<rw::math::vpu::Vector4>::PrintValue(ILogfile *file) const
{
    const float x = mValue.GetX();
    const float y = mValue.GetY();
    const float z = mValue.GetZ();
    const float w = mValue.GetW();
    file->Log("(%f, %f, %f, %f), [0x%08x, 0x%08x, 0x%08x, 0x%08x]\n",
              x, y, z, w,
              *reinterpret_cast<const unsigned int *>(&x),
              *reinterpret_cast<const unsigned int *>(&y),
              *reinterpret_cast<const unsigned int *>(&z),
              *reinterpret_cast<const unsigned int *>(&w));
}

// 0x830B26B8
template <>
void ValueSyncToken<rw::math::vpu::VecFloat>::PrintValue(ILogfile *file) const
{
    const float value = mValue;
    file->Log("(%f), [0x%08x]\n", value, *reinterpret_cast<const unsigned int *>(&value));
}

/**
  \brief Prints the matrix's four rows, one per line, one level deeper than the name.
*/
// 0x830B2728
template <>
void ValueSyncToken<rw::math::vpu::Matrix44Affine>::PrintValue(ILogfile *file) const
{
    file->Log("\n");
    ++msIndentLevel;
    for (int row = 0; row < 4; ++row)
    {
        const rw::math::vpu::Vector3 &axis = mValue.GetRow(row);
        const float x = axis.GetX();
        const float y = axis.GetY();
        const float z = axis.GetZ();
        PrintIndent(file);
        file->Log("(%f, %f, %f), [0x%08x, 0x%08x, 0x%08x]\n",
                  x, y, z,
                  *reinterpret_cast<const unsigned int *>(&x),
              *reinterpret_cast<const unsigned int *>(&y),
              *reinterpret_cast<const unsigned int *>(&z));
    }
    --msIndentLevel;
}

/**
  \brief Prints the matrix's four rows, one per line, one level deeper than the name.
*/
// 0x830B2860
template <>
void ValueSyncToken<rw::math::vpu::Matrix44>::PrintValue(ILogfile *file) const
{
    file->Log("\n");
    ++msIndentLevel;
    for (int row = 0; row < 4; ++row)
    {
        const rw::math::vpu::Vector4 &axis = mValue.GetRow(row);
        const float x = axis.GetX();
        const float y = axis.GetY();
        const float z = axis.GetZ();
        const float w = axis.GetW();
        PrintIndent(file);
        file->Log("(%f, %f, %f, %f), [0x%08x, 0x%08x, 0x%08x, 0x%08x]\n",
                  x, y, z, w,
                  *reinterpret_cast<const unsigned int *>(&x),
              *reinterpret_cast<const unsigned int *>(&y),
              *reinterpret_cast<const unsigned int *>(&z),
              *reinterpret_cast<const unsigned int *>(&w));
    }
    --msIndentLevel;
}

// 0x830B29C0
template <>
void ValueSyncToken<rw::math::vpu::Quaternion>::PrintValue(ILogfile *file) const
{
    const float x = mValue.GetX();
    const float y = mValue.GetY();
    const float z = mValue.GetZ();
    const float w = mValue.GetW();
    file->Log("(%f, %f, %f, %f), [0x%08x, 0x%08x, 0x%08x, 0x%08x]\n",
              x, y, z, w,
              *reinterpret_cast<const unsigned int *>(&x),
              *reinterpret_cast<const unsigned int *>(&y),
              *reinterpret_cast<const unsigned int *>(&z),
              *reinterpret_cast<const unsigned int *>(&w));
}

// 0x830C2598
template <>
void ValueSyncToken<Util::FastString<30> >::PrintValue(ILogfile *file) const
{
    char text[Util::FastString<30>::MAX_SIZE];
    mValue.ToUpperString(text);
    file->Log("(%s)\n", text);
}

// 0x830C54E0
template <>
void ValueSyncToken<Util::FastString<36> >::PrintValue(ILogfile *file) const
{
    // Binary bug, kept: the buffer is the 31 bytes of a FastString<30> (as in the function above),
    // so decoding 36 characters and their terminator writes past it. The compiler dropped the
    // out-of-bounds terminator store, so the printed text runs on into whatever follows it.
    char text[Util::FastString<30>::MAX_SIZE];
    mValue.ToUpperString(text);
    file->Log("(%s)\n", text);
}

} // namespace Sk8
