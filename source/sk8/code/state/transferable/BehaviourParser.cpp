// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BehaviourGraph::BehaviourParser: builds a transferable behaviour graph from a behaviour file (XML)
/// through the rwxml parser callbacks; BehaviourGraph::XMLAttributeMap, its element attributes.

#include "behaviourparser.h"

#include "transfercondition.h"
#include "transferexpressionoperator.h"
#include "rw/core/stdc/string.h"
#include "rw/core/xml/parser.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/singletons/thexallocator.h"
#include "scaffold/util/singletonholder.h"
#include "state/statefactory.h"
#include "state/StateState.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/print.h"

#include <stdlib.h>
#include <string.h>

namespace BehaviourGraph {

/// Spare zeroed bytes ReadFile allocates after the wrapped file.
enum { kReadFilePadding = 256 };

/// The factories the parser creates conditions and behaviour plugins with.
typedef StateGraph::Factory<TransferCondition, TransferExpression> tTransferConditionFactory;
typedef SingletonHolder<tTransferConditionFactory, DynamicMemorySingletonTypeTraits<tTransferConditionFactory> > tTransferConditionFactorySingleton;
typedef StateGraph::Factory<TransferableBehaviour, NodeBase> tTransferableBehaviourFactory;
typedef SingletonHolder<tTransferableBehaviourFactory, DynamicMemorySingletonTypeTraits<tTransferableBehaviourFactory> > tTransferableBehaviourFactorySingleton;

/**
  \brief Loads a file as a string wrapped in two others: pre + file + post, terminated, in a zeroed
         living world block with kReadFilePadding spare bytes.
  \param filename  The file.
  \param pre       Text put before the file's content.
  \param post      Text put after it.
  \return          The block (delete[] it).
*/
// 0x82FED8D8
#line 27
static const char *ReadFile(const char *filename, const char *pre, const char *post)
{
    // The file is loaded from the living world heap.
    unsigned int file_size;
    const char *file_data = static_cast<const char *>(SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get().SyncLoad(filename, &file_size, 1, 16, &TheXAllocator::Get().GetCoreAllocator(kMemCategory_LivingWorld)));
    XCORE_ASSERT(file_data);

    const unsigned int preLength = strlen(pre);
    const unsigned int postLength = strlen(post);

    const unsigned int bufferSize = preLength + postLength + file_size + kReadFilePadding;
    char *buffer = new (kMemCategory_LivingWorld, __FUNCTION__, 1) char[bufferSize];
    rw::core::stdc::MemClear(buffer, bufferSize);
    strcpy(buffer, pre);

    rw::core::stdc::MemCopy(buffer + strlen(buffer), file_data, file_size);

    strcat(buffer, post);

    // The block is zeroed, so the copied file needs no terminator of its own before post is
    // appended.
    delete file_data;

    return buffer;
}

/// The attributes of one XML element of a behaviour file (rw::core::xml::Attribute name/value pairs,
/// copied into a string hash map), read by the behaviour graph nodes and factories through IAttributeMap.
/// GetString and GetFloat without a default value assert that the attribute exists; GetBool reads
/// "true" or "false".
class XMLAttributeMap : public IAttributeMap
{
    typedef eastl::hash_map<eastl::basic_string<char,eastl::allocator>,eastl::basic_string<char,eastl::allocator>,eastl::hash<eastl::basic_string<char,eastl::allocator> >,eastl::equal_to<eastl::basic_string<char,eastl::allocator> >,eastl::allocator,0> Map;
    Map mMap;

public:
    // The members sit on the lines the PDB gives them (the asserts report __LINE__).
#line 57
    virtual ~XMLAttributeMap() {}
    XMLAttributeMap(const rw::core::xml::Attribute *attributes, unsigned int attributeCount)
    {
        // The parser's names and values point into the document and are not terminated: copy them.
        for (unsigned int i = 0; i < attributeCount; ++i)
        {
            // A later attribute of the same name replaces the earlier one.
            eastl::string name(attributes[i].name, attributes[i].name + attributes[i].nameLen);
            eastl::string value(attributes[i].value, attributes[i].value + attributes[i].valueLen);
            mMap[name] = value;
        }
    }

    virtual bool HasAttribute(const char *name) const
    {
        // Looked up by the C string (find_as), without a temporary key string.
        Map::const_iterator iter = mMap.find_as(name);
        return iter != mMap.end();
    }

    /// The attribute's value: defvalue when the element does not have it; the one-argument form
    /// asserts then and returns NULL.
    virtual const char *GetString(const char *name, const char *defvalue) const
    {

        Map::const_iterator iter = mMap.find_as(name);
        if (iter != mMap.end())
            return iter->second.c_str();
        return defvalue;
    }

    virtual const char *GetString(const char *name) const
    {
        const char *value = GetString(name, NULL);
        if (value == NULL)
        {
            XCORE_ASSERT(0);
            return NULL;
        }
        return value;
    }

    virtual bool GetBool(const char *name, bool defvalue) const
    {
        const char *value = GetString(name, NULL);
        if (value != NULL)
        {
            if (strcmp(value, "true") == 0)
                return true;
            if (strcmp(value, "false") == 0)
                return false;
            XCORE_ASSERT(0);
        }
        return defvalue;
    }

    virtual float GetFloat(const char *name) const
    {
        const char *value = GetString(name);
        if (value != NULL)
        {
            return static_cast<float>(atof(value));
        }
        XCORE_ASSERT(0);
        return 0.0f;
    }

    virtual float GetFloat(const char *name, float defvalue) const
    {
        const char *value = GetString(name, NULL);
        if (value != NULL)
            return static_cast<float>(atof(value));
        return defvalue;
    }
};

/**
  \brief An empty parser.
  \param parentState  Unused.
*/
// 0x82FF00F0
BehaviourParser::BehaviourParser(StateGraph::State *parentState)
{
}

/**
  \brief Releases the root behaviour and the element stack.
*/
// 0x82FF0130
BehaviourParser::~BehaviourParser()
{
}

/**
  \brief Parses a behaviour file: reads it wrapped in <BehaviourSource> tags and runs the XML
         parser over it with this object as the callback.
  \param filename  The file.
  \return          The file's first behaviour plugin.
*/
// 0x82FEDB30
#line 152
eastl::intrusive_ptr<TransferableBehaviour> BehaviourParser::Parse(const char *filename)
{
    strcpy(mFilename, filename);

    static const char pre[] = "<BehaviourSource>\n";
    static const char post[] = "</BehaviourSource>\n";
    const char *data = ReadFile(filename, pre, post);
    XCORE_ASSERT(data);

    rw::core::xml::Parser parser(this);
    parser.Parse(data);

    delete[] data;

    return mRootBehaviour;
}

/**
  \brief Starts a document: no root behaviour yet.
*/
// 0x82FEDC30
#line 169
void BehaviourParser::StartDocument()
{
    mRootBehaviour = NULL;
}

/**
  \brief Ends a document: every element is closed.
*/
// 0x82FE9410
#line 174
void BehaviourParser::EndDocument()
{
    XCORE_ASSERT(mStack.empty());
}

/**
  \brief Starts an element: creates the node it names below the innermost open element and pushes
         it on mStack. TransferExpression builds an expression operator; TransferCondition and
         BehaviourPlugin come from their factories by the "name" attribute (the first plugin is the
         root behaviour).
  \param name            The element name (not terminated).
  \param namelen         Its length.
  \param attributes      The element's attributes.
  \param attributeCount  Their number.
*/
// 0x83088388
#line 184
void BehaviourParser::StartElement(const char *name, unsigned int namelen, const rw::core::xml::Attribute *attributes, unsigned int attributeCount)
{
    // The parser's element name is not terminated: copy it.

    eastl::string name2(name, name + namelen);
    XMLAttributeMap attr(attributes, attributeCount);

    // The <BehaviourSource> wrapper ReadFile adds is no graph node.
    if (name2 == "BehaviourSource")
        return;

    // The element's parent: the innermost open element (none at the top level).
    NodeBase *parent = NULL;
    // The new node (none for unknown elements).
    eastl::intrusive_ptr<NodeBase> newNode;
    if (!mStack.empty())
    {
        eastl::intrusive_ptr<NodeBase> parentBase = mStack.back();
        parent = parentBase.get();
    }

    // TransferCondition below is tested with "if", not "else if": a TransferExpression element also
    // ends in the final else and is reported as unknown (binary behaviour, kept).
#line 218
    if (name2 == "TransferExpression")
    {
        XCORE_ASSERT(parent);
        if (parent->CastToExpressionOperator() != NULL)
        {
            eastl::intrusive_ptr<TransferExpressionOperator> expression = new (kMemCategory_LivingWorld, "TransferExpressionOperator", 1) TransferExpressionOperator(parent->CastToExpressionOperator(), attr);
            newNode = expression;
        }
        else
        {
            eastl::intrusive_ptr<TransferExpressionOperator> expression = new (kMemCategory_LivingWorld, "TransferExpressionOperator", 1) TransferExpressionOperator(parent);
            newNode = expression;
        }
    }
    if (name2 == "TransferCondition")
    {
        XCORE_ASSERT(parent);
        XCORE_ASSERT(parent->CastToExpressionOperator());

        eastl::intrusive_ptr<TransferCondition> condition = tTransferConditionFactorySingleton::Instance().Create(parent->CastToExpressionOperator(), attr);
        newNode = condition;
    }
    else if (name2 == "BehaviourPlugin")
    {
        // The file's first plugin is its root behaviour.
        eastl::intrusive_ptr<TransferableBehaviour> behaviour = tTransferableBehaviourFactorySingleton::Instance().Create(parent, attr);
        newNode = behaviour;
        if (mRootBehaviour == NULL)
        {
            mRootBehaviour = behaviour;
        }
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
// 0x82FF1DF8
void BehaviourParser::EndElement(const char *name, unsigned int namelen)
{
    eastl::string name2(name, name + namelen);

    // The <BehaviourSource> wrapper pushed nothing.
    if (name2 != "BehaviourSource")
        mStack.pop_back();
}

/**
  \brief CDATA sections are ignored.
*/
// 0x82FE59A8
void BehaviourParser::Cdata(const char *data, unsigned int datalen)
{
}

/**
  \brief The parser reports no errors.
  \return  0.
*/
// 0x82FE59B0
unsigned int BehaviourParser::GetErrorCount() const
{
    return 0;
}

/**
  \brief Character data is ignored.
*/
// 0x82FE59C0
void BehaviourParser::Characters(const char *characters, unsigned int charLen)
{
}

} // namespace BehaviourGraph
