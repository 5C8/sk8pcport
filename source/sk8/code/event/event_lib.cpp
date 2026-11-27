// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The event library's bulk-build unit (event_lib.obj): compiles eventmanager.cpp (against the
/// game's precompiled header, sk8\code\pch.h, which the tree does not have). Below: the
/// compiler-generated functions the PDB attributes to the unit.

// The original is sk8\code\event\event_lib.cpp (PDB). The include order is the one the binary shows
// (function addresses and dynamic initializer order; Rewrite\bulkunits.tsv).
#include "sk8/code/event/eventmanager.cpp"
