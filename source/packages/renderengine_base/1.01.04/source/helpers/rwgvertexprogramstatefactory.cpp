// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::VertexProgramStateFactory: a cache of VertexProgramStates, one per vertex descriptor
/// and vertex program pair, created on demand in the part of the factory's resource after its table.
///
/// The asserts carry the line numbers they had in the original source (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#include "renderengine/stateparams.h"
#include "renderengine/vertexdescriptor.h"
#include "renderengine/vertexprogramstatefactory.h"

namespace renderengine {

/**
  \brief Creates the factory at the start of its resource.
  \param resource  The resource, at least params' resource descriptor.
  \param params    The size of the whole resource and the number of states the table holds.
  \return          The factory, with an empty table; the rest of the resource is left for the states.
*/
// 0x8340B608
VertexProgramStateFactory *VertexProgramStateFactory::Initialize(const rw::Resource &resource, const VertexProgramStateFactory::Parameters &params)
{
    VertexProgramStateFactory *factory = static_cast<VertexProgramStateFactory *>(resource.GetMemoryResource());

    // The object itself with its state table extended to maxNumStates entries.
    rw::ResourceDescriptor headerResDesc(sizeof(VertexProgramStateFactory) + (params.maxNumStates - 1) * sizeof(StateDescriptor), 128);

    factory->m_resourceDescriptor = params.resourceDescriptor - headerResDesc;
    factory->m_remainingResource = resource + headerResDesc;
    factory->m_remainingResourceDescriptor = factory->m_resourceDescriptor;
    factory->m_maxNumStates = params.maxNumStates;
    factory->m_currentNumStates = 0;

    return factory;
}

/**
  \brief Takes a resource for one state from the remaining part of the factory's resource.
  \param resDesc  The size and alignment the state needs (asserted to fit).
  \return         The resource, aligned as resDesc asks.
*/
// 0x8340B708
rw::Resource VertexProgramStateFactory::GetResource(const rw::ResourceDescriptor &resDesc)
{
#line 74
    rwASSERTM(resDesc <= m_remainingResourceDescriptor, ("VertexProgramStateFactory Out of memory"));

    rw::Resource resource = m_remainingResource;
    resource.Align(resDesc);

    // As shipped, the alignment padding is added to the remaining size rather than taken off it.
    m_remainingResourceDescriptor += resource - m_remainingResource;
    m_remainingResource = resource + resDesc;
    m_remainingResourceDescriptor -= resDesc;

    return resource;
}

/**
  \brief Looks up the state created for a vertex descriptor and vertex program.
  \param vd          The vertex descriptor (compared by content).
  \param vertexProg  The vertex program (compared by address).
  \return            The cached state, or NULL when there is none yet.
*/
// 0x834098E0
const VertexProgramState *VertexProgramStateFactory::FindState(const VertexDescriptor *vd, const ProgramBuffer *vertexProg) const
{
    const VertexProgramState *state = NULL;

    for (unsigned int stateIndex = 0; stateIndex < m_currentNumStates; ++stateIndex)
    {
        if (m_vertexProgramStates[stateIndex].m_programBuffer == vertexProg &&
            VertexDescriptor::AreEqual(m_vertexProgramStates[stateIndex].m_vertexDescriptor, vd))
        {
            state = m_vertexProgramStates[stateIndex].m_state;
            break;
        }
    }

    return state;
}

/**
  \brief The state for a vertex descriptor and vertex program: the cached one, or a new one created in
         the factory's resource and added to the table (asserted to have room).
  \param vd          The vertex descriptor.
  \param vertexProg  The vertex program.
  \return            The state.
*/
// 0x8340B878
const VertexProgramState *VertexProgramStateFactory::GetVertexProgramState(const VertexDescriptor *vd, const ProgramBuffer *vertexProg)
{
    const VertexProgramState *cachedState = FindState(vd, vertexProg);

    if (cachedState != NULL)
    {
        return cachedState;
    }

#line 127
    rwASSERTM(m_currentNumStates < m_maxNumStates, ("Maximum number of states exceeded on VertexProgramStateFactory."));

    VertexProgramState::Parameters vpsParams;
    vpsParams.SetVertexDescriptor(vd);
    vpsParams.SetVertexProgram(vertexProg);

    rw::ResourceDescriptor resDesc = VertexProgramState::GetResourceDescriptor(vpsParams);
    rw::Resource vpsResource = GetResource(resDesc);
    VertexProgramState *state = VertexProgramState::Initialize(vpsResource, vpsParams);

    StateDescriptor &stateDescriptor = m_vertexProgramStates[m_currentNumStates++];
    stateDescriptor.m_vertexDescriptor = vd;
    stateDescriptor.m_programBuffer = vertexProg;
    stateDescriptor.m_state = state;

    return state;
}

} // namespace renderengine
