/* re_pc_d3d9_compat.h : the Xbox 360 D3D9 names that renderengine's PC headers and game code
 * still spell (docs/design_render_pc.md sections 1.6 and 1.7).
 *
 * Reached through the stub headers port/xdk_shim/<d3d9.h>, <d3d9types.h>, <d3d9gpu.h>,
 * <d3d9caps.h>, <xgraphics.h>, <d3dx9*.h>, so the #include lines of the Xbox code stay. The
 * Windows SDK's desktop D3D9 headers are never seen by the game build: their enum VALUES differ
 * from the Xbox ones (D3DBLEND_ZERO is 1 on the desktop, 0 on the Xbox) and the Xbox values are
 * the ABI of the renderengine state objects and of the arenas (design 2.1).
 *
 * Contents: types and constants only, with the Xbox 360 XDK values (xenonsdk 2.0.5632
 * d3d9types.h / d3d9caps.h / d3d9gpu.h), plus
 *   - D3DDevice = renderengine::pc::D3DDeviceShim, what renderengine::Device::GetD3DDevice()
 *     returns: the 13 methods game code calls on the device (implemented in renderengine's
 *     target/pc/rwgdevice.cpp);
 *   - D3DBaseTexture = renderengine::Texture;
 *   - the D3DX matrix helper the game uses (D3DXMatrixOrthoOffCenterLH), inline.
 * No D3D object model and no Xbox-only function exists here; a name that is missing is meant to
 * fail to compile so its call site gets a PC decision.
 */
#ifndef RE_PC_D3D9_COMPAT_H
#define RE_PC_D3D9_COMPAT_H

#include <xtl.h>   /* port/xdk_shim: windows.h types (DWORD, LONG, WORD, UINT, HRESULT, RECT) */

/* ---------------------------------------------------------------------------------------- */
/* Basic types (d3d9types.h)                                                                 */
/* ---------------------------------------------------------------------------------------- */

#ifndef D3DCOLOR_DEFINED
typedef DWORD D3DCOLOR;
#define D3DCOLOR_DEFINED
#endif

#define D3DCOLOR_ARGB(a, r, g, b) \
    ((D3DCOLOR)((((a) & 0xff) << 24) | (((r) & 0xff) << 16) | (((g) & 0xff) << 8) | ((b) & 0xff)))
#define D3DCOLOR_RGBA(r, g, b, a) D3DCOLOR_ARGB(a, r, g, b)
#define D3DCOLOR_XRGB(r, g, b) D3DCOLOR_ARGB(0xff, r, g, b)
#define D3DCOLOR_COLORVALUE(r, g, b, a) \
    D3DCOLOR_RGBA((DWORD)((r) * 255.f), (DWORD)((g) * 255.f), (DWORD)((b) * 255.f), (DWORD)((a) * 255.f))
#define D3DCOLOR_GETALPHA(argb) (((argb) >> 24) & 0xff)
#define D3DCOLOR_GETRED(argb) (((argb) >> 16) & 0xff)
#define D3DCOLOR_GETGREEN(argb) (((argb) >> 8) & 0xff)
#define D3DCOLOR_GETBLUE(argb) ((argb) & 0xff)

#ifndef D3DVECTOR_DEFINED
typedef struct _D3DVECTOR
{
    float x;
    float y;
    float z;
} D3DVECTOR;
#define D3DVECTOR_DEFINED
#endif

#ifndef D3DCOLORVALUE_DEFINED
typedef struct _D3DCOLORVALUE
{
    float r;
    float g;
    float b;
    float a;
} D3DCOLORVALUE;
#define D3DCOLORVALUE_DEFINED
#endif

#ifndef D3DRECT_DEFINED
typedef struct _D3DRECT
{
    LONG x1;
    LONG y1;
    LONG x2;
    LONG y2;
} D3DRECT;
#define D3DRECT_DEFINED
#endif

#ifndef D3DPOINT_DEFINED
typedef struct _D3DPOINT
{
    LONG x;
    LONG y;
} D3DPOINT;
#define D3DPOINT_DEFINED
#endif

#ifndef D3DMATRIX_DEFINED
typedef struct _D3DMATRIX
{
    union
    {
        struct
        {
            float _11, _12, _13, _14;
            float _21, _22, _23, _24;
            float _31, _32, _33, _34;
            float _41, _42, _43, _44;
        };
        float m[4][4];
    };
} D3DMATRIX;
#define D3DMATRIX_DEFINED
#endif

/* Xbox: typedef __vector4 D3DVECTOR4 (C++). Same 16 bytes, x y z w, 16-aligned. */
typedef struct __declspec(align(16)) _D3DVECTOR4
{
    float x;
    float y;
    float z;
    float w;
} D3DVECTOR4;
typedef D3DVECTOR4 *LPD3DVECTOR4;

typedef struct _D3DVIEWPORT9
{
    DWORD X;
    DWORD Y;
    DWORD Width;
    DWORD Height;
    float MinZ;
    float MaxZ;
} D3DVIEWPORT9;

typedef struct _D3DVIEWPORTF9
{
    float X;
    float Y;
    float Width;
    float Height;
    float MinZ;
    float MaxZ;
    DWORD Flags;
} D3DVIEWPORTF9;

typedef struct _D3DGAMMARAMP
{
    WORD red[256];
    WORD green[256];
    WORD blue[256];
} D3DGAMMARAMP;

/* ---------------------------------------------------------------------------------------- */
/* Clear, resolve, predication, callbacks                                                    */
/* ---------------------------------------------------------------------------------------- */

#define D3DCLEAR_TARGET0 0x00000001l
#define D3DCLEAR_TARGET1 0x00000002l
#define D3DCLEAR_TARGET2 0x00000004l
#define D3DCLEAR_TARGET3 0x00000008l
#define D3DCLEAR_ALLTARGETS (D3DCLEAR_TARGET0 | D3DCLEAR_TARGET1 | D3DCLEAR_TARGET2 | D3DCLEAR_TARGET3)
#define D3DCLEAR_TARGET D3DCLEAR_ALLTARGETS
#define D3DCLEAR_ZBUFFER 0x00000010l
#define D3DCLEAR_STENCIL 0x00000020l

#define D3DRESOLVE_RENDERTARGET0 0x0000
#define D3DRESOLVE_RENDERTARGET1 0x0001
#define D3DRESOLVE_RENDERTARGET2 0x0002
#define D3DRESOLVE_RENDERTARGET3 0x0003
#define D3DRESOLVE_DEPTHSTENCIL 0x0004
#define D3DRESOLVE_ALLFRAGMENTS 0x0000
#define D3DRESOLVE_FRAGMENT0 0x0010
#define D3DRESOLVE_FRAGMENT1 0x0020
#define D3DRESOLVE_FRAGMENT2 0x0030
#define D3DRESOLVE_FRAGMENT3 0x0040
#define D3DRESOLVE_FRAGMENTS01 0x0050
#define D3DRESOLVE_FRAGMENTS23 0x0060
#define D3DRESOLVE_FRAGMENTS0123 0x0070
#define D3DRESOLVE_CLEARRENDERTARGET 0x0100
#define D3DRESOLVE_CLEARDEPTHSTENCIL 0x0200
#define D3DRESOLVE_EXPONENTBIAS_SHIFT 26
#define D3DRESOLVE_EXPONENTBIAS(Bias) ((Bias) << D3DRESOLVE_EXPONENTBIAS_SHIFT)

typedef struct _D3DRESOLVE_PARAMETERS
{
    DWORD ColorExpBias;
    DWORD Reserved[3];
} D3DRESOLVE_PARAMETERS;

#define D3DPRED_TILE_Z(Tile) (0x1 << (2 * (Tile)))
#define D3DPRED_TILE_RENDER(Tile) (0x2 << (2 * (Tile)))
#define D3DPRED_TILE(Tile) (D3DPRED_TILE_Z(Tile) | D3DPRED_TILE_RENDER(Tile))
#define D3DPRED_ALL_Z 0x15555555
#define D3DPRED_ALL_RENDER 0x2AAAAAAA

#define D3DSETALLOCATION_PREDICATED 0x1

typedef DWORD D3DCALLBACKTYPE;
#define D3DCALLBACK_IDLE 0x00000000
#define D3DCALLBACK_IMMEDIATE 0x00000001
#define D3DCALLBACK_BEGIN 0x00000002
#define D3DCALLBACK_END 0x00000004

#define D3DTILING_SKIP_FIRST_TILE_CLEAR 0x00000001

/* ---------------------------------------------------------------------------------------- */
/* Render state enums: Xbox values (= the renderengine state ABI, design 2.4)                */
/* ---------------------------------------------------------------------------------------- */

typedef enum _D3DFILLMODE
{
    D3DFILL_POINT = 0x01,
    D3DFILL_WIREFRAME = 0x25,
    D3DFILL_SOLID = 0x00,
    D3DFILL_FORCE_DWORD = 0x7fffffff
} D3DFILLMODE;

typedef enum _D3DBLEND
{
    D3DBLEND_ZERO = 0,
    D3DBLEND_ONE = 1,
    D3DBLEND_SRCCOLOR = 4,
    D3DBLEND_INVSRCCOLOR = 5,
    D3DBLEND_SRCALPHA = 6,
    D3DBLEND_INVSRCALPHA = 7,
    D3DBLEND_DESTCOLOR = 8,
    D3DBLEND_INVDESTCOLOR = 9,
    D3DBLEND_DESTALPHA = 10,
    D3DBLEND_INVDESTALPHA = 11,
    D3DBLEND_BLENDFACTOR = 12,
    D3DBLEND_INVBLENDFACTOR = 13,
    D3DBLEND_CONSTANTALPHA = 14,
    D3DBLEND_INVCONSTANTALPHA = 15,
    D3DBLEND_SRCALPHASAT = 16,
    D3DBLEND_FORCE_DWORD = 0x7fffffff
} D3DBLEND;

typedef enum _D3DBLENDOP
{
    D3DBLENDOP_ADD = 0,
    D3DBLENDOP_SUBTRACT = 1,
    D3DBLENDOP_MIN = 2,
    D3DBLENDOP_MAX = 3,
    D3DBLENDOP_REVSUBTRACT = 4,
    D3DBLENDOP_FORCE_DWORD = 0x7fffffff
} D3DBLENDOP;

typedef enum _D3DTEXTUREADDRESS
{
    D3DTADDRESS_WRAP = 0,
    D3DTADDRESS_MIRROR = 1,
    D3DTADDRESS_CLAMP = 2,
    D3DTADDRESS_MIRRORONCE = 3,
    D3DTADDRESS_BORDER_HALF = 4,
    D3DTADDRESS_MIRRORONCE_BORDER_HALF = 5,
    D3DTADDRESS_BORDER = 6,
    D3DTADDRESS_MIRRORONCE_BORDER = 7,
    D3DTADDRESS_FORCE_DWORD = 0x7fffffff
} D3DTEXTUREADDRESS;

typedef enum _D3DCULL
{
    D3DCULL_NONE = 0x0,
    D3DCULL_CW = 0x2,
    D3DCULL_CCW = 0x6,
    D3DCULL_FORCE_DWORD = 0x7fffffff
} D3DCULL;

typedef enum _D3DCMPFUNC
{
    D3DCMP_NEVER = 0,
    D3DCMP_LESS = 1,
    D3DCMP_EQUAL = 2,
    D3DCMP_LESSEQUAL = 3,
    D3DCMP_GREATER = 4,
    D3DCMP_NOTEQUAL = 5,
    D3DCMP_GREATEREQUAL = 6,
    D3DCMP_ALWAYS = 7,
    D3DCMP_FORCE_DWORD = 0x7fffffff
} D3DCMPFUNC;

typedef enum _D3DSTENCILOP
{
    D3DSTENCILOP_KEEP = 0,
    D3DSTENCILOP_ZERO = 1,
    D3DSTENCILOP_REPLACE = 2,
    D3DSTENCILOP_INCRSAT = 3,
    D3DSTENCILOP_DECRSAT = 4,
    D3DSTENCILOP_INVERT = 5,
    D3DSTENCILOP_INCR = 6,
    D3DSTENCILOP_DECR = 7,
    D3DSTENCILOP_FORCE_DWORD = 0x7fffffff
} D3DSTENCILOP;

typedef enum _D3DPRIMITIVETYPE
{
    D3DPT_POINTLIST = 1,
    D3DPT_LINELIST = 2,
    D3DPT_LINESTRIP = 3,
    D3DPT_TRIANGLELIST = 4,
    D3DPT_TRIANGLEFAN = 5,
    D3DPT_TRIANGLESTRIP = 6,
    D3DPT_RECTLIST = 8,
    D3DPT_QUADLIST = 13,
    D3DPT_FORCE_DWORD = 0x7fffffff
} D3DPRIMITIVETYPE;

/* One render target's blend equation (bit fields allocated from bit 0, as on the Xbox compiler;
   RW4_BLEND_* in rw4w32_abi.h read the same word). */
typedef struct _D3DBLENDSTATE
{
    DWORD SrcBlend : 5;
    DWORD BlendOp : 3;
    DWORD DestBlend : 8;
    DWORD SrcBlendAlpha : 5;
    DWORD BlendOpAlpha : 3;
    DWORD DestBlendAlpha : 8;
} D3DBLENDSTATE;

typedef enum _D3DHISTENCILCMPFUNC
{
    D3DHSCMP_EQUAL = 0,
    D3DHSCMP_NOTEQUAL = 1,
    D3DHSCMP_FORCE_DWORD = 0x7fffffff
} D3DHISTENCILCMPFUNC;

typedef enum _D3DHIZENABLEMODE
{
    D3DHIZ_DISABLE = 0,
    D3DHIZ_ENABLE = 1,
    D3DHIZ_AUTOMATIC = 2,
    D3DHIZ_FORCE_DWORD = 0x7fffffff
} D3DHIZENABLEMODE;

#define D3DCOLORWRITEENABLE_RED (1L << 0)
#define D3DCOLORWRITEENABLE_GREEN (1L << 1)
#define D3DCOLORWRITEENABLE_BLUE (1L << 2)
#define D3DCOLORWRITEENABLE_ALPHA (1L << 3)
#define D3DCOLORWRITEENABLE_ALL 0xf

#define D3DALPHATOMASK_DITHERED 0x00000087
#define D3DALPHATOMASK_SOLID 0x000000AA

typedef enum _D3DTEXTUREFILTERTYPE
{
    D3DTEXF_NONE = 2,
    D3DTEXF_POINT = 0,
    D3DTEXF_LINEAR = 1,
    D3DTEXF_ANISOTROPIC = 4,
    D3DTEXF_FORCE_DWORD = 0x7fffffff
} D3DTEXTUREFILTERTYPE;

typedef enum _D3DTRILINEARTHRESHOLD
{
    D3DTRILINEAR_IMMEDIATE = 0,
    D3DTRILINEAR_ONESIXTH = 1,
    D3DTRILINEAR_ONEFOURTH = 2,
    D3DTRILINEAR_THREEEIGHTHS = 3,
    D3DTRILINEAR_FORCE_DWORD = 0x7fffffff
} D3DTRILINEARTHRESHOLD;

/* Vertex texture fetch samplers: Xbox fetch constants 16..19 (the PC device maps them to the vertex
   texture table). */
#define D3DDMAPSAMPLER (16)
#define D3DVERTEXTEXTURESAMPLER0 ((DWORD)(D3DDMAPSAMPLER + 0))
#define D3DVERTEXTEXTURESAMPLER1 ((DWORD)(D3DDMAPSAMPLER + 1))
#define D3DVERTEXTEXTURESAMPLER2 ((DWORD)(D3DDMAPSAMPLER + 2))
#define D3DVERTEXTEXTURESAMPLER3 ((DWORD)(D3DDMAPSAMPLER + 3))

/* GPUCULL (d3d9gpu.h): bits 0-1 culled faces, bit 2 front face clockwise. */
typedef enum
{
    GPUCULL_NONE_FRONTFACE_CCW = 0x0,
    GPUCULL_FRONT_FRONTFACE_CCW = 0x1,
    GPUCULL_BACK_FRONTFACE_CCW = 0x2,
    GPUCULL_NONE_FRONTFACE_CW = 0x4,
    GPUCULL_FRONT_FRONTFACE_CW = 0x5,
    GPUCULL_BACK_FRONTFACE_CW = 0x6
} GPUCULL;

/* Xbox texture fetch alignment (d3d9gpu.h). The PC GPU-data objects only need 16 (DDS images,
   design 3.3), but code that asks for the Xbox alignment gets the Xbox number. */
#define GPU_TEXTURE_ALIGNMENT 4096

/* ---------------------------------------------------------------------------------------- */
/* Vertex declarations                                                                        */
/* ---------------------------------------------------------------------------------------- */

#define D3DMAXSTREAMS 16

typedef enum _D3DDECLUSAGE
{
    D3DDECLUSAGE_POSITION = 0,
    D3DDECLUSAGE_BLENDWEIGHT,
    D3DDECLUSAGE_BLENDINDICES,
    D3DDECLUSAGE_NORMAL,
    D3DDECLUSAGE_PSIZE,
    D3DDECLUSAGE_TEXCOORD,
    D3DDECLUSAGE_TANGENT,
    D3DDECLUSAGE_BINORMAL,
    D3DDECLUSAGE_TESSFACTOR,
    D3DDECLUSAGE_COLOR = 10,
    D3DDECLUSAGE_FOG,
    D3DDECLUSAGE_DEPTH,
    D3DDECLUSAGE_SAMPLE
} D3DDECLUSAGE;

#define MAXD3DDECLUSAGE D3DDECLUSAGE_SAMPLE
#define MAXD3DDECLUSAGEINDEX 15
#define MAXD3DDECLLENGTH 64

typedef enum _D3DDECLMETHOD
{
    D3DDECLMETHOD_DEFAULT = 0,
    D3DDECLMETHOD_PARTIALU,
    D3DDECLMETHOD_PARTIALV,
    D3DDECLMETHOD_CROSSUV,
    D3DDECLMETHOD_UV,
    D3DDECLMETHOD_LOOKUP,
    D3DDECLMETHOD_LOOKUPPRESAMPLED
} D3DDECLMETHOD;

/* ---------------------------------------------------------------------------------------- */
/* Formats, multisampling, presentation                                                      */
/* ---------------------------------------------------------------------------------------- */

typedef enum _D3DMULTISAMPLE_TYPE
{
    D3DMULTISAMPLE_NONE = 0,
    D3DMULTISAMPLE_2_SAMPLES = 1,
    D3DMULTISAMPLE_4_SAMPLES = 2,
    D3DMULTISAMPLE_FORCE_DWORD = 0x7fffffff
} D3DMULTISAMPLE_TYPE;

/* Only the non-texture formats are named here: texture formats are renderengine::PixelFormat
   (the same numbers), so game code never spells D3DFMT_ for them. */
#define D3DFORMAT_TILED_MASK 0x00000100
#define MAKELINFMT(D3dFmt) ((D3dFmt) & ~D3DFORMAT_TILED_MASK)

typedef enum _D3DFORMAT
{
    D3DFMT_INDEX16 = 1,
    D3DFMT_INDEX32 = 6,
    D3DFMT_VERTEXDATA = 8,
    D3DFMT_UNKNOWN = 0xFFFFFFFF,
    D3DFMT_FORCE_DWORD = 0x7fffffff
} D3DFORMAT;

typedef enum _D3DSWAPEFFECT
{
    D3DSWAPEFFECT_DISCARD = 1,
    D3DSWAPEFFECT_FLIP = 2,
    D3DSWAPEFFECT_COPY = 3,
    D3DSWAPEFFECT_FORCE_DWORD = 0x7fffffff
} D3DSWAPEFFECT;

typedef struct _D3DVIDEO_SCALER_PARAMETERS
{
    D3DRECT ScalerSourceRect;
    DWORD ScaledOutputWidth;
    DWORD ScaledOutputHeight;
    DWORD FilterProfile;
} D3DVIDEO_SCALER_PARAMETERS;

#define D3DPRESENT_INTERVAL_DEFAULT 0x00000000L
#define D3DPRESENT_INTERVAL_ONE 0x00000001L
#define D3DPRESENT_INTERVAL_TWO 0x00000002L
#define D3DPRESENT_INTERVAL_THREE 0x00000004L
#define D3DPRESENT_INTERVAL_FOUR 0x00000008L
#define D3DPRESENT_INTERVAL_IMMEDIATE 0x80000000L

#define D3DPRESENTFLAG_NO_LETTERBOX 0x00000001

/* ---------------------------------------------------------------------------------------- */
/* The device shim (design 1.6) and the texture base name                                    */
/* ---------------------------------------------------------------------------------------- */

#ifdef __cplusplus

namespace renderengine {
class Texture;

namespace pc {

/// What renderengine::Device::GetD3DDevice() returns on PC: the methods game code calls on the
/// Xbox D3DDevice, implemented on the renderengine PC device (target/pc/rwgdevice.cpp). Not a D3D
/// object: it has no state of its own and exactly one instance.
class D3DDeviceShim
{
public:
    void BeginTiling(DWORD flags, DWORD count, const D3DRECT *rects, const D3DVECTOR4 *clearColor, float z, DWORD stencil);
    HRESULT EndTiling(DWORD resolveFlags, const D3DRECT *resolveRects, renderengine::Texture *destTexture,
                      const D3DVECTOR4 *clearColor, float z, DWORD stencil, const D3DRESOLVE_PARAMETERS *params);
    void ClearF(DWORD flags, const D3DRECT *rect, const D3DVECTOR4 *color, float z, DWORD stencil);
    void SetPredication(DWORD mask);
    void Resolve(DWORD flags, const D3DRECT *srcRect, renderengine::Texture *destTexture, const D3DPOINT *destPoint,
                 UINT destLevel, UINT destSliceOrFace, const D3DVECTOR4 *clearColor, float z, DWORD stencil,
                 const D3DRESOLVE_PARAMETERS *params);
    void SetShaderGPRAllocation(DWORD flags, DWORD vertexShaderCount, DWORD pixelShaderCount);
    void InsertCallback(D3DCALLBACKTYPE type, void (*callback)(DWORD), DWORD context);
    void SetGammaRamp(DWORD reserved, DWORD flags, const D3DGAMMARAMP *ramp);
    HRESULT BeginIndexedVertices(D3DPRIMITIVETYPE primitiveType, INT baseVertexIndex, UINT numVertices, UINT indexCount,
                                 D3DFORMAT indexDataFormat, UINT vertexStreamZeroStride, void **indexData,
                                 void **vertexData);
    void EndIndexedVertices();
    void *BeginVertices(D3DPRIMITIVETYPE primitiveType, UINT vertexCount, UINT vertexStreamZeroStride);
    void EndVertices();
    void AcquireThreadOwnership();
    void ReleaseThreadOwnership();
    DWORD InsertFence();
    void BlockOnFence(DWORD fence);
    BOOL IsFencePending(DWORD fence);
    void BlockUntilIdle();
};

} // namespace pc
} // namespace renderengine

typedef renderengine::pc::D3DDeviceShim D3DDevice;
typedef renderengine::Texture D3DBaseTexture;

/* Xbox free-function forms of two device methods (sk8appman.cpp). */
inline void D3DDevice_AcquireThreadOwnership(D3DDevice *device)
{
    device->AcquireThreadOwnership();
}
inline void D3DDevice_ReleaseThreadOwnership(D3DDevice *device)
{
    device->ReleaseThreadOwnership();
}

#endif /* __cplusplus */

/* ---------------------------------------------------------------------------------------- */
/* D3DX: the one math helper the game uses (shadowmap_csm.cpp, viewman.cpp)                   */
/* ---------------------------------------------------------------------------------------- */

typedef D3DMATRIX D3DXMATRIX;
typedef D3DMATRIX *LPD3DXMATRIX;

/* D3DX's left-handed off-centre orthographic projection, row-vector convention:
     2/(r-l)      0            0            0
     0            2/(t-b)      0            0
     0            0            1/(zf-zn)    0
     (l+r)/(l-r)  (t+b)/(b-t)  zn/(zn-zf)   1  */
static __inline D3DXMATRIX *D3DXMatrixOrthoOffCenterLH(D3DXMATRIX *out, float l, float r, float b, float t, float zn,
                                                       float zf)
{
    int i, j;
    for (i = 0; i < 4; ++i)
        for (j = 0; j < 4; ++j)
            out->m[i][j] = 0.0f;
    out->m[0][0] = 2.0f / (r - l);
    out->m[1][1] = 2.0f / (t - b);
    out->m[2][2] = 1.0f / (zf - zn);
    out->m[3][0] = (l + r) / (l - r);
    out->m[3][1] = (t + b) / (b - t);
    out->m[3][2] = zn / (zn - zf);
    out->m[3][3] = 1.0f;
    return out;
}

#endif /* RE_PC_D3D9_COMPAT_H */
