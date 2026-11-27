// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::Device, PC target: the RenderEngine device (a static class over the PC device core in
/// port/renderengine_pc, which records into the sk8rhi D3D12 / Vulkan RHI), with its draw, clear, viewport
/// and scissor parameter blocks and shader constant iterators. Same public API and Xbox-encoded values as
/// include/xbox2/renderengine/device.h (docs/design_render_pc.md section 1); GetD3DDevice() returns the
/// D3DDevice shim of re_pc_d3d9_compat.h (design 1.6).
///
/// The asserts carry the line numbers they had in the original header (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#ifndef RENDERENGINE_DEVICE_H
#define RENDERENGINE_DEVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "drvvertexiterator.h"
#include "indexbuffer.h"
#include "pixelbuffer.h"
#include "programbuffer.h"
#include "states.h"
#include "texture.h"
#include "vertexbuffer.h"
#include "eabase/eabase.h"
#include "renderengine/types.h"
#include "rw/core/debug/debug.h"
#include "rw/math/fpu/vector4.h"

#include <d3d9.h>
#include <d3d9types.h>
#include <windef.h>
#include <winnt.h>
#include <xtl.h>

namespace rw {
namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core

namespace math {
namespace fpu {

template <typename T> class Matrix44Template;

} // namespace fpu

namespace vpu {

class Matrix44;
class Matrix44Affine;
class Matrix44AffinePacked;

} // namespace vpu
} // namespace math
} // namespace rw

namespace renderengine {

class VertexDescriptor;
class StateBuffer;
class ProgramVariableState;
class VertexProgramState;

/// How a resource's memory is used and owned: static, rewritten every frame (dynamic, possibly
/// shared), owned elsewhere (external), or referenced.
enum Behaviour
{
    BEHAVIOUR_NA = -1,
    BEHAVIOUR_STATIC = 0,
    BEHAVIOUR_DYNAMIC = 1,
    BEHAVIOUR_DYNAMIC_SHARED = 2,
    BEHAVIOUR_EXTERNAL = 3,
    BEHAVIOUR_REFERENCE = 4,
    BEHAVIOUR_MAX = 5,
    BEHAVIOUR_FORCEENUMSIZEINT = 2147483647,
};

/// Primitive types; the values are those of D3DPRIMITIVETYPE, so they convert by a cast.
enum PrimitiveType
{
    PRIMITIVETYPE_NA = 0,
    PRIMITIVETYPE_POINTS = 1,
    PRIMITIVETYPE_LINES = 2,
    PRIMITIVETYPE_LINESTRIP = 3,
    PRIMITIVETYPE_TRIANGLES = 4,
    PRIMITIVETYPE_TRIANGLEFAN = 5,
    PRIMITIVETYPE_TRIANGLESTRIPS = 6,
    PRIMITIVETYPE_RECTS = 8,
    PRIMITIVETYPE_QUADS = 13,
    PRIMITIVETYPE_LINEPATCH = 16,
    PRIMITIVETYPE_TRIPATCH = 17,
    PRIMITIVETYPE_QUADPATCH = 18,
    PRIMITIVETYPE_MAX = 19,
    PRIMITIVETYPE_FORCEENUMSIZEINT = 2147483647,
};

/// Writes bool shader constants (the handle's range) straight into the D3D device's constant
/// shadow; Device::BeginShaderStates/EndShaderStates bracket its use, as for the other iterators.
class BoolShaderStateIterator
{
public:
    int *m_dest;
    ProgramVariableHandle m_handle;
    int m_numConstantsToWrite;

    void Write(const unsigned int *, unsigned int);

    void Write(const unsigned char *, unsigned int);

    void Write(bool);
};

/// Parameters of a colour clear (Device::Clear): the colour to clear to, opaque black by default.
struct ClearColorParameters
{
    RGBA32 color;

    // 0x82EE3AE0
    ClearColorParameters()
      : color(0.0f, 0.0f, 0.0f, 1.0f)
    {
    }

    // 0x82BF2EE0
    void SetColor(const RGBA32 &rgba)
    {
        color = rgba;
    }

    RGBA32 GetColor() const;

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *formal, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();
};

/// Parameters of a depth/stencil clear (Device::Clear): which of the two to clear (D3DCLEAR_* bits
/// in flags, both by default), and the values to clear them to.
struct ClearDepthStencilParameters
{
    unsigned int flags;
    float depthValue;
    unsigned int stencilValue;

    // 0x82EE3C40
    ClearDepthStencilParameters()
      : flags(D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL),
        depthValue(1.0f),
        stencilValue(0)
    {
    }

    void SetEnableClearDepth(bool);

    void SetEnableClearStencil(bool);

    void SetDepth(float depth)
    {
        depthValue = depth;
    }

    void SetStencil(unsigned int);

    bool GetEnableClearDepth() const;

    bool GetEnableClearStencil() const;

    float GetDepth() const;

    unsigned int GetStencil() const;

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *formal, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();
};

/// Parameters of an indexed draw (Device::Draw): primitive type, base vertex index, first index and
/// index count, as D3DDevice_DrawIndexedVertices takes them.
struct DrawIndexedParameters
{
    _D3DPRIMITIVETYPE primType;
    int baseVertexIndex;
    unsigned int startIndex;
    unsigned int indexCount;

    // 0x82EB6D30
    DrawIndexedParameters()
      : primType(static_cast<_D3DPRIMITIVETYPE>(PRIMITIVETYPE_NA)),
        baseVertexIndex(0),
        startIndex(0),
        indexCount(0)
    {
    }

    void SetBaseVertexIndex(unsigned int base)
    {
        baseVertexIndex = base;
    }

    void SetStartIndex(unsigned int start)
    {
        startIndex = start;
    }

    unsigned int GetBaseVertexIndex() const;

    unsigned int GetStartIndex() const;

    void SetPrimitiveType(PrimitiveType pt)
    {
        primType = static_cast<_D3DPRIMITIVETYPE>(pt);
    }

    PrimitiveType GetPrimitiveType() const;

    void SetIndexCount(unsigned int count)
    {
        indexCount = count;
    }

    unsigned int GetIndexCount() const;

    void SetMinVertexIndex(unsigned int);

    void SetMaxVertexIndex(unsigned int);

    unsigned int GetMinVertexIndex() const;

    unsigned int GetMaxVertexIndex() const;

    void SetPrimitiveCount(unsigned int);

    unsigned int GetPrimitiveCount() const;

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *formal, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();
};

/// Parameters of a non-indexed draw (Device::Draw): primitive type, first vertex and vertex count,
/// as D3DDevice_DrawVertices takes them.
struct DrawParameters
{
    _D3DPRIMITIVETYPE primType;
    unsigned int startVertex;
    unsigned int vertexCount;

    // 0x82EB6D10
    DrawParameters()
      : primType(static_cast<_D3DPRIMITIVETYPE>(PRIMITIVETYPE_NA)),
        startVertex(0),
        vertexCount(0)
    {
    }

    void SetStartVertex(unsigned int start)
    {
        startVertex = start;
    }

    unsigned int GetStartVertex() const;

    void SetPrimitiveType(PrimitiveType pt)
    {
        primType = static_cast<_D3DPRIMITIVETYPE>(pt);
    }

    PrimitiveType GetPrimitiveType() const;

    void SetVertexCount(unsigned int count)
    {
        vertexCount = count;
    }

    unsigned int GetVertexCount() const;

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *formal, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();
};

/// Parameters of an instanced non-indexed draw (Device::Draw): first vertex and vertex count of one
/// instance, first instance and instance count, primitive type.
struct DrawInstancedParameters
{
    unsigned int m_startVertex;
    unsigned int m_instanceVertexCount;
    unsigned int m_startInstance;
    unsigned int m_instanceCount;
    _D3DPRIMITIVETYPE m_primitiveType;

    DrawInstancedParameters();

    void SetInstanceCount(unsigned int);

    void SetInstanceVertexCount(unsigned int);

    void SetStartVertex(unsigned int);

    void SetStartInstance(unsigned int);

    unsigned int GetInstanceCount() const;

    unsigned int GetInstanceVertexCount() const;

    unsigned int GetStartVertex() const;

    unsigned int GetStartInstance() const;

    void SetPrimitiveType(PrimitiveType);

    PrimitiveType GetPrimitiveType() const;

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *formal, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();
};

/// Parameters of an instanced indexed draw (Device::Draw): first index and index count of one
/// instance, instance count, first instance, base vertex index, primitive type.
struct DrawIndexedInstancedParameters
{
    unsigned int m_startIndex;
    unsigned int m_instanceIndexCount;
    unsigned int m_instanceCount;
    unsigned int m_startInstance;
    unsigned int m_baseVertexIndex;
    _D3DPRIMITIVETYPE m_primitiveType;

    DrawIndexedInstancedParameters();

    void SetInstanceCount(unsigned int);

    void SetInstanceIndexCount(unsigned int);

    void SetStartIndex(unsigned int);

    void SetStartInstance(unsigned int);

    void SetPrimitiveType(PrimitiveType);

    void SetPrimitiveCount(unsigned int);

    void SetBaseVertexIndex(unsigned int);

    void SetMinVertexIndex(unsigned int);

    void SetMaxVertexIndex(unsigned int);

    unsigned int GetInstanceCount() const;

    unsigned int GetInstanceIndexCount() const;

    unsigned int GetStartIndex() const;

    unsigned int GetStartInstance() const;

    unsigned int GetBaseVertexIndex() const;

    unsigned int GetMinVertexIndex() const;

    unsigned int GetMaxVertexIndex() const;

    PrimitiveType GetPrimitiveType() const;

    unsigned int GetPrimitiveCount() const;

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *formal, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();
};

/// Usage and usage index of a vertex element (D3DDECLUSAGE and its index).
struct ElementTypeParams
{
    unsigned char usage;
    unsigned char usageIndex;
};

/// Writes float4 shader constants straight into the D3D device's constant shadow: Device::BeginShaderStates
/// points m_dest at the handle's first constant and marks the range pending, each Write fills the
/// next constants, and Device::EndShaderStates closes the range.
class FloatShaderStateIterator
{
public:
    static const ProgramVariableHandle::DataType m_dataType;
    rw::math::vpu::Vector4 *m_dest;
    ProgramVariableHandle m_handle;
    int m_numConstantsToWrite;

    /**
    \brief Write fpu vectors into the next shader constants.
    \param values     The vectors to write.
    \param numValues  How many there are: at least 1, at most the number of constants left.
    */
    // 0x82F08948
    void Write(const rw::math::fpu::Vector4Template<float> *values, unsigned int numValues)
    {
#line 996
        rwASSERT(m_dest);
        rwASSERT(numValues > 0);

        rwASSERT(m_numConstantsToWrite >= static_cast<int32_t>(numValues));
        m_numConstantsToWrite -= numValues;

        do
        {
            // An fpu vector is four floats in memory: copy them into the constant one by one.
            m_dest->mV.x = values->x;
            m_dest->mV.y = values->y;
            m_dest->mV.z = values->z;
            m_dest->mV.w = values->w;
            ++values;
            ++m_dest;
        }
        while (--numValues != 0);
    }

    void Write(const rw::math::fpu::Matrix44Template<float> &);

    void Write(const rw::math::fpu::Vector4Template<float> &);

    /**
    \brief Write vpu vectors into the next shader constants.
    \param values     The vectors to write.
    \param numValues  How many there are: at least 1, at most the number of constants left.
    */
    // 0x82EE3C78
    void Write(const rw::math::vpu::Vector4 *values, unsigned int numValues)
    {
#line 916
        rwASSERT(m_dest);
        rwASSERT(numValues > 0);

        rwASSERT(m_numConstantsToWrite >= static_cast<int32_t>(numValues));
        m_numConstantsToWrite -= numValues;

        do
        {
            *m_dest++ = *values++;
        }
        while (--numValues != 0);
    }

    void Write(const rw::math::vpu::Matrix44AffinePacked &);

    void Write(const rw::math::vpu::Matrix44Affine &);

    void Write(const rw::math::vpu::Matrix44 &);

    void Write(const rw::math::vpu::Vector4 &);

    void Increment(unsigned int);
};

/// Float4 shader constant writer variant that keeps a cached and a write-combined (WC) destination
/// pointer; no code of it is left in the binary.
class FloatShaderStateIterator4
{
public:
    rw::math::vpu::Vector4 *m_destCached;
    rw::math::vpu::Vector4 *m_destWC;
    int m_numConstantsToWrite;

    void Write(__vector4);

    void Write(const rw::math::vpu::Vector4 *, unsigned int);

    void Write(const rw::math::vpu::Matrix44AffinePacked &);

    void Write(const rw::math::vpu::Matrix44 &);

    void Write(const rw::math::vpu::Vector4 &);
};

/// Four ints: one integer shader constant.
struct VectorI4
{
    int elements[4];
};

/// Writes integer shader constants (VectorI4) into the D3D device's constant shadow, as
/// FloatShaderStateIterator does for float constants.
class IntShaderStateIterator
{
public:
    int *m_dest;
    ProgramVariableHandle m_handle;
    int m_numConstantsToWrite;

    void Write(const VectorI4 *, unsigned int);

    void Write(const VectorI4 &);
};

/// A memory range (mLow to mHigh) with a current position, read through or written to.
class IteratorRead
{
    const void *mCurrent;
    const void *mHigh;
    const void *mLow;

public:
    void GetReadAddresses(const void *&, const void *&) const;

    void GetWriteAddresses(void *&, void *&) const;

    bool IsEmpty() const;

    void SetReadAddresses(const void *, const void *);

    void SetWriteAddresses(void *, void *);

    void AddOffset(int);
};

/// A named shader constant: its name, first register, data type and number of registers.
class ProgramConstantHandle
{
public:
    const char *m_name;
    unsigned char m_index;
    unsigned char m_dataType;
    unsigned char m_numConstants;
};

/// Arena object type IDs of the RenderEngine (rwg) objects; their fixup callbacks are registered
/// under these.
enum RwgObjectType
{
    RWGOBJECTTYPE_NA = 131296,
    RWGOBJECTTYPE_VIEWPORTPARAMETERS = 131297,
    RWGOBJECTTYPE_SCISSORRECTPARAMETERS = 131298,
    RWGOBJECTTYPE_CLEARCOLORPARAMETERS = 131299,
    RWGOBJECTTYPE_CLEARDEPTHSTENCILPARAMETERS = 131300,
    RWGOBJECTTYPE_DRAWINDEXEDPARAMETERS = 131301,
    RWGOBJECTTYPE_DRAWPARAMETERS = 131302,
    RWGOBJECTTYPE_PIXELBUFFER = 131303,
    RWGOBJECTTYPE_TEXTURE = 131304,
    RWGOBJECTTYPE_VERTEXDESCRIPTOR = 131305,
    RWGOBJECTTYPE_VERTEXBUFFER = 131306,
    RWGOBJECTTYPE_INDEXBUFFER = 131307,
    RWGOBJECTTYPE_PROGRAMBUFFER = 131308,
    RWGOBJECTTYPE_STATEBUFFER = 131309,
    RWGOBJECTTYPE_PROGRAMSTATEBUFFER = 131310,
    RWGOBJECTTYPE_PROGRAMSTATES = 131311,
    RWGOBJECTTYPE_SAMPLERSTATE = 131313,
    RWGOBJECTTYPE_RENDERTARGETSTATE = 131315,
    RWGOBJECTTYPE_BLENDSTATE = 131316,
    RWGOBJECTTYPE_DEPTHSTENCILSTATE = 131317,
    RWGOBJECTTYPE_RASTERIZERSTATE = 131318,
    RWGOBJECTTYPE_VERTEXPROGRAMSTATE = 131319,
    RWGOBJECTTYPE_PROGRAMSTATEHANDLE = 131320,
    RWGOBJECTTYPE_DRAWINSTANCEDPARAMETERS = 131321,
    RWGOBJECTTYPE_DRAWINDEXEDINSTANCEDPARAMETERS = 131322,
    RWGOBJECTTYPE_MESHHELPER = 131201,
    RWGOBJECTTYPE_FORCEENUMSIZEINT = 2147483647,
};

/// Parameters of a scissor rectangle (Device::SetScissorRect): a D3D RECT.
struct ScissorRectParameters
{
    tagRECT m_rect;

    /**
    \brief Construct a scissor rectangle covering the whole of a pixel buffer.
    \param pixelBuffer  The render target the rectangle covers.
    */
    // 0x83409328
    ScissorRectParameters(const PixelBuffer &pixelBuffer)
    {
        m_rect.left = 0;
        m_rect.top = 0;
        m_rect.right = pixelBuffer.GetWidth();
        m_rect.bottom = pixelBuffer.GetHeight();
    }

    // 0x82EE3BF8
    ScissorRectParameters()
    {
        m_rect.left = 0;
        m_rect.top = 0;
        m_rect.right = 0;
        m_rect.bottom = 0;
    }

    // 0x82EE3C18
    void SetRectangle(unsigned int x, unsigned int y, unsigned int w, unsigned int h)
    {
        m_rect.left = x;
        m_rect.top = y;
        m_rect.right = x + w;
        m_rect.bottom = y + h;
    }

    void GetRectangle(unsigned int &, unsigned int &, unsigned int &, unsigned int &) const;

    // 0x833F9D20
    void EndianSwap()
    {
    }
};

/// Parameters of a viewport (Device::SetViewport): a D3D float viewport (rectangle and depth range).
struct ViewportParameters
{
    _D3DVIEWPORTF9 m_d3dViewport;

    /**
    \brief Construct a viewport covering the whole of a pixel buffer.
    \param pixelBuffer  The render target the viewport covers.
    \param minDepth     Depth the near plane maps to.
    \param maxDepth     Depth the far plane maps to.
    */
    // 0x834092B8
    ViewportParameters(const PixelBuffer &pixelBuffer, float minDepth, float maxDepth)
    {
        m_d3dViewport.X = 0.0f;
        m_d3dViewport.Y = 0.0f;
        m_d3dViewport.Width = static_cast<float>(pixelBuffer.GetWidth());
        m_d3dViewport.Height = static_cast<float>(pixelBuffer.GetHeight());
        m_d3dViewport.MinZ = minDepth;
        m_d3dViewport.MaxZ = maxDepth;
        m_d3dViewport.Flags = 0;
    }

    // 0x82EE3B20
    ViewportParameters()
    {
        m_d3dViewport.X = 0.0f;
        m_d3dViewport.Y = 0.0f;
        m_d3dViewport.Width = 0.0f;
        m_d3dViewport.Height = 0.0f;
        m_d3dViewport.MinZ = 0.0f;
        m_d3dViewport.MaxZ = 1.0f;
        m_d3dViewport.Flags = 0;
    }

    /**
    \brief Set the viewport rectangle.
    \param x  Left edge, in pixels.
    \param y  Top edge, in pixels.
    \param w  Width, in pixels.
    \param h  Height, in pixels.
    */
    // 0x82EE3B68
    void SetRectangle(unsigned int x, unsigned int y, unsigned int w, unsigned int h)
    {
        m_d3dViewport.X = static_cast<float>(x);
        m_d3dViewport.Y = static_cast<float>(y);
        m_d3dViewport.Width = static_cast<float>(w);
        m_d3dViewport.Height = static_cast<float>(h);
    }

    // 0x82EE3BE8
    void SetZRange(float minDepth, float maxDepth)
    {
        m_d3dViewport.MinZ = minDepth;
        m_d3dViewport.MaxZ = maxDepth;
    }

    void GetRectangle(unsigned int &, unsigned int &, unsigned int &, unsigned int &) const;

    void GetZRange(float &, float &) const;

    // 0x833F9D18
    void EndianSwap()
    {
    }

    void SetRectangleF(float, float, float, float);

    void GetRectangleF(float &, float &, float &, float &) const;
};

/// The RenderEngine device: a static wrapper around the Xbox 360 D3D device (start/stop, frame
/// begin/end, fences and time stamps, resource and state binding, draws, shader constants).
/// It is never instantiated.
class Device
{
public:
    /// Life cycle state of the device.
    enum State
    {
        STATE_NA = -1,
        STATE_COLD = 0,
        STATE_INITIALIZE = 1,
        STATE_START = 2,
        STATE_FORCEENUMSIZEINT = 2147483647,
    };

    /// Device creation parameters: back, front and depth/stencil buffer sizes and formats, D3D
    /// presentation settings, ring buffer sizes and the video scaler setup.
    class Parameters
    {
    public:
        /// Output display mode the parameters are initialized for.
        enum DisplayType
        {
            DISPLAYTYPE_NTSC = 0,
            DISPLAYTYPE_PAL_50 = 1,
            DISPLAYTYPE_PAL_60 = 2,
            DISPLAYTYPE_HDTV_480P = 3,
            DISPLAYTYPE_HDTV_720P = 4,
            DISPLAYTYPE_HDTV_1080i = 5,
            DISPLAYTYPE_DEFAULT = 6,
        };

        unsigned int backBufferWidth;
        unsigned int backBufferHeight;
        PixelFormat backBufferFormat;
        unsigned int frontBufferWidth;
        unsigned int frontBufferHeight;
        PixelFormat frontBufferFormat;
        unsigned int behaviorFlags;
        _D3DMULTISAMPLE_TYPE multiSampleType;
        _D3DSWAPEFFECT swapEffect;
        PixelFormat depthStencilFormat;
        bool depthStencilAutoCreate;
        unsigned int flags;
        unsigned int refreshRateInHz;
        unsigned int presentationInterval;
        unsigned int colorSpace;
        unsigned int primarySize;
        unsigned int secondarySize;
        unsigned int segmentCount;
        _D3DVIDEO_SCALER_PARAMETERS scaler;

    protected:
        void Initialize(Device::Parameters::DisplayType displayType);

    public:
        // 0x82EE3E00
        Parameters(Device::Parameters::DisplayType displayType)
        {
            Initialize(displayType);
        }

        bool Validate() const;

        void SetBackBufferWidth(unsigned int width)
        {
            backBufferWidth = width;
        }

        void SetBackBufferHeight(unsigned int height)
        {
            backBufferHeight = height;
        }

        void SetBackBufferFormat(PixelFormat);

        void SetFrontBufferWidth(unsigned int width)
        {
            frontBufferWidth = width;
        }

        void SetFrontBufferHeight(unsigned int height)
        {
            frontBufferHeight = height;
        }

        void SetFrontBufferFormat(PixelFormat);

        void SetDepthStencilBufferFormat(PixelFormat format)
        {
            depthStencilFormat = format;
        }

        void SetAutoDepthStencilEnable(bool);

        void SetNumFramesToBuffer(unsigned int);

        /**
        \brief Set how many vertical syncs a present waits for.
        \param vsyncs  0 (present immediately, no wait) to 4.
        */
        // 0x82EE3F88
        void SetNumVSyncToWait(unsigned int vsyncs)
        {
            switch (vsyncs)
            {
            case 0:
                presentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
                break;
            case 1:
                presentationInterval = D3DPRESENT_INTERVAL_ONE;
                break;
            case 2:
                presentationInterval = D3DPRESENT_INTERVAL_TWO;
                break;
            case 3:
                presentationInterval = D3DPRESENT_INTERVAL_THREE;
                break;
            case 4:
                presentationInterval = D3DPRESENT_INTERVAL_FOUR;
                break;
            default:
#line 2090
                rwASSERTM(0, ("Invalid number of vsyncs"));
                break;
            }
        }

        unsigned int GetBackBufferWidth() const;

        unsigned int GetBackBufferHeight() const;

        PixelFormat GetBackBufferFormat() const;

        unsigned int GetFrontBufferWidth() const
        {
            return frontBufferWidth;
        }

        unsigned int GetFrontBufferHeight() const
        {
            return frontBufferHeight;
        }

        PixelFormat GetFrontBufferFormat() const;

        PixelFormat GetDepthStencilBufferFormat() const;

        bool GetAutoDepthStencilEnable() const;

        unsigned int GetNumFramesToBuffer() const;

        unsigned int GetNumVSyncToWait() const;

        void SetFlags(unsigned int);

        unsigned int GetFlags() const;

        void FixD3DDefaults();
    };

    /// The front buffer as LockFrontBuffer returns it: pixels, format, pitch and size.
    struct LockedFrontBuffer
    {
        const void *pixelData;
        PixelFormat format;
        unsigned int pitch;
        unsigned short width;
        unsigned short height;
    };

    /// A GPU time stamp: SetTimeStamp has the GPU call TimeStampCallBack, which fills mValue, once it
    /// reaches that point of the command buffer.
    class TimeStamp
    {
        friend class Device;

    protected:
        _LARGE_INTEGER mValue;

    public:
        TimeStamp();
    };

    /// Immediate mode drawing: the CPU writes vertices straight into the D3D command buffer
    /// (D3DDevice_BeginVertices), batch by batch, between Device::BeginDirectDraw and EndDirectDraw.
    class DirectDraw
    {
    public:
        /// Parameters of a direct draw: the primitive type.
        class Parameters
        {
        protected:
            PrimitiveType m_primType;

        public:
            // 0x82EE3E40
            Parameters()
              : m_primType(PRIMITIVETYPE_NA)
            {
            }

            // 0x82EE3E50
            void SetPrimitiveType(PrimitiveType primType)
            {
#line 1528
                rwASSERT(primType != PRIMITIVETYPE_NA);
                m_primType = primType;
            }

            // 0x82EE3EF8
            PrimitiveType GetPrimitiveType() const
            {
                return m_primType;
            }
        };

        /// Writes the batches of a direct draw: BeginBatch reserves command buffer room for a batch
        /// and points a vertex iterator at it, EndBatch hands the batch to the GPU.
        class BatchIterator
        {
        protected:
            _D3DPRIMITIVETYPE m_primType;
            D3DDevice *m_device;

        public:
            // 0x82EE3F08
            BatchIterator()
              : m_primType(static_cast<_D3DPRIMITIVETYPE>(PRIMITIVETYPE_NA))
            {
            }

            /**
            \brief Start a batch: reserve command buffer room for its vertices.
            \param numVertices     Number of vertices in the batch.
            \param vertexIterator  Iterator to write the vertices with; pointed at the reserved room.
            \return                true.
            */
            // 0x82EFFE40: VertexIterator<VertexTypeFloat4>
            // 0x82EFFFF8: VertexIterator2<VertexTypeFloat4, VertexTypeFloat4>
            // 0x82F001B0: VertexIterator3<VertexTypeFloat4, VertexTypeFloat4, VertexTypeFloat4>
            // 0x82F00378: VertexIterator2<VertexTypeFloat4, VertexTypeFloat2>
            // 0x82F00540: VertexIterator3<VertexTypeFloat4, VertexTypeFloat4, VertexTypeFloat2>
            // 0x82F00708: VertexIterator4<VertexTypeFloat4, VertexTypeFloat4, VertexTypeFloat4, VertexTypeFloat2>
            // 0x82F012E0: VertexIterator2<VertexTypeFloat3, VertexTypeFloat2>
            // 0x82F027D0: VertexIterator5<VertexTypeFloat1, VertexTypeFloat1, VertexTypeFloat1, VertexTypeFloat1, VertexTypeFloat1>
            template <typename VertexIteratorType>
            bool BeginBatch(unsigned int numVertices, VertexIteratorType &vertexIterator)
            {
                enum { kLargeBatchSize = 0x80000 };     // 512KB of vertex data

#line 1557
                rwASSERT(DirectDraw::m_calledBegin == true);
                rwASSERT(DirectDraw::m_calledBeginBatch == false);
                DirectDraw::m_calledBeginBatch = true;

                const unsigned int stride = VertexIteratorType::GetStride();

                // A large batch gets a fence inserted in front of it.
                if (stride * numVertices > kLargeBatchSize)
                {
                    m_device->InsertFence();
                }

                // PC: the vertices go to the frame vertex ring; EndBatch draws them (quads are remapped).
                void *directDrawBuffer = m_device->BeginVertices(m_primType, numVertices, stride);
#line 1574
                rwASSERTM(directDrawBuffer, ("D3DDevice_BeginVertices failed, possible cause is too low secondary buffer size in Device::Paramaters"));

                vertexIterator.SetBuffer(directDrawBuffer);
                return true;
            }

            /**
            \brief End a batch: hand the vertices written since BeginBatch to the GPU.
            \param vertexIterator  The iterator the batch was written with.
            */
            // 0x82EEDB70: VertexIterator<VertexTypeFloat4>
            // 0x82EEDC78: VertexIterator2<VertexTypeFloat4, VertexTypeFloat4>
            // 0x82EEDE48: VertexIterator3<VertexTypeFloat4, VertexTypeFloat4, VertexTypeFloat4>
            // 0x82EEDFF0: VertexIterator2<VertexTypeFloat4, VertexTypeFloat2>
            // 0x82EEE0F8: VertexIterator3<VertexTypeFloat4, VertexTypeFloat4, VertexTypeFloat2>
            // 0x82EEE300: VertexIterator4<VertexTypeFloat4, VertexTypeFloat4, VertexTypeFloat4, VertexTypeFloat2>
            // 0x82EEEE70: VertexIterator2<VertexTypeFloat3, VertexTypeFloat2>
            // 0x82EF0CA0: VertexIterator5<VertexTypeFloat1, VertexTypeFloat1, VertexTypeFloat1, VertexTypeFloat1, VertexTypeFloat1>
            template <typename VertexIteratorType>
            void EndBatch(VertexIteratorType &vertexIterator)
            {
#line 1595
                rwASSERT(DirectDraw::m_calledBegin == true);
                rwASSERT(DirectDraw::m_calledBeginBatch == true);
                DirectDraw::m_calledBeginBatch = false;

                m_device->EndVertices();
            }

            // 0x82EE3F18
            void SetPrimitiveType(PrimitiveType primType)
            {
                m_primType = static_cast<_D3DPRIMITIVETYPE>(primType);
            }

            PrimitiveType GetPrimitiveType() const;

            // 0x82EE3F28
            void SetDevice(D3DDevice *device)
            {
                m_device = device;
            }

            D3DDevice *GetDevice() const;
        };

        static bool m_calledBegin;
        static bool m_calledBeginBatch;
    };

    /**
    \brief Start a direct draw: set up a batch iterator for the device and the primitive type.
    \param params         The parameters of the draw.
    \param batchIterator  The iterator to write the batches with.
    \return               true.
    */
    // 0x82EEED50: DirectDraw::BatchIterator
    template <typename BatchIteratorType>
    static bool BeginDirectDraw(const DirectDraw::Parameters &params, BatchIteratorType &batchIterator)
    {
#line 1653
        rwASSERT(DirectDraw::m_calledBegin == false);
        rwASSERT(DirectDraw::m_calledBeginBatch == false);
        DirectDraw::m_calledBegin = true;

        batchIterator.SetPrimitiveType(params.GetPrimitiveType());
        batchIterator.SetDevice(GetD3DDevice());
        return true;
    }

    /**
    \brief End a direct draw (after its last batch).
    \param batchIterator  The iterator the batches were written with.
    */
    // 0x82EEEF78: DirectDraw::BatchIterator
    template <typename BatchIteratorType>
    static void EndDirectDraw(BatchIteratorType &batchIterator)
    {
#line 1675
        rwASSERT(DirectDraw::m_calledBegin == true);
        rwASSERT(DirectDraw::m_calledBeginBatch == false);
        DirectDraw::m_calledBegin = false;
    }

    // Initialized here (the inline functions use the values as immediates); the binary also has their
    // out-of-line copies at 0x8201AE40..0x8201AE58.
    static const unsigned int MaxNumVertexBuffers = 16;
    static const unsigned int MaxNumIndexBuffers = 1;
    static const unsigned int MaxFramesToBuffer = 2;
    static const unsigned int MaxNumSamplerStates = 26;
    static const unsigned int MaxNumTextures = 26;
    static const unsigned int NumConditionalRenderIDs = 64;
    static const unsigned int MaxNumPendingFences = 0x7FFFFFF;
protected:
    static const unsigned int MaxFrontBuffers = 2;
    static const unsigned int SurfacePadding = 4;
    static const unsigned int TexturePadding = 4;
    static Device::State m_state;
    static D3DDevice *m_device;
    static PixelBuffer *m_renderSurface;
    static PixelBuffer *m_depthStencilSurface;
    static Texture *m_frontBuffer;
    static const RenderTargetState *m_defaultRenderTargetState;
    static unsigned int m_tiling;
    static unsigned int m_numTiles;
    static _D3DRECT m_tileRects[8];
    static unsigned int m_frameIndex;
    static unsigned int m_previousFramesFences[2];
    static __int64 m_timeSinceStart;
    static unsigned int m_currentFrontBuffer;
    static unsigned int m_numFrontBuffers;
    static rw::uint128_t m_backBufferObj[4];          // PC: the back buffer PixelBuffer object (52 bytes)
    static rw::uint128_t m_depthStencilBufferObj[4];  // PC: the depth/stencil PixelBuffer object
    static rw::uint128_t m_frontBuffersObj[2][4];     // PC: unused (the swap chain owns the front buffers)
    static Device::Parameters m_parameters;
    static const unsigned int MaxNumBoolConstants = 256;
    static const unsigned int MaxNumIntConstants = 32;
    static unsigned int m_temporaryConstantTable[];
    static const VertexProgramState *m_currentVertexProgramState;
    static bool m_blendStateDisabled;
    static bool m_rasterizerStateDisabled;
    static bool m_depthStencilStateDisabled;
    static bool m_vertexProgramStateDisabled;

public:
    // 0x83409358
    static Device::State GetState()
    {
        return m_state;
    }

    static bool Initialize();

    static void Release();

    static bool Start(const Device::Parameters &parameters);

    static bool Reset(const Device::Parameters &parameters);

    static void Stop();

    static void GetParameters(Device::Parameters &);

    /**
    \brief The back buffer the device renders to (the device must be started).
    \return The back buffer.
    */
    // 0x82EE4A78
    static PixelBuffer *GetBackBuffer()
    {
#line 2543
        rwASSERT(m_state == STATE_START);
        return m_renderSurface;
    }

    /**
    \brief The depth/stencil buffer that goes with the back buffer (the device must be started).
    \return The depth/stencil buffer.
    */
    // 0x82EE4B10
    static PixelBuffer *GetDepthStencilBuffer()
    {
#line 2551
        rwASSERT(m_state == STATE_START);
        return m_depthStencilSurface;
    }

    /**
    \brief The render target state that renders to the back and depth/stencil buffers (the device must
    be started).
    \return The default render target state.
    */
    // 0x82EE4BA8
    static const RenderTargetState *GetDefaultRenderTargetState()
    {
#line 2559
        rwASSERT(m_state == STATE_START);
        return m_defaultRenderTargetState;
    }

    // 0x82EE40F0
    static bool FrameBegin()
    {
        return true;
    }

    // 0x82EE4100
    static void FrameEnd()
    {
        ++m_frameIndex;
    }

    static void ShowPixelBuffer(PixelBuffer *pixelBuffer);

    static bool LockFrontBuffer(Device::LockedFrontBuffer &locked);

    static void UnlockFrontBuffer(Device::LockedFrontBuffer &locked);

    static void Flush();

    /**
    \brief Wait until the GPU has finished all the work it was given.
    */
    // 0x82EE4120
    static void BlockUntilIdle()
    {
#line 2185
        rwASSERT(m_device);
        m_device->BlockUntilIdle();
    }

    /**
    \brief Insert a fence into the command buffer, to wait for with BlockUntilFence.
    \return The fence.
    */
    // 0x82EE41C0
    static unsigned int InsertFence()
    {
#line 2198
        rwASSERT(m_device);
        return m_device->InsertFence();
    }

    static bool IsFencePending(unsigned int);

    /**
    \brief Wait until the GPU has passed a fence.
    \param fenceHandle  The fence, from InsertFence.
    */
    // 0x82EE4260
    static void BlockUntilFence(unsigned int fenceHandle)
    {
#line 2222
        rwASSERT(m_device);
        m_device->BlockOnFence(fenceHandle);
    }

    static unsigned int GetMaxNumPendingFences();

    static unsigned int GetCurrentFrameIndex();

    static bool IsFrameFinished(unsigned int frameIndex);

    // 0x833F9D30
    static void CreateTimeStamp(Device::TimeStamp &timeStamp)
    {
        timeStamp.mValue.QuadPart = 0;
    }

    // 0x833F9D40
    static void DestroyTimeStamp(Device::TimeStamp &timeStamp)
    {
    }

    /**
    \brief Have the GPU record the time when it reaches this point of the command buffer.
    \param timeStamp  The time stamp to fill (by TimeStampCallBack).
    */
    // 0x834000B8
    static void SetTimeStamp(Device::TimeStamp &timeStamp)
    {
        // Predicated on every tile, so that the callback is not skipped while tiling.
        m_device->SetPredication(D3DPRED_ALL_Z | D3DPRED_ALL_RENDER);
        m_device->InsertCallback(D3DCALLBACK_IDLE, TimeStampCallBack, reinterpret_cast<DWORD>(&timeStamp));
        m_device->SetPredication(0);
    }

    // 0x833F9D48
    static unsigned __int64 ReadTimeStamp(Device::TimeStamp &timeStamp)
    {
        return timeStamp.mValue.QuadPart;
    }

    /**
    \brief Frequency of the time stamps.
    \return Ticks per second (the 49.875MHz time base).
    */
    // 0x833F9D50
    static unsigned __int64 GetTimeStampFrequency()
    {
        return 49875000;
    }

    static void TimeStampCallBack(unsigned long lpPerformanceCount);

    // 0x833F9D28
    static unsigned int GetNumAvailableSamplers()
    {
        return MaxNumSamplerStates;
    }

    /**
    \brief Bind a texture to the sampler a shader variable handle names.
    \param texture      The texture.
    \param stateHandle  Handle of a sampler variable; its constant index is the sampler.
    */
    // 0x833F9D60
    static void SetResource(Texture *texture, const ProgramVariableHandle &stateHandle)
    {
#line 2433
        rwASSERT(stateHandle.GetDataType() == ProgramVariableHandle::DATATYPE_SAMPLER);
        SetResource(texture, stateHandle.GetConstantIndex());
    }

    /**
    \brief Bind a texture to a sampler.
    \param texture  The texture.
    \param id       The sampler (below MaxNumTextures).
    */
    // 0x82EE4568
    static void SetResource(Texture *texture, unsigned int id)
    {
#line 2417
        rwASSERT(texture != 0);
        rwASSERT(id < MaxNumTextures);
        PCSetTexture(texture, id);
    }

    /**
    \brief Bind a vertex buffer to a vertex stream.
    \param vertexBuffer  The vertex buffer.
    \param id            The stream (below MaxNumVertexBuffers).
    \param offset        Offset of the first vertex in the buffer, in bytes.
    */
    // 0x82EE4430
    static void SetResource(VertexBuffer *vertexBuffer, unsigned int id, unsigned int offset)
    {
#line 2401
        rwASSERT(vertexBuffer != 0);
        rwASSERT(id < MaxNumVertexBuffers);
        // Stride 0: the vertex declaration gives the strides on Xbox 360.
        PCSetStreamSource(vertexBuffer, id, offset);
    }

    /**
    \brief Bind the index buffer.
    \param indexBuffer  The index buffer.
    \param id           The index buffer slot (there is only slot 0).
    */
    // 0x82EE4338
    static void SetResource(IndexBuffer *indexBuffer, unsigned int id)
    {
#line 2383
        rwASSERT(indexBuffer != 0);
        rwASSERT(id == 0);
        PCSetIndices(indexBuffer);
    }

    static void SetState(const ProgramVariableState *programVariables);

    /**
    \brief Bind a vertex program state (the vertex shader bound to its vertex declaration).
    \param vertexProgramState  The vertex program state.
    */
    // 0x82EE4680
    static void SetState(const VertexProgramState *vertexProgramState)
    {
#line 2458
        rwASSERT(vertexProgramState != 0);
        PCSetVertexProgramState(vertexProgramState);
        m_currentVertexProgramState = vertexProgramState;
    }

    static void SetState(const RasterizerState *rasterizerState);

    static void SetState(const DepthStencilState *depthStencilState, unsigned int stencilRef);

    static void SetState(const DepthStencilState *depthStencilState);

    static void SetState(const BlendState *blendState);

    static void SetState(const RenderTargetState *renderTargetState);

    /**
    \brief Set the sampler state of the sampler a shader variable handle names.
    \param samplerState  The sampler state.
    \param stateHandle   Handle of a sampler variable; its constant index is the sampler.
    */
    // 0x83400120
    static void SetState(const SamplerState *samplerState, const ProgramVariableHandle &stateHandle)
    {
#line 2444
        rwASSERT(stateHandle.GetDataType() == ProgramVariableHandle::DATATYPE_SAMPLER);
        SetState(samplerState, stateHandle.GetConstantIndex());
    }

    static void SetState(const SamplerState *samplerState, unsigned int id);

    /**
    \brief Bind a pixel shader.
    \param pixelProgram  A program buffer of type TYPE_PIXEL, or NULL to unbind the pixel shader.
    */
    // 0x82EE4740
    static void SetPixelProgram(const ProgramBuffer *pixelProgram)
    {
        PCSetPixelProgram(pixelProgram);
    }

    static void DisableSamplerState(unsigned int samplerId);

    static void DisableRenderTargetState();

    static void DisableBlendState();

    static void DisableDepthStencilState();

    static void DisableRasterizerState();

    static void DisableVertexProgramState();

    /**
    \brief Set the viewport.
    \param viewportParameters  The viewport.
    \param id                  The render target (one viewport serves all of them here).
    */
    // 0x82EE4308
    static void SetViewport(const ViewportParameters &viewportParameters, RenderTargetState::TargetID id)
    {
        PCSetViewport(viewportParameters.m_d3dViewport);
    }

    /**
    \brief Set the scissor rectangle.
    \param scissorRectParameters  The scissor rectangle.
    \param id                     The render target (one rectangle serves all of them here).
    */
    // 0x82EE4320
    static void SetScissorRect(const ScissorRectParameters &scissorRectParameters, RenderTargetState::TargetID id)
    {
        PCSetScissorRect(scissorRectParameters.m_rect);
    }

    static bool BeginConditionalRenderQuery(unsigned int);

    static bool Xbox2BeginConditionalRenderQueryCullGeometry(unsigned int);

    static void EndConditionalRenderQuery();

    static void Xbox2SuspendConditionalRenderQuery();

    static void Draw(const DrawIndexedInstancedParameters &drawIndexedInstancedParameters);

    static void Draw(const DrawInstancedParameters &drawInstancedParameters);

    /**
    \brief Draw indexed primitives (from the bound vertex streams and index buffer).
    \param drawIndexedParameters  Primitive type, base vertex index, first index and index count.
    */
    // 0x82EE4900
    static void Draw(const DrawIndexedParameters &drawIndexedParameters)
    {
        // The blend, depth/stencil and rasterizer states must be set (not disabled) to draw.
#line 2521
        rwASSERT(m_blendStateDisabled == false);
        rwASSERT(m_depthStencilStateDisabled == false);
        rwASSERT(m_rasterizerStateDisabled == false);
        PCDrawIndexed(drawIndexedParameters.primType, drawIndexedParameters.baseVertexIndex,
                      drawIndexedParameters.startIndex, drawIndexedParameters.indexCount);
    }

    /**
    \brief Draw primitives (from the bound vertex streams).
    \param drawParameters  Primitive type, first vertex and vertex count.
    */
    // 0x82EE4790
    static void Draw(const DrawParameters &drawParameters)
    {
        // The blend, depth/stencil and rasterizer states must be set (not disabled) to draw.
#line 2497
        rwASSERT(m_blendStateDisabled == false);
        rwASSERT(m_depthStencilStateDisabled == false);
        rwASSERT(m_rasterizerStateDisabled == false);
        PCDraw(drawParameters.primType, drawParameters.startVertex, drawParameters.vertexCount);
    }

    static void BeginConditionalRendering(unsigned int);

    static void EndConditionalRendering();

    static void Clear(const ClearColorParameters &clearColorParameters, const ClearDepthStencilParameters &clearDepthStencilParameters, RenderTargetState::TargetID id);

    static void Clear(const ClearDepthStencilParameters &clearParameters);

    static void Clear(const ClearColorParameters &clearParameters, RenderTargetState::TargetID id);

    static void Dispatch(const StateBuffer *stateBuffer);

    /**
    \brief Start writing the float constants a shader variable handle names: point the iterator at
    them in the device's constant shadow and mark them pending (sent at the next draw).
    \param stateHandle          Handle of a float variable of a vertex or pixel program.
    \param shaderStateIterator  The iterator to write the constants with.
    */
    // 0x82EE4C40
    static void BeginShaderStates(const ProgramVariableHandle &stateHandle, FloatShaderStateIterator &shaderStateIterator)
    {
        // There are 256 float constants per shader type.
#line 2617
        rwASSERT(stateHandle.GetConstantIndex() < 256);
        rwASSERT((stateHandle.GetConstantIndex() + stateHandle.GetNumConstants()) <= 256);

        rwASSERT(stateHandle.m_numConstants != 0);
#line 2625
        rwASSERTM(stateHandle.GetDataType() == ProgramVariableHandle::DATATYPE_FLOAT, ("FloatShaderStateIterator only works on float data types"));

        // PC: m_dest points straight into the device's register shadow of the stage (the float cbuffer
        // is the register file, design 5.3); EndShaderStates marks the range dirty.
#line 2637
        rwASSERT(stateHandle.GetProgramType() == ProgramBuffer::TYPE_VERTEX || ProgramBuffer::TYPE_PIXEL == stateHandle.GetProgramType());
        shaderStateIterator.m_dest = reinterpret_cast<rw::math::vpu::Vector4 *>(
            PCBeginFloatConstants(stateHandle.GetProgramType(), stateHandle.GetConstantIndex(), stateHandle.GetNumConstants()));

        shaderStateIterator.m_handle = stateHandle;
        shaderStateIterator.m_numConstantsToWrite = stateHandle.GetNumConstants();
    }

    static void EndShaderStates(IntShaderStateIterator &);

    static void EndShaderStates(BoolShaderStateIterator &);

    /**
    \brief Finish writing the float constants started with BeginShaderStates.
    \param shaderStateIterator  The iterator the constants were written with.
    */
    // 0x82EE4F98
    static void EndShaderStates(FloatShaderStateIterator &shaderStateIterator)
    {
#line 2739
        rwASSERT(shaderStateIterator.m_dest);

        rwASSERT(shaderStateIterator.m_handle.GetProgramType() == ProgramBuffer::TYPE_VERTEX || shaderStateIterator.m_handle.GetProgramType() == ProgramBuffer::TYPE_PIXEL);

        rwASSERT(shaderStateIterator.m_handle.GetDataType() == ProgramVariableHandle::DATATYPE_FLOAT);
        PCEndFloatConstants(shaderStateIterator.m_handle.GetProgramType(), shaderStateIterator.m_handle.GetConstantIndex(),
                            shaderStateIterator.m_handle.GetNumConstants());
    }

    /**
    \brief The D3D device (the device must be started).
    \return The D3D device.
    */
    // 0x82BE9B08
    static D3DDevice *GetD3DDevice()
    {
#line 2575
        rwASSERT(m_state == STATE_START);
        return m_device;
    }

    static void UnSetResource(VertexProgramState *vertexProgramState);

    static void UnSetResource(ProgramBuffer *programBuffer);

    static void UnSetResource(IndexBuffer *indexBuffer);

    static void UnSetResource(VertexBuffer *vertexBuffer);

    static void UnSetResource(VertexDescriptor *vertexDescriptor);

    static void UnSetResource(Texture *texture);

    static void UnSetResource(PixelBuffer *pixelBuffer);

    // 0x833F9DF0
    static bool Xbox2IsTiling()
    {
        return m_tiling != 0;
    }

    static Texture *Xbox2GetFrontBuffer();

    static void Xbox2SetPresentationInterval(unsigned int);

    static void Xbox2SetPresentationImmediateThreshold(unsigned int);

    static void Xbox2SetVideoScalarParameters(const _D3DVIDEO_SCALER_PARAMETERS &);

protected:
    // PC: the out-of-line halves of the inline binding and draw calls above (target/pc/rwgdevice.cpp).
    static void PCSetTexture(Texture *texture, unsigned int id);
    static void PCSetStreamSource(VertexBuffer *vertexBuffer, unsigned int id, unsigned int offset);
    static void PCSetIndices(IndexBuffer *indexBuffer);
    static void PCSetVertexProgramState(const VertexProgramState *vertexProgramState);
    static void PCSetPixelProgram(const ProgramBuffer *pixelProgram);
    static void PCSetViewport(const _D3DVIEWPORTF9 &viewport);
    static void PCSetScissorRect(const tagRECT &rect);
    static void PCDraw(_D3DPRIMITIVETYPE primType, unsigned int startVertex, unsigned int vertexCount);
    static void PCDrawIndexed(_D3DPRIMITIVETYPE primType, int baseVertexIndex, unsigned int startIndex, unsigned int indexCount);
    static float *PCBeginFloatConstants(ProgramBuffer::Type programType, unsigned int firstRegister, unsigned int count);
    static void PCEndFloatConstants(ProgramBuffer::Type programType, unsigned int firstRegister, unsigned int count);

    friend class pc::D3DDeviceShim;


    static void InitializeGlobalBuffers();

    static void ReleaseGlobalBuffers();

    static bool UsingGlobalRasters();

    static void EnsureDefaultRenderTarget();

    Device();

    ~Device();
};

/// A Device that remembers (shadows) the states and resources bound through it in a StateBlockShadow;
/// of its code only StateBlockShadow::Reset is left in the binary.
class ShadowDevice : public Device
{
    typedef Device ParentDevice;
public:
    /// The states, programs and resources currently bound, one entry per binding point.
    struct StateBlockShadow
    {
        const BlendState *m_blendState;
        const SamplerState *m_samplerStates[26];
        const DepthStencilState *m_depthStencilState;
        const RasterizerState *m_rasterizerState;
        const RenderTargetState *m_renderTargetState;
        const VertexProgramState *m_vertexProgramState;
        const ProgramBuffer *m_pixelProgram;
        const IndexBuffer *m_indexBuffers[1];
        const VertexBuffer *m_vertexBuffers[16];
        unsigned int m_vertexBufferOffsets[16];
        const Texture *m_textures[26];

        void Reset();
    };

private:
    static ShadowDevice::StateBlockShadow m_shadow;

public:
    static void ResetShadowing();

    static bool Start(const Device::Parameters &);

    static bool Reset(const Device::Parameters &);

    static void SetState(const VertexProgramState *);

    static void SetState(const RasterizerState *);

    static void SetState(const DepthStencilState *);

    static void SetState(const BlendState *);

    static void SetState(const RenderTargetState *);

    static void SetState(const SamplerState *, unsigned int);

    static void SetState(const SamplerState *, const ProgramVariableHandle &);

    static void SetPixelProgram(const ProgramBuffer *);

    static void SetResource(Texture *, unsigned int);

    static void SetResource(Texture *, const ProgramVariableHandle &);

    static void SetResource(VertexBuffer *, unsigned int, unsigned int);

    static void SetResource(IndexBuffer *, unsigned int);

    static void DisableSamplerState(unsigned int);

    static void DisableRenderTargetState();

    static void DisableBlendState();

    static void DisableDepthStencilState();

    static void DisableRasterizerState();

    static void DisableVertexProgramState();

    static void DisableVertexDescriptor();

    static void Dispatch(const StateBuffer *);

    ShadowDevice();

    ~ShadowDevice();
};

/// Vertex iterator that steps through a vertex buffer batch with the stride of a vertex descriptor.
class StrideVertexIterator : public VertexIteratorBaseClass
{
protected:
    VertexDescriptor &m_vbDesc;

public:
    StrideVertexIterator(VertexDescriptor &);

    void *GetBuffer();

    unsigned int GetStride() const;

    void RestartAtElementOffset(VertexBuffer::BatchIterator &, unsigned int);

    void Increment();
};

/// Vertex iterator over a user supplied buffer.
class UserVertexIterator : public VertexIteratorBaseClass
{
public:
    void *GetBuffer();

    void IncrementBuffer(unsigned int);
};

/// Vertex element formats: the Xbox 360 D3DDECLTYPE values.
enum VertexFormat
{
    VERTEXFORMAT_FLOAT1 = 2917284,
    VERTEXFORMAT_FLOAT2 = 2892709,
    VERTEXFORMAT_FLOAT3 = 2761657,
    VERTEXFORMAT_FLOAT4 = 1713062,
    VERTEXFORMAT_INT1 = 2917281,
    VERTEXFORMAT_INT2 = 2892706,
    VERTEXFORMAT_INT4 = 1713059,
    VERTEXFORMAT_UINT1 = 2917025,
    VERTEXFORMAT_UINT2 = 2892450,
    VERTEXFORMAT_UINT4 = 1712803,
    VERTEXFORMAT_INT1N = 2916769,
    VERTEXFORMAT_INT2N = 2892194,
    VERTEXFORMAT_INT4N = 1712547,
    VERTEXFORMAT_UINT1N = 2916513,
    VERTEXFORMAT_UINT2N = 2891938,
    VERTEXFORMAT_UINT4N = 1712291,
    VERTEXFORMAT_D3DCOLOR = 1583238,
    VERTEXFORMAT_UBYTE4 = 1712774,
    VERTEXFORMAT_BYTE4 = 1713030,
    VERTEXFORMAT_UBYTE4N = 1712262,
    VERTEXFORMAT_BYTE4N = 1712518,
    VERTEXFORMAT_SHORT2 = 2892633,
    VERTEXFORMAT_SHORT4 = 1712986,
    VERTEXFORMAT_USHORT2 = 2892377,
    VERTEXFORMAT_USHORT4 = 1712730,
    VERTEXFORMAT_SHORT2N = 2892121,
    VERTEXFORMAT_SHORT4N = 1712474,
    VERTEXFORMAT_USHORT2N = 2891865,
    VERTEXFORMAT_USHORT4N = 1712218,
    VERTEXFORMAT_UDEC3 = 2761351,
    VERTEXFORMAT_DEC3 = 2761607,
    VERTEXFORMAT_UDEC3N = 2760839,
    VERTEXFORMAT_DEC3N = 2761095,
    VERTEXFORMAT_UDEC4 = 1712775,
    VERTEXFORMAT_DEC4 = 1713031,
    VERTEXFORMAT_UDEC4N = 1712263,
    VERTEXFORMAT_DEC4N = 1712519,
    VERTEXFORMAT_UHEND3 = 2761360,
    VERTEXFORMAT_HEND3 = 2761616,
    VERTEXFORMAT_UHEND3N = 2760848,
    VERTEXFORMAT_HEND3N = 2761104,
    VERTEXFORMAT_UDHEN3 = 2761361,
    VERTEXFORMAT_DHEN3 = 2761617,
    VERTEXFORMAT_UDHEN3N = 2760849,
    VERTEXFORMAT_DHEN3N = 2761105,
    VERTEXFORMAT_FLOAT16_2 = 2892639,
    VERTEXFORMAT_FLOAT16_4 = 1712992,
    VERTEXFORMAT_COLOR = 85126,
    VERTEXFORMAT_UNUSED = -1,
    VERTEXFORMAT_FORCEENUMSIZEINT = 2147483647,
};

// The VertexType* classes are the vertex element types of the VertexIterator templates: each is as
// big as its element (VertexTypeFloat4 16 bytes, VertexTypeShort2 4, ...), which gives the stride.

/// Vertex element: a packed colour (4 bytes).
class VertexTypeColor
{
    unsigned char pad[4];
};

class VertexTypeD3DColor
{
    unsigned char pad[4];
};

class VertexTypeDec3N
{
    unsigned char pad[4];
};

class VertexTypeFloat1
{
    unsigned char pad[4];
};

class VertexTypeFloat2
{
    unsigned char pad[8];
};

class VertexTypeFloat3
{
    unsigned char pad[12];
};

class VertexTypeFloat4
{
    unsigned char pad[16];
};

class VertexTypeShort2
{
    unsigned char pad[4];
};

class VertexTypeShort2N
{
    unsigned char pad[4];
};

class VertexTypeShort4
{
    unsigned char pad[8];
};

class VertexTypeShort4N
{
    unsigned char pad[8];
};

class VertexTypeUByte4
{
    unsigned char pad[4];
};

class VertexTypeUByte4N
{
    unsigned char pad[4];
};

class VertexTypeUDec3
{
    unsigned char pad[4];
};

class VertexTypeUShort2N
{
    unsigned char pad[4];
};

class VertexTypeUShort4N
{
    unsigned char pad[8];
};

} // namespace renderengine

#endif // RENDERENGINE_DEVICE_H
