// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE camera data elements: the element identifiers, the 32-bit element value and the element
/// description (data type, packing, limits and editor input settings of each element).

#ifndef ICE_RUNTIME_COMMON_ICEELEMENT_H
#define ICE_RUNTIME_COMMON_ICEELEMENT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "icelist.h"

/// Identifiers of the ICE camera data elements: the key elements (eICE_KEY_*, values stored per key
/// and interpolated between keys) followed by the interval elements (eICE_INTERVAL_*, settings that
/// hold for a whole interval between two keys).
enum ICEElement
{
    eICE_KEY_DUTCH = 0,
    eICE_KEY_EYE_X = 1,
    eICE_KEY_EYE_Y = 2,
    eICE_KEY_EYE_Z = 3,
    eICE_KEY_LENS_LENGTH = 4,
    eICE_KEY_LOOK_X = 5,
    eICE_KEY_LOOK_Y = 6,
    eICE_KEY_LOOK_Z = 7,
    eICE_KEY_TANGENT_EYE = 8,
    eICE_KEY_TANGENT_LOOK = 9,
    eICE_KEY_CLIPPING_FAR = 10,
    eICE_KEY_CLIPPING_NEAR = 11,
    eICE_KEY_LENS_LENGTH_AUX = 12,
    eICE_KEY_TANGENT_LENS = 13,
    eICE_KEY_APERTURE = 14,
    eICE_KEY_FOCAL_DISTANCE = 15,
    eICE_KEY_TANGENT_FOCUS = 16,
    eICE_KEY_BLUR_FALLOFF = 17,
    eICE_KEY_BLUR_INTENSITY = 18,
    eICE_KEY_FAR_FOCUS = 19,
    eICE_KEY_NEAR_FOCUS = 20,
    eICE_KEY_TANGENT_RAWFOCUS = 21,
    eICE_KEY_SHAKE_AMPLITUDE = 22,
    eICE_KEY_SHAKE_FREQUENCY = 23,
    eICE_KEY_TIME_SCALE = 24,
    eICE_KEY_LETTERBOX = 25,
    eICE_KEY_FADE = 26,
    eICE_KEY_LIGHT_RIG_DIR_U = 27,
    eICE_KEY_LIGHT_RIG_DIR_V = 28,
    eICE_KEY_LIGHT_RIG_KEY_INTENSITY = 29,
    eICE_KEY_LIGHT_RIG_SEC_INTENSITY = 30,
    eICE_KEY_LIGHT_RIG_FILL_INTENSITY = 31,
    eICE_KEY_LIGHT_RIG_RIM_INTENSITY = 32,
    eICE_KEY_TONEMAP_VALUE = 33,
    eICE_KEY_MOTION_BLUR_VALUE = 34,
    eICE_KEY_BLOOM_INTENSITY = 35,
    eICE_KEY_BLOOM_THRESHOLD = 36,
    eICE_KEY_NOISE_INTENSITY = 37,
    eICE_KEY_NOISE_SCALEX = 38,
    eICE_KEY_NOISE_SCALEY = 39,
    eICE_KEY_NOISE_SCROLLRATE = 40,
    eICE_KEY_NOISE_SCROLLX = 41,
    eICE_KEY_NOISE_SCROLLY = 42,
    eICE_KEY_FISHEYE_HORIZONTAL = 43,
    eICE_KEY_FISHEYE_MULTIPLIER = 44,
    eICE_KEY_FISHEYE_VERTICAL = 45,
    eICE_KEY_FOG_COLOR_X = 46,
    eICE_KEY_FOG_COLOR_Y = 47,
    eICE_KEY_FOG_COLOR_Z = 48,
    eICE_KEY_FOG_DISTANCE = 49,
    eICE_KEY_FOG_MAX = 50,
    eICE_KEY_FOG_START = 51,
    eICE_KEY_INTERPOLATION_FAR = 52,
    eICE_KEY_INTERPOLATION_NEAR = 53,
    eICE_KEY_BRIGHTNESS_FAR = 54,
    eICE_KEY_BRIGHTNESS_NEAR = 55,
    eICE_KEY_CONTRAST_FAR = 56,
    eICE_KEY_CONTRAST_FAR_MIDPOINT = 57,
    eICE_KEY_CONTRAST_NEAR = 58,
    eICE_KEY_CONTRAST_NEAR_MIDPOINT = 59,
    eICE_KEY_GREYSCALE_FAR = 60,
    eICE_KEY_GREYSCALE_NEAR = 61,
    eICE_KEY_SATURATE_FAR = 62,
    eICE_KEY_SATURATE_NEAR = 63,
    eICE_KEY_TINT_NEAR_COLOR_X = 64,
    eICE_KEY_TINT_NEAR_COLOR_Y = 65,
    eICE_KEY_TINT_NEAR_COLOR_Z = 66,
    eICE_KEY_TINT_FAR_COLOR_X = 67,
    eICE_KEY_TINT_FAR_COLOR_Y = 68,
    eICE_KEY_TINT_FAR_COLOR_Z = 69,
    eICE_KEY_POST_MODULATE_NEAR = 70,
    eICE_KEY_POST_MODULATE_FAR = 71,
    eICE_KEY_POST_QUANTISE_NEAR = 72,
    eICE_KEY_POST_QUANTISE_FAR = 73,
    eICE_KEY_POST_BRIGHTNESS_NEAR = 74,
    eICE_KEY_POST_BRIGHTNESS_FAR = 75,
    eICE_KEY_CHARACTER_EFFECT_MASK_VALUE = 76,
    eICE_KEY_SHAKE_POS_X = 77,
    eICE_KEY_SHAKE_POS_Y = 78,
    eICE_KEY_SHAKE_POS_Z = 79,
    eICE_KEY_SHAKE_QUAT_X = 80,
    eICE_KEY_SHAKE_QUAT_Y = 81,
    eICE_KEY_SHAKE_QUAT_Z = 82,
    eICE_NUM_KEY_ELEMENTS = 83,
    eICE_MAKE_ENUM_NEAT = 82,
    eICE_INTERVAL_ELEMENTS_OFFSET = 83,
    eICE_INTERVAL_AVATAR_EYE = 83,
    eICE_INTERVAL_AVATAR_LOOK = 84,
    eICE_INTERVAL_PLAYER_SPACE_BUNGEE = 85,
    eICE_INTERVAL_PLAYER_SPACE_LAG = 86,
    eICE_INTERVAL_PLAYER_SPACE_LOCK_TO_RENDER_OBJECT = 87,
    eICE_INTERVAL_AVOID_DYNAMIC_OBJECTS = 88,
    eICE_INTERVAL_AVOID_STATIC_OBJECTS = 89,
    eICE_INTERVAL_CUBIC_EYE = 90,
    eICE_INTERVAL_CUBIC_LOOK = 91,
    eICE_INTERVAL_SPACE_EYE = 92,
    eICE_INTERVAL_SPACE_LOOK = 93,
    eICE_INTERVAL_CUBIC_LENS = 94,
    eICE_INTERVAL_LENS_OVERRIDE = 95,
    eICE_INTERVAL_CUBIC_FOCUS = 96,
    eICE_INTERVAL_CUBIC_RAWFOCUS = 97,
    eICE_INTERVAL_RAWFOCUS_OVERRIDE = 98,
    eICE_INTERVAL_SHAKE_TYPE = 99,
    eICE_INTERVAL_EVENT_TAG = 100,
    eICE_INTERVAL_OVERLAY = 101,
    eICE_INTERVAL_FADE_TO_COLOR = 102,
    eICE_INTERVAL_TONEMAP_OVERRIDE = 103,
    eICE_INTERVAL_MOTION_BLUR_OVERRIDE = 104,
    eICE_INTERVAL_MOTION_BLUR_OBJECTAPPLY = 105,
    eICE_INTERVAL_BLOOM_OVERRIDE = 106,
    eICE_INTERVAL_FISHEYE_OVERRIDE = 107,
    eICE_INTERVAL_FOG_OVERRIDE = 108,
    eICE_INTERVAL_NEAR_FAR_OVERRIDE = 109,
    eICE_INTERVAL_BRIGHTNESS_OVERRIDE = 110,
    eICE_INTERVAL_CONTRAST_OVERRIDE = 111,
    eICE_INTERVAL_GREYSCALE_OVERRIDE = 112,
    eICE_INTERVAL_SATURATE_OVERRIDE = 113,
    eICE_INTERVAL_TINT_NEAR_NEGATIVE = 114,
    eICE_INTERVAL_TINT_FAR_NEGATIVE = 115,
    eICE_INTERVAL_TINT_OVERRIDE = 116,
    eICE_INTERVAL_CHARACTER_EFFECT_MASK_OVERRIDE = 117,
    eICE_INTERVAL_AUDIO_EFFECT_CMD = 118,
    eICE_INTERVAL_AUDIO_EFFECT_ID = 119,
    eICE_INTERVAL_AUDIO_MUSIC_CMD = 120,
    eICE_INTERVAL_AUDIO_MUSIC_ID = 121,
    eICE_INTERVAL_AUDIO_SPEECH_CMD = 122,
    eICE_INTERVAL_AUDIO_SPEECH_ID = 123,
    eICE_INTERVAL_AUDIO_SPEECH_CHARACTER = 124,
    eICE_INTERVAL_AUDIO_POST_CMD = 125,
    eICE_INTERVAL_AUDIO_POST_ID = 126,
    eICE_INTERVAL_FREEZE_CMD = 127,
    eICE_INTERVAL_FREEZE_TIME = 128,
    eICE_INTERVAL_CONTAINS_SUBTAKE = 129,
    eICE_INTERVAL_TAKE_NUMBER = 130,
    eICE_INTERVAL_TAKE_START = 131,
    eICE_NUM_ELEMENTS = 132,
    eICE_NUM_INTERVAL_ELEMENTS = 49,
};

/// The ICE channels: each groups the elements of one camera or effect aspect of a take (main
/// camera, lens, focus, shake, fades, post effects, audio cues, assembly), with its own keys and
/// intervals.
enum ICEChannels
{
    eICE_CHANNEL_MAIN = 0,
    eICE_CHANNEL_LENS = 1,
    eICE_CHANNEL_FOCUS = 2,
    eICE_CHANNEL_RAWFOCUS = 3,
    eICE_CHANNEL_SHAKE = 4,
    eICE_CHANNEL_TIME = 5,
    eICE_CHANNEL_TAG = 6,
    eICE_CHANNEL_OVERLAY = 7,
    eICE_CHANNEL_LETTERBOX = 8,
    eICE_CHANNEL_FADE = 9,
    eICE_CHANNEL_LIGHT_RIG = 10,
    eICE_CHANNEL_TONEMAP = 11,
    eICE_CHANNEL_MOTION_BLUR = 12,
    eICE_CHANNEL_BLOOM = 13,
    eICE_CHANNEL_NOISE = 14,
    eICE_CHANNEL_FISHEYE = 15,
    eICE_CHANNEL_FOG = 16,
    eICE_CHANNEL_NEAR_FAR = 17,
    eICE_CHANNEL_BRIGHTNESS = 18,
    eICE_CHANNEL_CONTRAST = 19,
    eICE_CHANNEL_GREYSCALE = 20,
    eICE_CHANNEL_SATURATE = 21,
    eICE_CHANNEL_TINT = 22,
    eICE_CHANNEL_POST_MODULATE = 23,
    eICE_CHANNEL_POST_QUANTISE = 24,
    eICE_CHANNEL_POST_BRIGHTNESS = 25,
    eICE_CHANNEL_CHARACTER_EFFECT_MASK = 26,
    eICE_CHANNEL_AUDIO_EFFECT = 27,
    eICE_CHANNEL_AUDIO_MUSIC = 28,
    eICE_CHANNEL_AUDIO_SPEECH = 29,
    eICE_CHANNEL_AUDIO_POST = 30,
    eICE_CHANNEL_FREEZE = 31,
    eICE_CHANNEL_ASSEMBLY = 32,
    eICE_CHANNEL_SHAKE_DATA = 33,
    eICE_NUM_CHANNELS = 34,
};

/// How the 32 bits of an element value are read: signed or unsigned integer, string hash, or a
/// float value (fixed point or float).
enum ICEDataType
{
    eICE_INT = 0,
    eICE_UINT = 1,
    eICE_HASH = 2,
    eICE_FIXED = 3,
    eICE_FLOAT = 4,
    eICE_NUM_DATA_TYPES = 5,
};

/// Whether an element is stored per key or per interval.
enum ICEElementType
{
    eICE_KEY = 0,
    eICE_INTERVAL = 1,
};

/// How the editor changes a value from the joypad: on/off, analog, in discrete steps, or
/// accelerating while held.
enum ICEInputType
{
    eICE_INPUT_BOOL = 0,
    eICE_INPUT_ANALOG = 1,
    eICE_INPUT_DISCREET = 2,
    eICE_INPUT_ACCELERATED = 3,
    eICE_NUM_INPUT_TYPES = 4,
};

/// Where the names of an element's values come from: its own token table (static), or the
/// channel manager for the current scene (dynamic).
enum ICETokensType
{
    eICE_STATIC = 0,
    eICE_DYNAMIC = 1,
};

/// Value of one element: a 32-bit integer or float, read according to the element's data type
/// (ICEDataType of its ICEElementDesc).
class ICEValue
{
    union
    {
        int Int;
        float Float;
    } Value;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEValue(const ICEValue &rhs)
    {
        Value.Int = rhs.Value.Int;
    }

    ICEValue(unsigned int n)
    {
        Value.Int = n;
    }

    ICEValue(int n)
    {
        Value.Int = n;
    }

    ICEValue(float f)
    {
        Value.Float = f;
    }

    ICEValue()
    {
        Value.Int = 0;
    }

    void Set(unsigned int);

    void Set(int n)
    {
        Value.Int = n;
    }

    void Set(float f)
    {
        Value.Float = f;
    }

    bool Bool() const
    {
        return 0 != Value.Int;
    }

    float Float() const
    {
        return Value.Float;
    }

    int SignedInt() const
    {
        return Value.Int;
    }

    unsigned int UnsignedInt() const
    {
        return Value.Int;
    }

    ICEValue &operator=(const ICEValue &rhs)
    {
        Value.Int = rhs.Value.Int;
        return *this;
    }

    ICEValue &operator=(unsigned int);

    ICEValue &operator=(int);

    ICEValue &operator=(float f)
    {
        Value.Float = f;
        return *this;
    }

    bool operator==(const ICEValue &) const;

    bool operator!=(const ICEValue &rhs) const
    {
        return Value.Int != rhs.Value.Int;
    }
};

/// Description of one ICE element: tag and display name, owning channel, data type and bit width of
/// the packed key/interval storage, default/min/max values, quantisation ranges, cubic or linear
/// interpolation, and the editor's input settings (buttons, increment speeds, value tokens).
class ICEElementDesc : public ICETNode<ICEElementDesc>
{
public:
    enum
    {
        VALUE_MIN = 0,
        VALUE_MAX = 1,
        VALUE_DEFAULT = 2,
    };

private:
    const char *sTag;
    const char *sDisplayName;
    int nChannelNumber;
    int nElementType;
    int nDataType;
    int nDataBits;
    ICEValue vDefaultValue;
    ICEValue vMinValue;
    ICEValue vMaxValue;
    float fQuantSlotsHi;
    float fQuantRangeHi;
    float fQuantSlotsLo;
    float fQuantRangeLo;
    int nCubicLinear;
    int nTangentScale;
    int nInputType;
    int nIncButton;
    int nDecButton;
    float fIncDecSpeed;
    float fIncDecAccel;
    float fIncDecDecel;
    int nTokensType;
    const char **pTokens;
    int nTokens;
    bool bRoll;
    bool bShiftKey;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEElementDesc");
    }

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEElementDesc(const char *tag, const char *displayName, int channelNumber, int elementType, int dataType, int dataBits, int defaultValue, int minValue, int maxValue, int cubicLinear, int tangentScale, int inputType, int incButton, int decButton, float incDecSpeed, float incDecAccel, float incDecDecel, int tokensType, const char **ptrTokens, int tokens, bool roll, bool shiftKey);

    ICEElementDesc(const char *tag, const char *displayName, int channelNumber, int elementType, int dataType, int dataBits, float defaultValue, float minValue, float maxValue, int cubicLinear, int tangentScale, int inputType, int incButton, int decButton, float incDecSpeed, float incDecAccel, float incDecDecel, int tokensType, const char **ptrTokens, int tokens, bool roll, bool shiftKey);

    ICEElementDesc();

    ~ICEElementDesc()
    {
    }

    void Init();

    bool IsInt() const
    {
        return !IsFloat();
    }

    bool IsFloat() const
    {
        return eICE_FIXED == nDataType || eICE_FLOAT == nDataType;
    }

    bool IsHash() const
    {
        return eICE_HASH == nDataType;
    }

    unsigned int GetDataSize(int num_data) const
    {
        // Bytes taken by num_data packed values of nDataBits bits each, rounded up to whole 32-bit words.
        return (((num_data * nDataBits) + 0x1f) & ~0x1f) >> 3;
    }

    ICEValue GetValue(unsigned char *data, int index) const;

    void SetValue(unsigned char *data, int index, const ICEValue &value) const;

    float GetMaxFloat()
    {
        return GetValueFloat(VALUE_MAX);
    }

    float GetMinFloat()
    {
        return GetValueFloat(VALUE_MIN);
    }

    float GetDefaultFloat()
    {
        return GetValueFloat(VALUE_DEFAULT);
    }

    unsigned int GetMinUnsignedInt()
    {
        return GetValueUnsignedInt(VALUE_MIN);
    }

    unsigned int GetMaxUnsignedInt()
    {
        return GetValueUnsignedInt(VALUE_MAX);
    }

    unsigned int GetDefaultUnsignedInt();

    // The signed getters read through GetValueUnsignedInt as well (both call it in the binary), so a
    // fixed or float limit comes back as its raw bits, not rounded as GetValueSignedInt would.
    int GetMinSignedInt()
    {
        return GetValueUnsignedInt(VALUE_MIN);
    }

    int GetMaxSignedInt()
    {
        return GetValueUnsignedInt(VALUE_MAX);
    }

    int GetDefaultSignedInt();

    ICEValue GetDefault()
    {
        return vDefaultValue;
    }

    int GetCubicLinear()
    {
        return nCubicLinear;
    }

    int GetChannelNumber()
    {
        return nChannelNumber;
    }

    int GetTangentScale()
    {
        return nTangentScale;
    }

    int GetElementType()
    {
        return nElementType;
    }

    int GetDataType()
    {
        return nDataType;
    }

    int GetDataBits()
    {
        return nDataBits;
    }

    const char *GetTag()
    {
        return sTag;
    }

    const char *GetDisplayName()
    {
        return sDisplayName;
    }

    int GetInputType()
    {
        return nInputType;
    }

    int GetIncButton()
    {
        return nIncButton;
    }

    int GetDecButton()
    {
        return nDecButton;
    }

    float GetIncDecSpeed()
    {
        return fIncDecSpeed;
    }

    float GetIncDecAccel()
    {
        return fIncDecAccel;
    }

    float GetIncDecDecel()
    {
        return fIncDecDecel;
    }

    int GetTokensType()
    {
        return nTokensType;
    }

    const char **GetTokens()
    {
        return pTokens;
    }

    int GetNumTokens()
    {
        return nTokens;
    }

    bool GetShiftKey()
    {
        return bShiftKey;
    }

    bool GetRoll()
    {
        return bRoll;
    }

private:
    float GetValueFloat(int x);

    int GetValueSignedInt(int x);

    unsigned int GetValueUnsignedInt(int x);

    unsigned int Encode(float value) const;

    float Decode(unsigned int value) const;

    unsigned int GetRawInt(unsigned char *data, int index) const;

    void SetRawInt(unsigned char *data, int index, unsigned int value) const;

    ICEValue *GetValueVariable(int x);
};

#endif // ICE_RUNTIME_COMMON_ICEELEMENT_H
