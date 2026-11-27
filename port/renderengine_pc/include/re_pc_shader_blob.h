/* re_pc_shader_blob.h : the PC shader object ("RWSH" container).
 *
 * Written by the shader build (tools/shaderc), read by renderengine::ProgramBuffer on PC.
 * It replaces the Xbox 360 microcode + D3DX constant table (CTAB) in three places:
 *   - the material shader assets  shaders/<name>.vsh.o / <name>.psh.o  (same asset names, so
 *     receffects::ShaderMan and the effect loader are untouched);
 *   - the 26 post-FX programs that the Xbox build links in as microcode arrays
 *     (sk8/code/render/rpostfx/shaders/xbox360, one .h per program): the PC build links RWSH arrays under the
 *     same symbol names;
 *   - ProgramBuffer's "physical part".
 *
 * Constant model (docs/design_render_pc.md section 5): the engine uploads register-indexed
 * constants, exactly as on Xbox. A shader's float constants live in one cbuffer whose layout
 * IS the register file: register cN is bytes [16*N, 16*N+16). The constant table below is the
 * CTAB equivalent: name -> (register set, first register, register count).
 *
 * All fields little-endian. Offsets are from the start of the container.
 */
#ifndef RE_PC_SHADER_BLOB_H
#define RE_PC_SHADER_BLOB_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RE_PC_SHADER_MAGIC   0x48535752u /* "RWSH" */
#define RE_PC_SHADER_VERSION 1u

enum RePcShaderStage { RE_PC_STAGE_VERTEX = 0, RE_PC_STAGE_PIXEL = 1 }; /* = ProgramBuffer::Type */

/* Register sets: the values of ProgramVariableHandle::DataType. */
enum RePcRegisterSet { RE_PC_REG_BOOL = 0, RE_PC_REG_INT = 1, RE_PC_REG_FLOAT = 2, RE_PC_REG_SAMPLER = 3 };

enum RePcSamplerKind { RE_PC_SAMPLER_2D = 0, RE_PC_SAMPLER_3D = 1, RE_PC_SAMPLER_CUBE = 2, RE_PC_SAMPLER_2D_ARRAY = 3 };

enum RePcShaderFlags
{
    RE_PC_SHADER_HAS_DXIL        = 1u << 0,
    RE_PC_SHADER_HAS_SPIRV       = 1u << 1,
    RE_PC_SHADER_UNIVERSAL_FETCH = 1u << 2, /* VS: inputs are raw uints decoded with re_fetch[] */
    RE_PC_SHADER_ALPHA_TEST      = 1u << 3, /* PS: wrapper applies the alpha test system constants */
    RE_PC_SHADER_WRITES_DEPTH    = 1u << 4,
    RE_PC_SHADER_FROM_MICROCODE  = 1u << 5, /* source was reconstructed from Xenos microcode */
    RE_PC_SHADER_NO_ALPHA_TEST_VARIANT = 1u << 6 /* PS: reserved1 = offset of a RePcShaderVariant: the same shader
                                                    without the alpha test (no SV_Coverage, no discard) */
};

typedef struct RePcShaderHeader
{
    uint32_t magic;             /* 0x00 RE_PC_SHADER_MAGIC */
    uint16_t version;           /* 0x04 RE_PC_SHADER_VERSION */
    uint8_t  stage;             /* 0x06 RePcShaderStage */
    uint8_t  reserved0;         /* 0x07 */
    uint32_t flags;             /* 0x08 RePcShaderFlags */
    uint32_t totalSize;         /* 0x0C size of the whole container */

    uint32_t numConstants;      /* 0x10 entries in the constant table */
    uint32_t constantsOffset;   /* 0x14 -> RePcShaderConstant[numConstants], sorted as the Xbox CTAB was */
    uint32_t numInputs;         /* 0x18 VS only: entries in the input table */
    uint32_t inputsOffset;      /* 0x1C -> RePcShaderInput[numInputs]; entry i is IA location i */
    uint32_t stringsOffset;     /* 0x20 -> zero-terminated names */
    uint32_t stringsSize;       /* 0x24 */

    uint32_t dxilOffset;        /* 0x28 DXIL container (dxc -T vs_6_0 / ps_6_0), 0 if absent */
    uint32_t dxilSize;          /* 0x2C */
    uint32_t spirvOffset;       /* 0x30 SPIR-V module (dxc -spirv), 0 if absent */
    uint32_t spirvSize;         /* 0x34 */

    uint32_t floatRegCount;     /* 0x38 highest float register referenced + 1: bytes of the float cbuffer to upload = 16 * this */
    uint32_t samplerMask;       /* 0x3C bit n = texture/sampler register n is used */
    uint32_t boolMask[8];       /* 0x40 bit n = bool register n is used (256 bools) */
    uint32_t intMask;           /* 0x60 bit n = int register n is used */
    uint32_t reserved1;         /* 0x64 RE_PC_SHADER_NO_ALPHA_TEST_VARIANT: offset of the RePcShaderVariant, else 0 */
    uint64_t sourceHash;        /* 0x68 hash of the preprocessed source + build options */
    uint64_t xboxMicrocodeHash; /* 0x70 hash of the Xbox .o whose CTAB supplied the register map, 0 if none */
} RePcShaderHeader;

/* The pixel shader built with RE_NO_ALPHA_TEST (port/shaders/tools/build_shaders.py), for draws with the alpha test
   off: the same colour, but no coverage output and no discard, so the GPU tests depth before running it. */
#define RE_PC_SHADER_VARIANT_MAGIC 0x5441414Eu /* "NOAT" */
typedef struct RePcShaderVariant
{
    uint32_t magic;
    uint32_t dxilOffset, dxilSize;
    uint32_t spirvOffset, spirvSize;
} RePcShaderVariant;

/* The CTAB equivalent. ProgramBuffer::Initialize turns each entry into a ProgramConstantHandle
   {m_name, m_index, m_dataType, m_numConstants}, so GetVariableHandleByName works unchanged. */
typedef struct RePcShaderConstant
{
    uint32_t nameOffset;        /* from stringsOffset */
    uint8_t  registerSet;       /* RePcRegisterSet */
    uint8_t  registerIndex;     /* first register */
    uint8_t  registerCount;     /* registers used (a float4x4 = 4, float4 arr[9] = 9, a scalar = 1) */
    uint8_t  samplerKind;       /* RePcSamplerKind when registerSet == RE_PC_REG_SAMPLER */
} RePcShaderConstant;

/* One vertex shader input. VertexProgramState matches it against the VertexDescriptor element
   with the same (usage, usageIndex), as D3DVertexShader::Bind did on Xbox. */
typedef struct RePcShaderInput
{
    uint8_t usage;              /* D3DDECLUSAGE */
    uint8_t usageIndex;
    uint8_t componentCount;     /* components the shader reads (1..4) */
    uint8_t reserved;
} RePcShaderInput;

#ifdef __cplusplus
static_assert(sizeof(RePcShaderHeader) == 0x78, "RePcShaderHeader size");
static_assert(sizeof(RePcShaderConstant) == 8, "RePcShaderConstant size");
static_assert(sizeof(RePcShaderInput) == 4, "RePcShaderInput size");
#else
_Static_assert(sizeof(RePcShaderHeader) == 0x78, "RePcShaderHeader size");
_Static_assert(sizeof(RePcShaderConstant) == 8, "RePcShaderConstant size");
_Static_assert(sizeof(RePcShaderInput) == 4, "RePcShaderInput size");
#endif

/* ---- Fixed binding plan every compiled shader follows (HLSL registers; see design 5.3). ----
 *
 *   register   content                                   D3D12 root parameter    Vulkan
 *   b0 (VS)    float4 c[256]  vertex float registers      CBV, VS visibility      set 0, binding 0
 *   b0 (PS)    float4 c[256]  pixel float registers       CBV, PS visibility      set 0, binding 1
 *   b1         RePcSystemConstants                        CBV, all stages         set 0, binding 2
 *   t0..t25    PS textures, s0..s25 PS samplers           2 tables, PS            set 1, bindings 0..25 / 32..57
 *   t0..t3     VS textures, s0..s3  VS samplers           2 tables, VS            set 2, bindings 0..3 / 32..35
 *
 * Vulkan numbers come from the dxc options
 *   VS: -fvk-b-shift 0 0  (b1 remapped to binding 2 with -fvk-bind-register)
 *   PS: -fvk-b-shift 1 0, -fvk-t-shift / -fvk-s-shift as above.
 */
#define RE_PC_MAX_FLOAT_REGS   256
#define RE_PC_MAX_BOOL_REGS    256
#define RE_PC_MAX_INT_REGS     16
#define RE_PC_MAX_PS_SAMPLERS  26   /* Device::MaxNumSamplerStates */
#define RE_PC_MAX_VS_SAMPLERS  4
#define RE_PC_MAX_VS_INPUTS    16

/* cbuffer RE_System : register(b1). Filled by the device, never by game code. */
typedef struct RePcSystemConstants
{
    float    ndcScale[4];       /* xy: scale applied to clip xy (viewportEnable == 0 path), zw: unused */
    float    ndcOffset[4];      /* xy: offset in NDC units times w (half-pixel offset emulation) */
    float    alphaTest[4];      /* x: reference 0..1, y: function (D3DCMPFUNC, 7 = always = off),
                                   z: samples of the bound target when > 1, else 0 (per-sample alpha test) */
    uint32_t fetchCode[RE_PC_MAX_VS_INPUTS]; /* VertexFormat code of the element feeding VS input i */
    uint32_t boolBits[8];       /* bool registers b0..b255 */
    int32_t  intRegs[RE_PC_MAX_INT_REGS][4]; /* int registers i0..i15 */
} RePcSystemConstants;

#ifdef __cplusplus
static_assert(sizeof(RePcSystemConstants) == 48 + 64 + 32 + 256, "RePcSystemConstants size");
}
#else
_Static_assert(sizeof(RePcSystemConstants) == 48 + 64 + 32 + 256, "RePcSystemConstants size");
#endif

#endif /* RE_PC_SHADER_BLOB_H */
