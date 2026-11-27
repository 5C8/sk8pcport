// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Data of the FLV container utilities of rwmovie (FLVUtils).
/// The rwmovie_flv library shipped without debug info, so this file was rebuilt from the binary: the linker map puts
/// only ?FCC_FLV1@FLVUtils@movie@rw@@2IB in rwmovie_flv:flvutils.obj (in .data, so it was initialized at startup;
/// the initializer form is a reconstruction, the value 0x464C5601 is read from 0x844AA3E4).

#include "rwmovie/utils/flvutils.h"

#include "endian/endian.h"

namespace rw {
namespace movie {

// 0x844AA3E4
const unsigned int FLVUtils::FCC_FLV1 = EA::Endian::make_id32('F', 'L', 'V', 1);

} // namespace movie
} // namespace rw
