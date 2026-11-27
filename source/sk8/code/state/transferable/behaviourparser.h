// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BehaviourGraph::BehaviourParser: the XML parser of the transferable behaviour files.

#ifndef STATE_TRANSFERABLE_BEHAVIOURPARSER_H
#define STATE_TRANSFERABLE_BEHAVIOURPARSER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "transferablebehaviour.h"
#include "EASTL/hash_map.h"
#include "rw/core/xml/xml.h"
#include "state/StateCommon.h"

namespace StateGraph {

class State;

} // namespace StateGraph

namespace rw {
namespace core {
namespace xml {

struct Attribute;

} // namespace xml
} // namespace core
} // namespace rw

namespace BehaviourGraph {

/// Builds a TransferableBehaviour from a behaviour file (the XML callbacks of the rwxml parser). Parse(filename) keeps the
/// file name in mFilename, reads the file wrapped in <BehaviourSource> tags and runs the XML parser with this object as the
/// callback; the elements are pushed on mStack as NodeBase objects and the parsed behaviour (mRootBehaviour) is returned.
class BehaviourParser : public rw::core::xml::ICallback
{
    char mFilename[256];
    eastl::vector<eastl::intrusive_ptr<NodeBase>,eastl::allocator> mStack;
    eastl::intrusive_ptr<TransferableBehaviour> mRootBehaviour;

public:
    BehaviourParser(StateGraph::State *parentState);

    virtual ~BehaviourParser();

    eastl::intrusive_ptr<TransferableBehaviour> Parse(const char *filename);

    virtual void StartDocument();

    virtual void EndDocument();

    virtual void StartElement(const char *name, unsigned int namelen, const rw::core::xml::Attribute *attributes, unsigned int attributeCount);

    virtual void EndElement(const char *name, unsigned int namelen);

    virtual void Cdata(const char *data, unsigned int datalen);

    virtual unsigned int GetErrorCount() const;

    virtual void Characters(const char *characters, unsigned int charLen);
};

} // namespace BehaviourGraph

#endif // STATE_TRANSFERABLE_BEHAVIOURPARSER_H
