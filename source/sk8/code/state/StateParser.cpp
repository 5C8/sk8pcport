// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGraph::Parser: builds the state graph of a state file (XML) through the rwxml parser callbacks.

#include "stateparser.h"

#include "statebehaviour.h"
#include "statecondition.h"
#include "stateexpressionoperator.h"
#include "statefactory.h"
#include "statenode.h"
#include "StateState.h"
#include "statetransition.h"
#include "statetransitionhook.h"
#include "XMLAttributeMap.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/singletons/thexallocator.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/print.h"

#include <string.h>

namespace StateGraph {

/// Limits of the "$name$" parameter replacement in Parser::Parse (the names its asserts use).
enum
{
    MAX_PARAM_LEN = 25,             ///< Parameter names are shorter than this.
    MAX_EXTRA_REPLACE_SIZE = 1024   ///< Characters the replaced text may grow by.
};

/// Spare zeroed bytes ReadFile allocates after the wrapped file.
enum { kReadFilePadding = 256 };

/// The factories the parser creates conditions, behaviours and transition hooks with.
typedef Factory<Condition, ExpressionOperator> tConditionFactory;
typedef SingletonHolder<tConditionFactory, DynamicMemorySingletonTypeTraits<tConditionFactory> > tConditionFactorySingleton;
typedef Factory<Behaviour, State> tBehaviourFactory;
typedef SingletonHolder<tBehaviourFactory, DynamicMemorySingletonTypeTraits<tBehaviourFactory> > tBehaviourFactorySingleton;
typedef Factory<TransitionHook, Transition> tTransitionHookFactory;
typedef SingletonHolder<tTransitionHookFactory, DynamicMemorySingletonTypeTraits<tTransitionHookFactory> > tTransitionHookFactorySingleton;

/**
  \brief Loads a file as a string wrapped in two others: pre + file + post, terminated, in a zeroed
         state graph block with kReadFilePadding spare bytes.
  \param filename  The file.
  \param pre       Text put before the file's content.
  \param post      Text put after it.
  \param sizeOut   Receives the size of the returned block.
  \return          The block (delete[] it).
*/
// 0x82FED088
#line 22
static const char *ReadFile(const char *filename, const char *pre, const char *post, int &sizeOut)
{
    // The file is loaded from the state graph heap.
    unsigned int file_size;
    const char *file = static_cast<const char *>(SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get().SyncLoad(filename, &file_size, 0, 16, &TheXAllocator::Get().GetCoreAllocator(kMemCategory_StateGraph)));
    XCORE_ASSERT_MSG(file != NULL, "StateGraph::Parser: Cant open file %s!!!\n", filename);

    const unsigned int preLength = strlen(pre);
    const unsigned int postLength = strlen(post);

    const int bufferSize = preLength + postLength + file_size + kReadFilePadding;
    char *buffer = new (kMemCategory_StateGraph, "ReadFile", 0) char[bufferSize];
    rw::core::stdc::MemClear(buffer, bufferSize);
    strcpy(buffer, pre);

    rw::core::stdc::MemCopy(buffer + strlen(buffer), file, file_size);

    strcat(buffer, post);

    // The block is zeroed, so the copied file needs no terminator of its own before post is
    // appended.
    delete file;


    sizeOut = bufferSize;
    return buffer;
}

/**
  \brief A parser that builds below parentState, with includes looked up in rootPath.
  \param parentState  The state the parsed top-level states go below (NULL for a whole graph).
  \param rootPath     Directory of included files (with its final slash); NULL: the directory of
                      the parsed file.
*/
// 0x82FEFEF0
Parser::Parser(State *parentState, const char *rootPath)
{
    mParentState = parentState;
    rw::core::stdc::MemClear(mFilename, sizeof(mFilename));
    rw::core::stdc::MemClear(mRootPath, sizeof(mRootPath));
    if (rootPath != NULL)
    {
        rw::core::stdc::StringCopy(mRootPath, rootPath);
    }
}

/**
  \brief Releases the element stack and the states.
*/
// 0x82FEFFA0
Parser::~Parser()
{
}

/**
  \brief Turns the backslashes of a path into slashes, in place.
  \param str  The path.
*/
// 0x82FE5538
void Parser::ConvertSlashes(char *str)
{
    char *slash = rw::core::stdc::FindFirstCharInString(str, '\\');
    while (slash != NULL)
    {
        *slash = '/';
        slash = rw::core::stdc::FindFirstCharInString(str, '\\');
    }
}

/**
  \brief Parses a state file: reads it wrapped in <stategraph> tags, replaces each "$name$" by the
         value of the attribute name when attributes has more than the file name, and runs the XML
         parser over it with this object as the callback.
  \param filename    The file (shorter than xcore::kMaxFilenameSize). Without a root path, its
                     directory becomes the root path of includes.
  \param attributes  The <include> element's attributes when the file is included, else NULL.
  \return            The root state of the file (its first top-level state).
*/
// 0x82FED2F8
#line 87
eastl::intrusive_ptr<State> Parser::Parse(const char *filename, const XMLAttributeMap *attributes)
{
    XCORE_ASSERT(rw::core::stdc::StringLength(filename) < static_cast<int>(xcore::kMaxFilenameSize));
    rw::core::stdc::StringCopy(mFilename, filename);
    ConvertSlashes(mFilename);

    // Without a root path, includes are found next to the file.
    if (mRootPath[0] == '\0')
    {
        // The root path is the file name up to its last slash, slash
        // included.
        char *rootEnd = rw::core::stdc::FindLastCharInString(mFilename, '/');
        XCORE_ASSERT(rootEnd);
        const int rootLength = rootEnd - mFilename;
        rw::core::stdc::MemCopy(mRootPath, mFilename, rootLength);
        mRootPath[rootLength] = '/';
        mRootPath[rootLength + 1] = '\0';
    }

    static const char pre[] = "<stategraph>\n";
    static const char post[] = "</stategraph>\n";
    int buffSize = 0;
    const char *data = ReadFile(mFilename, pre, post, buffSize);
    XCORE_ASSERT(data);

    // An included file gets its parameters replaced (the first attribute is the file name).
    if (attributes != NULL && attributes->GetSize() > 1)
    {
        // The values may be longer than the parameter names they replace: the copy has
        // MAX_EXTRA_REPLACE_SIZE more bytes.
        char param[MAX_PARAM_LEN];
        char *dataReplaced = new (kMemCategory_StateGraph, "Parser::Parse", 0) char[buffSize + MAX_EXTRA_REPLACE_SIZE];

        // dataReplacedHead: end of the replaced text so far; tail: the source text not copied yet.
        char *dataReplacedHead = dataReplaced;
        const char *tail = data;

        const char *replaceStart = rw::core::stdc::FindFirstCharInString(tail, '$');
        while (replaceStart != NULL)
        {
            // Copy the text up to the parameter.
            const int copyAmount = replaceStart - tail;
            rw::core::stdc::MemCopy(dataReplacedHead, tail, copyAmount);
            dataReplacedHead += copyAmount;

            // Read the parameter name, up to the closing $.
            const char *replaceEnd = rw::core::stdc::FindFirstCharInString(replaceStart + 1, '$');
            XCORE_ASSERT_MSG(replaceEnd != NULL, "Replace parameters should be surrounded by $");
            const int replaceParamLength = replaceEnd - replaceStart - 1;
            XCORE_ASSERT(replaceParamLength < MAX_PARAM_LEN);
            rw::core::stdc::MemCopy(param, replaceStart + 1, replaceParamLength);
            param[replaceParamLength] = '\0';

            // Copy the attribute's value in its place.
            XCORE_ASSERT(attributes->HasAttribute(param));
            const char *replaceWith = attributes->GetString(param);


            const int replaceWithLength = rw::core::stdc::StringLength(replaceWith);
            XCORE_ASSERT((dataReplacedHead - dataReplaced) + replaceWithLength < buffSize + MAX_EXTRA_REPLACE_SIZE);
            rw::core::stdc::MemCopy(dataReplacedHead, replaceWith, replaceWithLength);
            dataReplacedHead += replaceWithLength;

            // Go on after the closing $.
            tail = replaceEnd + 1;
            replaceStart = rw::core::stdc::FindFirstCharInString(tail, '$');
        }
        XCORE_ASSERT(static_cast<int>((dataReplacedHead - dataReplaced) + rw::core::stdc::StringLength(tail)) < buffSize + MAX_EXTRA_REPLACE_SIZE);
        rw::core::stdc::StringCopy(dataReplacedHead, tail);


        rw::core::xml::Parser parser(this);
        parser.Parse(dataReplaced);
        delete[] dataReplaced;
    }
    else
    {
        rw::core::xml::Parser parser(this);
        parser.Parse(data);
    }

    delete[] data;

    return mRootState;
}

/**
  \brief Starts a document: no root state yet.
*/
// 0x82FED738
#line 173
void Parser::StartDocument()
{
    mRootState = NULL;
}

/**
  \brief Ends a document: every element is closed; a top-level graph (no parent state) is processed.
*/
// 0x82FE8C90
#line 178
void Parser::EndDocument()
{
    XCORE_ASSERT(mStack.empty());

    if (mParentState == NULL)
    {
        mRootState->Process();
    }
}

/**
  \brief Starts an element: creates the graph object it names below the innermost open element (the
         parent state for the file's top level) and pushes it on mStack. state, transition and
         expression are built here; condition, behaviour and hook come from their factories by the
         "name" attribute; param adds its attributes to the parent; include parses another file
         below the parent state.
  \param name            The element name (not terminated).
  \param namelen         Its length.
  \param attributes      The element's attributes.
  \param attributeCount  Their number.
*/
// 0x830832C8
#line 188
void Parser::StartElement(const char *name, unsigned int namelen, const rw::core::xml::Attribute *attributes, unsigned int attributeCount)
{
    // The parser's element name is not terminated: copy it.
    eastl::string name2(name, name + namelen);
    XMLAttributeMap attr(attributes, attributeCount);

    // The <stategraph> wrapper ReadFile adds is no graph object.
    if (name2 == "stategraph")
        return;

    // The element's parent: the innermost open element, or the parser's parent state at the top level.
    Base *parent;
    Node *parentNode = NULL;
    State *parentState = NULL;
    Transition *parentTransition = NULL;
    if (!mStack.empty())
    {
        parent = mStack.back().get();
        parentNode = NodeCast(parent);
        parentState = StateCast(parent);
        parentTransition = TransitionCast(parent);
    }
    else
    {
        parent = mParentState.get();
        parentState = mParentState.get();
    }

    // The new graph object (none for param and unknown elements).
    eastl::intrusive_ptr<Base> newNode;

    if (name2 == "state")
    {
        eastl::intrusive_ptr<State> state = new State(parentState, attr);
        newNode = state;

        // The file's first top-level state is its root.
        if (mRootState == NULL)
            mRootState = state;
    }
    else if (name2 == "transition")
    {
        XCORE_ASSERT(parentState);
        eastl::intrusive_ptr<Transition> transition = new Transition(parentState, attr);
        newNode = transition;
    }
    else if (name2 == "expression")
    {
        XCORE_ASSERT(parent);
        if (parent->CastToState() != NULL || parent->CastToTransition() != NULL)
        {
            eastl::intrusive_ptr<ExpressionOperator> expression = new ExpressionOperator(parentNode, attr);
            newNode = expression;
        }
        else
        {
            XCORE_ASSERT(parent->CastToExpressionOperator());
            eastl::intrusive_ptr<ExpressionOperator> expression = new ExpressionOperator(parent->CastToExpressionOperator(), attr);
            newNode = expression;
        }
    }
    else if (name2 == "condition")
    {
        XCORE_ASSERT(parent);
        XCORE_ASSERT(parent->CastToExpressionOperator());
        eastl::intrusive_ptr<Condition> condition = tConditionFactorySingleton::Instance().Create(parent->CastToExpressionOperator(), attr);
        newNode = condition;
    }
    else if (name2 == "behaviour")
    {
        XCORE_ASSERT(parentState);
        eastl::intrusive_ptr<Behaviour> behaviour = tBehaviourFactorySingleton::Instance().Create(parentState, attr);
        newNode = behaviour;
    }
    else if (name2 == "param")
    {
        if (parent != NULL)
        {
            parent->AddParam(attr);
        }
    }
    else if (name2 == "hook")
    {
        XCORE_ASSERT(parentTransition);
        eastl::intrusive_ptr<TransitionHook> hook = tTransitionHookFactorySingleton::Instance().Create(parentTransition, attr);
        newNode = hook;
    }
    else if (name2 == "include")
    {
        XCORE_ASSERT(attr.HasAttribute("filename"));
        const char *filename = attr.GetString("filename");
        XCORE_ASSERT(filename);
        XCORE_ASSERT(parentState);
        // The file is named relative to the root path; its states go below the parent state.
        char pathConvertBuffer[256];
        rw::core::stdc::StringCopy(pathConvertBuffer, mRootPath);
        rw::core::stdc::StringCat(pathConvertBuffer, filename);
        ConvertSlashes(pathConvertBuffer);

        Parser parser(parentState, mRootPath);
        eastl::intrusive_ptr<State> state = parser.Parse(pathConvertBuffer, &attr);
        newNode = state;

        // An included file at the top level gives the root state.
        if (mRootState == NULL)
            mRootState = state;
    }
    else
    {
        XCORE_PRINT("State", "Unknown: %s\n", name2.c_str());
    }

    mStack.push_back(newNode);
}

/**
  \brief Ends an element: pops the entry StartElement pushed for it.
  \param name     The element name (not terminated).
  \param namelen  Its length.
*/
// 0x82FF1A68
void Parser::EndElement(const char *name, unsigned int namelen)
{
    eastl::string name2(name, name + namelen);

    // The <stategraph> wrapper pushed nothing.
    if (name2 != "stategraph")
        mStack.pop_back();
}

/**
  \brief CDATA sections are ignored.
*/
// 0x82FE55B8
void Parser::Cdata(const char *data, unsigned int datalen)
{
}

/**
  \brief The parser reports no errors.
  \return  0.
*/
// 0x82FE55C0
unsigned int Parser::GetErrorCount() const
{
    return 0;
}

/**
  \brief Character data is ignored.
*/
// 0x82FE55D0
void Parser::Characters(const char *characters, unsigned int charLen)
{
}

} // namespace StateGraph
