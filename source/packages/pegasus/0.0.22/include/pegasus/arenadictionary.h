// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Arena dictionary header of pegasus (0.0.22\include\pegasus).
///
/// Recreated (files1): the PDB names it in the file lists of 53 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its declarations
/// and includes are unknown (the PDB keeps no type source lines).

#ifndef PEGASUS_ARENADICTIONARY_H
#define PEGASUS_ARENADICTIONARY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/assetinfo.h"
#include "assmanex/assetstream.h"
#include "job_manager/job.h"
#include "pegasus/aipathdata.h"
#include "pegasus/arenadictionary.inl"
#include "pegasus/arenadictionarybuilder.inl"
#include "pegasus/cmodeldata.h"
#include "pegasus/massivedata.h"
#include "pegasus/navmeshdata.h"
#include "pegasus/rmeshdata.h"
#include "pegasus/rmodeldata.h"
#include "pegasus/statsdata.h"
#include "pegasus/tableofcontents.h"
#include "pegasus/wpquadtreedata.h"
#include "renderengine/libhelpers.h"
#include "pegasus/collisionsurfacetypes.h"
#endif // PEGASUS_ARENADICTIONARY_H
