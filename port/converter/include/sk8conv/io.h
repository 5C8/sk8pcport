// File access: positioned reads (no file is ever required to fit in the address space, so a
// 32-bit build can walk the 2 GB stream files), whole-file helpers, sorted directory walk.
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace sk8 {

// Read-only file with thread-safe positioned reads (pread / ReadFile + OVERLAPPED).
class InputFile {
public:
    InputFile();
    ~InputFile();
    InputFile(const InputFile&) = delete;
    InputFile& operator=(const InputFile&) = delete;
    // Paths are UTF-8. Throws sk8::Error on failure.
    void open(const std::string& path);
    void close();
    bool is_open() const;
    uint64_t size() const { return size_; }
    const std::string& path() const { return path_; }
    // Reads exactly n bytes at `offset`; throws on a short read.
    void read_at(uint64_t offset, void* dst, size_t n) const;
    std::vector<uint8_t> read_vec(uint64_t offset, size_t n) const;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    uint64_t base_ = 0;                  // mounted image file: offset of the data in the image
    const InputFile* parent_ = nullptr;  // mounted image file: the image itself
    uint64_t size_ = 0;
    std::string path_;
};

std::vector<uint8_t> read_file(const std::string& path);
// Writes through a temporary name and renames, so an interrupted run never leaves a half file.
void write_file(const std::string& path, const uint8_t* data, size_t n);
inline void write_file(const std::string& path, const std::vector<uint8_t>& v) {
    write_file(path, v.data(), v.size());
}
void write_text(const std::string& path, const std::string& text);
void make_dirs(const std::string& dir);
bool file_exists(const std::string& path);
bool is_directory(const std::string& path);

struct FileInfo {
    std::string rel;     // path relative to the root, '/' separators
    uint64_t size = 0;
};
// Every regular file under root, sorted by lower-cased relative path then exact path: the same
// order on every OS and file system, which is what makes the job output deterministic.
std::vector<FileInfo> list_files(const std::string& root);

// ---- read-only image file systems (disc images)
//
// An image (e.g. an Xbox 360 disc, xiso.h) is mounted under a path prefix "<image path>::"; every
// function above that reads (InputFile, read_file, list_files, file_exists, is_directory) and
// file_mtime / copy_file resolve paths under a mounted prefix inside the image, so the whole
// converter can read straight from the image without extracting it. Images are read-only: the
// writers refuse mounted paths. Files of an image are contiguous extents of the image file.
class ImageFs {
public:
    virtual ~ImageFs() = default;
    struct Node {
        bool dir = false;
        uint64_t size = 0;       // file size (directories: 0)
        uint64_t offset = 0;     // byte offset of the file's data in the image file
    };
    // rel: '/' or '\\' separated, relative to the image root ("" = root); case-insensitive.
    virtual bool find(const std::string& rel, Node* node) const = 0;
    // Every regular file under the directory rel, with paths relative to it ('/' separators).
    virtual std::vector<FileInfo> list(const std::string& rel) const = 0;
    virtual const InputFile& image() const = 0;
    // Reads image bytes (offset in the image file). Images that store some sectors transformed (encrypted
    // PS3 discs, ps3iso.h) override it; the default reads the image file as it is.
    virtual void read_at(uint64_t offset, void* dst, size_t n) const { image().read_at(offset, dst, n); }
    // One time stamp for every file (the image file's own modification time), so a resumed
    // conversion sees unchanged inputs.
    virtual int64_t mtime() const = 0;
};
// Mounts `fs` and returns its prefix ("<image path>::"); paths are then prefix + rel.
std::string mount_image(std::shared_ptr<ImageFs> fs);
void unmount_image(const std::string& prefix);
// true if `path` lies in a mounted image.
bool is_image_path(const std::string& path);

// Modification time of a file (a mounted image's time for its files), 0 if unknown.
int64_t file_mtime(const std::string& path);
// Copies a file (also out of a mounted image) to `dst` (a real path) through `dst`.tmp.
void copy_file_to(const std::string& src, const std::string& dst);

std::string lower(std::string s);
std::string ext_of(const std::string& path);          // lower-case, with the dot; "" if none
std::string path_join(const std::string& a, const std::string& b);
std::string replace_ext(const std::string& path, const std::string& new_ext);
std::string dir_of(const std::string& path);

} // namespace sk8
