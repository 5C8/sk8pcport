// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE element descriptions: construction, value limits and quantisation, and the packing of element
/// values into the bit-packed key and interval data of a take.

#include "iceelement.h"

#include "icemath.h"
#include "xcore/impl/assert.h"

/**
  \brief Describes an element with float values (eICE_FIXED or eICE_FLOAT data).
  \param tag           Short name of the element (take files, scripts).
  \param displayName   Name shown in the editor.
  \param channelNumber Channel the element belongs to (ICEChannels).
  \param elementType   eICE_KEY or eICE_INTERVAL.
  \param dataType      How the value bits are read (ICEDataType).
  \param dataBits      Bits each value takes in the packed take data.
  \param defaultValue  Default value.
  \param minValue      Smallest value.
  \param maxValue      Largest value.
  \param cubicLinear   Element that switches the interpolation of this one between cubic and linear.
  \param tangentScale  Element that scales the tangents of this one.
  \param inputType     How the editor changes the value (ICEInputType).
  \param incButton     Editor action that increases the value.
  \param decButton     Editor action that decreases the value.
  \param incDecSpeed   Editor change speed.
  \param incDecAccel   Editor change acceleration.
  \param incDecDecel   Editor change deceleration.
  \param tokensType    Where the names of the values come from (ICETokensType).
  \param ptrTokens     Names of the values.
  \param tokens        Number of names in ptrTokens.
  \param roll          Whether the editor wraps the value around at its limits.
  \param shiftKey      Whether the editor buttons need the shift key.
*/
// 0x8393A340
ICEElementDesc::ICEElementDesc(const char *tag, const char *displayName, int channelNumber, int elementType, int dataType, int dataBits, float defaultValue, float minValue, float maxValue, int cubicLinear, int tangentScale, int inputType, int incButton, int decButton, float incDecSpeed, float incDecAccel, float incDecDecel, int tokensType, const char **ptrTokens, int tokens, bool roll, bool shiftKey)
    : sTag(tag),
      sDisplayName(displayName),
      nChannelNumber(channelNumber),
      nElementType(elementType),
      nDataType(dataType),
      nDataBits(dataBits),
      vDefaultValue(defaultValue),
      vMinValue(minValue),
      vMaxValue(maxValue),
      fQuantSlotsHi(0.0f),
      fQuantRangeHi(0.0f),
      fQuantSlotsLo(0.0f),
      fQuantRangeLo(0.0f),
      nCubicLinear(cubicLinear),
      nTangentScale(tangentScale),
      nInputType(inputType),
      nIncButton(incButton),
      nDecButton(decButton),
      fIncDecSpeed(incDecSpeed),
      fIncDecAccel(incDecAccel),
      fIncDecDecel(incDecDecel),
      nTokensType(tokensType),
      pTokens(ptrTokens),
      nTokens(tokens),
      bRoll(roll),
      bShiftKey(shiftKey)
{
}

/**
  \brief Describes an element with integer values (eICE_INT, eICE_UINT or eICE_HASH data); the
         parameters are those of the float constructor, with integer default, minimum and maximum.
*/
// 0x8393A3F0
ICEElementDesc::ICEElementDesc(const char *tag, const char *displayName, int channelNumber, int elementType, int dataType, int dataBits, int defaultValue, int minValue, int maxValue, int cubicLinear, int tangentScale, int inputType, int incButton, int decButton, float incDecSpeed, float incDecAccel, float incDecDecel, int tokensType, const char **ptrTokens, int tokens, bool roll, bool shiftKey)
    : sTag(tag),
      sDisplayName(displayName),
      nChannelNumber(channelNumber),
      nElementType(elementType),
      nDataType(dataType),
      nDataBits(dataBits),
      vDefaultValue(defaultValue),
      vMinValue(minValue),
      vMaxValue(maxValue),
      fQuantSlotsHi(0.0f),
      fQuantRangeHi(0.0f),
      fQuantSlotsLo(0.0f),
      fQuantRangeLo(0.0f),
      nCubicLinear(cubicLinear),
      nTangentScale(tangentScale),
      nInputType(inputType),
      nIncButton(incButton),
      nDecButton(decButton),
      fIncDecSpeed(incDecSpeed),
      fIncDecAccel(incDecAccel),
      fIncDecDecel(incDecDecel),
      nTokensType(tokensType),
      pTokens(ptrTokens),
      nTokens(tokens),
      bRoll(roll),
      bShiftKey(shiftKey)
{
}

/**
  \brief Empty description: every field zero.
*/
// 0x8393A4A8
ICEElementDesc::ICEElementDesc()
    : sTag(NULL),
      sDisplayName(NULL),
      nChannelNumber(0),
      nElementType(0),
      nDataType(0),
      nDataBits(0),
      fQuantSlotsHi(0.0f),
      fQuantRangeHi(0.0f),
      fQuantSlotsLo(0.0f),
      fQuantRangeLo(0.0f),
      nCubicLinear(0),
      nTangentScale(0),
      nInputType(0),
      nIncButton(0),
      nDecButton(0),
      fIncDecSpeed(0.0f),
      fIncDecAccel(0.0f),
      fIncDecDecel(0.0f),
      nTokensType(0),
      pTokens(NULL),
      nTokens(0),
      bRoll(false),
      bShiftKey(false)
{
}

/**
  \brief Quantises a fixed point value: the value is clamped to the element's limits, and the parts of
         the range below and above the default value are mapped onto their quantisation slots
         (the default value itself encodes as fQuantSlotsLo).
  \param value  Value to encode.
  \return       Slot number, nDataBits wide.
*/
// 0x839365E0
unsigned int ICEElementDesc::Encode(float value) const
{
    float offset = ICE::Clamp(value, vMinValue.Float(), vMaxValue.Float()) - vDefaultValue.Float();

    if ((offset < 0.0f) && (fQuantRangeLo > 0.0f))
        return ICE::RoundFloatToInt(((fQuantSlotsLo * offset) / fQuantRangeLo) + fQuantSlotsLo);

    if ((offset > 0.0f) && (fQuantRangeHi > 0.0f))
        return ICE::RoundFloatToInt(((fQuantSlotsHi * offset) / fQuantRangeHi) + fQuantSlotsLo);

    return ICE::RoundFloatToInt(fQuantSlotsLo);
}

/**
  \brief Turns a quantisation slot back into a fixed point value (inverse of Encode).
  \param value  Slot number.
  \return       Value of the slot.
*/
// 0x839366F8
float ICEElementDesc::Decode(unsigned int value) const
{
    float offset = ICE::IntToFloat(value) - fQuantSlotsLo;

    if ((offset < 0.0f) && (fQuantSlotsLo > 0.0f))
        return ((fQuantRangeLo * offset) / fQuantSlotsLo) + vDefaultValue.Float();

    if ((offset > 0.0f) && (fQuantSlotsHi > 0.0f))
        return ((fQuantRangeHi * offset) / fQuantSlotsHi) + vDefaultValue.Float();

    return vDefaultValue.Float();
}

/**
  \brief Checks the description (data type, input type, channel, bit count and value limits) and works
         out the quantisation of fixed point values. Float values always take 32 bits.
*/
// The asserts pass __LINE__: the function sits on its lines in the original ICEElement.cpp.
#line 168
// 0x83936778
void ICEElementDesc::Init()
{
    XCORE_ASSERT(nDataType < eICE_NUM_DATA_TYPES);
    XCORE_ASSERT(nInputType < eICE_NUM_INPUT_TYPES);
    XCORE_ASSERT(nChannelNumber < eICE_NUM_CHANNELS);
    XCORE_ASSERT(nDataBits == ICE::Clamp( nDataBits, 1, 32));

    // Only fixed point values are quantised.
    fQuantSlotsLo = fQuantRangeLo = fQuantSlotsHi = fQuantRangeHi = 0.0f;

    switch (nDataType)
    {
        case eICE_FLOAT:
        {
            // A float value is stored as it is, in all 32 bits of the element data whatever
            // nDataBits the element table gives, and it is not quantised. Only its limits are
            // checked: the largest value must not be below the smallest one, and the default value
            // must lie between them.
            float min = vMinValue.Float();
            float max = vMaxValue.Float();
            float def = vDefaultValue.Float();

            XCORE_ASSERT(max >= min);
            XCORE_ASSERT(def == ICE::Clamp( def, min, max));
            nDataBits = 32;
            break;
        }

        case eICE_FIXED:
        {
            // A fixed point value is quantised into the (1 << nDataBits) - 1 slots of its range. The
            // slots are shared between the parts of the range below and above the default value in
            // proportion to their lengths, so that the default value is encoded exactly.
            float min = vMinValue.Float();
            float max = vMaxValue.Float();
            float def = vDefaultValue.Float();

            XCORE_ASSERT(max >= min);
            XCORE_ASSERT(def == ICE::Clamp( def, min, max));

            fQuantRangeLo = def - min;
            fQuantRangeHi = max - def;

            float slots = ICE::IntToFloat((1 << nDataBits) - 1);
            fQuantSlotsHi = ICE::Round((fQuantRangeHi * slots) / (max - min));
            fQuantSlotsLo = slots - fQuantSlotsHi;
            break;
        }

        case eICE_INT:
        {
            // A signed value is stored in nDataBits bits (two's complement; GetValue sign-extends
            // them again), so its limits must lie within -(1 << (nDataBits - 1)) and
            // (1 << (nDataBits - 1)) - 1.
            int max = 1 << (nDataBits - 1);
            XCORE_ASSERT(vMaxValue.SignedInt() <= max-1);
            XCORE_ASSERT(vMinValue.SignedInt() >= -max);
            break;
        }

        case eICE_UINT:
        case eICE_HASH:
        {
            // An unsigned value or a hash is stored in nDataBits bits, so its largest value must
            // fit in them. The smallest value needs no check: an unsigned value cannot be below
            // zero.
            unsigned int max = 0xFFFFFFFF >> (32 - nDataBits);

            XCORE_ASSERT(vMaxValue.UnsignedInt() <= max);
            break;
        }
    }
}

/**
  \brief Reads the index-th nDataBits-wide value of a bit-packed array. Values are packed most
         significant bit first, a value may span several bytes.
  \param data   Packed values.
  \param index  Index of the value.
  \return       The value's bits (not sign-extended).
*/
// 0x83936A60
unsigned int ICEElementDesc::GetRawInt(unsigned char *data, int index) const
{
    int dataBits = nDataBits;
    int startBit = dataBits * index;
    int endBit = startBit + dataBits;
    unsigned __int64 mask = ((unsigned __int64)1 << dataBits) - 1;
    int endByte = (endBit + 7) >> 3;
    int startByte = startBit >> 3;

    // Bits between the end of the value and the end of its last byte.
    int shift = (endByte << 3) - endBit;
    unsigned char *bytes = &data[startByte];
    int byteIndex = endByte - startByte - 1;
    unsigned int value = 0;

    // From the last byte back to the first: mask out the value's bits of each byte and move them
    // into place (right for the last byte, left by 8 more bits for each byte before it).
    for (mask <<= shift; byteIndex >= 0; mask >>= 8)
    {
        unsigned int bits = bytes[byteIndex] & (unsigned int)mask;
        if (shift > 0)
            bits >>= shift;
        else if (shift < 0)
            bits <<= -shift;
        byteIndex--;
        shift -= 8;
        value |= bits;
    }

    return value;
}

/**
  \brief Writes the index-th nDataBits-wide value of a bit-packed array (see GetRawInt), keeping the
         bits of the neighbouring values.
  \param data   Packed values.
  \param index  Index of the value.
  \param value  Value to store; only its low nDataBits bits are written.
*/
// 0x83936AF8
void ICEElementDesc::SetRawInt(unsigned char *data, int index, unsigned int value) const
{
    int dataBits = nDataBits;
    int startBit = dataBits * index;
    int endBit = startBit + dataBits;
    unsigned __int64 mask = ((unsigned __int64)1 << dataBits) - 1;
    int endByte = (endBit + 7) >> 3;
    int startByte = startBit >> 3;

    // Bits between the end of the value and the end of its last byte.
    int shift = (endByte << 3) - endBit;
    unsigned char *bytes = &data[startByte];
    int byteIndex = endByte - startByte - 1;

    // The value and the mask of the bits to keep, lined up with the bytes; written from the last
    // byte back to the first.
    unsigned __int64 bits = (unsigned __int64)value << shift;
    unsigned __int64 keep = ~(mask << shift);
    while (byteIndex >= 0)
    {
        bytes[byteIndex] = (unsigned char)((bytes[byteIndex] & keep) | bits);
        byteIndex--;
        bits >>= 8;
        keep >>= 8;
    }
}

/**
  \brief Stores the index-th value of an element's packed data: integers and hashes as their bits,
         fixed point values quantised (Encode), float values as plain floats.
  \param data   The element's data (see ICETakeData).
  \param index  Index of the key or interval.
  \param value  Value to store.
*/
// 0x83936B88
void ICEElementDesc::SetValue(unsigned char *data, int index, const ICEValue &value) const
{
    switch (nDataType)
    {
        case eICE_INT:
        case eICE_UINT:
        case eICE_HASH:
            SetRawInt(data, index, value.UnsignedInt());
            break;

        case eICE_FIXED:
            SetRawInt(data, index, Encode(value.Float()));
            break;

        case eICE_FLOAT:
            ((float *)data)[index] = value.Float();
            break;
    }
}

/**
  \brief Reads the index-th value of an element's packed data (see SetValue); signed integers are
         sign-extended from nDataBits bits.
  \param data   The element's data.
  \param index  Index of the key or interval.
  \return       The value; the default value for an unknown data type.
*/
// 0x8393A520
ICEValue ICEElementDesc::GetValue(unsigned char *data, int index) const
{
    switch (nDataType)
    {
        case eICE_INT:
        {
            int shift = 32 - nDataBits;
            return ICEValue((int)(GetRawInt(data, index) << shift) >> shift);
        }

        case eICE_UINT:
        case eICE_HASH:
            return ICEValue(GetRawInt(data, index));

        case eICE_FIXED:
            return ICEValue(Decode(GetRawInt(data, index)));

        case eICE_FLOAT:
            return ICEValue(((float *)data)[index]);

        default:
            return vDefaultValue;
    }
}

/**
  \brief Selects one of the value limits.
  \param x  VALUE_MIN, VALUE_MAX or VALUE_DEFAULT.
  \return   The value, NULL for any other x.
*/
// 0x83936C30
ICEValue *ICEElementDesc::GetValueVariable(int x)
{
    switch (x)
    {
        case VALUE_MIN:
            return &vMinValue;

        case VALUE_MAX:
            return &vMaxValue;

        case VALUE_DEFAULT:
            return &vDefaultValue;
    }

    return NULL;
}

/**
  \brief Reads a value limit as a float (integers converted).
  \param x  VALUE_MIN, VALUE_MAX or VALUE_DEFAULT.
  \return   The value, 0 for any other x.
*/
// 0x83936C68
float ICEElementDesc::GetValueFloat(int x)
{
    ICEValue *value = GetValueVariable(x);
    if (value != NULL)
    {
        switch (nDataType)
        {
            case eICE_INT:
                return ICE::IntToFloat(value->SignedInt());

            case eICE_UINT:
            case eICE_HASH:
                return ICE::IntToFloat(value->UnsignedInt());

            default:
                return value->Float();
        }
    }

    return 0.0f;
}

/**
  \brief Reads a value limit as a signed integer (float values rounded).
  \param x  VALUE_MIN, VALUE_MAX or VALUE_DEFAULT.
  \return   The value, 0 for any other x.
*/
// 0x83936CF8
int ICEElementDesc::GetValueSignedInt(int x)
{
    ICEValue *value = GetValueVariable(x);
    if (value != NULL)
    {
        switch (nDataType)
        {
            case eICE_FIXED:
            case eICE_FLOAT:
                return ICE::RoundFloatToInt(value->Float());

            default:
                return value->SignedInt();
        }
    }

    return 0;
}

/**
  \brief Reads a value limit as an unsigned integer: its bits, whatever the data type.
  \param x  VALUE_MIN, VALUE_MAX or VALUE_DEFAULT.
  \return   The value, 0 for any other x.
*/
// 0x83936D50
unsigned int ICEElementDesc::GetValueUnsignedInt(int x)
{
    ICEValue *value = GetValueVariable(x);
    if (value != NULL)
        return value->UnsignedInt();

    return 0;
}
