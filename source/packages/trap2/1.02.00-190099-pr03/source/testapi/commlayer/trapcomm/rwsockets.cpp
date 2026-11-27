// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Platform-independent part of rw::Socket, the trap2 socket wrapper: the library reference count.
///
/// The trap2 library shipped without debug info, so this file was rebuilt from the binary: the linker map
/// puts only data in trap2:rwsockets.obj (?m_refCount@Socket@rw@@0IA); no function of the binary comes
/// from it.

#include "rwsockets.h"

namespace rw {

// 0x845ABCA0
/// How many StartupLib calls are not yet matched by ShutdownLib (the network stack runs while > 0).
unsigned int Socket::m_refCount = 0;

} // namespace rw
