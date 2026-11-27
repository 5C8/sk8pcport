// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Snd9::Util::ReallocBuf: grows a SND9 buffer to hold a minimum number of elements.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name and the parameter names come from the Skate 2 PDB (rwaudiocore 4.04.00, sreallocbuf.cpp:14).

#include <string.h>
#include "sndcmn.h"

/**
  \brief Grows a buffer to at least newMinSize elements: the size doubles (or starts at newMinSize), the
         elements already there are copied into the new buffer and the old one is freed. A buffer that is big
         enough is left as it is.
  \param buffer          The buffer (NULL for none yet); receives the new buffer.
  \param curSize         The buffer's size in elements; receives the new size.
  \param newMinSize      The number of elements the buffer must hold.
  \param sizeofDataType  Bytes per element.
*/
// 0x831673C8
void Snd9::Util::ReallocBuf(void **buffer, int *curSize, int newMinSize, int sizeofDataType)
{
    const int oldSize = *curSize;

    if (oldSize >= newMinSize)
        return;

    if (oldSize == 0)
    {
        *curSize = newMinSize;
    }
    else
    {
        do
        {
            *curSize *= 2;
        } while (*curSize < newMinSize);
    }

    void *pOldBuffer = *buffer;
    void *pNewBuffer = SNDMEMI_alloc(0, *curSize * sizeofDataType);

    if (pOldBuffer != NULL)
    {
        memcpy(pNewBuffer, pOldBuffer, oldSize * sizeofDataType);
        SNDMEMI_free(pOldBuffer);
    }

    *buffer = pNewBuffer;
}
