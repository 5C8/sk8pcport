// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Profile::Handle: the identity of a profiled scope (name, source file and line).

#ifndef SCAFFOLD_PROFILING_IMPL_HANDLE_H
#define SCAFFOLD_PROFILING_IMPL_HANDLE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Profile {

/// Identifies a profiled scope: its name (PROFILE_FUNCTION uses __FUNCTION__) and the source
/// file and line it was declared at. Handles are equal when their names are the same pointer.
class Handle
{
    const char *mName;
    const char *mFile;
    int mLine;

public:
    Handle(const char *name = "", const char *file = "", int line = 0)
        : mName(name),
          mFile(file),
          mLine(line)
    {
    }

    const char *GetName() const
    {
        return mName;
    }

    const char *GetFile() const
    {
        return mFile;
    }

    int GetLine() const
    {
        return mLine;
    }
};

/**
  \brief Compares two handles by their name pointers (handles of one scope share the literal).
  \param lhs  First handle.
  \param rhs  Second handle.
  
  \return     True when both have the same name pointer.
*/
// 0x82BE9850
inline bool operator==(const Handle &lhs, const Handle &rhs)
{
    return lhs.GetName() == rhs.GetName();
}

} // namespace Profile

#endif // SCAFFOLD_PROFILING_IMPL_HANDLE_H
