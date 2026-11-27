// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptGlobalExtensionObject: the object holding the game's global extension values
/// (gpGlobalExtensionObject); its accessors are in AptGlobalExtensionObject.inl.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary and Apt 3.02.02
/// AptObject/AptGlobalExtensionObject.cpp. No file list names it for 2.03 (UNPROVEN): the binary's
/// .bss has gpGlobalExtensionObject right before AptGlobalObject.cpp's gpGlobalGlobalObject, and the
/// .inl functions sit right before AptGlobal's Lookup and Set.

#include "_Apt.h"
#include "AptObject/AptGlobalExtensionObject.h"

#include "AptObject/AptGlobalExtensionObject.inl"

AptGlobalExtensionObject *gpGlobalExtensionObject = NULL;
