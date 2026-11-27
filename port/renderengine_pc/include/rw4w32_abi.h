/* rw4w32_abi.h : in-arena layout of the renderengine objects for the PC builds of Skate 1.
 *
 * One header for BOTH sides:
 *   - the asset converter (Xbox 360 .rx2 -> PC .rw4), built for any host, C or C++;
 *   - the PC renderengine target (port/renderengine_pc), whose classes wrap these structs.
 *
 * Design rules (docs/design_render_pc.md section 3):
 *   1. Authentic PC RW4 (docs/DECISIONS.md, 2026-11-18): Texture, VertexDescriptor,
 *      VertexBuffer and IndexBuffer use the PC renderengine layouts of EA's own PC builds of
 *      the same engine family (Burnout Paradise PC, burnout.wiki), with PC D3D9 codes
 *      (D3DFORMAT, D3DDECLTYPE); those objects change size, so the converter lays main memory
 *      out again (object ids do not change). The GPU-data base resource (class 1) holds raw
 *      pixels, vertices and indices with no headers. The other renderengine objects keep their
 *      Xbox 360 size and a pointer where the Xbox object had its pointer / arena id.
 *   2. Every pointer field is an RwPtr. In the file it holds what the Xbox field held before
 *      fixup (an arena object id, or 0 for runtime-only fields); after fixup it holds an address.
 *      RW4_ABI_POINTER_BITS selects the variant: 32 = "RW4w32" (default), 64 = "RW4w64".
 *      Under 64 the same structs widen and the static sizes below change; nothing else does.
 *   3. All scalars are little-endian. Bitfield structs of the Xbox SDK are not used: packed words
 *      are plain uint32_t with shift/mask macros (the Xbox compiler allocates bitfields from the
 *      least significant bit, so after a 32-bit byte swap the numeric layout is the same).
 *   4. API-visible enum VALUES stay the Xbox ones (PixelFormat, VertexFormat, D3DBLEND, ...).
 *      Translation to DXGI / Vulkan happens inside the PC target (re_pc_format_tables.h).
 *
 * "file:" in a field comment = what the converter writes. "run:" = what the PC target stores.
 */
#ifndef RW4W32_ABI_H
#define RW4W32_ABI_H

#include <stddef.h>
#include <stdint.h>

#ifndef RW4_ABI_POINTER_BITS
#define RW4_ABI_POINTER_BITS 32
#endif

#if RW4_ABI_POINTER_BITS == 32
typedef uint32_t RwPtrStorage;
#define RW4_ABI_NAME "RW4w32"
#elif RW4_ABI_POINTER_BITS == 64
typedef uint64_t RwPtrStorage;
#define RW4_ABI_NAME "RW4w64"
#else
#error "RW4_ABI_POINTER_BITS must be 32 or 64"
#endif

#ifdef __cplusplus
/* A pointer slot of the target ABI. The converter (any host) reads and writes .raw; the game
   (host pointer size == ABI pointer size) uses Get()/Set(). */
template <typename T>
struct RwPtr
{
    RwPtrStorage raw;

    T *Get() const
    {
        static_assert(sizeof(void *) == sizeof(RwPtrStorage), "Get() only in a build whose pointers match the ABI");
        return reinterpret_cast<T *>(static_cast<uintptr_t>(raw));
    }
    void Set(T *p)
    {
        static_assert(sizeof(void *) == sizeof(RwPtrStorage), "Set() only in a build whose pointers match the ABI");
        raw = static_cast<RwPtrStorage>(reinterpret_cast<uintptr_t>(p));
    }
};
#define RW4_PTR(T) RwPtr<T>
#define RW4_STATIC_ASSERT(c, m) static_assert(c, m)
#define RW4_ALIGN16 alignas(16)
#else
typedef struct RwPtrC { RwPtrStorage raw; } RwPtrC;
#define RW4_PTR(T) RwPtrC
#define RW4_STATIC_ASSERT(c, m) _Static_assert(c, m)
#define RW4_ALIGN16 _Alignas(16)
#endif

/* Expected size of a struct: first value under RW4w32, second under RW4w64. */
#if RW4_ABI_POINTER_BITS == 32
#define RW4_SIZE(T, s32, s64) RW4_STATIC_ASSERT(sizeof(T) == (s32), #T " size (RW4w32)")
#define RW4_OFFSET(T, f, o32, o64) RW4_STATIC_ASSERT(offsetof(T, f) == (o32), #T "." #f " offset (RW4w32)")
#else
#define RW4_SIZE(T, s32, s64) RW4_STATIC_ASSERT(sizeof(T) == (s64), #T " size (RW4w64)")
#define RW4_OFFSET(T, f, o32, o64) RW4_STATIC_ASSERT(offsetof(T, f) == (o64), #T "." #f " offset (RW4w64)")
#endif

/* ------------------------------------------------------------------------------------------ */
/* Arena file header constants (rwarena.cpp:52 for xbox2; Spore PC for the w32 tag).           */
/* ------------------------------------------------------------------------------------------ */

#define RW4_MAGIC_PREFIX "\x89RW4"
#define RW4_MAGIC_BODY_XBOX2 "xb2\0"
#define RW4_MAGIC_BODY_W32 "w32\0"
#define RW4_MAGIC_BODY_W64 "w64\0"
#define RW4_MAGIC_SUFFIX "\r\n\x1a\n"

/* Arena object type ids of the renderengine types (device.h RwgObjectType; same on PC). */
enum Rw4ObjectType
{
    RW4_TYPE_MESHHELPER                     = 0x20081, /* 131201 */
    RW4_TYPE_CLEARCOLORPARAMETERS           = 0x200E3,
    RW4_TYPE_CLEARDEPTHSTENCILPARAMETERS    = 0x200E4,
    RW4_TYPE_DRAWINDEXEDPARAMETERS          = 0x200E5,
    RW4_TYPE_DRAWPARAMETERS                 = 0x200E6,
    RW4_TYPE_PIXELBUFFER                    = 0x200E7, /* id exists, never registered */
    RW4_TYPE_TEXTURE                        = 0x200E8,
    RW4_TYPE_VERTEXDESCRIPTOR               = 0x200E9,
    RW4_TYPE_VERTEXBUFFER                   = 0x200EA,
    RW4_TYPE_INDEXBUFFER                    = 0x200EB,
    RW4_TYPE_PROGRAMBUFFER                  = 0x200EC,
    RW4_TYPE_STATEBUFFER                    = 0x200ED,
    RW4_TYPE_PROGRAMSTATEBUFFER             = 0x200EE, /* ProgramVariableBuffer */
    RW4_TYPE_PROGRAMSTATES                  = 0x200EF, /* ProgramVariableState */
    RW4_TYPE_SAMPLERSTATE                   = 0x200F1,
    RW4_TYPE_RENDERTARGETSTATE              = 0x200F3,
    RW4_TYPE_BLENDSTATE                     = 0x200F4,
    RW4_TYPE_DEPTHSTENCILSTATE              = 0x200F5,
    RW4_TYPE_RASTERIZERSTATE                = 0x200F6,
    RW4_TYPE_VERTEXPROGRAMSTATE             = 0x200F7,
    RW4_TYPE_PROGRAMSTATEHANDLE             = 0x200F8, /* ProgramVariableHandle */
    RW4_TYPE_DRAWINSTANCEDPARAMETERS        = 0x200F9,
    RW4_TYPE_DRAWINDEXEDINSTANCEDPARAMETERS = 0x200FA
};

/* The base resource that carries GPU source data (texture data, vertex data, index data).
   On xbox2 it is PHYSICAL: class 2 of 5 descriptors, dictionary type id 0x10031.
   RW4w32 is authentic PC RW4 (docs/DECISIONS.md, 2026-11-18): 4 base-resource descriptors
   (Arena struct 0x98 like Spore's PC files) and the GPU data is in class 1, type id 0x10030
   (DISPOSABLE on the PC class list: 0 main memory, 1 disposable, 2 uninitialized,
   3 disposable uninitialized). The converter remaps Xbox class 2 -> 1 and 0x10031 -> 0x10030;
   on PC BASERESOURCE_PHYSICAL is an alias of the disposable class. */
#define RW4_PC_NUM_BASE_RESOURCES   4u
#define RW4_PC_GPU_DATA_CLASS       1u
#define RW4_PC_GPU_DATA_TYPE_ID     0x00010030u
#define RW4_XBOX2_GPU_DATA_CLASS    2u
#define RW4_XBOX2_GPU_DATA_TYPE_ID  0x00010031u

/* "Common" word shared by Texture / VertexBuffer / IndexBuffer / PixelBuffer. The low nibble
   keeps the Xbox D3DCOMMON_TYPE code so that existing debug code still reads it. */
#define RW4_COMMON_TYPE_MASK          0x0000000Fu
#define RW4_COMMON_TYPE_VERTEXBUFFER  1u
#define RW4_COMMON_TYPE_INDEXBUFFER   2u
#define RW4_COMMON_TYPE_TEXTURE       3u
#define RW4_COMMON_TYPE_SURFACE       4u
#define RW4_COMMON_PC                 0x00010000u /* set by the converter: "this header is the PC layout" */
#define RW4_COMMON_INDEX32            0x80000000u /* IndexBuffer only; same bit as D3DINDEXBUFFER_INDEX32 */

/* flags word (offset 0x14) of the resource headers */
#define RW4_RES_HAS_DATA      0x00000001u /* data pointer / id is valid */
#define RW4_RES_DYNAMIC       0x00000002u /* created at run time for Lock/Unlock use */
#define RW4_RES_RENDERABLE    0x00000004u /* Texture::FLAG_RENDERABLE: may be a resolve destination */
#define RW4_RES_GPU_PENDING   0x00000100u /* run: GPU object not created / not uploaded yet */
#define RW4_RES_CPU_DIRTY     0x00000200u /* run: CPU copy changed since the last upload */
#define RW4_RES_ALIAS         0x00000400u /* run: shares another object's GPU resource (Xbox2SetAddress) */

/* ------------------------------------------------------------------------------------------ */
/* Texture  (type 0x200E8): the PC renderengine::Texture of EA's own PC builds.                */
/* Layout: Burnout Paradise PC (same renderengine family), burnout.wiki                        */
/* "Texture/Burnout_Paradise/PC". 28 bytes under RW4w32 (the Xbox D3DBaseTexture is 52: the    */
/* converter shrinks the object; Arena::write lays main memory out again, ids do not change).  */
/* ------------------------------------------------------------------------------------------ */

/* Rw4Texture.type (Burnout PC values) */
#define RW4_TEXTYPE_2D      0u
#define RW4_TEXTYPE_CUBE    1u   /* Burnout's enum labels it "1D (Cube)"; it is IDirect3DCubeTexture9 */
#define RW4_TEXTYPE_VOLUME  2u
#define RW4_TEXTYPE_2D_ALT  3u   /* read like 2D; never written */

/* Rw4Texture.flags */
#define RW4_TEXFLAG_RENDERTARGET 0x02u   /* never in files */
#define RW4_TEXFLAG_FORCEMANAGED 0x04u   /* never in files */
#define RW4_TEXFLAG_IN_MODEL     0x08u   /* Burnout: data lives inside a Renderable. Never written by our converter */

#define RW4_D3DPOOL_MANAGED 1u

/* renderengine::Texture::Type: the API value Texture::GetType() returns (not stored). */
enum Rw4TextureType
{
    RW4_TEXTURE_1D = 0, RW4_TEXTURE_2D = 1, RW4_TEXTURE_2D_ARRAY = 2, RW4_TEXTURE_CUBE = 3, RW4_TEXTURE_3D = 4
};

typedef struct Rw4Texture
{
    RW4_PTR(uint8_t) data;      /* 0x00 file: arena object id of the texture data object (GPU-data class 1 /
                                        type 0x10030; the id the Xbox header had in Format.BaseAddress).
                                        run: its address (fixup: IdToObject) */
    RW4_PTR(void) texture;      /* 0x04 file: 0. run: the RHI texture (Burnout: IDirect3D[Cube|Volume]Texture9*) */
    uint32_t reserved;          /* 0x08 file: 0 (padding in Burnout PC). run: free for the PC target */
    uint16_t pool;              /* 0x0C file: RW4_D3DPOOL_MANAGED (1) */
    uint8_t  usage0;            /* 0x0E file: 0 (Burnout: unknown usage flags) */
    uint8_t  usage1;            /* 0x0F file: 0 */
    uint32_t format;            /* 0x10 file: PC D3DFORMAT code (Rw4D3dFormat below; FOURCC for DXTn) */
    uint16_t width;             /* 0x14 level 0 width in texels */
    uint16_t height;            /* 0x16 level 0 height */
    uint8_t  depth;             /* 0x18 volume depth, else 1 */
    uint8_t  mipLevels;         /* 0x19 number of mip levels in the data */
    uint8_t  type;              /* 0x1A RW4_TEXTYPE_* */
    uint8_t  flags;             /* 0x1B RW4_TEXFLAG_*: 0 in files */
} Rw4Texture;
RW4_SIZE(Rw4Texture, 28, 40);
RW4_OFFSET(Rw4Texture, data, 0x00, 0x00);
RW4_OFFSET(Rw4Texture, texture, 0x04, 0x08);
RW4_OFFSET(Rw4Texture, reserved, 0x08, 0x10);
RW4_OFFSET(Rw4Texture, pool, 0x0C, 0x14);
RW4_OFFSET(Rw4Texture, format, 0x10, 0x18);
RW4_OFFSET(Rw4Texture, width, 0x14, 0x1C);
RW4_OFFSET(Rw4Texture, depth, 0x18, 0x20);
RW4_OFFSET(Rw4Texture, mipLevels, 0x19, 0x21);
RW4_OFFSET(Rw4Texture, type, 0x1A, 0x22);
RW4_OFFSET(Rw4Texture, flags, 0x1B, 0x23);

/* ------------------------------------------------------------------------------------------ */
/* Texture formats: PC D3DFORMAT in the object, Xbox PixelFormat for the game's API.           */
/* ------------------------------------------------------------------------------------------ */

#define RW4_MAKEFOURCC(a, b, c, d) ((uint32_t)(uint8_t)(a) | ((uint32_t)(uint8_t)(b) << 8) | ((uint32_t)(uint8_t)(c) << 16) | ((uint32_t)(uint8_t)(d) << 24))
enum Rw4D3dFormat /* D3DFORMAT values (d3d9types.h, PC) */
{
    RW4_D3DFMT_A8R8G8B8 = 21, RW4_D3DFMT_X8R8G8B8 = 22, RW4_D3DFMT_R5G6B5 = 23, RW4_D3DFMT_A1R5G5B5 = 25,
    RW4_D3DFMT_A4R4G4B4 = 26, RW4_D3DFMT_A8 = 28, RW4_D3DFMT_A8B8G8R8 = 32, RW4_D3DFMT_G16R16 = 34,
    RW4_D3DFMT_A16B16G16R16 = 36, RW4_D3DFMT_L8 = 50, RW4_D3DFMT_A8L8 = 51, RW4_D3DFMT_L16 = 81,
    RW4_D3DFMT_R16F = 111, RW4_D3DFMT_G16R16F = 112, RW4_D3DFMT_A16B16G16R16F = 113, RW4_D3DFMT_R32F = 114,
    RW4_D3DFMT_A32B32G32R32F = 116,
    RW4_D3DFMT_DXT1 = 0x31545844, /* 'DXT1' */
    RW4_D3DFMT_DXT3 = 0x33545844, /* 'DXT3' */
    RW4_D3DFMT_DXT5 = 0x35545844, /* 'DXT5' */
    RW4_D3DFMT_ATI1 = 0x31495441, /* 'ATI1' (BC4) */
    RW4_D3DFMT_ATI2 = 0x32495441  /* 'ATI2' (BC5) */
};

/* One row per Xbox PixelFormat a converted texture can come from. The texture object stores
   `d3d`; Texture::GetFormat() returns `xbox` (the first row whose d3d matches; LIN_ and tiled
   Xbox variants are the same PC format, design 2.2). `dxgi` is the host format of the stored
   bits for the D3D12 / Vulkan back end (swizzle in re_pc_format_tables.h, looked up by `xbox`). */
typedef struct Rw4TextureFormatMap
{
    uint32_t d3d;          /* Rw4D3dFormat stored in Rw4Texture.format */
    uint32_t xbox;         /* renderengine::PixelFormat */
    uint16_t dxgi;         /* DXGI_FORMAT of the data */
    uint8_t  blockDim;     /* 4 for block-compressed formats, else 1 */
    uint8_t  blockBytes;   /* bytes per block (per texel when blockDim is 1) */
} Rw4TextureFormatMap;

static const Rw4TextureFormatMap g_rw4TextureFormats[] = {
    /* shipped (sk8re census: 58,037 textures) */
    { RW4_D3DFMT_DXT1,     0x1A200152u, 71, 4,  8 }, /* DXT1: 48,132 (148 cubes) */
    { RW4_D3DFMT_DXT5,     0x1A200154u, 77, 4, 16 }, /* DXT4/DXT5: 9,901 */
    { RW4_D3DFMT_DXT5,     0x1A200054u, 77, 4, 16 }, /* LIN_DXT4/LIN_DXT5: 2 */
    { RW4_D3DFMT_L8,       0x28000102u, 61, 1,  1 }, /* L8: 1 */
    { RW4_D3DFMT_A8R8G8B8, 0x18280186u, 87, 1,  4 }, /* A8R8G8B8: 1 (32x32x32 volume, colour cube); bytes B,G,R,A */
    /* not shipped, converted if they ever appear */
    { RW4_D3DFMT_DXT1,     0x1A200052u, 71, 4,  8 }, /* LIN_DXT1 */
    { RW4_D3DFMT_DXT3,     0x1A200153u, 74, 4, 16 }, /* DXT2/DXT3 */
    { RW4_D3DFMT_ATI2,     0x1A200171u, 83, 4, 16 }, /* DXN */
    { RW4_D3DFMT_ATI1,     0x1A20017Bu, 80, 4,  8 }, /* DXT5A */
    { RW4_D3DFMT_L8,       0x28000002u, 61, 1,  1 }, /* LIN_L8 */
    { RW4_D3DFMT_A8,       0x04900102u, 61, 1,  1 }, /* A8 */
    { RW4_D3DFMT_A8L8,     0x0800014Au, 49, 1,  2 }, /* A8L8: L = low byte */
    { RW4_D3DFMT_A8R8G8B8, 0x18280086u, 87, 1,  4 }, /* LIN_A8R8G8B8 */
    { RW4_D3DFMT_X8R8G8B8, 0x28280186u, 88, 1,  4 }, /* X8R8G8B8 */
    { RW4_D3DFMT_R5G6B5,   0x28280144u, 85, 1,  2 }, /* R5G6B5 */
    { RW4_D3DFMT_A1R5G5B5, 0x18280143u, 86, 1,  2 }, /* A1R5G5B5 */
    { RW4_D3DFMT_A4R4G4B4, 0x1828014Fu, 115, 1, 2 }, /* A4R4G4B4 */
    /* transcoded by the converter (no PC format with the Xbox bits) */
    { RW4_D3DFMT_A8L8,     0x1A20017Cu, 49, 1,  2 }, /* CTX1 -> 2 x 8 bits: X in the low byte (L), Y in the high byte (A) */
    { RW4_D3DFMT_L8,       0x1A20017Au, 61, 1,  1 }, /* DXT3A -> 8-bit alpha expanded from 4 bits */
};
#define RW4_NUM_TEXTURE_FORMATS (sizeof(g_rw4TextureFormats) / sizeof(g_rw4TextureFormats[0]))

static inline const Rw4TextureFormatMap *Rw4FindTextureFormatByXbox(uint32_t xboxPixelFormat)
{
    unsigned i;
    for (i = 0; i < RW4_NUM_TEXTURE_FORMATS; ++i)
        if (g_rw4TextureFormats[i].xbox == xboxPixelFormat) return &g_rw4TextureFormats[i];
    return 0;
}

static inline const Rw4TextureFormatMap *Rw4FindTextureFormatByD3d(uint32_t d3dFormat)
{
    unsigned i;
    for (i = 0; i < RW4_NUM_TEXTURE_FORMATS; ++i)
        if (g_rw4TextureFormats[i].d3d == d3dFormat) return &g_rw4TextureFormats[i];
    return 0;
}

/* ------------------------------------------------------------------------------------------ */
/* Texture data object (in the GPU-data resource, PC class 1 / type 0x10030).                  */
/* ------------------------------------------------------------------------------------------ */

/* Raw pixel data only, as in EA's PC RW4 (Spore Raster data, Burnout Paradise PC textures) and
   PS3 RW4 files: NO header. The Rw4Texture object describes it (format, width, height, depth,
   mipLevels, type).

   Order = D3D9 managed-texture order (LockRect per face and level, Spore / Burnout PC), which is
   also the PS3 RW4 order and the D3D12 subresource order (mip + face * mipLevels):
       for face in 0 .. F-1            F = 6 for a cube (+X -X +Y -Y +Z -Z), else 1
           for mip in 0 .. mipLevels-1 largest first
               D = max(1, depth >> mip) slices for a volume, else 1; each slice H rows of W blocks:
                   W = max(1, ceil(max(1, width  >> mip) / blockDim))
                   H = max(1, ceil(max(1, height >> mip) / blockDim))
                   level bytes = W * H * blockBytes * D
   blockDim / blockBytes: Rw4TextureFormatMap. Tightly packed: no padding between rows (the
   upload copies into the 256-byte row pitch D3D12 / Vulkan need), levels or faces (PS3 aligns
   cube faces to 128 bytes; we do not), nor at the end: the data object's size is the sum
   (Rw4TextureDataSize). Untiled, little-endian: every texel / block word was byte-swapped by
   the Xbox format's endian unit, so the bytes are what the D3DFORMAT names (A8R8G8B8 = B,G,R,A). */
#define RW4_TEXTURE_DATA_ALIGNMENT 16u    /* alignment of the data object in its base resource */

/* Bytes of one mip level of one face (all depth slices of a volume level); 0 for an unknown format. */
static inline uint32_t Rw4TextureLevelSize(uint32_t d3dFormat, uint32_t width, uint32_t height, uint32_t depth, uint32_t mip)
{
    const Rw4TextureFormatMap *f = Rw4FindTextureFormatByD3d(d3dFormat);
    uint32_t w = width >> mip, h = height >> mip, d = depth >> mip;
    if (!f) return 0;
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    if (d < 1) d = 1;
    return ((w + f->blockDim - 1) / f->blockDim) * ((h + f->blockDim - 1) / f->blockDim) * f->blockBytes * d;
}

/* Size of the whole data object of a texture. */
static inline uint32_t Rw4TextureDataSize(const Rw4Texture *t)
{
    uint32_t faces = t->type == RW4_TEXTYPE_CUBE ? 6u : 1u, total = 0, m;
    for (m = 0; m < t->mipLevels; ++m)
        total += Rw4TextureLevelSize(t->format, t->width, t->height, t->type == RW4_TEXTYPE_VOLUME ? t->depth : 1u, m);
    return total * faces;
}

/* ------------------------------------------------------------------------------------------ */
/* VertexBuffer  (type 0x200EA)                                                                */
/* Xbox: D3DVertexBuffer = D3DResource (24) + GPUVERTEX_FETCH_CONSTANT (dword0 = Type:2 |      */
/*       BaseAddress:30 = arena id << 2 while unfixed; dword1 = Endian:2 | Size:24 ...)        */
/*       + m_bufferSize + m_type. 40 bytes.                                                    */
/* ------------------------------------------------------------------------------------------ */

/* PC layout: renderengine::VertexBuffer of Burnout Paradise PC (burnout.wiki "Renderable/PC"):
   16 bytes. The Xbox D3DVertexBuffer (40 bytes) shrinks; Arena::write lays main memory out again. */
typedef struct Rw4VertexBuffer
{
    /* Xbox fields not kept: D3DResource (Common, ReferenceCount, Fence, ReadFence, Identifier,
       BaseFlush: run-time state, constant in every shipped buffer: Common 1, ReferenceCount 1),
       the GPUVERTEX_FETCH_CONSTANT (dword 0 = Type 3 | arena id << 2: the id is `data` below;
       dword 1 = Endian 2 (8in32) | Size = bufferSize / 4, the same for every shipped buffer) and
       m_type (VertexBuffer::TYPE_STATIC = 0 in every shipped buffer; the PC target treats arena
       buffers as static and creates dynamic ones at run time with VertexBuffer::Initialize).
       Measured by sk8re census over all 37,676 shipped vertex buffers (the converter checks the
       constant fields and refuses a buffer whose m_type or fetch constant says otherwise, so no
       information is lost silently). */
    RW4_PTR(uint8_t) data;      /* 0x00 file: arena object id of the vertex data object (GPU-data class 1).
                                        run: its address */
    RW4_PTR(void) buffer;       /* 0x04 file: 0. run: RHI buffer (Burnout: IDirect3DVertexBuffer9*, null in assets) */
    uint32_t bufferSize;        /* 0x08 file: size in bytes of the vertex data (Xbox m_bufferSize) */
    uint32_t reserved;          /* 0x0C file: 0 (padding in Burnout PC). run: free (e.g. offset in a pooled buffer) */
} Rw4VertexBuffer;
RW4_SIZE(Rw4VertexBuffer, 16, 24);
RW4_OFFSET(Rw4VertexBuffer, data, 0x00, 0x00);
RW4_OFFSET(Rw4VertexBuffer, bufferSize, 0x08, 0x10);

/* Vertex data: same offsets and stride as on Xbox, every element in its PC D3DDECLTYPE encoding
   (little-endian). All shipped Xbox types have the same bits as their PC type after a byte swap
   by the type's unit, except HEND3N (11:11:10, Xbox only), which the converter re-encodes in
   place as DEC3N (10:10:10:2, w = 0): same 4 bytes, so strides and offsets do not change. */

/* ------------------------------------------------------------------------------------------ */
/* IndexBuffer  (type 0x200EB)                                                                 */
/* Xbox: D3DIndexBuffer = D3DResource (24) + Address (arena id) + Size + m_numIndices. 36.     */
/* ------------------------------------------------------------------------------------------ */

/* PC layout: renderengine::IndexBuffer of Burnout Paradise PC (burnout.wiki "Renderable/PC"):
   16 bytes. The Xbox D3DIndexBuffer (36 bytes) shrinks. Burnout's 0x0C word is "flags?"; we
   define bit 0 as the index width. */
#define RW4_INDEXBUFFER_FLAG_INDEX32 0x00000001u  /* 32-bit indices (else 16-bit). No shipped buffer has it */

typedef struct Rw4IndexBuffer
{
    uint32_t numIndices;        /* 0x00 file: Xbox m_numIndices */
    RW4_PTR(uint8_t) data;      /* 0x04 file: arena object id of the index data object (GPU-data class 1).
                                        run: its address. The object holds numIndices indices (its size is
                                        the Xbox Size: rounded up to 16 bytes in 63,263 shipped buffers) */
    RW4_PTR(void) buffer;       /* 0x08 file: 0 (null in Burnout PC assets). run: RHI buffer */
    uint32_t flags;             /* 0x0C file: RW4_INDEXBUFFER_FLAG_* */
} Rw4IndexBuffer;
RW4_SIZE(Rw4IndexBuffer, 16, 32);
RW4_OFFSET(Rw4IndexBuffer, data, 0x04, 0x08);
RW4_OFFSET(Rw4IndexBuffer, flags, 0x0C, 0x18);

/* Index data: little-endian uint16_t (or uint32_t with FLAG_INDEX32), same count and order. */

/* ------------------------------------------------------------------------------------------ */
/* VertexDescriptor  (type 0x200E9): the PC renderengine::VertexDescriptor of Burnout Paradise  */
/* PC (burnout.wiki "Vertex_Descriptor/PC"): 16-byte header + 16 bytes per element (RW4w32).   */
/* Xbox: 16 + 16 * n + n (32-bit Xenos type codes, strides after the elements). Size changes.  */
/* ------------------------------------------------------------------------------------------ */

/* Element type: PC D3DDECLTYPE */
enum Rw4DeclType
{
    RW4_DECLTYPE_FLOAT1 = 0, RW4_DECLTYPE_FLOAT2 = 1, RW4_DECLTYPE_FLOAT3 = 2, RW4_DECLTYPE_FLOAT4 = 3,
    RW4_DECLTYPE_D3DCOLOR = 4, RW4_DECLTYPE_UBYTE4 = 5, RW4_DECLTYPE_SHORT2 = 6, RW4_DECLTYPE_SHORT4 = 7,
    RW4_DECLTYPE_UBYTE4N = 8, RW4_DECLTYPE_SHORT2N = 9, RW4_DECLTYPE_SHORT4N = 10, RW4_DECLTYPE_USHORT2N = 11,
    RW4_DECLTYPE_USHORT4N = 12, RW4_DECLTYPE_UDEC3 = 13, RW4_DECLTYPE_DEC3N = 14, RW4_DECLTYPE_FLOAT16_2 = 15,
    RW4_DECLTYPE_FLOAT16_4 = 16, RW4_DECLTYPE_UNUSED = 17
};

/* Xbox renderengine::VertexFormat -> PC D3DDECLTYPE, with the byte-swap unit of the Xbox data
   (2 for 16-bit components, else 4). Every type the shipped data uses is here (sk8re census:
   FLOAT1 FLOAT3 FLOAT4 FLOAT16_2 FLOAT16_4 SHORT2 SHORT2N SHORT4N UBYTE4 HEND3N). */
typedef struct Rw4DeclTypeMap
{
    uint32_t xbox;         /* renderengine::VertexFormat (Xbox D3DDECLTYPE) */
    uint8_t  pc;           /* Rw4DeclType */
    uint8_t  size;         /* bytes, the same on both sides */
    uint8_t  swapUnit;     /* converter: Xbox data byte-swap unit */
    uint8_t  reencode;     /* 1: converter re-encodes the bits (HEND3N -> DEC3N) */
} Rw4DeclTypeMap;

static const Rw4DeclTypeMap g_rw4DeclTypes[] = {
    { 0x2C83A4u, RW4_DECLTYPE_FLOAT1,     4, 4, 0 },
    { 0x2C23A5u, RW4_DECLTYPE_FLOAT2,     8, 4, 0 },
    { 0x2A23B9u, RW4_DECLTYPE_FLOAT3,    12, 4, 0 },
    { 0x1A23A6u, RW4_DECLTYPE_FLOAT4,    16, 4, 0 },
    { 0x182886u, RW4_DECLTYPE_D3DCOLOR,   4, 4, 0 },  /* bytes B,G,R,A after the swap */
    { 0x1A2286u, RW4_DECLTYPE_UBYTE4,     4, 4, 0 },  /* x = byte 0 after the swap */
    { 0x2C2359u, RW4_DECLTYPE_SHORT2,     4, 2, 0 },
    { 0x1A235Au, RW4_DECLTYPE_SHORT4,     8, 2, 0 },
    { 0x1A2086u, RW4_DECLTYPE_UBYTE4N,    4, 4, 0 },
    { 0x2C2159u, RW4_DECLTYPE_SHORT2N,    4, 2, 0 },
    { 0x1A215Au, RW4_DECLTYPE_SHORT4N,    8, 2, 0 },
    { 0x2C2059u, RW4_DECLTYPE_USHORT2N,   4, 2, 0 },
    { 0x1A205Au, RW4_DECLTYPE_USHORT4N,   8, 2, 0 },
    { 0x2A2287u, RW4_DECLTYPE_UDEC3,      4, 4, 0 },
    { 0x2A2187u, RW4_DECLTYPE_DEC3N,      4, 4, 0 },  /* x bits 0-9, y 10-19, z 20-29, w 30-31 */
    { 0x2C235Fu, RW4_DECLTYPE_FLOAT16_2,  4, 2, 0 },
    { 0x1A2360u, RW4_DECLTYPE_FLOAT16_4,  8, 2, 0 },
    { 0x2A2190u, RW4_DECLTYPE_DEC3N,      4, 4, 1 },  /* HEND3N (x 11, y 11, z 10 bits): Xbox only */
};
#define RW4_NUM_DECL_TYPES (sizeof(g_rw4DeclTypes) / sizeof(g_rw4DeclTypes[0]))

static inline const Rw4DeclTypeMap *Rw4FindDeclTypeByXbox(uint32_t xboxVertexFormat)
{
    unsigned i;
    for (i = 0; i < RW4_NUM_DECL_TYPES; ++i)
        if (g_rw4DeclTypes[i].xbox == xboxVertexFormat) return &g_rw4DeclTypes[i];
    return 0;
}

typedef struct Rw4VertexElement
{
    uint8_t  stream;        /* 0x0 */
    uint8_t  vertexSize;    /* 0x1 stride of this element's stream (Xbox: the stride byte of the stream) */
    uint16_t offset;        /* 0x2 byte offset in the vertex */
    uint8_t  type;          /* 0x4 Rw4DeclType (PC D3DDECLTYPE) */
    uint8_t  pad[3];        /* 0x5 0 */
    uint8_t  method;        /* 0x8 D3DDECLMETHOD */
    uint8_t  usage;         /* 0x9 D3DDECLUSAGE (0 POSITION, 1 BLENDWEIGHT, 2 BLENDINDICES, 3 NORMAL, 4 PSIZE,
                                   5 TEXCOORD, 6 TANGENT, 7 BINORMAL, 10 COLOR, 11 FOG); the converter keeps
                                   the Xbox value (Burnout writes 0xFF when indexedUsage is set) */
    uint8_t  usageIndex;    /* 0xA as usage */
    uint8_t  indexedUsage;  /* 0xB VertexDescriptor::ElementType (Xbox Element::type) */
    uint32_t elementClass;  /* 0xC 1 per vertex, 2 per instance */
} Rw4VertexElement;
RW4_STATIC_ASSERT(sizeof(Rw4VertexElement) == 16, "Rw4VertexElement size");

typedef struct Rw4VertexDescriptor
{
    uint32_t unknown0;          /* 0x00 file: 1 (Burnout PC: "always 1?") */
    RW4_PTR(void) declaration;  /* 0x04 file: 0. run: PC input-layout record (Burnout: IDirect3DVertexDeclaration9*) */
    uint32_t typesFlags;        /* 0x08 bit (1 << indexedUsage) per element (Xbox m_typesFlags) */
    uint8_t  numElements;       /* 0x0C */
    uint8_t  numStreams;        /* 0x0D highest element stream + 1 */
    uint16_t addressHash;       /* 0x0E file: 0. run: set by the PC target */
    Rw4VertexElement elements[1]; /* 0x10 numElements entries; nothing follows */
} Rw4VertexDescriptor;
RW4_SIZE(Rw4VertexDescriptor, 32, 40);
RW4_OFFSET(Rw4VertexDescriptor, typesFlags, 0x08, 0x10);
RW4_OFFSET(Rw4VertexDescriptor, elements, 0x10, 0x18);
#define RW4_VERTEXDESCRIPTOR_SIZE(n) (offsetof(Rw4VertexDescriptor, elements) + 16u * (n))

/* ------------------------------------------------------------------------------------------ */
/* Draw / clear parameter blocks (types 0x200E3..0x200E6, 0x200F9, 0x200FA). No pointers.      */
/* ------------------------------------------------------------------------------------------ */

typedef struct Rw4DrawIndexedParameters
{
    uint32_t primType;          /* renderengine::PrimitiveType = D3DPRIMITIVETYPE value */
    int32_t  baseVertexIndex;
    uint32_t startIndex;
    uint32_t indexCount;
} Rw4DrawIndexedParameters;
RW4_STATIC_ASSERT(sizeof(Rw4DrawIndexedParameters) == 16, "size");

typedef struct Rw4DrawParameters
{
    uint32_t primType;
    uint32_t startVertex;
    uint32_t vertexCount;
} Rw4DrawParameters;
RW4_STATIC_ASSERT(sizeof(Rw4DrawParameters) == 12, "size");

typedef struct Rw4DrawInstancedParameters
{
    uint32_t startVertex;
    uint32_t instanceVertexCount;
    uint32_t startInstance;
    uint32_t instanceCount;
    uint32_t primitiveType;
} Rw4DrawInstancedParameters;
RW4_STATIC_ASSERT(sizeof(Rw4DrawInstancedParameters) == 20, "size");

typedef struct Rw4DrawIndexedInstancedParameters
{
    uint32_t startIndex;
    uint32_t instanceIndexCount;
    uint32_t instanceCount;
    uint32_t startInstance;
    uint32_t baseVertexIndex;
    uint32_t primitiveType;
} Rw4DrawIndexedInstancedParameters;
RW4_STATIC_ASSERT(sizeof(Rw4DrawIndexedInstancedParameters) == 24, "size");

typedef struct Rw4ClearColorParameters
{
    RW4_ALIGN16 float color[4]; /* RGBA32 = a 16-byte aligned vector: r, g, b, a */
} Rw4ClearColorParameters;
RW4_STATIC_ASSERT(sizeof(Rw4ClearColorParameters) == 16, "size");

typedef struct Rw4ClearDepthStencilParameters
{
    uint32_t flags;             /* D3DCLEAR_ZBUFFER 0x10 | D3DCLEAR_STENCIL 0x20 */
    float    depthValue;
    uint32_t stencilValue;
} Rw4ClearDepthStencilParameters;
RW4_STATIC_ASSERT(sizeof(Rw4ClearDepthStencilParameters) == 12, "size");

/* ------------------------------------------------------------------------------------------ */
/* MeshHelper  (type 0x20081)   8 + sizeof(ptr) * (numIndexBuffers + numVertexBuffers)         */
/* ------------------------------------------------------------------------------------------ */

typedef struct Rw4MeshHelper
{
    uint32_t numIndexBuffers;
    uint32_t numVertexBuffers;
    RW4_PTR(void) buffers[1];   /* file: arena object ids. Index buffers first, then vertex buffers */
} Rw4MeshHelper;
RW4_SIZE(Rw4MeshHelper, 12, 16);

/* ------------------------------------------------------------------------------------------ */
/* State objects. Field-for-field the xbox2:: structs of statesinternal.h; values stay the     */
/* Xbox D3D9 enum values. No pointers except in RenderTargetState and VertexProgramState.      */
/* The PC target keeps its derived host state in a side cache keyed by object address.         */
/* ------------------------------------------------------------------------------------------ */

typedef struct Rw4SamplerState /* type 0x200F1 */
{
    float   mipmapLodBias;      /* 0x00 */
    float   anisotropyBias;     /* 0x04 */
    /* 0x08: 20 single bytes. The converter does NOT swap them. */
    uint8_t addressU, addressV, addressW;   /* D3DTEXTUREADDRESS */
    uint8_t clampPolicy;
    uint8_t mipFilter;                      /* D3DTEXF: 0 point, 1 linear, 2 none */
    int8_t  hGradientExpBias, vGradientExpBias;
    uint8_t borderColor;                    /* 0 black, 1 white */
    uint8_t forceBcwToMax;
    uint8_t trilinearThreshold;
    uint8_t minFilter, minFilterZ, magFilter, magFilterZ; /* D3DTEXF: 0 point, 1 linear, 4 anisotropic */
    uint8_t separateZFilterEnable;
    uint8_t maxAnisotropy;
    uint8_t maxMipLevel, minMipLevel;
    uint8_t srgbTexture;
    uint8_t pad;
    int32_t refCount;           /* 0x1C */
} Rw4SamplerState;
RW4_STATIC_ASSERT(sizeof(Rw4SamplerState) == 32, "size");

/* One render target's blend word = Xbox D3DBLENDSTATE, least significant bit first:
   SrcBlend:5 BlendOp:3 DestBlend:8 SrcBlendAlpha:5 BlendOpAlpha:3 DestBlendAlpha:8 */
#define RW4_BLEND_SRC(w)        ((uint32_t)(w) & 0x1Fu)
#define RW4_BLEND_OP(w)         (((uint32_t)(w) >> 5) & 0x7u)
#define RW4_BLEND_DEST(w)       (((uint32_t)(w) >> 8) & 0xFFu)
#define RW4_BLEND_SRC_ALPHA(w)  (((uint32_t)(w) >> 16) & 0x1Fu)
#define RW4_BLEND_OP_ALPHA(w)   (((uint32_t)(w) >> 21) & 0x7u)
#define RW4_BLEND_DEST_ALPHA(w) (((uint32_t)(w) >> 24) & 0xFFu)

typedef struct Rw4BlendState /* type 0x200F4 */
{
    uint32_t blend[4];                  /* 0x00 per render target */
    uint32_t colorWriteEnable[4];       /* 0x10 D3DCOLORWRITEENABLE bits: 1 R, 2 G, 4 B, 8 A */
    uint32_t alphaToMaskOffsets;        /* 0x20 */
    uint32_t blendFactor;               /* 0x24 D3DCOLOR */
    uint32_t alphaToMaskEnable;         /* 0x28 */
    uint32_t highPrecisionBlendEnable[4]; /* 0x2C ignored on PC */
    uint32_t alphaFunc;                 /* 0x3C D3DCMPFUNC */
    uint32_t alphaTestEnable;           /* 0x40 */
    uint32_t alphaRef;                  /* 0x44 0..255 */
    int32_t  refCount;                  /* 0x48 */
} Rw4BlendState;
RW4_STATIC_ASSERT(sizeof(Rw4BlendState) == 76, "size");

typedef struct Rw4DepthStencilState /* type 0x200F5 */
{
    uint32_t zFunc;
    uint32_t stencilFail, stencilZFail, stencilPass, stencilFunc;
    uint32_t ccwStencilFail, ccwStencilZFail, ccwStencilPass, ccwStencilFunc;
    uint32_t hiStencilFunc;             /* ignored on PC */
    uint32_t stencilRef, stencilMask, stencilWriteMask;
    uint32_t ccwStencilRef, ccwStencilMask, ccwStencilWriteMask;
    uint32_t hiStencilRef;              /* ignored on PC */
    uint32_t zEnable, zWriteEnable, stencilEnable, twoSidedStencilMode;
    uint32_t hiStencilEnable, hiStencilWriteEnable; /* ignored on PC */
    int32_t  refCount;
} Rw4DepthStencilState;
RW4_STATIC_ASSERT(sizeof(Rw4DepthStencilState) == 96, "size");

typedef struct Rw4RasterizerState /* type 0x200F6 */
{
    uint32_t fillMode;                  /* D3DFILLMODE: 0 solid, 1 point, 0x25 wireframe */
    uint32_t cullMode;                  /* CullMode | FrontFace (see RE_XCULL_* in re_pc_format_tables.h) */
    uint32_t depthBias;                 /* float bits */
    uint32_t slopeScaleDepthBias;       /* float bits */
    uint32_t multiSampleMask;
    uint32_t scissorTestEnable;
    uint32_t multiSampleAntialias;
    uint32_t srgbWriteEnable;
    uint32_t viewportEnable;            /* 0: positions are already in pixels (emulated in the VS wrapper) */
    uint32_t halfPixelOffset;           /* 0: D3D9 pixel centres (emulated in the VS wrapper) */
    uint32_t primitiveResetEnable;
    uint32_t primitiveResetIndex;
    int32_t  refCount;
} Rw4RasterizerState;
RW4_STATIC_ASSERT(sizeof(Rw4RasterizerState) == 52, "size");

typedef struct Rw4RenderTargetState /* type 0x200F3 */
{
    RW4_PTR(void) depthStencilSurface;  /* file: arena object id or 0 (PixelBuffer) */
    RW4_PTR(void) renderTarget[4];
    int32_t refCount;
} Rw4RenderTargetState;
RW4_SIZE(Rw4RenderTargetState, 24, 48);

/* ------------------------------------------------------------------------------------------ */
/* Shader objects                                                                              */
/* ------------------------------------------------------------------------------------------ */

typedef struct Rw4ProgramVariableHandle /* type 0x200F8 */
{
    uint8_t index;          /* first register (c / b / i / s number) */
    uint8_t dataType;       /* 0 bool, 1 int, 2 float, 3 sampler */
    uint8_t programType;    /* 0 vertex, 1 pixel */
    uint8_t numConstants;   /* number of registers */
} Rw4ProgramVariableHandle;
RW4_STATIC_ASSERT(sizeof(Rw4ProgramVariableHandle) == 4, "size");

/* One named constant (ProgramConstantHandle). Same on Xbox and PC. */
typedef struct Rw4ProgramConstant
{
    RW4_PTR(const char) name;   /* file: offset from the start of the constant table. run: address */
    uint8_t index;
    uint8_t dataType;
    uint8_t numConstants;
    uint8_t pad;
} Rw4ProgramConstant;
RW4_SIZE(Rw4ProgramConstant, 8, 16);

/* ProgramBuffer (type 0x200EC). Followed in memory by the "cached part" (cachedPartSize bytes)
   and then the constant table: numParameters Rw4ProgramConstant + their names.
   Xbox: cached part = D3DVertexShader / D3DPixelShader object, physical part = microcode.
   PC:   cached part = Rw4ProgramCachedPC, physical part = the RWSH container (re_pc_shader_blob.h).
   Shipped arenas do not contain ProgramBuffers (shaders are separate .vsh.o / .psh.o assets);
   the converter fails loudly if it meets one. */
typedef struct Rw4ProgramBuffer
{
    int32_t  type;              /* 0x00 0 vertex, 1 pixel */
    uint16_t numParameters;     /* 0x04 */
    uint16_t pad;               /* 0x06 */
    uint32_t cachedPartSize;    /* 0x08 */
    uint32_t physicalPartSize;  /* 0x0C */
    RW4_PTR(void) physicalPart; /* 0x10 file: arena object id. run: address of the RWSH container copy */
} Rw4ProgramBuffer;
RW4_SIZE(Rw4ProgramBuffer, 20, 24);

/* Run-time only (never in a file). */
typedef struct Rw4ProgramCachedPC
{
    RW4_PTR(void) rhiShader;    /* RHI shader module (created on first use) */
    RW4_PTR(void) reflection;   /* RePcShaderHeader inside the physical part */
    uint32_t floatRegCount;     /* highest float register the shader reads + 1 */
    uint32_t samplerMask;       /* bit n = sampler n used */
    uint32_t shaderId;          /* dense id used in pipeline keys */
    uint32_t pad;
} Rw4ProgramCachedPC;
RW4_SIZE(Rw4ProgramCachedPC, 24, 32);

typedef struct Rw4ProgramVariableBuffer /* type 0x200EE */
{
    int32_t  dataType;
    uint32_t numConstants;
    int32_t  programType;
    uint32_t bufferOffset;
    RW4_PTR(void) buffer;       /* file: arena object id of the value block (float4 per constant) */
} Rw4ProgramVariableBuffer;
RW4_SIZE(Rw4ProgramVariableBuffer, 20, 24);

typedef struct Rw4ProgramVariableState /* type 0x200EF */
{
    RW4_PTR(void) programBuffer;         /* file: arena object id */
    RW4_PTR(void) programVariableBuffer; /* file: arena object id */
    int32_t  programType;
    uint16_t index;
    uint16_t numConstants;
} Rw4ProgramVariableState;
RW4_SIZE(Rw4ProgramVariableState, 16, 24);

/* VertexProgramState (type 0x200F7): a vertex program bound to a vertex descriptor.
   Followed by cachedPartSize bytes (Xbox: a patched copy of the D3DVertexShader; PC:
   Rw4VertexBindingPC). Created at run time by the game (5 call sites); not shipped in arenas. */
typedef struct Rw4VertexProgramState
{
    RW4_PTR(void) physicalPart;          /* 0x00 Xbox: patched microcode copy. PC: 0 */
    uint32_t physicalPartSize;           /* 0x04 PC: 0 */
    uint32_t cachedPartSize;             /* 0x08 PC: sizeof(Rw4VertexBindingPC) */
    uint8_t  instanceStrides[16];        /* 0x0C */
    RW4_PTR(void) originalVertexDescriptor; /* 0x1C file: arena object id */
    RW4_PTR(void) originalVertexProgram;    /* 0x20 file: arena object id */
    int32_t  refCount;                   /* 0x24 */
} Rw4VertexProgramState;
RW4_SIZE(Rw4VertexProgramState, 40, 56);

#define RW4_MAX_VS_INPUTS 16

/* Run-time only: the PC equivalent of D3DVertexShader::Bind. For vertex shader input i:
   which stream / offset / IA format feeds it and the VertexFormat code the shader decodes it with. */
typedef struct Rw4VertexBindingPC
{
    uint32_t numInputs;
    uint32_t layoutId;                       /* dense id used in pipeline keys */
    uint32_t fetchCode[RW4_MAX_VS_INPUTS];   /* VertexFormat of the bound element; 0 = input not in the descriptor */
    uint16_t stream[RW4_MAX_VS_INPUTS];
    uint16_t offset[RW4_MAX_VS_INPUTS];
    uint16_t dxgiFormat[RW4_MAX_VS_INPUTS];  /* raw (uint) IA format */
} Rw4VertexBindingPC;
RW4_STATIC_ASSERT(sizeof(Rw4VertexBindingPC) == 8 + 16 * 4 + 16 * 2 * 3, "size");

/* ------------------------------------------------------------------------------------------ */
/* PixelBuffer (id 0x200E7). Run-time only: never registered as an arena type, never in files. */
/* Xbox: D3DSurface (48) + m_type. Same size kept so game-side sizeof assumptions hold.        */
/* ------------------------------------------------------------------------------------------ */

typedef struct Rw4PixelBuffer
{
    uint32_t common;            /* 0x00 RW4_COMMON_TYPE_SURFACE | RW4_COMMON_PC */
    uint32_t referenceCount;    /* 0x04 */
    RW4_PTR(void) gpuTexture;   /* 0x08 RHI render target / depth texture (created on first use) */
    RW4_PTR(void) aliasOwner;   /* 0x0C another PixelBuffer whose GPU texture this one shares, or 0 */
    uint32_t identifier;        /* 0x10 */
    uint32_t flags;             /* 0x14 */
    uint32_t edramBase;         /* 0x18 Xbox2SetBaseEDRAM value: only an alias key on PC */
    uint32_t hiZBase;           /* 0x1C Xbox2SetBaseHierarchicalZ value: stored, ignored */
    uint32_t pixelFormat;       /* 0x20 renderengine::PixelFormat as passed in */
    uint16_t width;             /* 0x24 */
    uint16_t height;            /* 0x26 */
    uint8_t  sampleCount;       /* 0x28 1, 2 or 4 (from D3DMULTISAMPLE_TYPE 0, 1, 2); may be raised by the PC MSAA setting */
    int8_t   colorExpBias;      /* 0x29 */
    uint16_t dxgiFormat;        /* 0x2A */
    uint32_t reserved;          /* 0x2C */
    int32_t  type;              /* 0x30 PixelBuffer::Type: 0 render target, 1 depth/stencil (m_type) */
} Rw4PixelBuffer;
RW4_SIZE(Rw4PixelBuffer, 52, 64);

/* StateBuffer (type 0x200ED): a recorded token stream with embedded object ids. Only rwaudiocore
   references the class and no shipped arena contains one: the converter fails loudly on it. */

#endif /* RW4W32_ABI_H */
