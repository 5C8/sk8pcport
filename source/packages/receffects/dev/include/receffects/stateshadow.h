// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateShadow: the receffects render state shadow (sets programs, render states, textures and samplers on
/// the device, skipping redundant changes) and the game's vertex program state factory.

#ifndef RECEFFECTS_STATESHADOW_H
#define RECEFFECTS_STATESHADOW_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderengine/stateparams.h"
#include "renderengine/states.h"
#include "renderengine/vertexdescriptor.h"
#include "renderengine/vertexprogramstatefactory.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/core/stdc/string.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"
#include "receffectsuserinclude.h"   // Sk8::Render::RecEffectsUserInit: the game's receffects allocator

namespace StateShadow {

/// Vertex program state factory of the game: as renderengine's, but a cached state is found by the
/// contents of its vertex descriptor (not its address), and each new state gets its own copy of the
/// descriptor in the factory's memory.
class Sk8VertexProgramStateFactory : public renderengine::VertexProgramStateFactory
{
    /// VertexDescriptor keeps its fields protected: AreVertexDescriptorEqual reads them through this view
    /// of a descriptor (a type with no members of its own, never constructed).
    struct VertexDescriptorFields : public renderengine::VertexDescriptor
    {
        using renderengine::VertexDescriptor::m_typesFlags;
        using renderengine::VertexDescriptor::m_numElements;
        using renderengine::VertexDescriptor::m_elements;
    };

    /**
      \brief Compares two vertex descriptors by contents: the fields after the D3D declaration pointer (types
             flags, element count, reference count, instance streams) and the elements.
      \param vdesc0  First descriptor (not NULL, with elements).
      \param vdesc1  Second descriptor (not NULL, with elements).
      \return        Whether they are equal.
    */
    // 0x82EF2450
    static bool AreVertexDescriptorEqual(const renderengine::VertexDescriptor *vdesc0, const renderengine::VertexDescriptor *vdesc1)
    {
#line 33
        XCORE_ASSERT(vdesc0 != NULL);
        XCORE_ASSERT(vdesc0->GetNumElements() > 0);
        XCORE_ASSERT(vdesc1 != NULL);
        XCORE_ASSERT(vdesc1->GetNumElements() > 0);

        // The 10 bytes from m_typesFlags to m_instanceStreams, then the elements.
        const VertexDescriptorFields *fields0 = static_cast<const VertexDescriptorFields *>(vdesc0);
        const VertexDescriptorFields *fields1 = static_cast<const VertexDescriptorFields *>(vdesc1);
        return rw::core::stdc::MemCompare(&fields0->m_typesFlags, &fields1->m_typesFlags, 10) == 0
            && rw::core::stdc::MemCompare(fields0->m_elements, fields1->m_elements, fields0->m_numElements * sizeof(renderengine::VertexDescriptor::Element)) == 0;
    }

public:
    /**
      \brief Looks up the cached state of a vertex descriptor (by contents) and vertex program.
      \param vd          The vertex descriptor.
      \param vertexProg  The vertex program.
      \return            The state, or NULL.
    */
    // 0x82EF2588
    const renderengine::VertexProgramState *FindState(const renderengine::VertexDescriptor *vd, const renderengine::ProgramBuffer *vertexProg) const
    {
        const renderengine::VertexProgramState *state = NULL;
        for (unsigned int stateIndex = 0; stateIndex < m_currentNumStates; ++stateIndex)
        {
            if (AreVertexDescriptorEqual(m_vertexProgramStates[stateIndex].m_vertexDescriptor, vd)
                && m_vertexProgramStates[stateIndex].m_programBuffer == vertexProg)
            {
                state = m_vertexProgramStates[stateIndex].m_state;
                break;
            }
        }

        return state;
    }

    /**
      \brief Returns the state of a vertex descriptor and vertex program: the cached one, or a new one
             created in the factory's memory with a copy of the descriptor (asserts when the state table
             is full).
      \param vd          The vertex descriptor.
      \param vertexProg  The vertex program.
      \return            The state.
    */
    // 0x82F052D8
    const renderengine::VertexProgramState *GetVertexProgramState(const renderengine::VertexDescriptor *vd, const renderengine::ProgramBuffer *vertexProg)
    {
        const renderengine::VertexProgramState *cachedState = FindState(vd, vertexProg);
        if (cachedState != NULL)
            return cachedState;

#line 114
        rwASSERTM(m_currentNumStates < m_maxNumStates, ("Maximum number of states exceeded on VertexProgramStateFactory."));
        XCORE_PRINT("Render", "m_currentNumStates : %d\n", m_currentNumStates);

        // Copy the vertex descriptor into the factory's memory.
        renderengine::VertexDescriptor::Parameters descriptorParams;
        vd->GetParameters(descriptorParams);
        rw::ResourceDescriptor descriptorResourceDescriptor = renderengine::VertexDescriptor::GetResourceDescriptor(descriptorParams);
        rw::Resource descriptorResource = GetResource(descriptorResourceDescriptor);
        renderengine::VertexDescriptor *descriptorCopy = renderengine::VertexDescriptor::Initialize(descriptorResource, descriptorParams);

        renderengine::VertexProgramState::Parameters stateParams;
        stateParams.SetVertexDescriptor(descriptorCopy);
        stateParams.SetVertexProgram(vertexProg);
        rw::ResourceDescriptor stateResourceDescriptor = renderengine::VertexProgramState::GetResourceDescriptor(stateParams);
        rw::Resource stateResource = GetResource(stateResourceDescriptor);
        renderengine::VertexProgramState *state = renderengine::VertexProgramState::Initialize(stateResource, stateParams);

        StateDescriptor &stateDescriptor = m_vertexProgramStates[m_currentNumStates++];
        stateDescriptor.m_vertexDescriptor = descriptorCopy;
        stateDescriptor.m_programBuffer = vertexProg;
        stateDescriptor.m_state = state;
        return state;
    }
};

/// The game's program state factory: owns the Sk8VertexProgramStateFactory, created in memory of the
/// receffects allocator.
class Sk8ProgramStateFactory
{
public:
    Sk8VertexProgramStateFactory *m_vertexProgramStateFactory;

    /**
      \brief Returns the state of a vertex descriptor and vertex program (see
             Sk8VertexProgramStateFactory::GetVertexProgramState).
    */
    // 0x82F054A0
    const renderengine::VertexProgramState *GetVertexProgramState(const renderengine::VertexDescriptor *vd, const renderengine::ProgramBuffer *vertexProg)
    {
        return m_vertexProgramStateFactory->GetVertexProgramState(vd, vertexProg);
    }

    inline Sk8ProgramStateFactory();

    ~Sk8ProgramStateFactory();
};

Sk8ProgramStateFactory *GetStateFactoryInstance();

void FlushStates();

void InitStateShadow();

void DeInitStateShadow();

void PrintStateShadowMetrics();

void SetVertexProgram(renderengine::ProgramBuffer *vProg);

void SetPixelProgram(renderengine::ProgramBuffer *pProg);

void SetState(renderengine::ProgramVariableState *programVariables);

void SetState(renderengine::RasterizerState *state);

void SetState(renderengine::DepthStencilState *state);

void SetState(renderengine::BlendState *state);

void SetState(renderengine::RenderTargetState *state);

void SetState(renderengine::Texture *state, unsigned int id);

void SetState(renderengine::SamplerState *state, unsigned int id);

void SetVertexProgramState(const renderengine::VertexProgramState *vertexProgramState);

/**
  \brief Allocates the factory's memory from the receffects allocator (500 KB of main memory, 400 KB of
         physical memory, 128-byte aligned) and creates the vertex program state factory in it, with room
         for 400 states.
*/
// 0x8395BAE8
inline Sk8ProgramStateFactory::Sk8ProgramStateFactory()
{
    enum
    {
        kMemorySize = 0x7D000,
        kPhysicalMemorySize = 0x64000,
        kAlignment = 0x80,
        kMaxNumStates = 400,
    };

    rw::ResourceDescriptor factoryResDesc(kMemorySize, kAlignment);
    factoryResDesc.Xbox2GetPhysicalResourceDescriptor() = rw::Xbox2PhysicalResourceDescriptor(kPhysicalMemorySize, kAlignment);
    rw::Resource factoryResource = Sk8::Render::RecEffectsUserInit::GetAllocator().Allocate(factoryResDesc, NULL);

    renderengine::VertexProgramStateFactory::Parameters factoryParams;
    factoryParams.SetMaxNumStates(kMaxNumStates);
    factoryParams.SetResourceDescriptor(factoryResDesc);
    m_vertexProgramStateFactory = static_cast<Sk8VertexProgramStateFactory *>(renderengine::VertexProgramStateFactory::Initialize(factoryResource, factoryParams));
}

} // namespace StateShadow

#endif // RECEFFECTS_STATESHADOW_H
