// RefPack (EA "10 FB") codec.
//
// The decoder follows the game's rw::core::codec::RefpackBuf::Decompress command for command
// (packages/rwcodec/dev/source/rwrefpackinflatebuf.cpp), with bounds checks added. The encoder
// emits only what that decoder (and the 128 KB ring buffer of ScatterRefpack /
// RefpackInflate) accepts: back-references of at most 131071 bytes (MAX_LOOKBACK_LONG), a
// terminating 0xFC..0xFF command, a 3-byte size or, above 16 MB, the 4-byte size flag 0x8000.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace sk8 {

struct RefpackHeader {
    uint32_t header_size = 0;   // bytes before the first command
    uint32_t unpacked_size = 0;
};

// True when p starts with a RefPack signature ((sig & 0x3EFF) == 0x10FB), as the game's
// RefpackBuf::GetDecompressedSize tests it.
bool refpack_parse_header(const uint8_t* p, size_t n, RefpackHeader* h);

// The sniff used for archive members (the BIG table has no "compressed" flag): signature,
// non-zero size, and a plausible ratio.
bool refpack_sniff(const uint8_t* p, size_t n, uint64_t packed_size, uint32_t* unpacked_size);

// Decompresses; throws sk8::Error on any malformed stream (overrun, bad reference, size
// mismatch). `consumed`, when given, receives the number of input bytes used.
void refpack_decompress(const uint8_t* src, size_t n, std::vector<uint8_t>& out, size_t* consumed = nullptr);

// Compresses. `effort` is the hash-chain depth (1 = fastest; 8 is the default; 64 is about the
// ratio of EA's own packer). Output is deterministic for a given input and effort.
void refpack_compress(const uint8_t* src, size_t n, std::vector<uint8_t>& out, int effort = 8);

} // namespace sk8
