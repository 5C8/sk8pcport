// Xbox 360 disc images (XDVDFS) and XEX headers: xiso.h.
//
// XDVDFS: 2048-byte sectors. The volume descriptor is sector 32 of the game partition:
//   0x000 "MICROSOFT*XBOX*MEDIA", 0x014 u32 root directory sector, 0x018 u32 root directory size,
//   0x01C u64 file time, 0x7EC the magic again (all little-endian).
// A directory is a table of entries forming a binary search tree, rooted at offset 0:
//   u16 left, u16 right (offsets in 4-byte units, 0 / 0xFFFF = none), u32 sector, u32 size,
//   u8 attributes (0x10 = directory), u8 name length, name. Unused space is 0xFF.
// File data is contiguous: partition + sector * 2048.
// Game partition offsets: 0 (bare XISO), 0x18300000 (XGD1), 0xFD90000 (XGD2), 0x2080000 (XGD3).
#include "sk8conv/xiso.h"
#include "sk8conv/endian.h"

#include <algorithm>
#include <cstring>
#include <ctime>
#include <map>
#include <set>

namespace sk8 {

namespace {

const char kMagic[] = "MICROSOFT*XBOX*MEDIA";
const uint64_t kSector = 2048;

std::string norm(const std::string& rel) {
    std::string s;
    s.reserve(rel.size());
    for (char c : rel) {
        if (c == '\\') c = '/';
        if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
        s += c;
    }
    while (!s.empty() && s.back() == '/') s.pop_back();
    while (!s.empty() && s[0] == '/') s.erase(0, 1);
    return s;
}

class XisoFs : public ImageFs {
public:
    explicit XisoFs(const std::string& path) {
        file_.open(path);
        mtime_ = file_mtime(path);
    }
    uint64_t scan() {
        static const uint64_t kOffsets[] = {0, 0xFD90000ull, 0x2080000ull, 0x18300000ull};
        uint8_t vd[kSector];
        for (uint64_t base : kOffsets) {
            if (base + 33 * kSector > file_.size()) continue;
            file_.read_at(base + 32 * kSector, vd, sizeof vd);
            if (memcmp(vd, kMagic, 20) != 0 || memcmp(vd + 0x7EC, kMagic, 20) != 0) continue;
            base_ = base;
            Node root;
            root.dir = true;
            nodes_[""] = root;
            walk_dir(le32(vd + 0x14), le32(vd + 0x18), "", 0);
            return base;
        }
        throw Error("no XDVDFS volume (\"MICROSOFT*XBOX*MEDIA\") at any known partition offset");
    }

    bool find(const std::string& rel, Node* node) const override {
        auto it = nodes_.find(norm(rel));
        if (it == nodes_.end()) return false;
        *node = it->second;
        return true;
    }
    std::vector<FileInfo> list(const std::string& rel) const override {
        std::vector<FileInfo> out;
        const std::string d = norm(rel);
        const std::string pre = d.empty() ? std::string() : d + "/";
        for (const auto& f : files_)
            if (pre.empty() || (f.first.size() > pre.size() && norm(f.first).compare(0, pre.size(), pre) == 0))
                out.push_back({f.first.substr(pre.size()), f.second});
        return out;
    }
    const InputFile& image() const override { return file_; }
    int64_t mtime() const override { return mtime_; }

private:
    void walk_dir(uint32_t sector, uint32_t size, const std::string& prefix, int depth) {
        if (size == 0) return;   // empty directory
        if (depth > 64) throw Error("disc image: directories nested too deep (damaged image?)");
        const uint64_t at = base_ + uint64_t(sector) * kSector;
        if (at > file_.size() || size > file_.size() - at) throw Error("disc image: a directory lies past the end of the file (truncated image?)");
        std::vector<uint8_t> t = file_.read_vec(at, size);
        std::set<uint32_t> seen;
        walk_node(t, 0, prefix, depth, seen);
    }
    void walk_node(const std::vector<uint8_t>& t, uint32_t off, const std::string& prefix, int depth, std::set<uint32_t>& seen) {
        // iterative over the right spine, recursive on the left
        while (off + 14 <= t.size() && seen.insert(off).second) {
            const uint8_t* e = t.data() + off;
            const uint16_t left = le16(e), right = le16(e + 2);
            if (left == 0xFFFF && right == 0xFFFF && le32(e + 4) == 0xFFFFFFFFu) return;   // filler
            const uint32_t sector = le32(e + 4), size = le32(e + 8);
            const uint8_t attr = e[12], len = e[13];
            if (off + 14 + len > t.size() || len == 0) throw Error("disc image: damaged directory entry");
            std::string name(reinterpret_cast<const char*>(e + 14), len);
            const std::string rel = prefix.empty() ? name : prefix + "/" + name;
            Node n;
            n.dir = (attr & 0x10) != 0;
            if (n.dir) {
                nodes_[norm(rel)] = n;
                walk_dir(sector, size, rel, depth + 1);
            } else {
                n.size = size;
                n.offset = base_ + uint64_t(sector) * kSector;
                if (n.offset > file_.size() || n.size > file_.size() - n.offset)
                    throw Error("disc image: " + rel + " lies past the end of the file (truncated image?)");
                nodes_[norm(rel)] = n;
                files_.emplace_back(rel, size);
            }
            if (left != 0 && left != 0xFFFF) walk_node(t, uint32_t(left) * 4, prefix, depth, seen);
            if (right == 0 || right == 0xFFFF) return;
            off = uint32_t(right) * 4;
        }
    }

    InputFile file_;
    int64_t mtime_ = 0;
    uint64_t base_ = 0;
    std::map<std::string, Node> nodes_;                       // normalised path -> node
    std::vector<std::pair<std::string, uint64_t>> files_;     // disc-case path, size
};

} // namespace

std::string XexInfo::version_text() const {
    return strf("%u.%u.%u.%u", version >> 28, (version >> 24) & 15, (version >> 8) & 0xFFFF, version & 0xFF);
}

std::string XexInfo::date_text() const {
    if (!timestamp) return "?";
    time_t t = time_t(timestamp);
    struct tm g;
#ifdef _WIN32
    gmtime_s(&g, &t);
#else
    gmtime_r(&t, &g);
#endif
    char b[40];
    strftime(b, sizeof b, "%Y-%m-%d %H:%M:%S UTC", &g);
    return b;
}

XexInfo parse_xex_header(const uint8_t* p, size_t n) {
    XexInfo x;
    if (n < 24 || memcmp(p, "XEX2", 4) != 0) {
        x.error = "not an Xbox 360 executable (no XEX2 header)";
        return x;
    }
    const uint32_t count = be32(p + 20);
    if (count > 4096 || 24 + size_t(count) * 8 > n) {
        x.error = "damaged XEX header";
        return x;
    }
    bool exec = false;
    for (uint32_t i = 0; i < count; ++i) {
        const uint32_t key = be32(p + 24 + i * 8), val = be32(p + 28 + i * 8);
        if (key == 0x00040006 && size_t(val) + 24 <= n) {   // execution info
            const uint8_t* e = p + val;
            x.media_id = be32(e);
            x.version = be32(e + 4);
            x.base_version = be32(e + 8);
            x.title_id = be32(e + 12);
            x.disc_number = e[18];
            x.disc_count = e[19];
            exec = true;
        } else if (key == 0x00018002 && size_t(val) + 8 <= n) {   // checksum + time stamp
            x.timestamp = be32(p + val + 4);
        }
    }
    if (!exec) {
        x.error = "XEX header without execution info";
        return x;
    }
    x.ok = true;
    return x;
}

XexInfo read_xex(const std::string& path) {
    XexInfo x;
    try {
        InputFile f;
        f.open(path);
        const size_t n = size_t(std::min<uint64_t>(f.size(), 64 * 1024));
        std::vector<uint8_t> head = f.read_vec(0, n);
        x = parse_xex_header(head.data(), head.size());
    } catch (const std::exception& e) {
        x.error = e.what();
    }
    return x;
}

std::string mount_xiso(const std::string& iso_path, uint64_t* partition) {
    std::shared_ptr<XisoFs> fs(new XisoFs(iso_path));
    const uint64_t base = fs->scan();
    if (partition) *partition = base;
    return mount_image(fs);
}

} // namespace sk8
