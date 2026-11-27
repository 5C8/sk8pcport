// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PC target (twin of target/xbox2/rwgdevicecommon.cpp, unchanged code). Device code shared by all device front ends: the default device parameters, the library version,
/// the registration of the arena callbacks of every renderengine arena type, and the arena callbacks of the
/// draw and clear parameter blocks.

#include "renderengine/device.h"

#include "renderengine/indexbuffer.h"
#include "renderengine/programstates_imp.h"
#include "renderengine/statebuffer.h"
#include "renderengine/texture.h"
#include "renderengine/vertexdescriptor.h"
#include "rw/core/arena/typereg.h"
#include "rw/graphics/core/types.h"

#include <xtl.h>

namespace renderengine {

namespace {

/// The library version, 1.01.04, as major * 1000000 + minor * 1000 + revision.
enum { kLibraryVersion = 1001004 };

} // namespace

// The defaults for the current video mode. The binary's dynamic initializer only runs the part of
// Parameters::Initialize from XGetVideoMode on (sizes, refresh rate, scaler); the compiler put the constant
// defaults stored before that call into the initial data.
// 0x841FB508: dynamic initializer
Device::Parameters Device::m_parameters(Device::Parameters::DISPLAYTYPE_DEFAULT);

/**
  \brief The version of the renderengine library.
  \return  kLibraryVersion (1.01.04).
*/
// 0x833FA2C8
unsigned int GetLibraryVersion()
{
    return kLibraryVersion;
}

/**
  \brief Registers the arena callbacks used when reading renderengine objects (fixup, and destruct for the
  types that own resources) for every renderengine arena type.
*/
// 0x83408C48
void RegisterArenaReadCallbacks()
{
    DrawParameters::RegisterArenaReadCallbacks();
    DrawIndexedParameters::RegisterArenaReadCallbacks();
    DrawInstancedParameters::RegisterArenaReadCallbacks();
    DrawIndexedInstancedParameters::RegisterArenaReadCallbacks();
    ClearColorParameters::RegisterArenaReadCallbacks();
    ClearDepthStencilParameters::RegisterArenaReadCallbacks();
    StateBuffer::RegisterArenaReadCallbacks();
    IndexBuffer::RegisterArenaReadCallbacks();
    VertexBuffer::RegisterArenaReadCallbacks();
    VertexDescriptor::RegisterArenaReadCallbacks();
    VertexProgramState::RegisterArenaReadCallbacks();
    Texture::RegisterArenaReadCallbacks();
    ProgramBuffer::RegisterArenaReadCallbacks();
    ProgramVariableHandle::RegisterArenaReadCallbacks();
    ProgramVariableBuffer::RegisterArenaReadCallbacks();
    ProgramVariableState::RegisterArenaReadCallbacks();
    SamplerState::RegisterArenaReadCallbacks();
    RenderTargetState::RegisterArenaReadCallbacks();
    BlendState::RegisterArenaReadCallbacks();
    DepthStencilState::RegisterArenaReadCallbacks();
    RasterizerState::RegisterArenaReadCallbacks();
}

/**
  \brief Registers the arena callbacks used when writing renderengine objects (unfix and refix) for every
  renderengine arena type.
*/
// 0x83408F58
void RegisterArenaWriteCallbacks()
{
    DrawParameters::RegisterArenaWriteCallbacks();
    DrawIndexedParameters::RegisterArenaWriteCallbacks();
    DrawInstancedParameters::RegisterArenaWriteCallbacks();
    DrawIndexedInstancedParameters::RegisterArenaWriteCallbacks();
    ClearColorParameters::RegisterArenaWriteCallbacks();
    ClearDepthStencilParameters::RegisterArenaWriteCallbacks();
    StateBuffer::RegisterArenaWriteCallbacks();
    IndexBuffer::RegisterArenaWriteCallbacks();
    VertexBuffer::RegisterArenaWriteCallbacks();
    VertexDescriptor::RegisterArenaWriteCallbacks();
    VertexProgramState::RegisterArenaWriteCallbacks();
    Texture::RegisterArenaWriteCallbacks();
    ProgramBuffer::RegisterArenaWriteCallbacks();
    ProgramVariableHandle::RegisterArenaWriteCallbacks();
    ProgramVariableBuffer::RegisterArenaWriteCallbacks();
    ProgramVariableState::RegisterArenaWriteCallbacks();
    SamplerState::RegisterArenaWriteCallbacks();
    RenderTargetState::RegisterArenaWriteCallbacks();
    BlendState::RegisterArenaWriteCallbacks();
    DepthStencilState::RegisterArenaWriteCallbacks();
    RasterizerState::RegisterArenaWriteCallbacks();
}

/**
  \brief Arena unfix callback: a draw parameter block holds no pointers, so there is nothing to unfix.
  \param ptr     The parameter block.
  \param offset  The arena unfix context.
  \return        offset.
*/
// 0x834006F8
rw::core::arena::SizeAndAlignment *DrawParameters::Unfix(void * /*ptr*/, rw::core::arena::SizeAndAlignment *offset)
{
    return offset;
}

/**
  \brief Arena refix callback: a draw parameter block holds no pointers, so there is nothing to refix.
*/
// 0x83400700
void DrawParameters::Refix(void * /*ptr*/, void * /*formal*/, rw::core::arena::ArenaIterator * /*iterator*/)
{
}

/**
  \brief Arena fixup callback: a draw parameter block holds no pointers, so there is nothing to fix up.
  \return  1.
*/
// 0x83400708
unsigned int DrawParameters::Fixup(void * /*ptr*/, rw::core::arena::ArenaIterator * /*iterator*/)
{
    return 1;
}

/**
  \brief Endian-swaps the parameter block before it is written out; nothing to do on Xbox 360.
*/
// 0x833FA2D8
void DrawParameters::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the parameter block after it is read in; nothing to do on Xbox 360.
*/
// 0x833FA2E0
void DrawParameters::EndianSwapFixup()
{
}

/**
  \brief Registers the arena callback used when reading draw parameter blocks: fixup.
*/
// 0x83400710
void DrawParameters::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_DRAWPARAMETERS)->fixupCB = &DrawParameters::Fixup;
}

/**
  \brief Registers the arena callbacks used when writing draw parameter blocks: unfix and refix.
*/
// 0x83400748
void DrawParameters::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_DRAWPARAMETERS);

    typeReg->unfixCB = &DrawParameters::Unfix;
    typeReg->refixCB = &DrawParameters::Refix;
}

/**
  \brief Arena unfix callback: a indexed draw parameter block holds no pointers, so there is nothing to unfix.
  \param ptr     The parameter block.
  \param offset  The arena unfix context.
  \return        offset.
*/
// 0x83400788
rw::core::arena::SizeAndAlignment *DrawIndexedParameters::Unfix(void * /*ptr*/, rw::core::arena::SizeAndAlignment *offset)
{
    return offset;
}

/**
  \brief Arena refix callback: a indexed draw parameter block holds no pointers, so there is nothing to refix.
*/
// 0x83400790
void DrawIndexedParameters::Refix(void * /*ptr*/, void * /*formal*/, rw::core::arena::ArenaIterator * /*iterator*/)
{
}

/**
  \brief Arena fixup callback: a indexed draw parameter block holds no pointers, so there is nothing to fix up.
  \return  1.
*/
// 0x83400798
unsigned int DrawIndexedParameters::Fixup(void * /*ptr*/, rw::core::arena::ArenaIterator * /*iterator*/)
{
    return 1;
}

/**
  \brief Endian-swaps the parameter block before it is written out; nothing to do on Xbox 360.
*/
// 0x833FA2E8
void DrawIndexedParameters::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the parameter block after it is read in; nothing to do on Xbox 360.
*/
// 0x833FA2F0
void DrawIndexedParameters::EndianSwapFixup()
{
}

/**
  \brief Registers the arena callback used when reading indexed draw parameter blocks: fixup.
*/
// 0x834007A0
void DrawIndexedParameters::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_DRAWINDEXEDPARAMETERS)->fixupCB = &DrawIndexedParameters::Fixup;
}

/**
  \brief Registers the arena callbacks used when writing indexed draw parameter blocks: unfix and refix.
*/
// 0x834007D8
void DrawIndexedParameters::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_DRAWINDEXEDPARAMETERS);

    typeReg->unfixCB = &DrawIndexedParameters::Unfix;
    typeReg->refixCB = &DrawIndexedParameters::Refix;
}

/**
  \brief Arena unfix callback: a instanced draw parameter block holds no pointers, so there is nothing to unfix.
  \param ptr     The parameter block.
  \param offset  The arena unfix context.
  \return        offset.
*/
// 0x83400818
rw::core::arena::SizeAndAlignment *DrawInstancedParameters::Unfix(void * /*ptr*/, rw::core::arena::SizeAndAlignment *offset)
{
    return offset;
}

/**
  \brief Arena refix callback: a instanced draw parameter block holds no pointers, so there is nothing to refix.
*/
// 0x83400820
void DrawInstancedParameters::Refix(void * /*ptr*/, void * /*formal*/, rw::core::arena::ArenaIterator * /*iterator*/)
{
}

/**
  \brief Arena fixup callback: a instanced draw parameter block holds no pointers, so there is nothing to fix up.
  \return  1.
*/
// 0x83400828
unsigned int DrawInstancedParameters::Fixup(void * /*ptr*/, rw::core::arena::ArenaIterator * /*iterator*/)
{
    return 1;
}

/**
  \brief Endian-swaps the parameter block before it is written out; nothing to do on Xbox 360.
*/
// 0x833FA2F8
void DrawInstancedParameters::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the parameter block after it is read in; nothing to do on Xbox 360.
*/
// 0x833FA300
void DrawInstancedParameters::EndianSwapFixup()
{
}

/**
  \brief Registers the arena callback used when reading instanced draw parameter blocks: fixup.
*/
// 0x83400830
void DrawInstancedParameters::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_DRAWINSTANCEDPARAMETERS)->fixupCB = &DrawInstancedParameters::Fixup;
}

/**
  \brief Registers the arena callbacks used when writing instanced draw parameter blocks: unfix and refix.
*/
// 0x83400868
void DrawInstancedParameters::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_DRAWINSTANCEDPARAMETERS);

    typeReg->unfixCB = &DrawInstancedParameters::Unfix;
    typeReg->refixCB = &DrawInstancedParameters::Refix;
}

/**
  \brief Arena unfix callback: a indexed instanced draw parameter block holds no pointers, so there is nothing to unfix.
  \param ptr     The parameter block.
  \param offset  The arena unfix context.
  \return        offset.
*/
// 0x834008A8
rw::core::arena::SizeAndAlignment *DrawIndexedInstancedParameters::Unfix(void * /*ptr*/, rw::core::arena::SizeAndAlignment *offset)
{
    return offset;
}

/**
  \brief Arena refix callback: a indexed instanced draw parameter block holds no pointers, so there is nothing to refix.
*/
// 0x834008B0
void DrawIndexedInstancedParameters::Refix(void * /*ptr*/, void * /*formal*/, rw::core::arena::ArenaIterator * /*iterator*/)
{
}

/**
  \brief Arena fixup callback: a indexed instanced draw parameter block holds no pointers, so there is nothing to fix up.
  \return  1.
*/
// 0x834008B8
unsigned int DrawIndexedInstancedParameters::Fixup(void * /*ptr*/, rw::core::arena::ArenaIterator * /*iterator*/)
{
    return 1;
}

/**
  \brief Endian-swaps the parameter block before it is written out; nothing to do on Xbox 360.
*/
// 0x833FA308
void DrawIndexedInstancedParameters::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the parameter block after it is read in; nothing to do on Xbox 360.
*/
// 0x833FA310
void DrawIndexedInstancedParameters::EndianSwapFixup()
{
}

/**
  \brief Registers the arena callback used when reading indexed instanced draw parameter blocks: fixup.
*/
// 0x834008C0
void DrawIndexedInstancedParameters::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_DRAWINDEXEDINSTANCEDPARAMETERS)->fixupCB = &DrawIndexedInstancedParameters::Fixup;
}

/**
  \brief Registers the arena callbacks used when writing indexed instanced draw parameter blocks: unfix and refix.
*/
// 0x834008F8
void DrawIndexedInstancedParameters::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_DRAWINDEXEDINSTANCEDPARAMETERS);

    typeReg->unfixCB = &DrawIndexedInstancedParameters::Unfix;
    typeReg->refixCB = &DrawIndexedInstancedParameters::Refix;
}

/**
  \brief Endian-swaps the parameter block before it is written out; nothing to do on Xbox 360.
*/
// 0x83400938
void ClearColorParameters::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the parameter block after it is read in; nothing to do on Xbox 360.
*/
// 0x83400940
void ClearColorParameters::EndianSwapFixup()
{
}

/**
  \brief Arena unfix callback: a color clear parameter block holds no pointers, so there is nothing to unfix.
  \param ptr     The parameter block.
  \param offset  The arena unfix context.
  \return        offset.
*/
// 0x83400948
rw::core::arena::SizeAndAlignment *ClearColorParameters::Unfix(void * /*ptr*/, rw::core::arena::SizeAndAlignment *offset)
{
    return offset;
}

/**
  \brief Arena refix callback: a color clear parameter block holds no pointers, so there is nothing to refix.
*/
// 0x83400950
void ClearColorParameters::Refix(void * /*ptr*/, void * /*formal*/, rw::core::arena::ArenaIterator * /*iterator*/)
{
}

/**
  \brief Arena fixup callback: a color clear parameter block holds no pointers, so there is nothing to fix up.
  \return  1.
*/
// 0x83400958
unsigned int ClearColorParameters::Fixup(void * /*ptr*/, rw::core::arena::ArenaIterator * /*iterator*/)
{
    return 1;
}

/**
  \brief Registers the arena callback used when reading color clear parameter blocks: fixup.
*/
// 0x83400960
void ClearColorParameters::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_CLEARCOLORPARAMETERS)->fixupCB = &ClearColorParameters::Fixup;
}

/**
  \brief Registers the arena callbacks used when writing color clear parameter blocks: unfix and refix.
*/
// 0x83400998
void ClearColorParameters::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_CLEARCOLORPARAMETERS);

    typeReg->unfixCB = &ClearColorParameters::Unfix;
    typeReg->refixCB = &ClearColorParameters::Refix;
}

/**
  \brief Endian-swaps the parameter block before it is written out; nothing to do on Xbox 360.
*/
// 0x833FA318
void ClearDepthStencilParameters::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the parameter block after it is read in; nothing to do on Xbox 360.
*/
// 0x833FA320
void ClearDepthStencilParameters::EndianSwapFixup()
{
}

/**
  \brief Arena unfix callback: a depth/stencil clear parameter block holds no pointers, so there is nothing to unfix.
  \param ptr     The parameter block.
  \param offset  The arena unfix context.
  \return        offset.
*/
// 0x833FA328
rw::core::arena::SizeAndAlignment *ClearDepthStencilParameters::Unfix(void * /*ptr*/, rw::core::arena::SizeAndAlignment *offset)
{
    return offset;
}

/**
  \brief Arena refix callback: a depth/stencil clear parameter block holds no pointers, so there is nothing to refix.
*/
// 0x833FA330
void ClearDepthStencilParameters::Refix(void * /*ptr*/, void * /*formal*/, rw::core::arena::ArenaIterator * /*iterator*/)
{
}

/**
  \brief Arena fixup callback: a depth/stencil clear parameter block holds no pointers, so there is nothing to fix up.
  \return  1.
*/
// 0x833FA338
unsigned int ClearDepthStencilParameters::Fixup(void * /*ptr*/, rw::core::arena::ArenaIterator * /*iterator*/)
{
    return 1;
}

/**
  \brief Registers the arena callback used when reading depth/stencil clear parameter blocks: fixup.
*/
// 0x833FA340
void ClearDepthStencilParameters::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_CLEARDEPTHSTENCILPARAMETERS)->fixupCB = &ClearDepthStencilParameters::Fixup;
}

/**
  \brief Registers the arena callbacks used when writing depth/stencil clear parameter blocks: unfix and refix.
*/
// 0x833FA378
void ClearDepthStencilParameters::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_CLEARDEPTHSTENCILPARAMETERS);

    typeReg->unfixCB = &ClearDepthStencilParameters::Unfix;
    typeReg->refixCB = &ClearDepthStencilParameters::Refix;
}

} // namespace renderengine
