// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The command buffer and command graph of the animation command system: the frame's commands in
/// the order they were added, and the tree of their dependencies (the commands whose outputs each
/// command takes as inputs) that tells when a command's job can run.

#ifndef SOURCE_CMDLIB_CMN_CMDSYS_H
#define SOURCE_CMDLIB_CMN_CMDSYS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "userCmds.h"
#include "rw/core/stdc/string.h"

#include <xtl.h>

namespace cmdSys {

/// CommandNode::dependents of a node whose command has run (until then it counts the node's
/// dependencies that have not run yet).
enum { CMD_EXECUTED = -1 };

/// Most jobs the job of one command node can depend on (CommandNode::mJobHandleList holds the
/// node's own job, then these).
enum { kMaxJobDependents = 6 };

// The classes below sit on the lines they have in the original cmdSys.h (#line), with the asserts
// exactly: they pass __LINE__, and these are the binary's values.

#line 18
/// The command buffer: the frame's commands in the order they were added (mNum of mMax_Num), and a
/// stack of the ids of the commands added (mCmdStackTop of mMaxCmdStack). The constructor and the
/// destructor are in cmdSys.cpp.
class CommandBuffer
{
    AnimCmdSys::Command *mCmdList;
    unsigned int mMax_Num;
    unsigned int mNum;
    unsigned int *mCmdStack;
    unsigned int mCmdStackTop;
    unsigned int mMaxCmdStack;

public:
    ACS_CLASS_ALLOCATOR("AnimCmdSys::CommandBuffer")
    CommandBuffer(unsigned int n, unsigned int MaxCmdsPerCharacter);
    ~CommandBuffer();
    AnimCmdSys::Command GetCommand(unsigned int);
    AnimCmdSys::Command *GetCommandPtr(unsigned int id) { return &mCmdList[id]; }
    AnimCmdSys::Command *GetCommandList() { return mCmdList; }
    unsigned int GetNumCmds() { return mNum; }
    unsigned int GetMaxNumCmds() { return mMax_Num; }
    int GetLastCmdId();
    int GetPrevCmdId(unsigned int);
    unsigned int GetCmdSize() { return sizeof(AnimCmdSys::Command); }
    void CleanUp() { rw::core::stdc::MemClear(mCmdList, GetCmdSize() * mMax_Num); mNum = 0; mCmdStackTop = 0; }
    // Keeps the commands up to Cid and empties the stack.
    void RollBackBufferTo(unsigned int Cid) { mNum = Cid + 1; mCmdStackTop = 0; }

    int PopCmdId() { XCORE_ASSERT(mCmdStackTop > 0); return mCmdStack[--mCmdStackTop]; }
    void ClearCmdStack() { mCmdStackTop = 0; }

    /**
      \brief Returns the slot the next command is written to (AddCurrentCommand then adds it).
      \return The slot, or NULL when the buffer or the stack is full.
    */
#line 70
    AnimCmdSys::Command *GetNextCmd()
    {
        XCORE_ASSERT_MSG(mNum < mMax_Num, "ACS Error:: Command Buffer overflow trying to add command# %d with Max=%d.  Initialization parameters underestimated.\n", mNum, mMax_Num);
        if (mNum < mMax_Num && mCmdStackTop < mMaxCmdStack)
            return &mCmdList[mNum];
        return NULL;
    }

    /**
      \brief Adds the command written to the GetNextCmd slot and pushes its id on the stack.
      \return The command's id, or -1 when the buffer or the stack is full.
    */
#line 81
    int AddCurrentCommand()
    {
        // The stack fills up first when too many animations are in transition at once.
        XCORE_ASSERT_MSG(mCmdStackTop < mMaxCmdStack, "ACS Error:: Pushing command Id on full stack!! - Probably transitioning too many anims\n");
        if (mNum < mMax_Num && mCmdStackTop < mMaxCmdStack)
        {
            mCmdStack[mCmdStackTop] = mNum;
            mCmdStackTop++;
            return mNum++;
        }
        return -1;
    }

    /**
      \brief Replaces the commands with NumCmds commands copied from buffer.
      \param buffer   The commands (8 bytes each).
      \param NumCmds  How many (at most GetMaxNumCmds()).
      \return         true.
    */
#line 100
    bool LoadCmdBuffer(const void *buffer, unsigned int NumCmds)
    {
        XCORE_ASSERT_MSG(NumCmds <= mMax_Num, "Cannot Load Command Buffer - too many commands\n");
        mNum = NumCmds;
        XMemCpy(mCmdList, buffer, GetCmdSize() * NumCmds);
        return true;
    }

    // Number of ids on the stack.
#line 110
    unsigned int GetStackTop() { return mCmdStackTop; }
};

/// One node of the command graph, for the command cid: its parent pid (the node that takes its
/// output, -1 for none), its dependencies that have not run yet (dependents; CMD_EXECUTED once its
/// own command has run), and its job followed by the jobs that job depends on (mJobHandleList).
class CommandNode
{
public:
    unsigned short cid;
    short pid;
    signed char dependents;
    unsigned char mNumJobDependents;
    void *mJobHandleList[7];

    static void *operator new(unsigned int, void *);
    static void *operator new(unsigned int);
    static void operator delete(void *, void *);
    static void operator delete(void *, unsigned int);

    // Counts off one dependency that has run.
#line 131
    void DecrDependents()
    {
        if (dependents > 0)
            dependents--;
        XCORE_ASSERT((dependents >= CMD_EXECUTED) && ( dependents < 5));
    }

    void SetCmdStatus(int cmdStatus) { dependents = cmdStatus; }
    void *GetJobHandle() { return mJobHandleList[0]; }
    void SetJobHandle(void *&jobHandle) { mJobHandleList[0] = jobHandle; }
    void **GetJobDependents() { return &mJobHandleList[1]; }
    void AddJobDependent(void *cmdHandle)
    {
        mJobHandleList[mNumJobDependents + 1] = cmdHandle;  // after the node's own job
        mNumJobDependents++;
        XCORE_ASSERT_MSG(mNumJobDependents < kMaxJobDependents, "ACS Internal Error:: Number of job dependents=%d exceeded, max=%d\n", mNumJobDependents, kMaxJobDependents);
    }
    int GetNumJobDependents() { return mNumJobDependents; }
    int GetCmdIdx() { return cid; }
    int GetParent() { return pid; }
    int GetDependents();
    CommandNode();
    ~CommandNode();
};

#line 158
/// The command graph: one node per command (mNumNodes of mMaxNodes), built like an expression
/// stack. Each new node pops the nodes of the commands whose outputs it takes from the node stack
/// (mGraphStackTop of mMaxGraphStack), becomes their parent, and is pushed itself. A node can run
/// once all its children have (MarkExecuted counts them off).
class CommandGraph
{
    CommandNode *mCmdNodeList;
    unsigned int mMaxNodes;
    unsigned int mNumNodes;
    unsigned int *mGraphStack;
    unsigned int mGraphStackTop;
    unsigned int mMaxGraphStack;

public:
    ACS_CLASS_ALLOCATOR("AnimCmdSys::CommandGraph")

    /**
      \brief Creates a graph of at most n nodes, with a node stack of MaxCmdsPerCharacter ids.
    */
    CommandGraph(unsigned int n, unsigned int MaxCmdsPerCharacter)
        : mMaxNodes(n), mNumNodes(0), mGraphStackTop(0), mMaxGraphStack(MaxCmdsPerCharacter)
    {
        mCmdNodeList = (CommandNode *)AnimCmdSys::Alloc(sizeof(CommandNode) * mMaxNodes, "AnimCmdSys::CmdBuffer");
        mGraphStack = (unsigned int *)AnimCmdSys::Alloc(sizeof(unsigned int) * mMaxGraphStack, "AnimCmdSys::CmdBuffer");
    }

    ~CommandGraph()
    {
        AnimCmdSys::Free(mCmdNodeList, sizeof(CommandNode) * mMaxNodes, "AnimCmdSys::CmdBuffer");
        AnimCmdSys::Free(mGraphStack, sizeof(unsigned int) * mMaxGraphStack, "AnimCmdSys::CmdBuffer");
    }

    void UpdateCmdStatus(unsigned int, int);

    /**
      \brief Marks node nodeId executed and counts it off the dependencies of its parent.
      \param nodeId        The node whose command has run.
      \param parentNodeId  Its parent (0 or less: none is counted).
    */
#line 204
    void MarkExecuted(int nodeId, int parentNodeId)
    {
        mCmdNodeList[nodeId].SetCmdStatus(CMD_EXECUTED);
        if (parentNodeId > 0)
            mCmdNodeList[parentNodeId].DecrDependents();
    }

    int GetDependents(unsigned int NodeId) { return mCmdNodeList[NodeId].dependents; }
    void DecrDependents(unsigned int);
    int GetCmdIdx(unsigned int NodeId) { return mCmdNodeList[NodeId].cid; }
    void SetParent(unsigned int, int);
    int GetParent(unsigned int NodeId) { return mCmdNodeList[NodeId].pid; }
    void UpdateParent(unsigned int nodeId, int parentId) { mCmdNodeList[nodeId].pid = parentId; }
    int GetNumNodes() { return mNumNodes; }
    const CommandNode *GetCmdNodePtr(unsigned int) const;
    CommandNode *GetCmdNodePtr(unsigned int NodeId) { return &mCmdNodeList[NodeId]; }

    // The node stack: the nodes that no node depends on yet.
    int PopNodeId() { XCORE_ASSERT(mGraphStackTop > 0); return mGraphStack[--mGraphStackTop]; }
    void ClearNodeStack() { mGraphStackTop = 0; }
    unsigned int GetStackTop() { return mGraphStackTop; }

    // Keeps the nodes up to NodeId and empties the stack.
    void RollBackGraphTo(unsigned int NodeId) { mNumNodes = NodeId + 1; mGraphStackTop = 0; }

    // Adds the node of command cid, with its number of dependencies and its parent, and pushes it
    // on the node stack. Returns the node's id.
    int AddNode(unsigned int cid, short dependents, short pid)
    {
        XCORE_ASSERT_MSG(mNumNodes < mMaxNodes, "ACS Error:: Command Graph overflow trying to add command# %d with Max=%d.  Initialization parameters underestimated.\n", mNumNodes, mMaxNodes);

        CommandNode *__restrict node = &mCmdNodeList[mNumNodes];
        node->cid = cid;
        node->dependents = dependents;
        node->pid = pid;
        // No job yet, and no jobs to wait for.
        node->mJobHandleList[0] = NULL;
        node->mNumJobDependents = 0;

        XCORE_ASSERT_MSG(mGraphStackTop < mMaxGraphStack, "ACS Error:: Pushing node Id on full stack!!\n");
        int nodeId = mNumNodes;
        mGraphStack[mGraphStackTop] = nodeId;
        mGraphStackTop++;
        mNumNodes++;
        return nodeId;
    }

    // Adds the node of command cid, whose children are the top dependents nodes of the stack.
    void MakeDependent(const short dependents, const unsigned short cid)
    {
        switch (dependents)
        {
        // No inputs: a leaf.
        case 0:
            AddNode(cid, 0, -1);
            break;

        case 1:
        {
            unsigned int childId = PopNodeId();
            int nodeId = AddNode(cid, 1, -1);
            UpdateParent(childId, nodeId);
            break;
        }

        case 2:
        {
            unsigned int firstChildId = PopNodeId();
            unsigned int secondChildId = PopNodeId();
            int nodeId = AddNode(cid, 2, -1);
            UpdateParent(firstChildId, nodeId);
            UpdateParent(secondChildId, nodeId);
            break;
        }

        default:
        {
            unsigned int childIds[AnimCmdSys::kMaxNBlendDims];

            // More than two inputs: an n-blend.
            XCORE_ASSERT_MSG(dependents < AnimCmdSys::kMaxNBlendDims, "ACS Error::MakeDependent - dependents exceeds MAX NBlend dimensions");
            for (int i = 0; i < dependents; i++)
                childIds[i] = PopNodeId();
            int nodeId = AddNode(cid, dependents, -1);
            for (int i = 0; i < dependents; i++)
                UpdateParent(childIds[i], nodeId);
            break;
        }
        }
    }

    void CleanUp();
    void FilterDecompose();
    void FilterMirrorBlend();
};

#line 311
/// The command system of one animation command system: the command buffer and the command graph
/// (both sized for size commands, their stacks for MaxCmdsPerCharacter ids) and the output table,
/// the output id of each command. Constructor, destructor, CleanUp, UpdateCmdStatus and
/// RewindCmdSysToNode are in cmdSys.cpp.
class CommandSystem
{
    CommandBuffer *mCmdBuff;
    CommandGraph *mCmdGraph;
    unsigned short *mOutputTable;
    unsigned int mMaxCmdsPerCharacter;

public:
    ACS_CLASS_ALLOCATOR("AnimCmdSys::CmdSys")
    CommandSystem(unsigned int size, unsigned int MaxCmdsPerCharacter);
    ~CommandSystem();
    void CleanUp();
    void RewindCmdSysToNode(unsigned int nodeId);
    void UpdateCmdStatus(unsigned int, int);

    void MarkExecuted(int nodeId, int parentNodeId) { mCmdGraph->MarkExecuted(nodeId, parentNodeId); }
    int GetType(unsigned int);
    int GetDependents(unsigned int cmdNodeId) { return mCmdGraph->GetDependents(cmdNodeId); }
    int GetNumNodes() { return mCmdGraph->GetNumNodes(); }

    /**
      \brief Adds the current command (written to the CommandBuffer::GetNextCmd slot): to the
             buffer, to the output table, and to the graph, as the parent of the top dependents
             nodes of the node stack.
      \param dependents  Number of earlier commands whose outputs the command takes as inputs.
      \return            The command's id (-1 when the buffer is full).
    */
    int AddCurrentCmdAndUpdDependents(const short dependents)
    {
        int cmdId = mCmdBuff->AddCurrentCommand();
        UpdateOutputTable(cmdId, mCmdBuff->GetCommandPtr(cmdId)->GetOutput());
        mCmdGraph->MakeDependent(dependents, cmdId);
        return cmdId;
    }

    /**
      \brief Loads NumCmds commands from buffer into the command buffer and fills the output table.
      \return true.
    */
    bool LoadCmdBuffer(const void *buffer, unsigned int NumCmds)
    {
        mCmdBuff->LoadCmdBuffer(buffer, NumCmds);
        for (unsigned int cmdId = 0; cmdId < NumCmds; cmdId++)
            UpdateOutputTable(cmdId, mCmdBuff->GetCommandPtr(cmdId)->GetOutput());
        return true;
    }

    /**
      \brief Returns the node of the command cid (GetNumNodes() if none has it).
    */
    unsigned int GetNodeIdFromCmdId(int cid)
    {
        // Nodes are added in command order: the node with the command's index usually is it.
        if (mCmdGraph->GetCmdIdx(cid) != cid)
        {
            unsigned int nodeId;
            for (nodeId = 0; nodeId < (unsigned int)mCmdGraph->GetNumNodes(); nodeId++)
            {
                if (mCmdGraph->GetCmdIdx(nodeId) == cid)
                    break;
            }
            return nodeId;
        }
        return cid;
    }

    CommandGraph *GetCmdGraph() { return mCmdGraph; }
    CommandBuffer *GetCmdBuffer() { return mCmdBuff; }
    void ClearInternalStacks() { mCmdBuff->ClearCmdStack(); mCmdGraph->ClearNodeStack(); }
    unsigned int GetOutputViaOutputTable(unsigned int cmdId) { return mOutputTable[cmdId]; }
    void UpdateOutputTable(int cmdId, unsigned int outputId) { mOutputTable[cmdId] = outputId; }
    unsigned int GetCmdBufferStackTop();
    void OutputRemapTable();
};

} // namespace cmdSys

#endif // SOURCE_CMDLIB_CMN_CMDSYS_H
