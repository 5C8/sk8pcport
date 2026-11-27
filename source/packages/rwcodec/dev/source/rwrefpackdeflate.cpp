// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Implementation of rw::core::codec::RefpackDeflate, the Refpack compressor. The asserts pass
/// __LINE__: the code sits on the binary's lines (#line directives where the layout differs).

#include <stdlib.h>
#include <new>          // As the rwcodec reference (placement new); the unit's first header data.

#include "rw/core/codec/refpack.h"
#include "private_rwirefpack.h"

#include "eaassert/eaassert.h"
#if defined(EA_PLATFORM_XENON)
#include "endian/big/endian.h"
#else
#include "endian/endian.h"      // the host's byte order (big/ or little/endian.h)
#endif
#include "job_manager/job.h"
#include "rw/core/stdc/string.h"

#include <stddef.h>     // NULL, size_t

#ifndef MIN
#define MIN(a,b) ((a) < (b) ? (a) : (b))
#endif

#ifndef MAX
#define MAX(a,b) ((a) > (b) ? (a) : (b))
#endif

namespace rw {
namespace core {
namespace codec {

// Number of hash table entries (GetHash: 14 bits of the next 3 bytes).
const int HASHTABLESIZE = 16384;

// table for mapping levels to window sizes/quick factors.
// After a match, quick 0 enters every byte of it in the hash table and quick 1 only its first
// byte; quick 3 enters the first byte as the end of its hash chain and limits matches to 67 bytes
// (as any quick factor of 2 or more does).
static const LevelToQMap gQMapTable[10] = {
    { 0, 0 },
    { 3,   1*1024-1 },
    { 3,  16*1024-1 },
    { 1,   1*1024-1 },
    { 1,   2*1024-1 },
    { 1,   4*1024-1 },
    { 0,  16*1024-1 },
    { 0,  32*1024-1 },
    { 0,  64*1024-1 },
    { 0, 128*1024-1 },
};

/**
  \brief Creates a compressor for the given level (0-9; the window size and search effort of each
         level are in gQMapTable). The hash and link buffer is allocated by the first Exec or
         SetJob.
  \param allocator  Allocator for the hash and link buffer.
  \param level      Compression level.
*/
#line 61
// 0x833F88C8
RefpackDeflate::RefpackDeflate(EA::Allocator::ICoreAllocator *allocator, unsigned int level)
: ICodec(allocator, level), mWindowSize(0), mWindowBuf(NULL)
{
    RefpackDeflate::Init(level);
}
// 0x833F8938
RefpackDeflate::~RefpackDeflate()
{
    RefpackDeflate::End();
    if (mWindowBuf != NULL)
    {
        mAllocator->Free(mWindowBuf, 0);
        mWindowBuf = NULL;
    }
}

// 0x833F71E0
void RefpackDeflate::Init(unsigned int level)
{
    if (mReady)
    {
        // A ready codec may only be initialized again at the same level.
        EA_ASSERT_MSG(level == mLevel,
            "To re-initialize with a different compression level, change the compression level, first call End");
    }

    ClearValues();

    mLevel = level;
    mReady = true;
}

// 0x833F7290
void RefpackDeflate::End()
{
    if (mReady)
    {
        mReady = false;
    }
    if (mWindowBuf != NULL)
    {
        mAllocator->Free(mWindowBuf, 0);
        mWindowBuf = NULL;
    }
}

// 0x833F7300
void RefpackDeflate::AllocateWindowBuffer(unsigned int flags)
{
    // The whole input is compressed in one go: Exec or the job runs Compress once.
    EA_ASSERT_MSG(mReady,
        ("Error - codec not initialized - called Init first"));

    EA_ASSERT_MSG(flags == ICodec::FINISH,
        ("Error - Refpack deflator cannot be done in chunks.  Must pass the ICodec::FINISH flag the first time Exec is done"));

    EA_ASSERT_MSG(mOutputBytesAvailable >= 6,
        ("The output buffer size must be at least 6 bytes to hold the header"));

    // The hash table and the window's link table share one buffer, kept until End.
    if (mWindowBuf == NULL)
    {
        int windowSize = gQMapTable[mLevel].WindowSize + 1;
        mWindowBuf = mAllocator->Alloc((HASHTABLESIZE + windowSize) * sizeof(hash_t),
            "rw::core::codec::RefpackDeflate::Hash & link temp buffer",
            EA::Allocator::MEM_TEMP, 16, 0);
    }
}

/**
  \brief  Compresses the whole input buffer into the output buffer; flags must be ICodec::FINISH.
  \return ICodec::STREAM_END.
*/
// 0x833F89F0
ICodec::Status RefpackDeflate::Exec(unsigned int flags)
{
    AllocateWindowBuffer(flags);

    Compress(reinterpret_cast<unsigned int>(this), reinterpret_cast<unsigned int>(mWindowBuf), 0, 0);

    // be consistent with zlib and return STREAM_END when the compression
    // is complete.
    return ICodec::STREAM_END;
}

// 0x833F7450
void RefpackDeflate::SetJob(EA::Jobs::Job *job, unsigned int flags)
{
    AllocateWindowBuffer(flags);

    // The job runs Compress(this, hash and link buffer) instead of Exec.
    job->SetEntryPoint(sRefPackJobEntryPoint.GetEntryPoint());
    job->SetParam(0, reinterpret_cast<unsigned int>(this));
    job->SetParam(1, reinterpret_cast<unsigned int>(mWindowBuf));
}

/// The job entry point SetJob gives its jobs: Compress, named "RefPack".
// 0x841FB4B8: dynamic initializer
#line 177
RefpackDeflate::RefPackEntryPointWrapper RefpackDeflate::sRefPackJobEntryPoint(RefpackDeflate::Compress);

// Compress finds matches through a hash of the next 3 bytes: hashtbl holds the latest source
// offset with each hash and link[offset & MaxLookBack] the previous offset with the same hash, so
// a hash chain leads back through the window from the most recent occurrence; MatchLength then
// measures each candidate.

/**
  \brief Counts how many bytes at s and d are equal, comparing 4 at a time while 4 or more may
         match.
  \param s         The bytes to encode.
  \param d         Earlier bytes to compare with.
  \param maxmatch  Most bytes to compare.
  \return          Length of the match, 0 to maxmatch.
*/
// 0x833F74C0
RefpackDeflate::gint_t RefpackDeflate::MatchLength(unsigned char *s, unsigned char *d, RefpackDeflate::gint_t maxmatch)
{
    RefpackDeflate::gint_t current=0;

    while (maxmatch>=4)
    {
        if (s[0]!=d[0]) return current;
        if (s[1]!=d[1]) return current+1;
        if (s[2]!=d[2]) return current+2;
        if (s[3]!=d[3]) return current+3;
        s += 4;
        d += 4;
        current += 4;
        maxmatch -= 4;
    }

    if (maxmatch<1 || s[0]!=d[0]) return current;
    if (maxmatch<2 || s[1]!=d[1]) return current+1;
    if (maxmatch<3 || s[2]!=d[2]) return current+2;
    if (maxmatch<4 || s[3]!=d[3]) return current+3;

    return current+4;
}
// 0x833F75A8
RefpackDeflate::hash_t RefpackDeflate::GetHash(const unsigned char *cptr)
{
    RefpackDeflate::hash_t hash = cptr[0]*1089u + cptr[1]*33u+cptr[2];

    return hash&(HASHTABLESIZE-1);
}

// The message of the output buffer size asserts.
static const char *failMsg = "Output buffer is not large enough to hold all the compressed data.";

// 0x833F75D8
void RefpackDeflate::Compress(unsigned int param1, unsigned int param2, unsigned int, unsigned int)
{
    // The output is a Refpack stream (multi-byte values big-endian):
    // - header: REF_SIG, with REF_HEADER_FLAG_SIZE32 when the uncompressed size needs 32 bits,
    //   then the uncompressed size in 3 bytes (4 with the flag);
    // - commands. A reference command first copies 0-3 literal bytes (r), then a run of bytes
    //   that starts offset + 1 bytes back in the output (o: offset bits, l: length bits):
    //       0oolllrr oooooooo                       offset < 1K, length 3-10 (lll = length - 3)
    //       10llllll rroooooo oooooooo              offset < 16K, length 4-67 (length - 4)
    //       110ollrr oooooooo oooooooo llllllll     offset < 128K, length 5-1028 (length - 5)
    //   111nnnnn copies a literal block of (n + 1) * 4 bytes (4-112); 111111rr ends the stream,
    //   followed by the last 0-3 literal bytes.
    // Bytes without a match are kept as literals (run bytes from rptr) and written before the
    // next match; a match is taken when it saves more bytes than its command costs.

    // param1 is the compressor, param2 its hash and link buffer (from Exec or the job).
    RefpackDeflate *self = reinterpret_cast<RefpackDeflate *>(param1);

    unsigned char *dest = static_cast<unsigned char *>(self->mOutputBuffer);
    unsigned char *src = const_cast<unsigned char *>(
        static_cast<const unsigned char *>(self->mInputBuffer));

    hash_t *hashtbl = reinterpret_cast<hash_t *>(param2);
    hash_t *link = hashtbl + HASHTABLESIZE;

    gint_t tlen;
    gint_t tcost;
    gint_t run(0);
    unsigned int toffset;
    unsigned int boffset;
    gint_t blen;
    gint_t bcost;
    gint_t mlen;
    unsigned char *tptr;
    unsigned char *cptr(src);
    unsigned char *to(dest);
    unsigned char *rptr(src);
    hash_t hash;
    hash_t hoffset;
    hash_t minhoffset;

    unsigned short refsig = REF_SIG;
    int sizebytes = 3;
    int MaxLookBack = gQMapTable[self->mLevel].WindowSize;
    int quick = gQMapTable[self->mLevel].Quick;

    if (self->mInputBytesAvailable >= 0x1000000)  // source size >= 2^24?  Use 32-bit header
    {
        refsig |= REF_HEADER_FLAG_SIZE32;
        sizebytes = 4;
    }

    EA::Endian::big_put(to, refsig, 2);
    EA::Endian::big_put(to+2, self->mInputBytesAvailable, sizebytes);

    size_t headerlength = sizeof(REF_SIG) + sizebytes;
    to += headerlength;

    int destBufSize = static_cast<int>(self->mOutputBytesAvailable - headerlength);

    // All hash chains start empty: offset 0 is below every minhoffset (at least 1).
    rw::core::stdc::MemFill32(hashtbl, 0, HASHTABLESIZE*sizeof(hash_t));

    // srcBufSize is the number of bytes left minus 4: the search stops 4 bytes before the end,
    // and those bytes go out as literals with the end of stream command.
    int srcBufSize = static_cast<int>(self->mInputBytesAvailable) - 4;

#line 305
    while (srcBufSize>=0)
    {
        boffset = 0;
        blen = 2;
        bcost = 2;
        mlen = static_cast<gint_t>(MIN(srcBufSize,1028));

        if (quick >= 2 && mlen > 67)
            mlen = 67;

        // Find the match with the most bytes saved: walk the hash chain of the next 3 bytes.
        hash = GetHash(cptr);
        hoffset = hashtbl[hash];
        minhoffset = static_cast<hash_t>(MAX(cptr-src-MaxLookBack,1));

        if (hoffset>=minhoffset)
        {
            do
            {
                tptr = src+hoffset;
                if (cptr[blen]==tptr[blen])
                {
                    tlen = MatchLength(cptr,tptr,mlen);

                    toffset = static_cast<unsigned int>((cptr-1)-tptr);
                    if ((toffset<1024) && (tlen<=10))
                    {
                        tcost = 2;  // two byte short form
                    }
                    else if ((toffset<16384) && (tlen<=67))
                    {
                        tcost = 3;  // three byte long form
                    }
                    else
                    {
                        tcost = 4;  // four byte very long form
                    }

                    if ((tlen-tcost+4) > (blen-bcost+4))
                    {
                        blen = tlen;
                        bcost = tcost;
                        boffset = toffset;
                        if (blen >= 1028) break;
                    }
                }
            } while ((hoffset = link[hoffset & MaxLookBack]) >= minhoffset);
        }

        if ((bcost>=blen) || (srcBufSize<4))
        {
            hoffset = static_cast<hash_t>(cptr-src);
            link[hoffset&MaxLookBack] = hashtbl[hash];
            hashtbl[hash] = hoffset;

            ++run;
            ++cptr;
            --srcBufSize;
        }
        else
        {
            while (run>3)                   // literal block of data
            {
                tlen = MIN(gint_t(112),run&~3);
                run -= tlen;

                EA_ASSERT_MSG(destBufSize >= 1, failMsg);
                --destBufSize;

                // 111nnnnn: (n + 1) * 4 literal bytes follow
                to[0] = static_cast<unsigned char>(0xe0+(tlen>>2)-1);

                EA_ASSERT_MSG(destBufSize >= static_cast<int>(tlen), failMsg);
                destBufSize -= static_cast<int>(tlen);

                rw::core::stdc::MemCopy(to+1,rptr,static_cast<unsigned int>(tlen));
                rptr += tlen;
                to += 1+tlen;
            }
            if (bcost==2)                   // two byte long form
            {

                EA_ASSERT_MSG(destBufSize >= 2, failMsg);
                destBufSize -= 2;

                to[0] = static_cast<unsigned char>(((boffset>>8)<<5) + ((blen-3)<<2) + run);
                to[1] = static_cast<unsigned char>(boffset);
                to += 2;
            }
            else if (bcost==3)              // three byte long form
            {

                EA_ASSERT_MSG(destBufSize >= 3, failMsg);
                destBufSize -= 3;

                to[0] = static_cast<unsigned char>(0x80 + (blen-4));
                to[1] = static_cast<unsigned char>((run<<6) + (boffset>>8));
                to[2] = static_cast<unsigned char>(boffset);
                to += 3;
            }
            else                            // four byte very long form
            {

                EA_ASSERT_MSG(destBufSize >= 4, failMsg);
                destBufSize -= 4;

                to[0] = static_cast<unsigned char>(0xc0 + ((boffset>>16)<<4) + (((blen-5)>>8)<<2) + run);
                to[1] = static_cast<unsigned char>(boffset>>8);
                to[2] = static_cast<unsigned char>(boffset);
                to[3] = static_cast<unsigned char>(blen-5);
                to += 4;
            }

            if (run > 0)
            {

                EA_ASSERT_MSG(destBufSize >= static_cast<int>(run), failMsg);
                destBufSize -= static_cast<int>(run);

                rw::core::stdc::MemCopy(to, rptr, static_cast<unsigned int>(run));
                to += run;
                run = 0;
            }

            if (quick)
            {
                if (quick==3)
                {
                    hoffset = static_cast<hash_t>(cptr-src);
                    link[hoffset&MaxLookBack] = 0;
                    hashtbl[hash] = hoffset;
                }
                else if (quick==1 || (hoffset&3)==0)
                {
                    hoffset = static_cast<hash_t>(cptr-src);
                    link[hoffset&MaxLookBack] = hashtbl[hash];
                    hashtbl[hash] = hoffset;
                }
                cptr += blen;
            }
            else
            {
                for (int i=0; i < static_cast<int>(blen); ++i)
                {
                    hash = GetHash(cptr);
                    hoffset = static_cast<hash_t>(cptr-src);
                    link[hoffset&MaxLookBack] = hashtbl[hash];
                    hashtbl[hash] = hoffset;
                    ++cptr;
                }
            }

            rptr = cptr;
            srcBufSize -= static_cast<int>(blen);
        }
    }
    srcBufSize += 4;
    run += srcBufSize;
    while (run>3)                               // no match at end, use literal
    {
        tlen = MIN(gint_t(112),run&~3);
        run -= tlen;

        EA_ASSERT_MSG(destBufSize >= 1, failMsg);
        --destBufSize;

        // 111nnnnn: (n + 1) * 4 literal bytes follow
        to[0] = static_cast<unsigned char>(0xe0+(tlen>>2)-1);

        EA_ASSERT_MSG(destBufSize >= static_cast<int>(tlen), failMsg);
        destBufSize -= static_cast<int>(tlen);

        rw::core::stdc::MemCopy(to+1,rptr,static_cast<unsigned int>(tlen));
        rptr += tlen;
        to += 1+tlen;
    }


    EA_ASSERT_MSG(destBufSize >= 1, failMsg);
    --destBufSize;

    to[0] = static_cast<unsigned char>(0xfc+run); // end of stream command + 0..3 literal
    to += 1;
    if (run > 0)
    {

        EA_ASSERT_MSG(destBufSize >= static_cast<int>(run), failMsg);
        destBufSize -= static_cast<int>(run);

        rw::core::stdc::MemCopy(to,rptr,static_cast<unsigned int>(run));
        to += run;
    }

    // update the object members
    self->mOutputBytesAvailable = static_cast<unsigned int>(to-dest);
    self->mOutputBuffer = static_cast<void *>(
        static_cast<unsigned char *>(self->mOutputBuffer) + self->mOutputBytesAvailable);
    self->mInputBuffer = static_cast<const void *>(
        static_cast<const unsigned char *>(self->mInputBuffer) + self->mInputBytesAvailable);
    self->mInputBytesAvailable = 0;
    self->mOutputBytes = self->mOutputBytesAvailable;
}

} // namespace codec
} // namespace core
} // namespace rw
