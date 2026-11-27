// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The named colours of xcore::tRGBA (each has a dynamic initializer in the binary).

#include "xcore/impl/colour.h"

namespace xcore {

#line 3
const tRGBA tRGBA::kRed(1.0f, 0.0f, 0.0f, 1.0f);
const tRGBA tRGBA::kBlue(0.0f, 0.0f, 1.0f, 1.0f);
const tRGBA tRGBA::kYellow(1.0f, 1.0f, 0.0f, 1.0f);
const tRGBA tRGBA::kPurple(1.0f, 0.0f, 1.0f, 1.0f);
const tRGBA tRGBA::kGreen(0.0f, 1.0f, 0.0f, 1.0f);
const tRGBA tRGBA::kOrange(1.0f, 0.5f, 0.0f, 1.0f);
const tRGBA tRGBA::kBlack(0.0f, 0.0f, 0.0f, 1.0f);
const tRGBA tRGBA::kWhite(1.0f, 1.0f, 1.0f, 1.0f);
const tRGBA tRGBA::kGray(0.25f, 0.25f, 0.25f, 1.0f);
const tRGBA tRGBA::kTransparent(0.0f, 0.0f, 0.0f, 0.0f);
const tRGBA tRGBA::kMagenta(1.0f, 0.0f, 1.0f, 1.0f);
const tRGBA tRGBA::kCyan(0.0f, 1.0f, 1.0f, 1.0f);

} // namespace xcore
