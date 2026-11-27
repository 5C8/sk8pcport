// PlayStation 3 game discs as a converter source: ISO 9660 disc images (.iso) read in place, without extracting,
// like the Xbox 360 images of xiso.h (docs/ps3_source.md "Disc images").
//
// A PS3 Blu-ray image is an ISO 9660 volume (with a Joliet tree holding the real-case names) whose sector 0
// lists the plain-text sector ranges; every sector outside them is AES-128-CBC encrypted on the pressed disc.
// "Decrypted" images (PS3 Disc Dumper, ManaGunZ, 3k3y "decrypted" ...) keep that table but hold plain sectors;
// raw / Redump-style images need the disc key (a .dkey file next to the image), and are decrypted while read.
#pragma once
#include "sk8conv/io.h"

#include <cstdint>
#include <string>

namespace sk8 {

// true if the file starts like a PS3 disc image: "PlayStation3" in sector 1, or an ISO 9660 volume
// that has PS3_GAME/PARAM.SFO.
bool is_ps3_disc_image(const std::string& path);

struct Ps3ImageInfo {
    uint32_t plain_ranges = 0;        // sector 0's table (0: no table, the whole image is plain)
    uint64_t encrypted_sectors = 0;   // sectors outside the plain ranges
    bool decrypted_image = false;     // the encrypted ranges already hold plain data
    std::string key_file;             // non-empty: the disc key used to decrypt while reading
    std::string disc_id;              // sector 1's id ("BLES-00125"), "" if absent
    std::string description() const;  // "decrypted image" / "encrypted image, disc key <file>" / "plain ISO 9660"
};

// Opens a PS3 disc image and mounts it: returns the mount prefix ("<iso>::"), so that prefix + "PS3_GAME/..."
// is a path every io.h function reads. Throws sk8::Error with a message meant for a person when it is not a
// usable PS3 image (e.g. encrypted without a disc key). `info` (optional) receives what was found.
std::string mount_ps3_iso(const std::string& iso_path, Ps3ImageInfo* info = nullptr);

// AES-128-CBC decryption of whole 2048-byte disc sectors in place (IV = the sector number, big-endian, in the
// last 4 of 16 bytes). Exposed for the self test.
void ps3_decrypt_sectors(const uint8_t key[16], uint64_t first_sector, uint8_t* data, size_t sectors);
void ps3_encrypt_sectors(const uint8_t key[16], uint64_t first_sector, uint8_t* data, size_t sectors);
// FIPS-197 / SP 800-38A known-answer checks of the AES code; returns "" or what failed.
std::string ps3_aes_selftest();

} // namespace sk8
