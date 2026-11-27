// re_viewer_data.h: data access for re_arena_viewer (C++14 interface over the converter's C++17
// readers: BIG archives with RefPack members, .csf world stream records).
#ifndef RE_VIEWER_DATA_H
#define RE_VIEWER_DATA_H

#include <stdint.h>
#include <functional>
#include <string>
#include <vector>

namespace re_viewer {

// A member of a BIG archive by name ('\' or '/' separators, case-insensitive), decompressed.
bool ReadBigMember(const std::string &bigPath, const std::string &name, std::vector<uint8_t> *out);

// Whole file.
bool ReadFile(const std::string &path, std::vector<uint8_t> *out);

// A .csf stream: record ids, and one record's asset bytes (decompressed arena resources).
struct StreamRecord
{
    uint64_t id;
    uint32_t index;
    uint32_t size;
};
bool ListStream(const std::string &csfPath, std::vector<StreamRecord> *records);
bool ReadStreamRecord(const std::string &csfPath, uint32_t index, std::vector<uint8_t> *out);
// Every record in file order, one file scan: f(index, id, asset bytes); f returns false to stop.
bool ForEachStreamRecord(const std::string &csfPath, const std::function<bool(uint32_t, uint64_t, const std::vector<uint8_t> &)> &f);

// PNG writer (RGBA8 rows, stored deflate).
bool WritePng(const std::string &path, const uint8_t *rgba, uint32_t width, uint32_t height);

} // namespace re_viewer

#endif
