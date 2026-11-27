#include "sk8conv/io.h"
#include "sk8conv/endian.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <mutex>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace sk8 {

std::string strf(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    va_list ap2;
    va_copy(ap2, ap);
    int n = vsnprintf(nullptr, 0, fmt, ap);
    va_end(ap);
    std::string s(n > 0 ? size_t(n) : 0, '\0');
    if (n > 0) vsnprintf(&s[0], size_t(n) + 1, fmt, ap2);
    va_end(ap2);
    return s;
}

static fs::path to_path(const std::string& utf8) {
    return fs::u8path(utf8);
}

static std::string from_path(const fs::path& p) {
    return p.generic_u8string();
}

struct InputFile::Impl {
#ifdef _WIN32
    HANDLE h = INVALID_HANDLE_VALUE;
#else
    int fd = -1;
#endif
    std::shared_ptr<ImageFs> image;   // mounted image file: keeps the image open
};

// ---- mounted images

namespace {
std::mutex g_mount_mutex;
std::vector<std::pair<std::string, std::shared_ptr<ImageFs>>> g_mounts;

// Image of `path` and the path inside it, or nullptr.
std::shared_ptr<ImageFs> resolve_image(const std::string& path, std::string* rel) {
    std::lock_guard<std::mutex> g(g_mount_mutex);
    for (const auto& m : g_mounts) {
        if (path.size() >= m.first.size() && path.compare(0, m.first.size(), m.first) == 0) {
            std::string r = path.substr(m.first.size());
            while (!r.empty() && (r[0] == '/' || r[0] == '\\')) r.erase(0, 1);
            *rel = r;
            return m.second;
        }
    }
    return nullptr;
}
} // namespace

std::string mount_image(std::shared_ptr<ImageFs> fs) {
    std::string prefix = fs->image().path() + "::";
    std::lock_guard<std::mutex> g(g_mount_mutex);
    for (auto& m : g_mounts)
        if (m.first == prefix) {
            m.second = std::move(fs);
            return prefix;
        }
    g_mounts.emplace_back(prefix, std::move(fs));
    return prefix;
}

void unmount_image(const std::string& prefix) {
    std::lock_guard<std::mutex> g(g_mount_mutex);
    for (size_t i = 0; i < g_mounts.size(); ++i)
        if (g_mounts[i].first == prefix) {
            g_mounts.erase(g_mounts.begin() + std::ptrdiff_t(i));
            return;
        }
}

bool is_image_path(const std::string& path) {
    std::string rel;
    return resolve_image(path, &rel) != nullptr;
}

InputFile::InputFile() : impl_(new Impl) {}
InputFile::~InputFile() { close(); }

void InputFile::open(const std::string& path) {
    close();
    path_ = path;
    std::string rel;
    if (std::shared_ptr<ImageFs> img = resolve_image(path, &rel)) {
        ImageFs::Node n;
        if (!img->find(rel, &n) || n.dir) throw Error("cannot open " + path);
        if (n.offset > img->image().size() || n.size > img->image().size() - n.offset)
            throw Error("file extends past the end of the image: " + path);
        impl_->image = img;
        parent_ = &img->image();
        base_ = n.offset;
        size_ = n.size;
        return;
    }
#ifdef _WIN32
    std::wstring w = to_path(path).wstring();
    impl_->h = CreateFileW(w.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (impl_->h == INVALID_HANDLE_VALUE) throw Error("cannot open " + path);
    LARGE_INTEGER sz;
    if (!GetFileSizeEx(impl_->h, &sz)) throw Error("cannot size " + path);
    size_ = uint64_t(sz.QuadPart);
#else
    impl_->fd = ::open(path.c_str(), O_RDONLY);
    if (impl_->fd < 0) throw Error("cannot open " + path);
    struct stat st;
    if (fstat(impl_->fd, &st) != 0) throw Error("cannot size " + path);
    size_ = uint64_t(st.st_size);
#endif
}

void InputFile::close() {
    impl_->image.reset();
    parent_ = nullptr;
    base_ = 0;
#ifdef _WIN32
    if (impl_->h != INVALID_HANDLE_VALUE) CloseHandle(impl_->h);
    impl_->h = INVALID_HANDLE_VALUE;
#else
    if (impl_->fd >= 0) ::close(impl_->fd);
    impl_->fd = -1;
#endif
}

bool InputFile::is_open() const {
    if (parent_) return true;
#ifdef _WIN32
    return impl_->h != INVALID_HANDLE_VALUE;
#else
    return impl_->fd >= 0;
#endif
}

void InputFile::read_at(uint64_t offset, void* dst, size_t n) const {
    if (offset > size_ || n > size_ - offset)
        throw Error(strf("%s: read of %zu bytes at 0x%llX past end", path_.c_str(), n, (unsigned long long)offset));
    if (parent_) {
        impl_->image->read_at(base_ + offset, dst, n);
        return;
    }
    uint8_t* p = static_cast<uint8_t*>(dst);
    while (n) {
        size_t chunk = std::min<size_t>(n, size_t(1) << 30);
#ifdef _WIN32
        OVERLAPPED ov;
        memset(&ov, 0, sizeof ov);
        ov.Offset = DWORD(offset & 0xFFFFFFFFu);
        ov.OffsetHigh = DWORD(offset >> 32);
        DWORD got = 0;
        if (!ReadFile(impl_->h, p, DWORD(chunk), &got, &ov) || got == 0)
            throw Error("read failed: " + path_);
#else
        ssize_t got = pread(impl_->fd, p, chunk, off_t(offset));
        if (got <= 0) throw Error("read failed: " + path_);
#endif
        p += got;
        offset += uint64_t(got);
        n -= size_t(got);
    }
}

std::vector<uint8_t> InputFile::read_vec(uint64_t offset, size_t n) const {
    std::vector<uint8_t> v(n);
    if (n) read_at(offset, v.data(), n);
    return v;
}

std::vector<uint8_t> read_file(const std::string& path) {
    InputFile f;
    f.open(path);
    if (f.size() > SIZE_MAX / 2) throw Error("file too large to load whole: " + path);
    return f.read_vec(0, size_t(f.size()));
}

void make_dirs(const std::string& dir) {
    if (dir.empty()) return;
    std::error_code ec;
    fs::create_directories(to_path(dir), ec);
    if (ec && !fs::is_directory(to_path(dir))) throw Error("cannot create directory " + dir);
}

void write_file(const std::string& path, const uint8_t* data, size_t n) {
    if (is_image_path(path)) throw Error("cannot write into a disc image: " + path);
    fs::path p = to_path(path);
    if (p.has_parent_path()) make_dirs(from_path(p.parent_path()));
    fs::path tmp = p;
    tmp += ".tmp";
    {
        std::ofstream o(tmp, std::ios::binary | std::ios::trunc);
        if (!o) throw Error("cannot create " + path);
        if (n) o.write(reinterpret_cast<const char*>(data), std::streamsize(n));
        o.flush();
        if (!o) throw Error("write failed: " + path);
    }
    std::error_code ec;
    fs::rename(tmp, p, ec);
    if (ec) {
        fs::remove(p, ec);
        fs::rename(tmp, p, ec);
        if (ec) throw Error("cannot rename into " + path);
    }
}

void write_text(const std::string& path, const std::string& text) {
    write_file(path, reinterpret_cast<const uint8_t*>(text.data()), text.size());
}

bool file_exists(const std::string& path) {
    std::string rel;
    if (std::shared_ptr<ImageFs> img = resolve_image(path, &rel)) {
        ImageFs::Node n;
        return img->find(rel, &n) && !n.dir;
    }
    std::error_code ec;
    return fs::is_regular_file(to_path(path), ec);
}

bool is_directory(const std::string& path) {
    std::string rel;
    if (std::shared_ptr<ImageFs> img = resolve_image(path, &rel)) {
        ImageFs::Node n;
        return img->find(rel, &n) && n.dir;
    }
    std::error_code ec;
    return fs::is_directory(to_path(path), ec);
}

std::string lower(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
    return s;
}

static void sort_listing(std::vector<FileInfo>& out) {
    std::sort(out.begin(), out.end(), [](const FileInfo& a, const FileInfo& b) {
        std::string la = lower(a.rel), lb = lower(b.rel);
        return la != lb ? la < lb : a.rel < b.rel;
    });
}

std::vector<FileInfo> list_files(const std::string& root) {
    std::vector<FileInfo> out;
    std::string rel;
    if (std::shared_ptr<ImageFs> img = resolve_image(root, &rel)) {
        ImageFs::Node n;
        if (!img->find(rel, &n)) throw Error("not a file or directory: " + root);
        if (!n.dir) {
            size_t slash = rel.find_last_of("/\\");
            out.push_back({slash == std::string::npos ? rel : rel.substr(slash + 1), n.size});
            return out;
        }
        out = img->list(rel);
        sort_listing(out);
        return out;
    }
    fs::path r = to_path(root);
    std::error_code ec;
    if (fs::is_regular_file(r, ec)) {
        out.push_back({from_path(r.filename()), uint64_t(fs::file_size(r))});
        return out;
    }
    if (!fs::is_directory(r, ec)) throw Error("not a file or directory: " + root);
    for (auto it = fs::recursive_directory_iterator(r, fs::directory_options::skip_permission_denied);
         it != fs::recursive_directory_iterator(); ++it) {
        if (!it->is_regular_file(ec)) continue;
        FileInfo fi;
        // lexically: fs::relative canonicalises both paths, i.e. opens every file (and the root) again, which
        // cost minutes for the 8548-file 2007-10-11 folder on a USB disk (docs/first_run_import.md "Speed")
        fi.rel = from_path(it->path().lexically_relative(r));
        fi.size = uint64_t(it->file_size(ec));
        out.push_back(std::move(fi));
    }
    sort_listing(out);
    return out;
}

int64_t file_mtime(const std::string& path) {
    std::string rel;
    if (std::shared_ptr<ImageFs> img = resolve_image(path, &rel)) return img->mtime();
    std::error_code ec;
    auto t = fs::last_write_time(to_path(path), ec);
    return ec ? 0 : int64_t(t.time_since_epoch().count());
}

void copy_file_to(const std::string& src, const std::string& dst) {
    if (is_image_path(dst)) throw Error("cannot write into a disc image: " + dst);
    fs::path p = to_path(dst);
    if (p.has_parent_path()) make_dirs(from_path(p.parent_path()));
    fs::path tmp = p;
    tmp += ".tmp";
    std::error_code ec;
    if (!is_image_path(src)) {
        fs::copy_file(to_path(src), tmp, fs::copy_options::overwrite_existing, ec);
        if (ec) throw Error("cannot copy " + src + " -> " + dst + ": " + ec.message());
    } else {
        InputFile f;
        f.open(src);
        std::ofstream o(tmp, std::ios::binary | std::ios::trunc);
        if (!o) throw Error("cannot create " + dst);
        std::vector<uint8_t> buf(size_t(4) << 20);
        for (uint64_t at = 0; at < f.size();) {
            size_t n = size_t(std::min<uint64_t>(buf.size(), f.size() - at));
            f.read_at(at, buf.data(), n);
            o.write(reinterpret_cast<const char*>(buf.data()), std::streamsize(n));
            at += n;
        }
        o.flush();
        if (!o) throw Error("write failed: " + dst);
    }
    fs::rename(tmp, p, ec);
    if (ec) {
        fs::remove(p, ec);
        fs::rename(tmp, p, ec);
        if (ec) throw Error("cannot rename into " + dst);
    }
}

std::string ext_of(const std::string& path) {
    size_t slash = path.find_last_of("/\\");
    size_t dot = path.rfind('.');
    if (dot == std::string::npos || (slash != std::string::npos && dot < slash)) return "";
    return lower(path.substr(dot));
}

std::string path_join(const std::string& a, const std::string& b) {
    if (a.empty()) return b;
    if (b.empty()) return a;
    char c = a.back();
    return (c == '/' || c == '\\') ? a + b : a + "/" + b;
}

std::string replace_ext(const std::string& path, const std::string& new_ext) {
    size_t slash = path.find_last_of("/\\");
    size_t dot = path.rfind('.');
    if (dot == std::string::npos || (slash != std::string::npos && dot < slash)) return path + new_ext;
    return path.substr(0, dot) + new_ext;
}

std::string dir_of(const std::string& path) {
    size_t slash = path.find_last_of("/\\");
    return slash == std::string::npos ? std::string() : path.substr(0, slash);
}

} // namespace sk8
