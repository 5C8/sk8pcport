// sk8pc/stub.h - common marker for Xbox SDK functions that have no real PC implementation yet.
//
//   DWORD XFlushUtilityDrive(void)
//   {
//       SK8_STUB();                 // logs "[sk8 stub] XFlushUtilityDrive (file:line)" once
//       return ERROR_SUCCESS;
//   }
//
// SK8_STUB() logs the first time a given call site is reached (debugger output + stderr) so a
// run shows which unimplemented platform functions the game actually hits.  SK8_STUB_MSG adds a
// note.  The log can be silenced with the environment variable SK8_STUB_LOG=0.
#ifndef SK8PC_STUB_H
#define SK8PC_STUB_H

#ifdef __cplusplus
extern "C" {
#endif

// Returns nonzero the first time it is called for *once (thread safe), and logs the line.
void sk8_stub_hit(volatile long* once, const char* function, const char* file, int line,
                  const char* note);

#ifdef __cplusplus
}
#endif

#define SK8_STUB_MSG(note)                                                    \
    do {                                                                      \
        static volatile long sk8_stub_once_ = 0;                              \
        if (!sk8_stub_once_)                                                  \
            sk8_stub_hit(&sk8_stub_once_, __FUNCTION__, __FILE__, __LINE__, (note)); \
    } while (0)

#define SK8_STUB() SK8_STUB_MSG(0)

#endif // SK8PC_STUB_H
