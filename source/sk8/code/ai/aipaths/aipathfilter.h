// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AI path filters (which recorded AI paths a query considers) and the AI path enumerations.

#ifndef AI_AIPATHS_AIPATHFILTER_H
#define AI_AIPATHS_AIPATHFILTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aipathid.h"
#include "ai/aipaths/aipathdebug.h"
namespace Sk8 {
namespace AIPath {

/// The AI path enumerations: path editor modes, node and extended node bit flags, node event and node
/// types, where paths are read from and written to on disk, path query types, recording detail and
/// path types.
enum EEditMode
{
    eEditModeNone = 0,
    eEditModeTrimStart = 1,
    eEditModeTrimEnd = 2,
    eEditModeEditWidths = 3,
    eEditModeSelectPathWithCamera = 4,
    eEditModeSelectPathWithRuntimeCycling = 5,
    eEditModeSelectPathWithCameraAndRuntimeCycling = 6,
    eEditModeMax = 7,
};

enum EExtendedNodeBitFlags
{
    eExtendedNodeBitFlag_HasValidTrajectory = 0,
    eExtendedNodeBitFlag_Max = 1,
};

enum ENodeBitFlags
{
    eNodeBitFlag_IsBoardFlipped = 0,
    eNodeBitFlag_IsCrouched = 1,
    eNodeBitFlag_Max = 2,
};

enum ENodeEventType
{
    eNodeEventTypeNone = 0,
    eNodeEventTypeStartTrick = 1,
    eNodeEventTypeEndTrick = 2,
    eNodeEventTypeWipeout = 3,
    eNodeEventTypeIncidentalAir = 4,
    eNodeEventTypeMax = 5,
};

enum ENodeType
{
    eNodeTypeNormal = 0,
    eNodeTypeFinal = 1,
    eNodeTypeMax = 2,
};

enum EPathDiskLocation
{
    ePathDiskLocationOutput = 0,
    ePathDiskLocationRead = 1,
    ePathDiskLocationOutputToRead = 2,
    ePathDiskLocationMax = 3,
};

enum EPathQueryType
{
    ePathQueryTypeStart = 0,
    ePathQueryTypeAny = 1,
    ePathQueryTypeMax = 2,
};

enum EPathRecordingDetail
{
    ePathRecordingDetailNormal = 0,
    ePathRecordingDetailHigh = 1,
};

enum EPathType
{
    ePathTypeInvalid = 0,
    ePathTypeTrick = 1,
    ePathTypeRace = 2,
    ePathTypeAmbient = 3,
    ePathTypeMax = 4,
};

/// Interface of an AI path filter (4 bytes, the vtable): which path IDs a path query accepts, and the
/// list of IDs it holds.
class IFilter
{
public:
    // 0x827ECB50
    virtual ~IFilter()
    {
    }

    virtual bool IsPathIDIncluded(const AIPathID &id) const = 0;

    virtual int GetListSize() const = 0;

    virtual const AIPathID &GetPathID(int index) const = 0;
};

/// A filter of several path IDs (20 bytes): a path is included when it matches any ID of the list
/// (AIPathID::CompareAgainstFilter).
class MultipleFilter : public IFilter
{
    typedef eastl::vector<AIPathID,eastl::allocator> AIPathIDList;
    eastl::vector<AIPathID,eastl::allocator> mAIPathIDList;

public:
    MultipleFilter();

    virtual ~MultipleFilter();

    virtual bool IsPathIDIncluded(const AIPathID &id) const;

    void AddPathID(const AIPathID &id);

    void ResetAllPaths();

    virtual int GetListSize() const;

    virtual const AIPathID &GetPathID(int index) const;
};

/// The result of a path query (16 bytes): the path found, the node index on it, the squared distance
/// to that node and the path's ambition level.
struct PathQueryResult
{
    const Path *path;
    int nodeIndex;
    float distSqr;
    float ambitionLevel;
};

/// A filter of one path ID (20 bytes): a path is included when it matches mAIPathID
/// (AIPathID::CompareAgainstFilter); the list size is always 1.
class SingleFilter : public IFilter
{
    AIPathID mAIPathID;

public:
    SingleFilter(const AIPathID &id);

    SingleFilter();

    virtual ~SingleFilter();

    void SetPathID(const AIPathID &id);

    virtual bool IsPathIDIncluded(const AIPathID &id) const;

    virtual int GetListSize() const;

    virtual const AIPathID &GetPathID(int index) const;
};

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_AIPATHFILTER_H
