// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Packing of the command data blocks into byte streams: pad input, spawns, teleports, contacts,
/// with vectors sent as halfs and unit normals in 32 bits.

#include "commanddata.h"

#include "render/half/half.h"
#include "rw/math/vpu/detail/scalar_operation_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "scaffold/core/math/math.h"
#include "Util/ByteStream.h"

// Largest magnitudes of the x (15 bits) and y (14 bits) fields of a CompressedNormal.
static const float kMaxValueX = 32767.0f;
static const float kMaxValueY = 16383.0f;
static const float kInvMaxValueX = 1.0f / kMaxValueX;
static const float kInvMaxValueY = 1.0f / kMaxValueY;

namespace {

/// Writes the x, y and z of vec (12 bytes).
// 0x82A15CE8
void Write(Sk8::ByteStream &bs, const rw::math::vpu::Vector3 &vec)
{
    bs.Write(reinterpret_cast<const float *>(&vec), 3);
}

/// Reads x, y and z into vec (12 bytes); w is left as it was.
// 0x82A15CF8
void Read(Sk8::ByteStream &bs, rw::math::vpu::Vector3 &vec)
{
    bs.Read(reinterpret_cast<float *>(&vec), 3);
}

/// Writes the four rows of mtx, 12 bytes each.
// 0x82A15D08
void Write(Sk8::ByteStream &bs, const rw::math::vpu::Matrix44Affine &mtx)
{
    Write(bs, mtx.XAxis());
    Write(bs, mtx.YAxis());
    Write(bs, mtx.ZAxis());
    Write(bs, mtx.WAxis());
}

/// Reads the four rows of mtx, 12 bytes each.
// 0x82A15D90
void Read(Sk8::ByteStream &bs, rw::math::vpu::Matrix44Affine &mtx)
{
    Read(bs, mtx.XAxis());
    Read(bs, mtx.YAxis());
    Read(bs, mtx.ZAxis());
    Read(bs, mtx.WAxis());
}

/// Writes x, y and z of vec as halfs (6 bytes).
// 0x82A163B0
void WriteCompressed(Sk8::ByteStream &bs, const rw::math::vpu::Vector3 &vec)
{
    const float *xyz = reinterpret_cast<const float *>(&vec);
    {
        const half h(xyz[0]);
        bs.Write(h.bits());
    }
    {
        const half h(xyz[1]);
        bs.Write(h.bits());
    }
    {
        const half h(xyz[2]);
        bs.Write(h.bits());
    }
}

/// Reads x, y and z of vec written by WriteCompressed; w is left as it was.
// 0x82A15E18
void ReadCompressed(Sk8::ByteStream &bs, rw::math::vpu::Vector3 &vec)
{
    unsigned short bits[3];
    bs.Read(bits, 3);

    float *xyz = reinterpret_cast<float *>(&vec);
    half component;
    component.setBits(bits[0]);
    xyz[0] = component;
    component.setBits(bits[1]);
    xyz[1] = component;
    component.setBits(bits[2]);
    xyz[2] = component;
}

/// Bits of CompressedNormal::sign: the components that are negative.
enum Sign
{
    Sign_XNeg = 1,
    Sign_YNeg = 2,
    Sign_ZNeg = 4,
};

/// A unit normal packed into 32 bits: the magnitudes of x and y and the signs of all three
/// components (z is rebuilt from the unit length).
union CompressedNormal
{
    struct
    {
        unsigned int x : 15;
        unsigned int y : 14;
        unsigned int sign : 3;
    };
    unsigned int value;
};

/// A pad state packed into 64 bits: the digital buttons as bits, the triggers as 0-255 and the
/// stick axes as -127-127.
union CompressedInput
{
    struct
    {
        unsigned short buttons;
        unsigned char LT;
        unsigned char RT;
        signed char LX;
        signed char LY;
        signed char RX;
        signed char RY;
    };
    unsigned __int64 value;
};

/// Indices into InputDevices::CacheLine::Buttons: the analog triggers and the stick axes, each
/// stick axis as its positive and its negative half. The others (0-9, 12-15) are digital buttons.
enum
{
    kButtonLT = 10,
    kButtonRT = 11,
    kButtonLXPositive = 16,
    kButtonLXNegative = 17,
    kButtonLYPositive = 18,
    kButtonLYNegative = 19,
    kButtonRXPositive = 20,
    kButtonRXNegative = 21,
    kButtonRYPositive = 22,
    kButtonRYNegative = 23,
};

/// sign if value is negative, else 0 (also for a NaN).
// 0x82A157B8
unsigned int GetSign(float value, Sign sign)
{
    return value < 0.0f ? sign : 0;
}

/// -1 if the sign bit of value is set, else 1.
// 0x82A157E0
float GetSignMultiplier(unsigned int value, Sign sign)
{
    return (value & sign) != 0 ? -1.0f : 1.0f;
}

/// Writes a unit normal in 32 bits (CompressedNormal).
// 0x82A16478
void WriteCompressedNormal(Sk8::ByteStream &bs, const rw::math::vpu::Vector3 &normal)
{
    CompressedNormal compressed;
    compressed.x = static_cast<unsigned int>(static_cast<float>(rw::math::vpu::Abs(normal.GetX()) * kMaxValueX));
    compressed.y = static_cast<unsigned int>(static_cast<float>(rw::math::vpu::Abs(normal.GetY()) * kMaxValueY));
    compressed.sign = GetSign(normal.GetX(), Sign_XNeg) | GetSign(normal.GetY(), Sign_YNeg) | GetSign(normal.GetZ(), Sign_ZNeg);
    bs.Write(compressed.value);
}

/// Reads a unit normal written by WriteCompressedNormal: z is rebuilt from x and y, and the result
/// normalized again.
// 0x82A16628
// (#line: body on lines 159-174 as in the original file; the asserts report lines 166-168 and 171-173.)
void ReadCompressedNormal(Sk8::ByteStream &bs, rw::math::vpu::Vector3 &vec)
#line 159
{
    CompressedNormal compressed;
    bs.Read(compressed.value);
    const float x = GetSignMultiplier(compressed.sign, Sign_XNeg) * (compressed.x * kInvMaxValueX);
    const float y = GetSignMultiplier(compressed.sign, Sign_YNeg) * (compressed.y * kInvMaxValueY);
    // Unit length: z * z = 1 - x * x - y * y, which rounding can take just below 0.
    const float z = rw::math::vpu::Sqrt(rw::math::vpu::Max(1.0f - x * x - y * y, 0.0f)) * GetSignMultiplier(compressed.sign, Sign_ZNeg);
    XCORE_ASSERT(!Math::IsNaN( x ));
    XCORE_ASSERT(!Math::IsNaN( y ));
    XCORE_ASSERT(!Math::IsNaN( z ));

    vec = rw::math::vpu::Normalize(rw::math::vpu::Vector3(x, y, z));
    XCORE_ASSERT(!Math::IsNaN( vec.GetX() ));
    XCORE_ASSERT(!Math::IsNaN( vec.GetY() ));
    XCORE_ASSERT(!Math::IsNaN( vec.GetZ() ));
}

} // namespace

namespace Sk8 {

/**
  \brief Writes the pad state in 8 bytes (CompressedInput): the digital buttons as bits (pressed
         when above 0), the triggers scaled to 0-255 and each stick axis, positive half minus
         negative half, scaled to -127-127.
  \param bs  Stream to write to.
*/
// 0x82A16A40
void PlayerInputData::Pack(ByteStream &bs) const
{
    const float *buttons = mCacheLine.Buttons;
    CompressedInput input;

    input.buttons = 0;
    input.buttons |= buttons[0] > 0.0f ? 0x0001 : 0;
    input.buttons |= buttons[1] > 0.0f ? 0x0002 : 0;
    input.buttons |= buttons[2] > 0.0f ? 0x0004 : 0;
    input.buttons |= buttons[3] > 0.0f ? 0x0008 : 0;
    input.buttons |= buttons[4] > 0.0f ? 0x0010 : 0;
    input.buttons |= buttons[5] > 0.0f ? 0x0020 : 0;
    input.buttons |= buttons[6] > 0.0f ? 0x0040 : 0;
    input.buttons |= buttons[7] > 0.0f ? 0x0080 : 0;
    input.buttons |= buttons[8] > 0.0f ? 0x0100 : 0;
    input.buttons |= buttons[9] > 0.0f ? 0x0200 : 0;
    input.buttons |= buttons[12] > 0.0f ? 0x0400 : 0;
    input.buttons |= buttons[13] > 0.0f ? 0x0800 : 0;
    input.buttons |= buttons[14] > 0.0f ? 0x1000 : 0;
    input.buttons |= buttons[15] > 0.0f ? 0x2000 : 0;

    input.LT = static_cast<unsigned char>(buttons[kButtonLT] * 255.0f);
    input.RT = static_cast<unsigned char>(buttons[kButtonRT] * 255.0f);
    input.LX = static_cast<signed char>((buttons[kButtonLXPositive] - buttons[kButtonLXNegative]) * 127.0f);
    input.LY = static_cast<signed char>((buttons[kButtonLYPositive] - buttons[kButtonLYNegative]) * 127.0f);
    input.RX = static_cast<signed char>((buttons[kButtonRXPositive] - buttons[kButtonRXNegative]) * 127.0f);
    input.RY = static_cast<signed char>((buttons[kButtonRYPositive] - buttons[kButtonRYNegative]) * 127.0f);

    bs.Write(input.value);
}

/**
  \brief Reads the pad state written by Pack: buttons 1 or 0, triggers 0-1, and each stick axis
         split back into its positive and negative half (0-1 each).
  \param bs  Stream to read from.
*/
// 0x82A16DA0
void PlayerInputData::Unpack(ByteStream &bs)
{
    CompressedInput input;
    bs.Read(input.value);

    float *buttons = mCacheLine.Buttons;
    buttons[0] = (input.buttons & 0x0001) != 0 ? 1.0f : 0.0f;
    buttons[1] = (input.buttons & 0x0002) != 0 ? 1.0f : 0.0f;
    buttons[2] = (input.buttons & 0x0004) != 0 ? 1.0f : 0.0f;
    buttons[3] = (input.buttons & 0x0008) != 0 ? 1.0f : 0.0f;
    buttons[4] = (input.buttons & 0x0010) != 0 ? 1.0f : 0.0f;
    buttons[5] = (input.buttons & 0x0020) != 0 ? 1.0f : 0.0f;
    buttons[6] = (input.buttons & 0x0040) != 0 ? 1.0f : 0.0f;
    buttons[7] = (input.buttons & 0x0080) != 0 ? 1.0f : 0.0f;
    buttons[8] = (input.buttons & 0x0100) != 0 ? 1.0f : 0.0f;
    buttons[9] = (input.buttons & 0x0200) != 0 ? 1.0f : 0.0f;
    buttons[12] = (input.buttons & 0x0400) != 0 ? 1.0f : 0.0f;
    buttons[13] = (input.buttons & 0x0800) != 0 ? 1.0f : 0.0f;
    buttons[14] = (input.buttons & 0x1000) != 0 ? 1.0f : 0.0f;
    buttons[15] = (input.buttons & 0x2000) != 0 ? 1.0f : 0.0f;

    buttons[kButtonLT] = input.LT * (1.0f / 255.0f);
    buttons[kButtonRT] = input.RT * (1.0f / 255.0f);
    buttons[kButtonLXPositive] = input.LX > 0 ? input.LX * (1.0f / 127.0f) : 0.0f;
    buttons[kButtonLXNegative] = input.LX < 0 ? input.LX * (-1.0f / 127.0f) : 0.0f;
    buttons[kButtonLYPositive] = input.LY > 0 ? input.LY * (1.0f / 127.0f) : 0.0f;
    buttons[kButtonLYNegative] = input.LY < 0 ? input.LY * (-1.0f / 127.0f) : 0.0f;
    buttons[kButtonRXPositive] = input.RX > 0 ? input.RX * (1.0f / 127.0f) : 0.0f;
    buttons[kButtonRXNegative] = input.RX < 0 ? input.RX * (-1.0f / 127.0f) : 0.0f;
    buttons[kButtonRYPositive] = input.RY > 0 ? input.RY * (1.0f / 127.0f) : 0.0f;
    buttons[kButtonRYNegative] = input.RY < 0 ? input.RY * (-1.0f / 127.0f) : 0.0f;
}

// 0x82A17238
void PlayerSpawnData::Pack(ByteStream &bs) const
{
    bs.Write(mPlayerIndex);
    Write(bs, mWhere);
}

// 0x82A172E8
void PlayerSpawnData::Unpack(ByteStream &bs)
{
    bs.Read(mPlayerIndex);
    Read(bs, mWhere);
}

// 0x82A17398
void PlayerUnSpawnData::Pack(ByteStream &bs) const
{
    bs.Write(mPlayerIndex);
    bs.Write(mDisconnected);
}

// 0x82A17408
void PlayerUnSpawnData::Unpack(ByteStream &bs)
{
    bs.Read(mPlayerIndex);
    bs.Read(mDisconnected);
}

// 0x82A17478
void GhostSpawnData::Pack(ByteStream &bs) const
{
    bs.Write(mSimPlayerIndex);
    Write(bs, mWhere);
}

// 0x82A17528
void GhostSpawnData::Unpack(ByteStream &bs)
{
    bs.Read(mSimPlayerIndex);
    Read(bs, mWhere);
}

// 0x82A175D8
void AiSpawnData::Pack(ByteStream &bs) const
{
    bs.Write(mPlayerIndex);
    bs.Write(mRecipeId);
    Write(bs, mWhere);
    bs.WriteEnum(mClientType);
    bs.Write(mSkaterProfileName, mSkaterProfileNameMaxLength);
}

// 0x82A176B0
void AiSpawnData::Unpack(ByteStream &bs)
{
    bs.Read(mPlayerIndex);
    bs.Read(mRecipeId);
    Read(bs, mWhere);
    bs.ReadEnum(mClientType);
    bs.Read(mSkaterProfileName, mSkaterProfileNameMaxLength);
}

// 0x82A17778
void AiUnSpawnData::Pack(ByteStream &bs) const
{
    bs.Write(mPlayerIndex);
}

// 0x82A17798
void AiUnSpawnData::Unpack(ByteStream &bs)
{
    bs.Read(mPlayerIndex);
}

// 0x82A177B8
void PlayerTeleportData::Pack(ByteStream &bs) const
{
    bs.Write(mPlayerIndex);
    bs.WriteEnum(mFootForward);
    Write(bs, mWhere);
}

// 0x82A17880
void PlayerTeleportData::Unpack(ByteStream &bs)
{
    bs.Read(mPlayerIndex);
    bs.ReadEnum(mFootForward);
    Read(bs, mWhere);
}

// 0x82A17940
void PlayerWipeoutData::Pack(ByteStream &bs) const
{
    bs.Write(mPlayerIndex);
}

// 0x82A17960
void PlayerWipeoutData::Unpack(ByteStream &bs)
{
    bs.Read(mPlayerIndex);
}

// 0x82A17980
void PlayerPinData::Pack(ByteStream &bs) const
{
    bs.Write(mPlayerIndex);
    bs.Write(mPin);
}

// 0x82A179F0
void PlayerPinData::Unpack(ByteStream &bs)
{
    bs.Read(mPlayerIndex);
    bs.Read(mPin);
}

// 0x82A17A60
void PlayerSetTransformData::Pack(ByteStream &bs) const
{
    bs.Write(mPlayerIndex);
    Write(bs, mTransform);
}

// 0x82A17B10
void PlayerSetTransformData::Unpack(ByteStream &bs)
{
    bs.Read(mPlayerIndex);
    Read(bs, mTransform);
}

/**
  \brief Writes the contact point and normal as halfs, then the part index as a byte, only when
         it is not 0.
  \param bs  Stream to write to.
*/
// 0x82A17BC0
void ContactData::Pack(ByteStream &bs) const
{
    WriteCompressed(bs, mPoint);
    WriteCompressed(bs, mNormal);
    if (mPartIndex != 0)
    {
        const unsigned char index = static_cast<unsigned char>(mPartIndex);
        bs.Write(index);
    }
}

/**
  \brief Reads a contact written by Pack: the part index is 0 when the stream ends after the
         normal.
  \param bs  Stream to read from.
*/
// 0x82A17C48
void ContactData::Unpack(ByteStream &bs)
{
    ReadCompressed(bs, mPoint);
    ReadCompressed(bs, mNormal);

    unsigned char index = 0;
    if (bs.GetPos() != bs.GetSize())
        bs.Read(index);
    mPartIndex = index;
}

/**
  \brief Writes each contact as its compressed normal and its point as halfs (asserts that there
         is at least one).
  \param bs  Stream to write to.
*/
// 0x82A17D68
// (#line: body on lines 529-535 as in the original file; the assert reports line 530.)
void SkateboardContactsData::Pack(ByteStream &bs) const
#line 529
{
    XCORE_ASSERT(mCount > 0);
    for (unsigned int i = 0; i < mCount; ++i)
    {
        WriteCompressedNormal(bs, mNormal[i]);
        WriteCompressed(bs, mPoint[i]);
    }
}

/**
  \brief Reads contacts written by Pack until the end of the stream.
  \param bs  Stream to read from.
*/
// 0x82A17E08
void SkateboardContactsData::Unpack(ByteStream &bs)
{
    for (mCount = 0; bs.GetPos() != bs.GetSize(); ++mCount)
    {
        ReadCompressedNormal(bs, mNormal[mCount]);
        ReadCompressed(bs, mPoint[mCount]);
    }
}

/**
  \brief Writes each contact as its compressed normal, its point as halfs and its part index as a
         byte (asserts that there is at least one).
  \param bs  Stream to write to.
*/
// 0x82A17EF8
// (#line: body on lines 554-562 as in the original file; the assert reports line 555.)
void SkeletonContactsData::Pack(ByteStream &bs) const
#line 554
{
    XCORE_ASSERT(mCount > 0);
    for (unsigned int i = 0; i < mCount; ++i)
    {
        WriteCompressedNormal(bs, mNormal[i]);
        WriteCompressed(bs, mPoint[i]);
        const signed char partIndex = static_cast<signed char>(mPartIndex[i]);
        bs.Write(partIndex);
    }
}

/**
  \brief Reads contacts written by Pack until the end of the stream.
  \param bs  Stream to read from.
*/
// 0x82A17FC0
void SkeletonContactsData::Unpack(ByteStream &bs)
{
    for (mCount = 0; bs.GetPos() != bs.GetSize(); ++mCount)
    {
        ReadCompressedNormal(bs, mNormal[mCount]);
        ReadCompressed(bs, mPoint[mCount]);
        signed char tmp;
        bs.Read(tmp);
        mPartIndex[mCount] = tmp;
    }
}

} // namespace Sk8
