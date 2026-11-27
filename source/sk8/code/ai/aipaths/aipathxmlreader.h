// (c) Electronic Arts. All Rights Reserved.

/// \file
/// XmlReader: reads an AI path from its XML file.

#ifndef AI_AIPATHS_AIPATHXMLREADER_H
#define AI_AIPATHS_AIPATHXMLREADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "util/sk8xmlparser.h"

namespace Sk8 {
namespace AIPath {

class CompressedPositionVector;
class CompressedQuaternion;
class Node;
class Path;

} // namespace AIPath
} // namespace Sk8

namespace rw {
namespace core {
namespace xml {

struct Attribute;

} // namespace xml
} // namespace core
} // namespace rw

namespace Sk8 {
namespace AIPath {

/// Reader of the AI path XML files: an XmlParser whose callbacks build a Path from an ai path element (version number
/// checked, expected node count), its nodes and the extended node data (compressed positions and quaternions given as
/// hex strings); Parse returns the path and GetErrorCount the number of errors found.
class XmlReader : public Sk8::XmlParser
{
    const char *mFilename;
    Path *mCurrentPath;
    int mVersionNumber;
    unsigned int mErrorCount;
    int mExpectedNodeCount;
    int mNodeCount;
    int mCurrentNodeIndex;

public:
    XmlReader();

    Path *Parse(const char *filename);

    virtual void StartDocument();

    virtual void EndDocument();

    virtual void StartElement(const char *name, unsigned int namelen, const rw::core::xml::Attribute *attributes, unsigned int attributeCount);

    virtual void EndElement(const char *name, unsigned int namelen);

    virtual void Cdata(const char *data, unsigned int datalen);

    virtual unsigned int GetErrorCount() const;

    virtual void Characters(const char *characters, unsigned int charLen);

    static unsigned char HexCharToUInt8(char hexChar);

    static unsigned char HexPairToUInt8(char hexA, char hexB);

    static unsigned int ParseHexString(const char *hexString, int hexLength, unsigned char *outArray, int arrayLength);

private:
    Node *GetCurrentNode();

    bool CheckVersionNumber(const rw::core::xml::Attribute *attributes, unsigned int attributeCount);

    void ParseAiPath(const rw::core::xml::Attribute *attributes, unsigned int attributeCount);

    void ParseNode(const rw::core::xml::Attribute *attributes, unsigned int attributeCount);

    void ParseExtendedNodeData(const rw::core::xml::Attribute *attributes, unsigned int attributeCount);
};

// Read an attribute value of the element: a compressed position vector, a compressed quaternion, a float or an int.
void GetCompressedVector3(const rw::core::xml::Attribute *attributes, unsigned int attributeCount, CompressedPositionVector &outVector);

void GetCompressedQuaternion(const rw::core::xml::Attribute *attributes, unsigned int attributeCount, CompressedQuaternion &outQuaternion);

float GetFloat(const rw::core::xml::Attribute *attributes, unsigned int attributeCount);

int GetInt(const rw::core::xml::Attribute *attributes, unsigned int attributeCount);

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_AIPATHXMLREADER_H
