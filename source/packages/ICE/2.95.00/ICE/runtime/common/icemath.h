// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE math: vector, quaternion and matrix types, 16-bit angles, rounding, string/memory wrappers and vector helpers.

#ifndef ICE_RUNTIME_COMMON_ICEMATH_H
#define ICE_RUNTIME_COMMON_ICEMATH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "icedatachannels.h"

#include <string.h>

namespace ICE {

/// Frame rate of ICE takes (TimeToFrame, FrameToTime).
enum
{
    ICE_FPS = 30
};

/// A full turn in radians (Sin, SinCos).
const float TWO_PI = 6.2831853f;

/// The lens model: the half frame width is LENS_BASE * ASPECT_X mm (ConvertLensLengthToFovAngle and its
/// inverses).
const float ASPECT_X = 1.33f;
const float LENS_BASE = 12.0f;

/// Debug joypad binding: an action (eJoyAtion) and its name.
struct DebugJoyHandlerStruct
{
    int action;
    char name[32];
};

/// 2D float vector.
struct Vector2
{
    float x;
    float y;

    Vector2(float x, float y)
    : x(x),
      y(y)
    {
    }

    Vector2();
};

/// 3D float vector, padded to 16 bytes (pad is set to 0 by the constructors, not copied).
struct Vector3
{
    float x;
    float y;
    float z;
    float pad;

    Vector3(const Vector3 &v);

    Vector3(float x, float y, float z)
    : x(x),
      y(y),
      z(z),
      pad(0.0f)
    {
    }

    Vector3()
    : x(0.0f),
      y(0.0f),
      z(0.0f),
      pad(0.0f)
    {
    }
};

/// 4D float vector; also used for RGBA colours (components 0..255, see icecolor.h).
struct Vector4
{
    float x;
    float y;
    float z;
    float w;

    Vector4(const Vector4 &v);

    Vector4(float x, float y, float z, float w)
    : x(x),
      y(y),
      z(z),
      w(w)
    {
    }

    Vector4()
    : x(0.0f),
      y(0.0f),
      z(0.0f),
      w(0.0f)
    {
    }
};

/// Quaternion (x, y, z, w).
struct Quat
{
    float x;
    float y;
    float z;
    float w;

    Quat(float x, float y, float z, float w)
    : x(x),
      y(y),
      z(z),
      w(w)
    {
    }

    Quat();
};

/// 4x4 float matrix stored as four row vectors: v0 is the forward axis (Forward), v2 the up axis (Up)
/// and v3 the position (w = 1, see Copy).
struct Matrix4
{
    Vector4 v0;
    Vector4 v1;
    Vector4 v2;
    Vector4 v3;

    Matrix4()
    {
    }

    const Vector3 *Forward() const
    {
        return (const Vector3 *)&v0;
    }

    const Vector3 *Left() const;

    const Vector3 *Up() const
    {
        return (const Vector3 *)&v2;
    }
};

/// Four vertex indices (a quad of the editor UI).
struct Quad
{
    int p0;
    int p1;
    int p2;
    int p3;
};

/// Textures of the ICE editor UI (icons, alpha and solid fills, logo).
enum Texture
{
    eIconNoTexture = 0,
    eIconStateDefault = 1,
    eIconStateEdit = 2,
    eIconStateLoad = 3,
    eIconStatePlay = 4,
    eIconStateScrub = 5,
    eIconChnlDefault = 6,
    eIconChnlMain = 7,
    eIconChnlShake = 8,
    eIconChnlTime = 9,
    eIconAssembly = 10,
    eIconTake = 11,
    eAlpha = 12,
    eSolid = 13,
    eLogo = 14,
    eNumTextures = 15,
};

/// Vertex of the ICE editor UI (screen position).
struct Vertex
{
    float x;
    float y;
};

/// ICE editor menu options and states: browser, delete/exit/length confirmations, interface visibility.
enum eICEBrowseOption
{
    eICE_BROWSE_CONTEXT = 0,
    eICE_BROWSE_HANDLE = 1,
    eICE_BROWSE_MARKER = 2,
    eICE_BROWSE_CAMERA = 3,
    eICE_BROWSE_TAKE = 4,
    eICE_BROWSE_TAKE_DELETE = 5,
    eICE_BROWSE_ASSEMBLY = 6,
    eICE_BROWSE_ASSEMBLY_DELETE = 7,
    eICE_BROWSE_SAVE = 8,
    eICE_NUM_BROWSE_OPTIONS = 9,
};

enum eICEBrowserStatus
{
    eICE_BROWSER_OK = 0,
    eICE_BROWSER_NONE = 1,
    eICE_BROWSER_ERROR = 2,
};

enum eICEDeleteConfirmOptions
{
    eICE_DELETE_CONFIRM_NO = 0,
    eICE_DELETE_CONFIRM_YES = 1,
    eICE_NUM_DELETE_CONFIRM_OPTIONS = 2,
};

enum eICEExitConfirmOptions
{
    eICE_EXIT_SAVE = 0,
    eICE_EXIT_DISCARD = 1,
    eICE_CANCEL_RESET_TAKE = 2,
    eICE_NUM_EXIT_CONFIRM_OPTIONS = 3,
};

enum eICEInterfaceStatus
{
    eICE_INTERFACE_HIDDEN = 0,
    eICE_INTERFACE_TIMECODE = 1,
    eICE_INTERFACE_VISIBLE = 2,
};

enum eICELengthConfirmOptions
{
    eICE_LENGTH_CONFIRM_DESC = 0,
    eICE_LENGTH_CONFIRM_NO = 1,
    eICE_LENGTH_CONFIRM_YES = 2,
    eICE_NUM_LENGTH_CONFIRM_OPTIONS = 3,
};

/// Cubic1D flags and state.
enum eICE_CUBIC_FLAGS
{
    eICE_ONE_SPLINE = 0,
    eICE_RE_EVALUATE = 1,
};

enum eICE_CUBIC_STATE
{
    eICE_RESTING = 0,
    eICE_INPROGRESS = 1,
    eICE_NEWSPLINE = 2,
};

/// ICE editor joypad actions (debug joypad handler).
enum eJoyAtion
{
    ICE_NULL_ACTION = 0,
    ICE_ACTION_START = 1,
    ICE_ACTION_SELECT = 2,
    ICE_ACTION_SOUTH = 3,
    ICE_ACTION_SOUTH_PRESS = 4,
    ICE_ACTION_NORTH = 5,
    ICE_ACTION_NORTH_PRESS = 6,
    ICE_ACTION_WEST = 7,
    ICE_ACTION_WEST_PRESS = 8,
    ICE_ACTION_EAST = 9,
    ICE_ACTION_EAST_PRESS = 10,
    ICE_ACTION_DOWN = 11,
    ICE_ACTION_DOWN_PRESS = 12,
    ICE_ACTION_UP = 13,
    ICE_ACTION_UP_PRESS = 14,
    ICE_ACTION_LEFT = 15,
    ICE_ACTION_LEFT_PRESS = 16,
    ICE_ACTION_RIGHT = 17,
    ICE_ACTION_RIGHT_PRESS = 18,
    ICE_ACTION_L1 = 19,
    ICE_ACTION_L1_PRESS = 20,
    ICE_ACTION_R1 = 21,
    ICE_ACTION_R1_PRESS = 22,
    ICE_ACTION_L2 = 23,
    ICE_ACTION_L2_PRESS = 24,
    ICE_ACTION_R2 = 25,
    ICE_ACTION_R2_PRESS = 26,
    ICE_ACTION_L3 = 27,
    ICE_ACTION_L3_PRESS = 28,
    ICE_ACTION_R3 = 29,
    ICE_ACTION_R3_RELEASE = 30,
    ICE_ACTION_LEFTSTICK_LEFT = 31,
    ICE_ACTION_LEFTSTICK_RIGHT = 32,
    ICE_ACTION_LEFTSTICK_DOWN = 33,
    ICE_ACTION_LEFTSTICK_UP = 34,
    ICE_ACTION_RIGHTSTICK_LEFT = 35,
    ICE_ACTION_RIGHTSTICK_RIGHT = 36,
    ICE_ACTION_RIGHTSTICK_DOWN = 37,
    ICE_ACTION_RIGHTSTICK_UP = 38,
    ICE_NUM_ACTIONS = 39,
};

void EndianSwap32(void *value);

void EndianSwap16(void *value);

unsigned int StringHash(const char *text);

float Abs(float x);

float Sqrt(float x);

float Max(float a, float b);

float Min(float a, float b);

int Max(int a, int b);

int Min(int a, int b);

float Clamp(float a, float min, float max);

int Clamp(int a, int min, int max);

void Clamp(Vector3 *dst, const Vector3 *min, const Vector3 *max);

float Roll(float a, float min, float max);

int Roll(int a, int min, int max);

float FMod(float a, float b);

int SignedMod(int a, int b);

float Sin(unsigned short angle);

void SinCos(float *presult_sin, float *presult_cos, unsigned short angle);

unsigned short ASin(float x);

unsigned short ATan(float x, float y);

float DistBetween(const Vector3 *v1, const Vector3 *v2);

void Normalize(Vector3 *dst, const Vector3 *src);

void Cross(Vector3 *dst, const Vector3 *v1, const Vector3 *v2);

void ScaleAdd(Vector3 *dst, const Vector3 *v1, const Vector3 *v2, float scale);

void MulMatrix(Matrix4 *dst, const Matrix4 *a, const Matrix4 *b);

void MulMatrix(Vector4 *dst, const Matrix4 *m, const Vector4 *v);

void MulMatrix(Vector3 *dst, const Matrix4 *m, const Vector3 *v);

void TransposeMatrix(Matrix4 *dst, const Matrix4 *src);

void InvertTransformationMatrix(Matrix4 *dst, const Matrix4 *src);

void RotateX(Matrix4 *dst, const Matrix4 *src, unsigned short angle);

void RotateY(Matrix4 *dst, const Matrix4 *src, unsigned short angle);

void RotateZ(Matrix4 *dst, const Matrix4 *src, unsigned short angle);

void QuatToMatrix(Matrix4 *m, const Quat *q);

unsigned short ConvertLensLengthToFovAngle(float f_lens_mm);

float ConvertFovAngleToLensLength(unsigned short a_fov);

float ConvertLensDeltaToFovDelta(float f_lens_mm, float f_lens_slope);

float ConvertApertureNumberToFStop(float aperture);

void RGB2HSV(float r, float g, float b, float &h, float &s, float &v);

void HSV2RGB(float h, float s, float v, float &r, float &g, float &b);

void HSV2XYZ(float h, float s, float v, float &x, float &y, float &z);

void XYZ2HSV(float x, float y, float z, float &h, float &s, float &v);

// The ICE data files are little-endian: on this platform every value read from them is swapped.

// 0x839371C0
inline void PlatEndianSwap(float *value)
{
    EndianSwap32(value);
}

// 0x839371E8
inline void PlatEndianSwap(unsigned int *value)
{
    EndianSwap32(value);
}

// 0x83937210
inline void PlatEndianSwap(unsigned short *value)
{
    EndianSwap16(value);
}

// 0x83931D48
inline void MemCpy(void *dst, const void *src, unsigned int numbytes)
{
    memcpy(dst, src, numbytes);
}

// 0x83931D50
inline int MemCmp(const void *src1, const void *src2, unsigned int numbytes)
{
    return memcmp(src1, src2, numbytes);
}

// 0x82A68948
inline int StrLen(const char *s)
{
    return strlen(s);
}

// 0x82A68978
inline int StrCmp(const char *s1, const char *s2)
{
    return strcmp(s1, s2);
}

// 0x82A689B0
inline void StrCpy(char *dst, const char *src)
{
    strcpy(dst, src);
}

// 0x83942368
inline void StrNCpy(char *dst, const char *src, int count)
{
    strncpy(dst, src, count);
}

// 0x82A68AE0
inline int FloatToInt(float x)
{
    return (int)x;
}

// 0x82A68B00
inline float IntToFloat(int x)
{
    return (float)x;
}

// 0x83931DB8
inline float Truncate(float a)
{
    return IntToFloat(FloatToInt(a));
}

// 0x83931DE0
inline float Floor(float a)
{
    float t = Truncate(a);
    if (t > a)
        t = t - 1.0f;
    return t;
}

// 0x83931E28
inline float Round(float a)
{
    float floor = Floor(a);
    return ((a - floor) < 0.5f) ? floor : floor + 1.0f;
}

// 0x83931E88
inline int RoundFloatToInt(float f)
{
    float frac = f - Floor(f);
    int ret = FloatToInt(f);
    return (frac < 0.5f) ? ret : ret + 1;
}

// 0x83942370
inline int TimeToFrame(float seconds)
{
    // The small bias keeps a time that is a whole number of frames from truncating to the frame before.
    return FloatToInt(seconds * ICE_FPS + 0.0005f);
}

// 0x83942398
inline float FrameToTime(int frame)
{
    return IntToFloat(frame) / ICE_FPS;
}

// 0x83931EE0
inline int Abs(int x)
{
    return (x < 0) ? -x : x;
}

// Angles are 16-bit: one revolution is 65536 units (TWO_PI_ANGLE).

// 0x82A68B20
inline unsigned short FloatToAng(float angle)
{
    return (unsigned short)FloatToInt(angle);
}

// 0x83931EF0
inline float AngToRev(unsigned short angle)
{
    return IntToFloat(angle) / 65536.0f;
}

// 0x83931F18
inline unsigned short RevToAng(float revolutions)
{
    return (unsigned short)FloatToInt(revolutions * TWO_PI_ANGLE);
}

// 0x83931F40
inline float RevToDeg(float revolutions)
{
    return revolutions * TWO_PI_DEG;
}

// 0x82A68B40
inline unsigned short DegToAng(float degrees)
{
    return (unsigned short)FloatToInt(degrees * (65536.0f / 360.0f));
}

// 0x82A68B70
inline float AngToDeg(unsigned short angle)
{
    return IntToFloat(angle) * (360.0f / 65536.0f);
}

// 0x82F540C0
inline float AngToRad(unsigned short angle)
{
    return IntToFloat(angle) * (6.2831853f / 65536.0f);
}

/**
  \brief Converts an angle to a float in -32768..32767 (the upper half of the circle is negative).
*/
// 0x83931F50
inline float SignExtendAng(unsigned short angle)
{
    return IntToFloat((short)angle);
}

// 0x83937228
inline float Cos(unsigned short angle)
{
    // cos(a) = sin(a + quarter turn); 0x4000 is a quarter of the 65536-unit circle.
    return Sin((unsigned short)(angle + 0x4000));
}

// 0x83937238
inline float Tan(unsigned short angle)
{
    return Sin(angle) / Cos(angle);
}

// 0x839423C0
inline float Length(const Vector2 *src)
{
    float x = src->x;
    float y = src->y;
    return Sqrt(x * x + y * y);
}

// 0x83937270
inline float Length(const Vector3 *src)
{
    float x = src->x;
    float y = src->y;
    float z = src->z;
    return Sqrt(x * x + y * y + z * z);
}

// 0x83931F68
inline void Copy(Vector3 *dst, const Vector3 *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

// 0x82A68BA0
inline void Copy(Vector4 *dst, const Vector4 *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
    dst->w = src->w;
}

// 0x83931F88
inline void Copy(Vector4 *dst, const Vector3 *src, float w)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
    dst->w = w;
}

// 0x83931FA8
inline void Copy(Matrix4 *dst, const Matrix4 *src)
{
    Copy(&dst->v0, &src->v0);
    Copy(&dst->v1, &src->v1);
    Copy(&dst->v2, &src->v2);
    Copy(&dst->v3, &src->v3);
}

/**
  \brief Copies the axes of a matrix and sets its position.
*/
// 0x83932030
inline void Copy(Matrix4 *dst, const Matrix4 *src, const Vector3 *pos)
{
    Copy(&dst->v0, &src->v0);
    Copy(&dst->v1, &src->v1);
    Copy(&dst->v2, &src->v2);
    Copy(&dst->v3, pos, 1.0f);
}

// 0x839320B8
inline Vector3::Vector3(const Vector3 &v)
{
    Copy(this, &v);
}

// 0x839423D8
inline Vector4::Vector4(const Vector4 &v)
{
    Copy(this, &v);
}

// 0x839320D8
inline float Dot(const Vector3 *v1, const Vector3 *v2)
{
    return v1->x * v2->x + v1->y * v2->y + v1->z * v2->z;
}

// 0x83932100
inline void Add(Vector3 *dst, const Vector3 *v1, const Vector3 *v2)
{
    dst->x = v1->x + v2->x;
    dst->y = v1->y + v2->y;
    dst->z = v1->z + v2->z;
}

// 0x83932138
inline void Sub(Vector3 *dst, const Vector3 *v1, const Vector3 *v2)
{
    dst->x = v1->x - v2->x;
    dst->y = v1->y - v2->y;
    dst->z = v1->z - v2->z;
}

// 0x83932170
inline void Scale(Vector3 *dst, const Vector3 *src, float scale)
{
    dst->x = src->x * scale;
    dst->y = src->y * scale;
    dst->z = src->z * scale;
}

// 0x83932198
inline void Scale(Vector4 *dst, const Vector4 *src, float scale)
{
    dst->x = src->x * scale;
    dst->y = src->y * scale;
    dst->z = src->z * scale;
    dst->w = src->w * scale;
}

// 0x839321D0
inline void Scale(Vector3 *dst, const Vector3 *src, const Vector3 *scale)
{
    dst->x = src->x * scale->x;
    dst->y = src->y * scale->y;
    dst->z = src->z * scale->z;
}

// 0x83932208
inline void Scale(Vector4 *dst, const Vector4 *src, const Vector4 *scale)
{
    dst->x = src->x * scale->x;
    dst->y = src->y * scale->y;
    dst->z = src->z * scale->z;
    dst->w = src->w * scale->w;
}

/**
  \brief Linear interpolation: dst = v1 + (v2 - v1) * lerp.
*/
// 0x83932250
inline void Lerp(Vector3 *dst, const Vector3 *v1, const Vector3 *v2, float lerp)
{
    Vector3 diff;
    Sub(&diff, v2, v1);
    Scale(&diff, &diff, lerp);
    Add(dst, v1, &diff);
}

// 0x839322A8
inline void Identity(Matrix4 *m)
{
    m->v0.x = 1.0f;
    m->v0.y = 0.0f;
    m->v0.z = 0.0f;
    m->v0.w = 0.0f;
    m->v1.x = 0.0f;
    m->v1.y = 1.0f;
    m->v1.z = 0.0f;
    m->v1.w = 0.0f;
    m->v2.x = 0.0f;
    m->v2.y = 0.0f;
    m->v2.z = 1.0f;
    m->v2.w = 0.0f;
    m->v3.x = 0.0f;
    m->v3.y = 0.0f;
    m->v3.z = 0.0f;
    m->v3.w = 1.0f;
}

// 0x83942400
inline void MulVector(Vector3 *dst, const Matrix4 *m, const Vector3 *v)
{
    MulMatrix(dst, m, v);
}

} // namespace ICE

#endif // ICE_RUNTIME_COMMON_ICEMATH_H
