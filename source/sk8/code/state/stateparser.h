// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGraph::Parser: the XML parser of the state files.

#ifndef STATE_STATEPARSER_H
#define STATE_STATEPARSER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "StateState.h"
#include "rw/core/xml/xml.h"
#include "rw/core/xml/parser.h"

namespace StateGraph {

class XMLAttributeMap;

/// Builds a State tree from a state file (the XML callbacks of the rwxml parser). Parse(filename, attributes) checks the
/// name (under 256 characters), copies it to mFilename with the slashes converted (ConvertSlashes), derives the root path
/// from its directory when none is set, reads the file wrapped in <stategraph> tags, replaces "$name$" parameters by the
/// values of attributes when it has any, and runs the XML parser with this object as the callback; the elements are pushed
/// on mStack as Base objects below mParentState and the parsed state (mRootState) is returned.
class Parser : public rw::core::xml::ICallback
{
    eastl::intrusive_ptr<State> mParentState;
    eastl::intrusive_ptr<State> mRootState;
    eastl::vector<eastl::intrusive_ptr<Base>,eastl::allocator> mStack;
    char mFilename[256];
    char mRootPath[256];

public:
    Parser(State *parentState, const char *rootPath);

    virtual ~Parser();

    eastl::intrusive_ptr<State> Parse(const char *filename, const XMLAttributeMap *attributes);

    virtual void StartDocument();

    virtual void EndDocument();

    virtual void StartElement(const char *name, unsigned int namelen, const rw::core::xml::Attribute *attributes, unsigned int attributeCount);

    virtual void EndElement(const char *name, unsigned int namelen);

    virtual void Cdata(const char *data, unsigned int datalen);

    virtual unsigned int GetErrorCount() const;

    virtual void Characters(const char *characters, unsigned int charLen);

private:
    static void ConvertSlashes(char *str);
};

} // namespace StateGraph

#endif // STATE_STATEPARSER_H
