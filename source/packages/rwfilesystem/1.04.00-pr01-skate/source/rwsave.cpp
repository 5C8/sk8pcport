// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Implements the save function. Save sits on the lines the binary passes as __LINE__ (#line).

#include "rw/core/filesys/loadsave.h"
#include "rw/core/filesys/async.h"
#include "eaassert/eaassert.h"

namespace rw {
namespace core {
namespace filesys {

// 0x833DE018
/**
  \brief Saves a contiguous buffer to a file, blocking the calling thread until it is written.
         The file is created, or overwritten if it exists.
  \param filePath  File path. If not fully-qualified, the file is stored in the current working
                   directory (see Manager::SetCWD).
  \param addr      Memory address to save from.
  \param bytes     Number of bytes to save.
*/
#line 24
void Save(const char *filePath, const void *addr, unsigned __int64 bytes)
{
    AsyncOp op;

    op.Open(filePath, AsyncOp::FOPEN_CREATE | AsyncOp::FOPEN_OVERWRITE | AsyncOp::FOPEN_READWRITE, NULL, NULL, 0);
    op.Wait();

    filesys::Handle *fh = op.GetResultHandle();
    EA_ASSERT_MSG(fh != NULL, "Error Opening file for writing");
    // Unlike later versions, the write is issued even when the open failed.
    op.Write(fh, addr, 0, bytes, NULL, NULL, 0);
    op.Wait();


    unsigned __int64 nWritten = op.GetResultSize();
    EA_ASSERT_MSG(nWritten == bytes, "Error saving file");
    (void)nWritten;

    op.Close(fh, NULL, NULL, 0);
    op.Wait();
}

} // namespace filesys
} // namespace core
} // namespace rw
