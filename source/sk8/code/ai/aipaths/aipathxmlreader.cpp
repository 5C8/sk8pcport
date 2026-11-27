// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Reader of the AI path XML files: builds a Path from its AiPath, Node and ExtendedNodeData elements.

#include "aipathxmlreader.h"

#include "aipath.h"
#include "aipathdebug.h"
#include "aipathnode.h"
#include "extendednodedata.h"
#include "score/score2/types/publictypes.h"
#include "score/trickscoringsettings.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

namespace Sk8 {
namespace AIPath {

#line 18
static cVarBoolRef kbEnablePathVersionUpdating("AI_Path", "kbEnablePathVersionUpdating", "Enable Path Version Updating", false, NULL);

// 0x828135A0
#line 28
XmlReader::XmlReader()
    : mFilename(NULL)
    , mCurrentPath(NULL)
    , mVersionNumber(0)
    , mErrorCount(0)
    , mExpectedNodeCount(0)
    , mNodeCount(0)
    , mCurrentNodeIndex(0)
#line 29
{
}

/**
    \brief Reads an AI path file.
    \param filename  The file to read.
    \return          The path read (the caller owns it), or NULL if the file had no valid path.
*/
// 0x82813640
#line 33
Path *XmlReader::Parse(const char *filename)
{
    Path *path = NULL;
    mFilename = filename;

    if (XmlParser::Parse(filename) && (mCurrentPath != NULL))
    {
        mCurrentPath->AddPathStatistics();
        path = mCurrentPath;
        mCurrentPath = NULL;
    }

#line 50
    XCORE_ASSERT(mCurrentPath == 0);
    mFilename = NULL;
    return path;
}

// 0x827F60F0
#line 57
void XmlReader::StartDocument()
{
    XCORE_ASSERT(mCurrentPath == 0);
    mExpectedNodeCount = 0;
    mNodeCount = 0;
    mCurrentNodeIndex = 0;
}

/**
    \brief Checks, unless an error was found, that the document made a path with all its nodes.
*/
// 0x827F6168
#line 67
void XmlReader::EndDocument()
{
    // An error stops the parse; the checks only hold for a complete document.
    if (mErrorCount > 0)
    {
        return;
    }

#line 75
    XCORE_ASSERT(mCurrentPath != 0);
    XCORE_ASSERT(mNodeCount == mExpectedNodeCount);
}

/**
    \brief Reads a compressed position vector from x, y and z attributes.
    \param attributes      The element's attributes.
    \param attributeCount  The number of attributes (3).
    \param outVector       Receives the vector.
*/
// 0x828136D8
#line 80
void GetCompressedVector3(const rw::core::xml::Attribute *attributes, unsigned int attributeCount, CompressedPositionVector &outVector)
{
    XCORE_ASSERT(attributeCount == 3);
    XCORE_ASSERT(0 == strncmp("x", attributes[0].name, attributes[0].nameLen));
    XCORE_ASSERT(0 == strncmp("y", attributes[1].name, attributes[1].nameLen));
    XCORE_ASSERT(0 == strncmp("z", attributes[2].name, attributes[2].nameLen));

    rw::math::vpu::Vector3 vector3 = rw::math::vpu::GetVector3_Zero();
    vector3.SetX(rw::core::stdc::ConvertAToF(attributes[0].value));
    vector3.SetY(rw::core::stdc::ConvertAToF(attributes[1].value));
    vector3.SetZ(rw::core::stdc::ConvertAToF(attributes[2].value));
    outVector = vector3;
}

/**
    \brief Reads a compressed quaternion from x, y, z and w attributes; asserts that the quaternion it
           packs to is still of unit length.
    \param attributes      The element's attributes.
    \param attributeCount  The number of attributes (4).
    \param outQuaternion   Receives the quaternion.
*/
// 0x82813878
#line 99
void GetCompressedQuaternion(const rw::core::xml::Attribute *attributes, unsigned int attributeCount, CompressedQuaternion &outQuaternion)
{
    XCORE_ASSERT(attributeCount == 4);
    XCORE_ASSERT(0 == strncmp("x", attributes[0].name, attributes[0].nameLen));
    XCORE_ASSERT(0 == strncmp("y", attributes[1].name, attributes[1].nameLen));
    XCORE_ASSERT(0 == strncmp("z", attributes[2].name, attributes[2].nameLen));
    XCORE_ASSERT(0 == strncmp("w", attributes[3].name, attributes[3].nameLen));

    rw::math::vpu::Quaternion quaternion = rw::math::vpu::GetQuaternion_Zero();
    quaternion.SetX(rw::core::stdc::ConvertAToF(attributes[0].value));
    quaternion.SetY(rw::core::stdc::ConvertAToF(attributes[1].value));
    quaternion.SetZ(rw::core::stdc::ConvertAToF(attributes[2].value));
    quaternion.SetW(rw::core::stdc::ConvertAToF(attributes[3].value));
    outQuaternion = quaternion;

    const rw::math::vpu::Quaternion unCompressedQuat = outQuaternion;
#line 123
    XCORE_ASSERT_MSG(rw::math::vpu::Abs(rw::math::vpu::Magnitude(unCompressedQuat) - rw::math::vpu::GetVecFloat_One()) < rw::math::vpu::VecFloat(0.01f), "Quaternion must be of unit length (%0.5f, %0.5f, %0.5f, %0.5f)", static_cast<float>(unCompressedQuat.GetX()), static_cast<float>(unCompressedQuat.GetY()), static_cast<float>(unCompressedQuat.GetZ()), static_cast<float>(unCompressedQuat.GetW()));
}

/**
    \brief Reads a float from a value attribute.
    \param attributes      The element's attributes.
    \param attributeCount  The number of attributes (1).
    \return                The value.
*/
// 0x827F6218
#line 131
float GetFloat(const rw::core::xml::Attribute *attributes, unsigned int attributeCount)
{
    XCORE_ASSERT(attributeCount == 1);
    XCORE_ASSERT(0 == strncmp("value", attributes[0].name, attributes[0].nameLen));
    return rw::core::stdc::ConvertAToF(attributes[0].value);
}

/**
    \brief Reads an int from a value attribute.
    \param attributes      The element's attributes.
    \param attributeCount  The number of attributes (1).
    \return                The value.
*/
// 0x827F62C8
#line 142
int GetInt(const rw::core::xml::Attribute *attributes, unsigned int attributeCount)
{
    XCORE_ASSERT(attributeCount == 1);
    XCORE_ASSERT(0 == strncmp("value", attributes[0].name, attributes[0].nameLen));
    return rw::core::stdc::ConvertAToI(attributes[0].value);
}

/**
    \brief Gets the node being read.
    \return  The node.
*/
// 0x827F6378
#line 153
Node *XmlReader::GetCurrentNode()
{
    XCORE_ASSERT(mCurrentPath != 0);
    XCORE_ASSERT((mCurrentNodeIndex >= 0) && (mCurrentNodeIndex < mExpectedNodeCount));
    return mCurrentPath->GetNode(mCurrentNodeIndex);
}

/**
    \brief Reads the file's version number; a version out of the supported range is an error.
    \param attributes      The AiPath element's attributes (VersionNumber first).
    \param attributeCount  The number of attributes.
    \return                True if the version is supported.
*/
// 0x827F6430
#line 162
bool XmlReader::CheckVersionNumber(const rw::core::xml::Attribute *attributes, unsigned int attributeCount)
{
    XCORE_ASSERT(attributeCount >= 1);
    XCORE_ASSERT(0 == strncmp("VersionNumber", attributes[0].name, attributes[0].nameLen));
    mVersionNumber = rw::core::stdc::ConvertAToI(attributes[0].value);

    if ((mVersionNumber >= Path::mMinVersionSupported) && (mVersionNumber <= Path::mMaxVersionSupported))
    {
        return true;
    }

#line 170
    XCORE_SPAM("[WARNING] AIPath '%s': version (%d) out of supported range (%d..%d)\n", mFilename, mVersionNumber, Path::mMinVersionSupported, Path::mMaxVersionSupported);
    ++mErrorCount;
    return false;
}

/**
    \brief Converts a hex digit (either case).
    \param hexChar  The digit.
    \return         Its value (0 for a character that is no hex digit, which asserts).
*/
// 0x827F6548
#line 179
unsigned char XmlReader::HexCharToUInt8(char hexChar)
{
    const char lowerHexChar = static_cast<char>(tolower(hexChar));

    if ((lowerHexChar >= 'a') && (lowerHexChar <= 'f'))
    {
        return static_cast<unsigned char>(lowerHexChar - 'a' + 10);
    }

    if ((lowerHexChar >= '0') && (lowerHexChar <= '9'))
    {
        return static_cast<unsigned char>(lowerHexChar - '0');
    }

#line 193
    XCORE_ASSERT(0);
    return 0;
}

/**
    \brief Converts two hex digits (high, then low) to a byte.
*/
// 0x827F6610
#line 198
unsigned char XmlReader::HexPairToUInt8(char hexA, char hexB)
{
    const unsigned char highNibble = HexCharToUInt8(hexA);
    const unsigned char lowNibble = HexCharToUInt8(hexB);
    return static_cast<unsigned char>((highNibble << 4) | (lowNibble & 0x0F));
}

/**
    \brief Converts a string of hex digit pairs to bytes.
    \param hexString    The hex digits.
    \param hexLength    The number of hex digits (a positive multiple of 2).
    \param outArray     Receives the bytes.
    \param arrayLength  The size of outArray.
    \return             The number of bytes written.
*/
// 0x827F6670
#line 207
unsigned int XmlReader::ParseHexString(const char *hexString, int hexLength, unsigned char *outArray, int arrayLength)
{
    XCORE_ASSERT_MSG((hexLength > 0) && ((hexLength & 1) == 0), "hexLength must be +ve multiple of 2");
    XCORE_ASSERT(hexLength <= (arrayLength*2));

    unsigned int byteCount = 0;

    for (int hexIndex = 0; hexIndex < hexLength; hexIndex += 2)
    {
        outArray[byteCount++] = HexPairToUInt8(hexString[hexIndex], hexString[hexIndex + 1]);
    }

    return byteCount;
}

/**
    \brief Reads the AiPath element: checks the version, then makes the path with its ID, node count and type.
    \param attributes      The element's attributes (VersionNumber, mNodeCount, mPathType, mID).
    \param attributeCount  The number of attributes (4).
*/
// 0x82833910
#line 222
void XmlReader::ParseAiPath(const rw::core::xml::Attribute *attributes, unsigned int attributeCount)
{
    if (CheckVersionNumber(attributes, attributeCount))
    {
#line 228
        XCORE_ASSERT(attributeCount == 4);
        XCORE_ASSERT(0 == strncmp("mNodeCount", attributes[1].name, attributes[1].nameLen));
        XCORE_ASSERT(0 == strncmp("mPathType", attributes[2].name, attributes[2].nameLen));
        XCORE_ASSERT(0 == strncmp("mID", attributes[3].name, attributes[3].nameLen));

        mExpectedNodeCount = rw::core::stdc::ConvertAToI(attributes[1].value);
        const EPathType pathType = static_cast<EPathType>(rw::core::stdc::ConvertAToI(attributes[2].value));

        // The ID is stored as a hex string of its bytes.
        unsigned char idBytes[16];
        const unsigned int idByteCount = ParseHexString(attributes[3].value, attributes[3].valueLen, idBytes, sizeof(idBytes));
        const AIPathID id(idBytes, idByteCount);

#line 244
        XCORE_ASSERT(mCurrentPath == 0);
        mCurrentPath = new (kMemCategory_AI, "AIPath", EA::Allocator::MEM_PERM) Path(id, mExpectedNodeCount, pathType);
    }
}

/**
    \brief Reads a Node element: the next node's event type, frame count and width.
    \param attributes      The element's attributes (mEventType, mFrameCountSinceLastNode, mNodeWidth).
    \param attributeCount  The number of attributes (3).
*/
// 0x827F6770
#line 259
void XmlReader::ParseNode(const rw::core::xml::Attribute *attributes, unsigned int attributeCount)
{
    XCORE_ASSERT(attributeCount == 3);

    XCORE_ASSERT(0 == strncmp("mEventType", attributes[0].name, attributes[0].nameLen));
    XCORE_ASSERT(0 == strncmp("mFrameCountSinceLastNode", attributes[1].name, attributes[1].nameLen));
    XCORE_ASSERT(0 == strncmp("mNodeWidth", attributes[2].name, attributes[2].nameLen));

    mCurrentNodeIndex = mNodeCount;
    Node *node = GetCurrentNode();
    node->mEventType = static_cast<unsigned char>(rw::core::stdc::ConvertAToI(attributes[0].value));
    node->mFrameCountSinceLastNode = static_cast<unsigned char>(rw::core::stdc::ConvertAToI(attributes[1].value));
    node->mNodeWidth = static_cast<unsigned char>(rw::core::stdc::ConvertAToI(attributes[2].value));
}

/**
    \brief Reads an ExtendedNodeData element into the current node: the trick type and scorable of a
           start-trick node, and whether the trajectory is valid.
    \param attributes      The element's attributes (mTrickType, mTrickIndex, mHasValidTrajectory).
    \param attributeCount  The number of attributes (3).
*/
// 0x82813BB0
#line 277
void XmlReader::ParseExtendedNodeData(const rw::core::xml::Attribute *attributes, unsigned int attributeCount)
{
    XCORE_ASSERT(attributeCount == 3);

    XCORE_ASSERT(0 == strncmp("mTrickType", attributes[0].name, attributes[0].nameLen));
    XCORE_ASSERT(0 == strncmp("mTrickIndex", attributes[1].name, attributes[1].nameLen));
    XCORE_ASSERT(0 == strncmp("mHasValidTrajectory", attributes[2].name, attributes[2].nameLen));

    Node *node = GetCurrentNode();
    node->SafeAllocateExtendedNodeData();

    if (node->GetEventType() == eNodeEventTypeStartTrick)
    {
        const Sk8::Score::ETrickType trickType = static_cast<Sk8::Score::ETrickType>(rw::core::stdc::ConvertAToI(attributes[0].value));

        if (trickType != Sk8::Score::eTrickTypeNone)
        {
            node->SetTrickType(trickType);
        }
        else
        {
#line 299
            AIPATH_WARNING(0, "AIPath '%s': tricktype == eTrickTypeNone for StartTrick node %d\n", mFilename, mCurrentNodeIndex);
        }

        node->mExtendedNodeData->mTrickScorable = static_cast<short>(rw::core::stdc::ConvertAToI(attributes[1].value));
    }

    node->mExtendedNodeData->SetHasValidTrajectory(rw::core::stdc::ConvertAToI(attributes[2].value) != 0);
}

/**
    \brief Reads an element: AiPath, Node and ExtendedNodeData start the path, a node and its extended
           data; the other elements are fields of the current node. Nothing is read once an error was found.
    \param name            The element name (not terminated).
    \param namelen         The length of name.
    \param attributes      The element's attributes.
    \param attributeCount  The number of attributes.
*/
// 0x82833AE8
#line 310
void XmlReader::StartElement(const char *name, unsigned int namelen, const rw::core::xml::Attribute *attributes, unsigned int attributeCount)
{
    if (mErrorCount == 0)
    {
        if (0 == strncmp("AiPath", name, namelen))
        {
            ParseAiPath(attributes, attributeCount);
        }
        else if (0 == strncmp("Node", name, namelen))
        {
            ParseNode(attributes, attributeCount);
        }
        else if (0 == strncmp("ExtendedNodeData", name, namelen))
        {
            ParseExtendedNodeData(attributes, attributeCount);
        }
        else if (0 == strncmp("TrickName", name, namelen))
        {
#line 328
            XCORE_ASSERT(attributeCount == 1);
            XCORE_ASSERT(0 == strncmp("value", attributes[0].name, attributes[0].nameLen));
            Node *node = GetCurrentNode();

            // The trick name wins over the stored trick index (the scorable) when both are known.
            if (node->GetEventType() == eNodeEventTypeStartTrick)
            {
                char trickName[64];
                unsigned int trickNameLength = attributes[0].valueLen;
                if (trickNameLength >= (sizeof(trickName) - 1))
                {
                    trickNameLength = sizeof(trickName) - 1;
                }

                rw::core::stdc::StringnCopy(trickName, attributes[0].value, trickNameLength);
                trickName[trickNameLength] = '\0';

                Sk8::Score::TrickScoringSettings trickInfo(trickName);

                if (trickInfo.IsValid())
                {
                    const Sk8::Score::EScorableID scorableID = trickInfo.GetScorableID();

                    if (scorableID != node->GetTrickScorable())
                    {
#line 348
                        XCORE_ASSERT_MSG(0, "AIPath '%s': trick index doesn't match name - updating trick '%s' from %d '%s' to %d '%s'\n", mFilename, trickName, node->GetTrickScorable(), Sk8::Score::GetScorableIDString(node->GetTrickScorable()), scorableID, Sk8::Score::GetScorableIDString(scorableID));
                        node->SetTrickScorable(scorableID);
                    }
                }
                else
                {
#line 360
                    AIPATH_WARNING(0, "AIPath '%s': trick '%s' not found - leaving trick index as %d '%s'\n", mFilename, trickName, node->GetTrickScorable(), Sk8::Score::GetScorableIDString(node->GetTrickScorable()));
                }
            }
        }
        else if (0 == strncmp("TrajectoryOffset", name, namelen))
        {
            GetCompressedVector3(attributes, attributeCount, GetCurrentNode()->mExtendedNodeData->mTrajectoryOffset);
        }
        else if (0 == strncmp("TrajectoryStartPos", name, namelen))
        {
            GetCompressedVector3(attributes, attributeCount, GetCurrentNode()->mExtendedNodeData->mTrajectoryStartPos);
        }
        else if (0 == strncmp("TrajectoryStartVel", name, namelen))
        {
            GetCompressedVector3(attributes, attributeCount, GetCurrentNode()->mExtendedNodeData->mTrajectoryStartVel);
        }
        else if (0 == strncmp("TrajectoryGravity", name, namelen))
        {
            GetCompressedVector3(attributes, attributeCount, GetCurrentNode()->mExtendedNodeData->mTrajectoryGravity);
        }
        else if (0 == strncmp("mPos", name, namelen))
        {
            GetCompressedVector3(attributes, attributeCount, GetCurrentNode()->mPos);
        }
        else if (0 == strncmp("mDirection", name, namelen))
        {
            GetCompressedVector3(attributes, attributeCount, GetCurrentNode()->mDirection);
        }
        else if (0 == strncmp("mBoardOrientation", name, namelen))
        {
            GetCompressedQuaternion(attributes, attributeCount, GetCurrentNode()->mBoardOrientation);
        }
        else if (0 == strncmp("mSkaterOrientation", name, namelen))
        {
            GetCompressedQuaternion(attributes, attributeCount, GetCurrentNode()->mSkaterOrientation);
        }
        else if (0 == strncmp("mTrickMetricPlayerYaw", name, namelen))
        {
            const float playerYaw = GetFloat(attributes, attributeCount);
            Node *node = GetCurrentNode();

            if (node->GetEventType() == eNodeEventTypeStartTrick)
            {
                node->SetTrickMetric(Sk8::Score::eTrickMetricTypePlayerYaw, playerYaw);
            }
        }
        else if (0 == strncmp("mTrickMetricPlayerPitch", name, namelen))
        {
            const float playerPitch = GetFloat(attributes, attributeCount);
            Node *node = GetCurrentNode();

            if (node->GetEventType() == eNodeEventTypeStartTrick)
            {
                node->SetTrickMetric(Sk8::Score::eTrickMetricTypePlayerPitch, playerPitch);
            }
        }
        else if (0 == strncmp("mIsBoardFlipped", name, namelen))
        {
            GetCurrentNode()->SetIsBoardFlipped(GetInt(attributes, attributeCount) != 0);
        }
        else if (0 == strncmp("mIsCrouched", name, namelen))
        {
            GetCurrentNode()->SetIsCrouched(GetInt(attributes, attributeCount) != 0);
        }
        else
        {
            char warningMessage[128];
#line 450
            XCORE_ASSERT(namelen < 64);
            sprintf(warningMessage, "Unexpected XML tag '%.*s'\n", namelen, name);

            // Binary bug, kept: the format has no %s for warningMessage, so the message itself is never printed.
#line 453
            AIPATH_WARNING(0, "AIPath '%s': ", mFilename, warningMessage);
        }
    }
}

/**
    \brief Ends an element: the AiPath element must have had all its nodes; a Node element moves on to the next node.
    \param name     The element name (not terminated).
    \param namelen  The length of name.
*/
// 0x827F68B0
#line 459
void XmlReader::EndElement(const char *name, unsigned int namelen)
{
    if (mErrorCount == 0)
    {
        if (0 == strncmp("AiPath", name, namelen))
        {
#line 465
            XCORE_ASSERT(mNodeCount == mExpectedNodeCount);
        }
        else if (0 == strncmp("Node", name, namelen))
        {
            mCurrentNodeIndex = -1;
            ++mNodeCount;
#line 473
            XCORE_ASSERT(mNodeCount <= mExpectedNodeCount);
        }
    }
}

// 0x827F69A0
#line 479
void XmlReader::Cdata(const char *data, unsigned int datalen)
{
}

// 0x827F69A8
#line 484
unsigned int XmlReader::GetErrorCount() const
{
    return mErrorCount;
}

// 0x827F69B8
#line 490
void XmlReader::Characters(const char *characters, unsigned int charLen)
{
}

} // namespace AIPath
} // namespace Sk8
