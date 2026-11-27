// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ropa_lib: the ROPA cloth sources (the effect, then its constraint solvers) compiled as one
/// translation unit.

// The original is sk8\code\ropa\ropa_lib.cpp (PDB), built with the game's precompiled header. The
// include order is the one the binary shows (Rewrite\bulkunits.tsv).
#include "sk8/code/ropa/Effect.cpp"
#include "sk8/code/ropa/ConstraintsSets.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// ParticleDebug's default constructor is the inlined default constructor of its mColor (white,
// xcore::tRGBA()); VolumeTransform's constructs nothing (Matrix44 has a trivial one).
// 0x82F4BCC0: ROPA::ParticleDebug::ParticleDebug (compiler-generated)
// 0x82F4BFB0: ROPA::VolumeTransform::VolumeTransform (compiler-generated)
// The unit's other compiler output: the atexit destructors of the ROPA console variables (kSolverMode,
// kProfilerMode, ..., cv_UseConstraintLengthOnNormals), which are defined in sk8/code/ropa/Effect.cpp.
