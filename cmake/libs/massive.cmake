# massive (Massive AdClient3) library settings.
#
# MASSIVE_LIBRARY: the library build's view of include/massiveclientcore.h and
# massiveadobjectsubscriber.h (base classes, vtables and data members); the game sees only the
# static interface.  The original library build got it from pkgflags.json.
#
# NO_EXTRA_HTON_FUNCTIONS: MassivePlatform.h declares its own htonf / ntohf / htonll / ntohll
# (float and 64-bit network order); the Windows 8+ <winsock2.h> has inline functions with the
# same names and other types unless this is defined.
target_compile_definitions(${lib} PRIVATE MASSIVE_LIBRARY NO_EXTRA_HTON_FUNCTIONS)
