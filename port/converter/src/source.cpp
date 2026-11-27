#include "sk8conv/source.h"
#include "sk8conv/arena.h"
#include "sk8conv/refpack.h"

#include <cstring>

namespace sk8 {

const char* blob_kind_name(BlobKind k) {
    switch (k) {
    case BlobKind::Loose: return "loose";
    case BlobKind::BigMember: return "big";
    default: return "xsf";
    }
}

std::unique_ptr<DataSet> DataSet::scan(const std::string& root) {
    std::unique_ptr<DataSet> ds(new DataSet);
    ds->root = root;
    std::vector<FileInfo> files = list_files(root);
    bool single = files.size() == 1 && !is_directory(root);
    for (const FileInfo& fi : files) {
        std::string full = single ? root : path_join(root, fi.rel);
        std::string ext = ext_of(fi.rel);
        Container c;
        c.rel = fi.rel;
        uint32_t ci = uint32_t(ds->containers.size());
        if (ext == ".big") {
            c.kind = BlobKind::BigMember;
            c.big.reset(new BigArchive);
            try {
                c.big->open(full);
                for (size_t i = 0; i < c.big->entries.size(); ++i) {
                    BlobInfo b;
                    b.kind = BlobKind::BigMember;
                    b.container = ci;
                    b.item = uint32_t(i);
                    b.name = c.big->entries[i].name;
                    b.stored_size = c.big->entries[i].stored_size;
                    ds->blobs.push_back(std::move(b));
                }
            } catch (const std::exception& e) {
                c.error = e.what();
            }
        } else if (ext == ".xsf") {
            c.kind = BlobKind::XsfRecord;
            c.file.reset(new InputFile);
            try {
                c.file->open(full);
                c.xsf = XsfFile::scan(*c.file);
                for (size_t i = 0; i < c.xsf.records.size(); ++i) {
                    BlobInfo b;
                    b.kind = BlobKind::XsfRecord;
                    b.container = ci;
                    b.item = uint32_t(i);
                    b.asset_id = c.xsf.records[i].id;
                    b.name = strf("%016llX", (unsigned long long)b.asset_id);
                    b.stored_size = c.xsf.records[i].size;
                    ds->blobs.push_back(std::move(b));
                }
            } catch (const std::exception& e) {
                c.error = e.what();
            }
        } else {
            BlobInfo b;
            b.kind = BlobKind::Loose;
            b.container = ci;
            b.stored_size = fi.size;
            ds->blobs.push_back(std::move(b));
        }
        ds->containers.push_back(std::move(c));
    }
    for (size_t i = 0; i < ds->blobs.size(); ++i) ds->blobs[i].index = i;
    return ds;
}

std::string DataSet::blob_path(const BlobInfo& b) const {
    const Container& c = containers[b.container];
    return b.kind == BlobKind::Loose ? c.rel : c.rel + ":" + b.name;
}

Blob DataSet::load(const BlobInfo& b, bool arenas_only) const {
    Blob out;
    out.info = &b;
    out.path = blob_path(b);
    const Container& c = containers[b.container];
    try {
        switch (b.kind) {
        case BlobKind::Loose: {
            std::string full = (containers.size() == 1 && !is_directory(root)) ? root : path_join(root, c.rel);
            InputFile f;
            f.open(full);
            uint8_t head[28];
            size_t k = size_t(std::min<uint64_t>(f.size(), sizeof head));
            f.read_at(0, head, k);
            out.is_arena = is_arena(head, k);
            if (out.is_arena || !arenas_only) {
                out.data = f.read_vec(0, size_t(f.size()));
                out.loaded = true;
            }
            break;
        }
        case BlobKind::BigMember: {
            const BigEntry& e = c.big->entries[b.item];
            out.was_compressed = e.compressed;
            if (e.compressed || !arenas_only) {
                out.data = c.big->read(b.item);
                out.loaded = true;
                out.is_arena = is_arena(out.data.data(), out.data.size());
            } else {
                std::vector<uint8_t> h = c.big->read_head(b.item, 28);
                out.is_arena = is_arena(h.data(), h.size());
                if (out.is_arena) {
                    out.data = c.big->read_stored(b.item);
                    out.loaded = true;
                }
            }
            break;
        }
        case BlobKind::XsfRecord: {
            out.was_compressed = c.xsf.format == 1;
            out.data = c.xsf.read_asset(*c.file, c.xsf.records[b.item]);
            out.loaded = true;
            out.is_arena = is_arena(out.data.data(), out.data.size());
            break;
        }
        }
    } catch (const std::exception& e) {
        out.error = e.what();
        out.loaded = false;
    }
    return out;
}

void DataSet::for_each(const WalkOptions& opt, const std::function<void(const Blob&, unsigned)>& fn) const {
    uint64_t total = 0;
    for (const BlobInfo& b : blobs) total += b.stored_size;
    ProgressReporter rep(opt.stage, total, opt.progress);
    parallel_for(blobs.size(), opt.threads, [&](size_t i, unsigned worker) {
        Blob blob = load(blobs[i], opt.arenas_only);
        fn(blob, worker);
        rep.advance(blobs[i].stored_size, blob.path);
    });
}

// ------------------------------------------------------------------ game sources

const char* const kBuildDev1011 = "dev-2007-10-11";
const char* const kBuildRetail = "retail";
const char* const kBuildUnknown = "unknown";
const char* const kBuildPs3Us = "ps3-us";
const char* const kBuildPs3Eu = "ps3-eu";

Ps3Sfo read_param_sfo(const std::string& path) {
    Ps3Sfo s;
    try {
        const std::vector<uint8_t> d = read_file(path);
        // header: "\0PSF", u32 version, u32 key table, u32 data table, u32 entries (little-endian); entries
        // {u16 key offset, u16 format, u32 length, u32 max length, u32 data offset}
        if (d.size() < 20 || memcmp(d.data(), "\0PSF", 4) != 0) {
            s.error = "not a PARAM.SFO file";
            return s;
        }
        const uint32_t keys = le32(&d[8]), data = le32(&d[12]), n = le32(&d[16]);
        if (20 + uint64_t(n) * 16 > d.size()) {
            s.error = "PARAM.SFO is cut short";
            return s;
        }
        for (uint32_t i = 0; i < n; ++i) {
            const uint8_t* e = &d[20 + 16 * size_t(i)];
            const size_t ko = keys + size_t(e[0] | (e[1] << 8)), dlen = le32(e + 4), dof = data + size_t(le32(e + 12));
            const unsigned fmt = unsigned(e[2] | (e[3] << 8));
            if (ko >= d.size() || dof + dlen > d.size()) continue;
            const std::string key(reinterpret_cast<const char*>(&d[ko]), strnlen(reinterpret_cast<const char*>(&d[ko]), d.size() - ko));
            if (fmt == 0x0404) continue;   // integers: not needed
            std::string v(reinterpret_cast<const char*>(&d[dof]), strnlen(reinterpret_cast<const char*>(&d[dof]), dlen));
            if (key == "TITLE") s.title = v;
            else if (key == "TITLE_ID") s.title_id = v;
            else if (key == "VERSION") s.version = v;
            else if (key == "APP_VER") s.app_ver = v;
            else if (key == "CATEGORY") s.category = v;
            else if (key == "PS3_SYSTEM_VER") s.system_ver = v;
        }
        s.ok = !s.title_id.empty();
        if (!s.ok) s.error = "PARAM.SFO has no TITLE_ID";
    } catch (const std::exception& e) {
        s.error = e.what();
    }
    return s;
}

bool is_skate_ps3_title(const std::string& title_id, const std::string& title) {
    if (title_id == "BLUS30059" || title_id == "BLES00125") return true;
    // other regions: the title is "skate." on the US disc; Skate 2 / 3 are "skate 2" / "skate 3"
    std::string t;
    for (char c : title) t += char(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
    return t == "skate." || t == "skate";
}

namespace {

// The data folder holds these (Xbox names) in every Skate build.
const char* const kSkateDataProbes[] = {"big", "content", "audio", "fe"};

bool looks_like_skate_data(const std::string& dir, std::string* missing) {
    for (const char* p : kSkateDataProbes)
        if (!is_directory(path_join(dir, p))) {
            *missing = p;
            return false;
        }
    return true;
}

// By default.xex's link time: the 2007-10-11 build (the 2007-10-11 build's data folder: 2007-10-12 00:00:42 UTC) and the
// US retail disc (2007-08-22 06:59:32 UTC, media id 7D3C6C51). Without default.xex (the data folder given
// directly) the data decides: the 2007-10-11 build has the loose fe/languages folder, the disc has not.
std::string identify_build(const XexInfo& x, const std::string& data_root) {
    if (x.ok) {
        if (x.timestamp == 0x470EB92Au) return kBuildDev1011;
        if (x.timestamp == 0x46CBDED4u) return kBuildRetail;
        return kBuildUnknown;
    }
    return is_directory(path_join(data_root, "fe/languages")) ? kBuildDev1011 : kBuildRetail;
}

} // namespace

std::string GameSource::description() const {
    std::string s = kind == Kind::DiscImage ? "disc image " : "folder ";
    s += input;
    if (platform == Platform::PS3 && kind == Kind::DiscImage) s += "; " + ps3_image.description();
    if (platform == Platform::PS3) {
        if (sfo.ok)
            s += "; PS3 PARAM.SFO title " + sfo.title_id + " \"" + sfo.title + "\" version " + sfo.version +
                 (sfo.app_ver.empty() ? "" : " app " + sfo.app_ver) + " system " + sfo.system_ver;
        else
            s += "; PS3 data folder given directly (no PARAM.SFO)";
    } else if (xex.ok)
        s += strf("; default.xex title %08X version %s base %s disc %u/%u media %08X linked %s", xex.title_id,
                  xex.version_text().c_str(), XexInfo{true, "", 0, 0, xex.base_version}.version_text().c_str(),
                  xex.disc_number, xex.disc_count, xex.media_id, xex.date_text().c_str());
    else
        s += "; no default.xex (data folder given directly)";
    s += strf("; data %llu files %.1f MB; build %s", (unsigned long long)data_files, double(data_bytes) / 1048576.0, build.c_str());
    return s;
}

GameSource::~GameSource() {
    if (!mount.empty()) unmount_image(mount);
}

namespace {

// A PS3 copy of Skate (docs/ps3_source.md): the extracted disc root (PS3_GAME/USRDIR/data), PS3_GAME, USRDIR or
// the data folder itself (PS3 arenas: content/textures/globaltextures.psg). Returns false when `path` is none of
// those; true with *error set when it is a PS3 folder that is not Skate or is incomplete.
bool open_ps3_folder(const std::string& path, GameSource* g, std::string* error) {
    std::string game;   // PS3_GAME folder
    if (is_directory(path_join(path, "PS3_GAME")) && file_exists(path_join(path, "PS3_GAME/PARAM.SFO"))) game = path_join(path, "PS3_GAME");
    else if (file_exists(path_join(path, "PARAM.SFO")) && is_directory(path_join(path, "USRDIR"))) game = path;
    else if (is_directory(path_join(path, "data")) && file_exists(path_join(path, "EBOOT.BIN"))) {
        const std::string up = path_join(path, "..");
        if (file_exists(path_join(up, "PARAM.SFO"))) game = up;
        g->data_root = path_join(path, "data");
    } else if (file_exists(path_join(path, "content/textures/globaltextures.psg"))) {
        g->data_root = path;
    } else {
        return false;
    }
    g->platform = GameSource::Platform::PS3;
    if (!game.empty()) {
        g->sfo = read_param_sfo(path_join(game, "PARAM.SFO"));
        if (!g->sfo.ok) {
            *error = "PARAM.SFO cannot be read (" + g->sfo.error + "): this is not a PlayStation 3 game folder.";
            return true;
        }
        if (!is_skate_ps3_title(g->sfo.title_id, g->sfo.title)) {
            *error = "This is another PlayStation 3 game (" + g->sfo.title_id + " \"" + g->sfo.title + "\"), not Skate.";
            return true;
        }
        if (g->data_root.empty()) g->data_root = path_join(game, "USRDIR/data");
    }
    std::string missing;
    if (!is_directory(g->data_root) || !looks_like_skate_data(g->data_root, &missing)) {
        *error = "The PlayStation 3 game's data folder is missing or incomplete (no \"USRDIR/data/" + missing + "\").";
        return true;
    }
    if (!file_exists(path_join(g->data_root, "content/textures/globaltextures.psg"))) {
        *error = "The PlayStation 3 game's data folder has no PS3 assets (content/textures/globaltextures.psg).";
        return true;
    }
    return true;
}

std::string ps3_build_name(const GameSource& g) {
    if (!g.sfo.ok) return "ps3";
    if (g.sfo.title_id == "BLUS30059") return kBuildPs3Us;
    if (g.sfo.title_id == "BLES00125") return kBuildPs3Eu;
    return "ps3-" + g.sfo.title_id;
}

// The image a .cue sheet names (FILE "<name>" BINARY), if it exists next to the sheet; "" otherwise.
std::string image_of_cue(const std::string& cue) {
    try {
        const std::vector<uint8_t> d = read_file(cue);
        if (d.size() > 64 * 1024) return "";
        const std::string t(d.begin(), d.end());
        const size_t f = t.find("FILE");
        if (f == std::string::npos) return "";
        const size_t q1 = t.find('"', f), q2 = q1 == std::string::npos ? q1 : t.find('"', q1 + 1);
        if (q2 == std::string::npos || q2 == q1 + 1) return "";
        const std::string name = t.substr(q1 + 1, q2 - q1 - 1);
        const std::string full = path_join(dir_of(cue), name);
        return file_exists(full) && !is_directory(full) ? full : "";
    } catch (const std::exception&) {
        return "";
    }
}

// A PS3 disc image (ps3iso.h): mounted, then checked like the extracted disc's root folder.
bool open_ps3_image(const std::string& path, GameSource* g, std::string* error) {
    g->kind = GameSource::Kind::DiscImage;
    g->platform = GameSource::Platform::PS3;
    try {
        g->mount = mount_ps3_iso(path, &g->ps3_image);
    } catch (const std::exception& e) {
        // ps3iso.cpp's own sentences ("this ... disc image is encrypted ...", "the disc key ...") stand alone
        std::string m = e.what();
        if (m.compare(0, 5, "this ") == 0 || m.compare(0, 4, "the ") == 0) {
            m[0] = char(m[0] - 'a' + 'A');
            *error = m + ".";
        } else {
            *error = "This PlayStation 3 disc image cannot be read: " + m + ".";
        }
        return false;
    }
    error->clear();
    if (!open_ps3_folder(g->mount, g, error)) {
        *error = "This PlayStation 3 disc image has no PS3_GAME folder with PARAM.SFO.";
        return false;
    }
    if (!error->empty()) return false;
    for (const FileInfo& f : list_files(g->data_root)) {
        ++g->data_files;
        g->data_bytes += f.size;
    }
    g->build = ps3_build_name(*g);
    return true;
}

} // namespace

std::unique_ptr<GameSource> open_game_source(const std::string& path_in, std::string* error) {
    std::unique_ptr<GameSource> g(new GameSource);
    std::string path = path_in;
    while (path.size() > 3 && (path.back() == '/' || path.back() == '\\')) path.pop_back();
    g->input = path;
    std::string root;   // disc root (holds default.xex), "" when the data folder was given
    try {
        if (is_directory(path)) {
            error->clear();
            if (open_ps3_folder(path, g.get(), error)) {
                if (!error->empty()) return nullptr;
                for (const FileInfo& f : list_files(g->data_root)) {
                    ++g->data_files;
                    g->data_bytes += f.size;
                }
                g->build = ps3_build_name(*g);
                return g;
            }
        }
        if (file_exists(path) && ext_of(path) == ".cue") {
            // a .cue sheet beside the image (some PS3 dumps come with one): its FILE line names the image
            const std::string image = image_of_cue(path);
            if (image.empty()) {
                *error = "This .cue file names no disc image next to it: choose the .iso file itself.";
                return nullptr;
            }
            path = image;
            g->input = path;
        }
        if (file_exists(path) && is_ps3_disc_image(path)) {
            if (!open_ps3_image(path, g.get(), error)) return nullptr;
            return g;
        }
        if (file_exists(path)) {
            g->kind = GameSource::Kind::DiscImage;
            try {
                g->mount = mount_xiso(path);
            } catch (const std::exception& e) {
                *error = "This file is not an Xbox 360 or PlayStation 3 disc image (" + std::string(e.what()) + ").";
                return nullptr;
            }
            root = g->mount;
        } else if (is_directory(path)) {
            g->kind = GameSource::Kind::Folder;
            if (file_exists(path_join(path, "default.xex")) || is_directory(path_join(path, "data"))) root = path;
        } else {
            *error = "Cannot open " + path + ".";
            return nullptr;
        }
        if (!root.empty()) {
            const std::string xex = path_join(root, "default.xex");
            if (!file_exists(xex)) {
                *error = "There is no default.xex in " + path + ": this is not an Xbox 360 game" +
                         (g->kind == GameSource::Kind::DiscImage ? " disc." : " folder.");
                return nullptr;
            }
            g->xex = read_xex(xex);
            if (!g->xex.ok) {
                *error = "default.xex cannot be read: " + g->xex.error + ".";
                return nullptr;
            }
            if (g->xex.title_id != kSkateTitleId) {
                *error = strf("This is another game (title id %08X), not Skate for Xbox 360 (title id %08X).", g->xex.title_id,
                              kSkateTitleId);
                return nullptr;
            }
            g->data_root = path_join(root, "data");
        } else {
            g->data_root = path;   // the data folder itself
        }
        std::string missing;
        if (!is_directory(g->data_root) || !looks_like_skate_data(g->data_root, &missing)) {
            *error = root.empty() ? "This folder is not the Skate game folder: pick the folder that holds default.xex and data, "
                                    "or the data folder itself (it has no \"" + missing + "\" folder)."
                                  : "The game's data folder is missing or incomplete (no \"data/" + missing + "\").";
            return nullptr;
        }
        for (const FileInfo& f : list_files(g->data_root)) {
            ++g->data_files;
            g->data_bytes += f.size;
        }
        g->build = identify_build(g->xex, g->data_root);
    } catch (const std::exception& e) {
        *error = std::string("Reading the game failed: ") + e.what();
        return nullptr;
    }
    return g;
}

} // namespace sk8