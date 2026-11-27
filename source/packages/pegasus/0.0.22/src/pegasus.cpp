// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus: names of the arena object types (TypeToString) and the registration of every pegasus arena type.

#include "pegasus/aipathdata.h"
#include "pegasus/arenadictionary.inl"
#include "pegasus/collisionbezier.h"
#include "pegasus/depthmapcpudata.h"
#include "pegasus/liondata.h"
#include "pegasus/massivedata.h"
#include "pegasus/navmeshdata.h"
#include "pegasus/raindata.h"
#include "pegasus/rblendshapedata.h"
#include "pegasus/rmeshdata.h"
#include "pegasus/rmodeldata.h"
#include "pegasus/simpletrimeshdata.h"
#include "pegasus/statsdata.h"
#include "pegasus/tableofcontents.h"
#include "pegasus/versiondata.h"
#include "pegasus/wpdictionarydata.h"
#include "pegasus/wplayerdata.h"
#include "pegasus/wpquadtreedata.h"
#include "rw/core/arena/typereg.h"

// The type names. Plain (non-const) pointers, so the table below copies them when the program starts.
static const char *RENDERMESHDATA = "PEGASUS::RWOBJECTTYPE_RENDERMESHDATA";
static const char *RENDERMODELDATA = "PEGASUS::RWOBJECTTYPE_RENDERMODELDATA";
static const char *SIMPLETRIMESHDATA = "PEGASUS::RWOBJECTTYPE_SIMPLETRIMESHDATA";
static const char *SPLINEDATA = "PEGASUS::RWOBJECTTYPE_SPLINEDATA";
static const char *RENDERMATERIALDATA = "PEGASUS::RWOBJECTTYPE_RENDERMATERIALDATA";
static const char *COLLISIONMATERIALDATA = "PEGASUS::RWOBJECTTYPE_COLLISIONMATERIALDATA";
static const char *ROLLERDESCDATA = "PEGASUS::RWOBJECTTYPE_ROLLERDESCDATA";
static const char *VERSIONDATA = "PEGASUS::RWOBJECTTYPE_VERSIONDATA";
static const char *LOCATIONDESCDATA = "PEGASUS::RWOBJECTTYPE_LOCATIONDESCDATA";
static const char *COLLISIONMODELDATA = "PEGASUS::RWOBJECTTYPE_COLLISIONMODELDATA";
static const char *TABLEOFCONTENTS = "PEGASUS::RWOBJECTTYPE_TABLEOFCONTENTS";
static const char *COLLISIONBEZIERDATA = "PEGASUS::RWOBJECTTYPE_COLLISIONBEZIERDATA";
static const char *INSTANCEDATA = "PEGASUS::RWOBJECTTYPE_INSTANCEDATA";
static const char *TRIGGERINSTANCEDATA = "PEGASUS::RWOBJECTTYPE_TRIGGERINSTANCEDATA";
static const char *RENDERBLENDSHAPEDATA = "PEGASUS::RWOBJECTTYPE_RENDERBLENDSHAPEEDATA";
static const char *WORLDPAINTERLAYERDATA = "PEGASUS::RWOBJECTTYPE_WORLDPAINTERLAYERDATA";
static const char *WORLDPAINTERQUADTREEDATA = "PEGASUS::RWOBJECTTYPE_WORLDPAINTERQUADTREEDATA";
static const char *WORLDPAINTERDICTIONARYDATA = "PEGASUS::RWOBJECTTYPE_WORLDPAINTERDICTIONARYDATA";
static const char *NAVMESHDATA = "PEGASUS::RWOBJECTTYPE_NAVMESHDATA";
static const char *RAINDATA = "PEGASUS::RWOBJECTTYPE_RAINDATA";
static const char *AIPATHDATA = "PEGASUS::RWOBJECTTYPE_AIPATHDATA";
static const char *STATSDATA = "PEGASUS::RWOBJECTTYPE_STATSDATA";
static const char *MASSIVEDATA = "PEGASUS::RWOBJECTTYPE_MASSIVEDATA";
static const char *DEPTHMAPDATA = "PEGASUS::RWOBJECTTYPE_DEPTHMAPDATA";
static const char *LIONDATA = "PEGASUS::RWOBJECTTYPE_LIONDATA";
static const char *WAYPOINTDATA = "PEGASUS::RWOBJECTTYPE_WAYPOINTDATA";
static const char *SPLINESUBREF = "PEGASUS::RWOBJECTTYPE_SPLINESUBREF";
static const char *ROLLERDESCSUBREF = "PEGASUS::RWOBJECTTYPE_ROLLERDESCSUBREF";
static const char *RENDERMATERIALSUBREF = "PEGASUS::RWOBJECTTYPE_RENDERMATERIALSUBREF";
static const char *COLLISIONMATERIALSUBREF = "PEGASUS::RWOBJECTTYPE_COLLISIONMATERIALSUBREF";
static const char *LOCATIONDESCSUBREF = "PEGASUS::RWOBJECTTYPE_LOCATIONDESCSUBREF";
static const char *INSTANCESUBREF = "PEGASUS::RWOBJECTTYPE_INSTANCESUBREF";
static const char *WAYPOINTSUBREF = "PEGASUS::RWOBJECTTYPE_WAYPOINTSUBREF";
static const char *TRIGGERINSTANCESUBREF = "PEGASUS::RWOBJECTTYPE_TRIGGERINSTANCESUBREF";

namespace pegasus {

/// Marks the end of TypeToStringTable.
enum
{
    kTypeToStringEnd = 0xFFFFFFFF
};

/// The name of each pegasus arena object type; ends with kTypeToStringEnd and the name of unknown types.
// (Each entry on its original line: the PDB gives each store of the dynamic initializer its own line.)
#line 57
tTypeToString TypeToStringTable[] = {
    { RWOBJECTTYPE_RENDERMESHDATA, RENDERMESHDATA },
    { RWOBJECTTYPE_RENDERMODELDATA, RENDERMODELDATA },
    { RWOBJECTTYPE_SIMPLETRIMESHDATA, SIMPLETRIMESHDATA },
    { RWOBJECTTYPE_SPLINEDATA, SPLINEDATA },
    { RWOBJECTTYPE_RENDERMATERIALDATA, RENDERMATERIALDATA },
    { RWOBJECTTYPE_COLLISIONMATERIALDATA, COLLISIONMATERIALDATA },
    { RWOBJECTTYPE_ROLLERDESCDATA, ROLLERDESCDATA },
    { RWOBJECTTYPE_VERSIONDATA, VERSIONDATA },
    { RWOBJECTTYPE_LOCATIONDESCDATA, LOCATIONDESCDATA },
    { RWOBJECTTYPE_COLLISIONMODELDATA, COLLISIONMODELDATA },
    { RWOBJECTTYPE_TABLEOFCONTENTS, TABLEOFCONTENTS },
    { RWOBJECTTYPE_COLLISIONBEZIERDATA, COLLISIONBEZIERDATA },
    { RWOBJECTTYPE_INSTANCEDATA, INSTANCEDATA },
    { RWOBJECTTYPE_TRIGGERINSTANCEDATA, TRIGGERINSTANCEDATA },
    { RWOBJECTTYPE_RENDERBLENDSHAPEDATA, RENDERBLENDSHAPEDATA },
    { RWOBJECTTYPE_WORLDPAINTERLAYERDATA, WORLDPAINTERLAYERDATA },
    { RWOBJECTTYPE_WORLDPAINTERQUADTREEDATA, WORLDPAINTERQUADTREEDATA },
    { RWOBJECTTYPE_WORLDPAINTERDICTIONARYDATA, WORLDPAINTERDICTIONARYDATA },
    { RWOBJECTTYPE_NAVMESHDATA, NAVMESHDATA },
    { RWOBJECTTYPE_RAINDATA, RAINDATA },
    { RWOBJECTTYPE_AIPATHDATA, AIPATHDATA },
    { RWOBJECTTYPE_STATSDATA, STATSDATA },
    { RWOBJECTTYPE_MASSIVEDATA, MASSIVEDATA },
    { RWOBJECTTYPE_DEPTHMAPDATA, DEPTHMAPDATA },
    { RWOBJECTTYPE_LIONDATA, LIONDATA },
    { RWOBJECTTYPE_WAYPOINTDATA, WAYPOINTDATA },

    { RWOBJECTTYPE_SPLINESUBREF, SPLINESUBREF },
    { RWOBJECTTYPE_ROLLERDESCSUBREF, ROLLERDESCSUBREF },
    { RWOBJECTTYPE_RENDERMATERIALSUBREF, RENDERMATERIALSUBREF },
    { RWOBJECTTYPE_COLLISIONMATERIALSUBREF, COLLISIONMATERIALSUBREF },
    { RWOBJECTTYPE_LOCATIONDESCSUBREF, LOCATIONDESCSUBREF },
    { RWOBJECTTYPE_INSTANCESUBREF, INSTANCESUBREF },
    { RWOBJECTTYPE_WAYPOINTSUBREF, WAYPOINTSUBREF },
    { RWOBJECTTYPE_TRIGGERINSTANCESUBREF, TRIGGERINSTANCESUBREF },

    { kTypeToStringEnd, "NOT PEGASUS TYPE" }
};

/**
  \brief Returns the name of a pegasus arena object type ("NOT PEGASUS TYPE" for others).
  \param iType  The RwObjectType.
*/
// 0x8375E818
#line 99
const char *TypeToString(const unsigned int iType)
{
    int i = 0;
    while (TypeToStringTable[i].m_iType != kTypeToStringEnd)
    {
        if (TypeToStringTable[i].m_iType == iType)
            break;
        ++i;
    }
    return TypeToStringTable[i].m_pszString;
}

/**
  \brief Registers the read (fixup) and write (unfix, refix) callbacks of every pegasus arena type.
*/
// 0x83771DA8
#line 115
void RegisterArenaTypes()
{
    tRMeshData::RegisterArenaReadCallbacks();
    tRMeshData::RegisterArenaWriteCallbacks();

    tRModelData::RegisterArenaReadCallbacks();
    tRModelData::RegisterArenaWriteCallbacks();

    tSimpleTriMeshData::RegisterArenaReadCallbacks();
    tSimpleTriMeshData::RegisterArenaWriteCallbacks();

    tSplineData::RegisterArenaReadCallbacks();
    tSplineData::RegisterArenaWriteCallbacks();

    tRMaterialData::RegisterArenaReadCallbacks();
    tRMaterialData::RegisterArenaWriteCallbacks();

    tCMaterialData::RegisterArenaReadCallbacks();
    tCMaterialData::RegisterArenaWriteCallbacks();

    tCModelData::RegisterArenaReadCallbacks();
    tCModelData::RegisterArenaWriteCallbacks();

    tRollerDescData::RegisterArenaReadCallbacks();
    tRollerDescData::RegisterArenaWriteCallbacks();

    tInstanceData::RegisterArenaReadCallbacks();
    tInstanceData::RegisterArenaWriteCallbacks();

    tTriggerInstanceData::RegisterArenaReadCallbacks();
    tTriggerInstanceData::RegisterArenaWriteCallbacks();

    tVersionData::RegisterArenaReadCallbacks();
    tVersionData::RegisterArenaWriteCallbacks();

    tCollisionBezier::RegisterArenaReadCallbacks();
    tCollisionBezier::RegisterArenaWriteCallbacks();

    tLocationDescData::RegisterArenaReadCallbacks();
    tLocationDescData::RegisterArenaWriteCallbacks();

    tRBlendShapeData::RegisterArenaReadCallbacks();
    tRBlendShapeData::RegisterArenaWriteCallbacks();

    EA::ArenaDictionary::RegisterArenaType();

    tTableOfContents::RegisterArenaReadCallbacks();
    tTableOfContents::RegisterArenaWriteCallbacks();

    tWorldPainterLayerData::RegisterArenaReadCallbacks();
    tWorldPainterLayerData::RegisterArenaWriteCallbacks();

    tWorldPainterQuadTreeData::RegisterArenaReadCallbacks();
    tWorldPainterQuadTreeData::RegisterArenaWriteCallbacks();

    tWorldPainterDictionaryData::RegisterArenaReadCallbacks();
    tWorldPainterDictionaryData::RegisterArenaWriteCallbacks();

    tNavMeshData::RegisterArenaReadCallbacks();
    tNavMeshData::RegisterArenaWriteCallbacks();

    tRAINData::RegisterArenaReadCallbacks();
    tRAINData::RegisterArenaWriteCallbacks();

    tAIPathData::RegisterArenaReadCallbacks();
    tAIPathData::RegisterArenaWriteCallbacks();

    tLionData::RegisterArenaReadCallbacks();
    tLionData::RegisterArenaWriteCallbacks();

    tStatsData::RegisterArenaReadCallbacks();
    tStatsData::RegisterArenaWriteCallbacks();

    tMassiveData::RegisterArenaReadCallbacks();
    tMassiveData::RegisterArenaWriteCallbacks();

    tDepthMapCPUData::RegisterArenaReadCallbacks();
    tDepthMapCPUData::RegisterArenaWriteCallbacks();

    tWayPointData::RegisterArenaReadCallbacks();
    tWayPointData::RegisterArenaWriteCallbacks();
}

} // namespace pegasus
