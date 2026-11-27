# Apt.lib was compiled with APTLIBRARY defined (include/Apt/aptdefine.h): inside the library the
# APT_ACCESS_INTERNAL members are public, the game's modules see them protected.
target_compile_definitions(${lib} PRIVATE APTLIBRARY)
