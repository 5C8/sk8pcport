// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Settable att source of the game's anim\animtree code: SettableAtt's static data.
///
/// Recreated (files1): the PDB names it in the file list of the anim_lib.obj bulk-build unit, but no
/// function, line record, __FILE__ string or initializer of the binary comes from it. It holds
/// SettableAtt::kSimilarThresh (fin7): the PDB gives the constant no source line, and its .rdata copy
/// (0x8203B9C8) sits between channelblend.cpp's literals and animsys.cpp's, so this file is included there.

#include "settableatt.h"

namespace Anim {
namespace AnimTree {

// SettableAtt::HasSimilarValue treats two values as similar when they differ by less than this
// (?kSimilarThresh@SettableAtt@AnimTree@Anim@@2MB, .rdata 0x8203B9C8: 0x38D1B717).
const float SettableAtt::kSimilarThresh = 0.0001f;

} // namespace AnimTree
} // namespace Anim
