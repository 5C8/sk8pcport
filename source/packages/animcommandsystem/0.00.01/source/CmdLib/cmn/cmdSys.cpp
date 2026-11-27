// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The command system's buffers: construction and destruction of the command buffer and of the
/// command system (buffer, graph and output table), and resetting or rewinding them.

#include "cmdSys.h"

namespace cmdSys {

// The functions sit on the lines they have in the original cmdSys.cpp (#line: the opening brace on
// the PDB's line): the constructor's assert passes __LINE__.

/**
  \brief Creates a buffer of at most n commands, with a command id stack of MaxCmdsPerCharacter.
  \param n                    Most commands the buffer holds.
  \param MaxCmdsPerCharacter  Size of the command id stack.
*/
#line 24
// 0x83790840
CommandBuffer::CommandBuffer(unsigned int n, unsigned int MaxCmdsPerCharacter) : mMax_Num(n), mNum(0), mCmdStackTop(0), mMaxCmdStack(MaxCmdsPerCharacter)
{
    mCmdList = (AnimCmdSys::Command *)AnimCmdSys::Alloc(GetCmdSize() * n, "AnimCmdSys::CommandBuffer");
    XCORE_ASSERT_MSG(mCmdList != NULL, "ACS Error:: Could not allocate CommandBuffer -out of memory?\n");
    mCmdStack = (unsigned int *)AnimCmdSys::Alloc(sizeof(unsigned int) * mMaxCmdStack, "AnimCmdSys::CommandBuffer");
}

/**
  \brief Frees the command list and the command id stack.
*/
#line 31
// 0x83790928
CommandBuffer::~CommandBuffer()
{
    AnimCmdSys::Free(mCmdList, GetCmdSize() * mMax_Num, "AnimCmdSys::CommandBuffer");
    AnimCmdSys::Free(mCmdStack, sizeof(unsigned int) * mMaxCmdStack, "AnimCmdSys::CommandBuffer");
}

/**
  \brief Removes all nodes and empties the node stack.
*/
#line 41
// 0x837909A0
void CommandGraph::CleanUp()
{
    mNumNodes = 0;
    mGraphStackTop = 0;
}

/**
  \brief Creates the command buffer and the command graph, both for size commands with stacks of
         MaxCmdsPerCharacter ids, and the output table of size entries.
  \param size                 Most commands per frame.
  \param MaxCmdsPerCharacter  Size of the command and node stacks.
*/
#line 55
// 0x837909B0
CommandSystem::CommandSystem(unsigned int size, unsigned int MaxCmdsPerCharacter) : mCmdGraph(NULL), mOutputTable(NULL), mMaxCmdsPerCharacter(MaxCmdsPerCharacter)
{
    mCmdBuff = new CommandBuffer(size, mMaxCmdsPerCharacter);
    mCmdGraph = new CommandGraph(size, mMaxCmdsPerCharacter);
    mOutputTable = (unsigned short *)AnimCmdSys::Alloc(sizeof(unsigned short) * size, "AnimCmd::OutputTable");
}

/**
  \brief Frees the output table, the command buffer and the command graph.
*/
#line 65
// 0x8379E8E8
CommandSystem::~CommandSystem()
{
    if (mOutputTable != NULL)
    {
        // Takes the buffer's command count off the memory use, not the table's size in bytes
        // (2 per command), as the binary does.
        AnimCmdSys::Free(mOutputTable, mCmdBuff->GetMaxNumCmds(), "AnimCmd::OutputTable");
    }
    delete mCmdBuff;
    delete mCmdGraph;
}

/**
  \brief Clears the command buffer and removes all nodes of the command graph.
*/
#line 78
// 0x83790B90
void CommandSystem::CleanUp()
{
    mCmdBuff->CleanUp();
    mCmdGraph->CleanUp();
}

/**
  \brief Rewinds the buffer and the graph to node nodeId: keeps it, its command and everything
         added before them, and empties both stacks.
  \param nodeId  The last node kept.
*/
#line 85
// 0x83790BF0
void CommandSystem::RewindCmdSysToNode(unsigned int nodeId)
{
    mCmdBuff->RollBackBufferTo(mCmdGraph->GetCmdIdx(nodeId));
    mCmdGraph->RollBackGraphTo(nodeId);
}

} // namespace cmdSys
