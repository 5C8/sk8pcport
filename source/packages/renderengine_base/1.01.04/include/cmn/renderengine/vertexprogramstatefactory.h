// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::VertexProgramStateFactory: creates and caches the VertexProgramState of each vertex
/// descriptor and vertex program pair.

#ifndef RENDERENGINE_VERTEXPROGRAMSTATEFACTORY_H
#define RENDERENGINE_VERTEXPROGRAMSTATEFACTORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourcetarget.h"

namespace renderengine {

class ProgramBuffer;
class VertexDescriptor;
class VertexProgramState;

/// Hands out one VertexProgramState per (vertex descriptor, vertex program) pair: GetVertexProgramState
/// returns the cached state or creates one in the rest of the factory's resource. The object sits at the
/// start of that resource, its state table m_vertexProgramStates extended to m_maxNumStates entries.
class VertexProgramStateFactory
{
public:
    /// Initialize parameters: the size of the whole resource (object, state table, states) and of the table.
    class Parameters
    {
        friend class VertexProgramStateFactory;

    protected:
        rw::ResourceDescriptor resourceDescriptor;
        unsigned int maxNumStates;

    public:
        // 0x8395BAA8
        Parameters()
        {
        }

        // 0x83958400
        void SetResourceDescriptor(const rw::ResourceDescriptor &rd)
        {
            resourceDescriptor = rd;
        }

        // 0x83958428
        void SetMaxNumStates(unsigned int mns)
        {
            maxNumStates = mns;
        }
    };

    /// One cached state and the pair it was created for.
    struct StateDescriptor
    {
        const VertexDescriptor *m_vertexDescriptor;
        const ProgramBuffer *m_programBuffer;
        VertexProgramState *m_state;
    };

protected:
    rw::ResourceDescriptor m_resourceDescriptor;
    rw::ResourceDescriptor m_remainingResourceDescriptor;
    rw::Resource m_remainingResource;
    unsigned int m_maxNumStates;
    unsigned int m_currentNumStates;
    VertexProgramStateFactory::StateDescriptor m_vertexProgramStates[1];

public:
    static rw::ResourceDescriptor GetMinimumResourceDescriptor();

    static VertexProgramStateFactory *Initialize(const rw::Resource &resource, const VertexProgramStateFactory::Parameters &params);

    void Release();

    const VertexProgramState *GetVertexProgramState(const VertexDescriptor *vd, const ProgramBuffer *vertexProg);

protected:
    rw::Resource GetResource(const rw::ResourceDescriptor &resDesc);

    const VertexProgramState *FindState(const VertexDescriptor *vd, const ProgramBuffer *vertexProg) const;
};

} // namespace renderengine

#endif // RENDERENGINE_VERTEXPROGRAMSTATEFACTORY_H
