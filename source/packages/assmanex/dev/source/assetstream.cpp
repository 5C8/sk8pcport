// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The invalid collection ID.

#include "assmanex/assetstream.h"

#include "rw/core/hash/hash.h"

namespace assman {

/// The ID of no collection: the hash of "InvalidStringHash", like the other invalid assman IDs, computed at start-up.
unsigned __int64 kInvalidCollectionID = rw::RwHash64String("InvalidStringHash", rw::RWHASH64_INIT);

} // namespace assman
