// (c) Electronic Arts. All Rights Reserved.

/// \file
/// A hash function implementation: 32 and 64 bit Fowler/Noll/Vo (FNV-1) hashes.

/*!
 * Fowler/Noll/Vo hash code
 *
 ***
 *
 * Fowler/Noll/Vo hash
 *
 * The basis of this hash algorithm was taken from an idea sent
 * as reviewer comments to the IEEE POSIX P1003.2 committee by:
 *
 *      Phong Vo (http://www.research.att.com/info/kpv/)
 *      Glenn Fowler (http://www.research.att.com/~gsf/)
 *
 * In a subsequent ballot round:
 *
 *      Landon Curt Noll (http://www.isthe.com/chongo/)
 *
 * improved on their algorithm.  Some people tried this hash
 * and found that it worked rather well.  In an EMail message
 * to Landon, they named it the ``Fowler/Noll/Vo'' or FNV hash.
 *
 * FNV hashes are designed to be fast while maintaining a low
 * collision rate. The FNV speed allows one to quickly hash lots
 * of data while maintaining a reasonable collision rate.  See:
 *
 *      http://www.isthe.com/chongo/tech/comp/fnv/index.html
 *
 * for more details as well as other forms of the FNV hash.
 ***
 *
 * Please do not copyright this code.  This code is in the public domain.
 *
 * LANDON CURT NOLL DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE,
 * INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS. IN NO
 * EVENT SHALL LANDON CURT NOLL BE LIABLE FOR ANY SPECIAL, INDIRECT OR
 * CONSEQUENTIAL DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF
 * USE, DATA OR PROFITS, WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR
 * OTHER TORTIOUS ACTION, ARISING OUT OF OR IN CONNECTION WITH THE USE OR
 * PERFORMANCE OF THIS SOFTWARE.
 *
 * By:
 *    chongo <Landon Curt Noll> /\oo/\
 *      http://www.isthe.com/chongo/
 *
 * Share and Enjoy!    :-)
 */

// ***********************************************************************************************************
// Includes
#include "rw/core/debug/debug.h"

#include "rw/core/hash/hash.h"


// ***********************************************************************************************************
// Typedefs


// ***********************************************************************************************************
// Defines + Enums + Consts

namespace
{

// 32 bit magic FNV-1 prime
const unsigned int rw_32_PRIME(0x01000193u);

// 64 bit magic FNV-1 prime
const unsigned __int64 rw_64_PRIME(0x00000100000001b3ull);

} // namespace

namespace rw
{

// The FNV-1 offset bases: the initial hash values for the functions below (pass one as
// hashValue to start a new hash).
const unsigned int RWHASH32_INIT(0x811c9dc5u);
const unsigned __int64 RWHASH64_INIT(0xcbf29ce484222325ull);

// ***********************************************************************************************************
// Static Variables + Static Data Member Definitions


// ***********************************************************************************************************
// Structs + Unions + Classes


// ***********************************************************************************************************
// Static Functions


// ***********************************************************************************************************
// External Functions

/**
Performs a 32 bit Fowler/Noll/Vo hash on a 32 bit unsigned int.

\param integer      The 32 bit unsigned int to hash.
\param hashValue    Previous hash value.

\note   To use the recommended 32 bit FNV-1 hash, use RWHASH32_INIT as the hash value
        argument.

\return 32 bit hash of the integer.
*/
// 0x833BC210
unsigned int RwHash32UInt32(unsigned int integer,
                            unsigned int hashValue)
{
    // FNV-1 hash each byte in the int, lowest first so the hash is endian portable: multiply
    // the hash value by the 32 bit FNV magic prime mod 2^32, then xor in the byte
    hashValue *= rw_32_PRIME;
    hashValue ^= (unsigned int)(integer & 0xff);
    integer >>= 8;

    hashValue *= rw_32_PRIME;
    hashValue ^= (unsigned int)(integer & 0xff);
    integer >>= 8;

    hashValue *= rw_32_PRIME;
    hashValue ^= (unsigned int)(integer & 0xff);
    integer >>= 8;

    hashValue *= rw_32_PRIME;
    hashValue ^= (unsigned int)(integer & 0xff);

    return hashValue;
}


/**
Performs a 32 bit Fowler/Noll/Vo hash on a buffer.

\param buffer       Start of buffer to hash.
\param length       Length in bytes of the buffer to hash.
\param hashValue    Previous hash value.

\note   To use the recommended 32 bit FNV-1 hash, use RWHASH32_INIT as the hash value
        argument.

\return 32 bit hash of the buffer.
*/
// 0x833BC260
unsigned int RwHash32Buffer(const unsigned char *buffer,
                            unsigned int length,
                            unsigned int hashValue)
{
    // one past the last byte to hash
    const unsigned char *bufferEnd = buffer + length;

    rwASSERT(buffer != NULL);
    rwASSERT(length > 0);

    // FNV-1 hash each byte in the buffer
    while (buffer < bufferEnd)
    {
        // multiply by the 32 bit FNV magic prime mod 2^32
        hashValue *= rw_32_PRIME;

        // xor the bottom with the current byte
        hashValue ^= (unsigned int)(*buffer++);
    }

    return hashValue;
}


/**
Perform a 32 bit Fowler/Noll/Vo hash on a string.

\param str          String to hash.
\param hashValue    Previous hash value.

\note   To use the recommended 32 bit FNV-1 hash, use RWHASH32_INIT as the hash value
        argument.

\return 32 bit hash of the string.
*/
// 0x833BC378
unsigned int RwHash32String(const char *str,
                            unsigned int hashValue)
{
    // read the characters unsigned (char is signed), so bytes above 0x7f hash as 0x80..0xff
    const unsigned char *s = (const unsigned char *)str;

    rwASSERT(str != NULL);

    // FNV-1 hash each byte in the buffer
    while (*s)
    {
        // multiply by the 32 bit FNV magic prime mod 2^32
        hashValue *= rw_32_PRIME;

        // xor the bottom with the current byte
        hashValue ^= (unsigned int)(*s++);
    }

    return hashValue;
}


/**
Perform a 64 bit Fowler/Noll/Vo hash on a buffer.

\param buffer       Start of buffer to hash.
\param length       Length in bytes of the buffer to hash.
\param hashValue    Previous hash value.

\note   To use the recommended 64 bit FNV-1 hash, use RWHASH64_INIT as the hash value
        argument.

\return 64 bit hash of the buffer.
*/
// 0x833BC440
unsigned __int64 RwHash64Buffer(const unsigned char *buffer,
                                unsigned int length,
                                unsigned __int64 hashValue)
{
    // one past the last byte to hash
    const unsigned char *bufferEnd = buffer + length;

    rwASSERT(buffer != NULL);
    rwASSERT(length > 0);

    // FNV-1 hash each byte of the buffer
    while (buffer < bufferEnd)
    {
        // multiply by the 64 bit FNV magic prime mod 2^64
        hashValue *= rw_64_PRIME;

        // xor the bottom with the current byte
        hashValue ^= (unsigned __int64)(*buffer++);
    }

    return hashValue;
}


/**
Perform a 64 bit Fowler/Noll/Vo hash on a char array string.

\param str          String to hash.
\param hashValue    Previous hash value.

\note   To use the recommended 64 bit FNV-1 hash, use RWHASH64_INIT as the hash value
        argument.

\return 64 bit hash of the string.
*/
// 0x833BC558
unsigned __int64 RwHash64String(const char *str,
                                unsigned __int64 hashValue)
{
    // read the characters unsigned (char is signed), so bytes above 0x7f hash as 0x80..0xff
    const unsigned char *s = (const unsigned char *)str;

    rwASSERT(str != NULL);

    // FNV-1 hash each byte of the string
    while (*s)
    {
        // multiply by the 64 bit FNV magic prime mod 2^64
        hashValue *= rw_64_PRIME;

        // xor the bottom with the current byte
        hashValue ^= (unsigned __int64)(*s++);
    }

    return hashValue;
}

} // namespace rw
