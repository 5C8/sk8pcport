// Xbox 360 game sources: disc images (XDVDFS / "XISO" game partition of XGD1 / XGD2 / XGD3 discs,
// or a bare XISO) read directly, without extracting, and the XEX header fields that identify a
// game (title id, version, link time stamp). Portable: only io.h is used.
#pragma once
#include "sk8conv/io.h"

#include <cstdint>
#include <memory>
#include <string>

namespace sk8 {

// XEX2 header fields (all from the plain-text header; the image itself may be encrypted).
struct XexInfo {
    bool ok = false;
    std::string error;                 // !ok: why
    uint32_t title_id = 0, media_id = 0;
    uint32_t version = 0, base_version = 0;   // packed: major 4 bits, minor 4, build 16, qfe 8
    uint8_t disc_number = 0, disc_count = 0;
    uint32_t timestamp = 0;            // PE link time (seconds since 1970), 0 if absent
    std::string version_text() const;  // "1.0.1234.5"
    std::string date_text() const;     // "2008-08-25 21:03:11 UTC" or "?"
};
XexInfo parse_xex_header(const uint8_t* p, size_t n);
XexInfo read_xex(const std::string& path);   // also inside a mounted image

// Opens an Xbox 360 disc image and mounts it: returns the mount prefix ("<iso>::"), so that
// prefix + "default.xex" / prefix + "data" are paths every io.h function reads. Throws sk8::Error
// with a message meant for a person when the file is not an Xbox disc image.
// `partition` (optional) receives the game partition's byte offset.
std::string mount_xiso(const std::string& iso_path, uint64_t* partition = nullptr);

} // namespace sk8
