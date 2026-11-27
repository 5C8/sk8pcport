// (c) Electronic Arts. All Rights Reserved.

/// \file
/// FToI: float to int conversions with a given rounding (here only Round, the one the 3.02 plug-ins use).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary. The Skate 2 PDB file list names
/// rwaudiocore 4.04.00's source\extern\ftoi.h; the code follows EAAudioCore's extern/ftoi.h, whose Xenon build takes
/// the portable branch (the inlined copies in the binary add or subtract 0.5 and truncate).

#ifndef FTOI_H
#define FTOI_H 1

/// FToI sits in its own namespace to avoid clashes with other code.
namespace FToI
{

/**
  \brief Float to int conversion that rounds to the nearest integer, halves away from zero.
  \param val  The value.
  \return     The rounded value.
*/
static inline int Round(float val)
{
    int result;
    if (val >= 0.0f)
        result = (int)(val + 0.5f);
    else
        result = (int)(val - 0.5f);
    return (result);
}

} // namespace FToI

#endif // FTOI_H
