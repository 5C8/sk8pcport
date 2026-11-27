# PlasmaSDK carries a private EASTL copy in namespace plasma_eastl
# (packages/PlasmaSDK/3.5.0.0/packages/eastl).  Its sources spell the includes "EASTL/...", so
# inside this library the private copy must come before the game's EASTL 1.05.01.
target_include_directories(${lib} BEFORE PRIVATE
  ${SK8_SRC}/packages/PlasmaSDK/3.5.0.0/packages/eastl/include)
