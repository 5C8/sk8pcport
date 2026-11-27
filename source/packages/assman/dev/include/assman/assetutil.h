// (c) Electronic Arts. All Rights Reserved.

/// \file
/// assman asset utilities: resource descriptors and resources for an asset memory type, arena asset info and file name to
/// asset id.

#ifndef ASSMAN_ASSETUTIL_H
#define ASSMAN_ASSETUTIL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assetid.h"
#include "assets/collectionrequest.h"
#include "rw/core/resource/resourcetarget.h"

namespace assman {

class cAssetInfo;

rw::ResourceDescriptor GetResourceDescriptor(eAssetMemory memType, int size, int alignment);

rw::Resource GetResource(void *object, eAssetMemory memType);

bool SyncCreateArenaAssetInfo(const char *const filename, cAssetInfo &assetInfo);

cAssetID FilenameToAssetID(const char *filename);

} // namespace assman

#endif // ASSMAN_ASSETUTIL_H
