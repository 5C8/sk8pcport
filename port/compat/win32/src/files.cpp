// files.cpp - Win32 / MSVC CRT file functions on POSIX (port/compat/win32, docs/linux_port.md).
//
// Every path the game passes goes through MapPath: first the platform's path filter (sk8w_path_filter, installed
// by port/platform's file guard: Xbox devices -> data root / cache, save packages, allowed directories, refusals),
// then '\\' -> '/' and a case-insensitive match of each component that does not exist as spelled (the data was
// made on Windows and on the console, where case never mattered).
#include "handles.h"

#include <dirent.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/types.h>
#include <unistd.h>

// The platform layer's path filter: 0 = use the path as it is, 1 = use `out`, 2 = refused (EACCES).
extern "C" int (*sk8w_path_filter)(const char* in, int write, char* out, size_t outSize) = nullptr;
// The platform's name filter of directory searches: 0 = report the entry as it is, 1 = report `out` instead,
// 2 = skip it (a save package search reports the console's names, without "." / "..": fsguard_posix.cpp).
extern "C" int (*sk8w_find_name_filter)(const char* spec, const char* hostName, char* out, size_t outSize) = nullptr;

namespace sk8w {

struct FileObj : Object
{
    int fd = -1;
    bool append = false;
    String path;
    FileObj() : Object(Kind::File) {}
};

struct FindObj : Object
{
    DIR* dir = nullptr;
    String dirPath, pattern, spec;
    FindObj() : Object(Kind::Find) {}
};

// Case-insensitive resolution of an absolute or relative POSIX path, component by component.
static String ResolveCase(const String& p)
{
    struct stat st;
    if (p.empty() || lstat(p.c_str(), &st) == 0)
        return p;
    String out = p[0] == '/' ? "/" : "";
    size_t i = p[0] == '/' ? 1 : 0;
    while (i <= p.size())
    {
        size_t j = p.find('/', i);
        if (j == String::npos)
            j = p.size();
        String comp = p.substr(i, j - i);
        i = j + 1;
        if (comp.empty())
            continue;
        String cand = out + comp;
        if (comp != "." && comp != ".." && lstat(cand.c_str(), &st) != 0)
        {
            DIR* d = opendir(out.empty() ? "." : out.c_str());
            if (d)
            {
                while (dirent* e = readdir(d))
                    if (!strcasecmp(e->d_name, comp.c_str()))
                    {
                        cand = out + e->d_name;
                        break;
                    }
                closedir(d);
            }
        }
        out = cand;
        if (j < p.size())
            out += '/';
    }
    return out;
}

bool MapPath(const char* in, bool write, String* out)
{
    if (!in)
    {
        errno = EINVAL;
        return false;
    }
    String p;
    if (sk8w_path_filter)
    {
        char buf[4096];
        int r = sk8w_path_filter(in, write ? 1 : 0, buf, sizeof(buf));
        if (r == 2)
        {
            errno = EACCES;
            return false;
        }
        p = r == 1 ? buf : in;
    }
    else
        p = in;
    for (char& c : p)
        if (c == '\\')
            c = '/';
    *out = ResolveCase(p);
    return true;
}

static FILETIME ToFileTime(const timespec& t)
{
    unsigned long long v = (unsigned long long)t.tv_sec * 10000000ULL + t.tv_nsec / 100 + 116444736000000000ULL;
    FILETIME f;
    f.dwLowDateTime = (DWORD)v;
    f.dwHighDateTime = (DWORD)(v >> 32);
    return f;
}

static DWORD AttributesOf(const struct stat& st, const char* name)
{
    DWORD a = S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : 0;
    if (!(st.st_mode & S_IWUSR))
        a |= FILE_ATTRIBUTE_READONLY;
    if (name && name[0] == '.' && strcmp(name, ".") && strcmp(name, ".."))
        a |= FILE_ATTRIBUTE_HIDDEN;
    return a ? a : FILE_ATTRIBUTE_NORMAL;
}

static void FillFindData(const String& full, const char* name, WIN32_FIND_DATAA* fd)
{
    memset(fd, 0, sizeof(*fd));
    struct stat st;
    if (stat(full.c_str(), &st) == 0)
    {
        fd->dwFileAttributes = AttributesOf(st, name);
        fd->ftCreationTime = ToFileTime(st.st_mtim);
        fd->ftLastAccessTime = ToFileTime(st.st_atim);
        fd->ftLastWriteTime = ToFileTime(st.st_mtim);
        fd->nFileSizeHigh = (DWORD)((unsigned long long)st.st_size >> 32);
        fd->nFileSizeLow = (DWORD)st.st_size;
    }
    strncpy(fd->cFileName, name, MAX_PATH - 1);
}

static bool FindNext(FindObj* f, WIN32_FIND_DATAA* fd)
{
    while (dirent* e = readdir(f->dir))
        if (fnmatch(f->pattern.c_str(), e->d_name, FNM_CASEFOLD) == 0 ||
            (f->pattern == "*.*"))
        {
            FillFindData(f->dirPath + "/" + e->d_name, e->d_name, fd);
            if (sk8w_find_name_filter)
            {
                char name[MAX_PATH];
                const int r = sk8w_find_name_filter(f->spec.c_str(), e->d_name, name, sizeof(name));
                if (r == 2)
                    continue;
                if (r == 1)
                {
                    strncpy(fd->cFileName, name, MAX_PATH - 1);
                    fd->cFileName[MAX_PATH - 1] = 0;
                    fd->cAlternateFileName[0] = 0;
                }
            }
            return true;
        }
    return false;
}

static void FindToWide(const WIN32_FIND_DATAA& a, WIN32_FIND_DATAW* w)
{
    memset(w, 0, sizeof(*w));
    w->dwFileAttributes = a.dwFileAttributes;
    w->ftCreationTime = a.ftCreationTime;
    w->ftLastAccessTime = a.ftLastAccessTime;
    w->ftLastWriteTime = a.ftLastWriteTime;
    w->nFileSizeHigh = a.nFileSizeHigh;
    w->nFileSizeLow = a.nFileSizeLow;
    U16String n = Utf8ToWide(a.cFileName);
    memcpy(w->cFileName, n.c_str(), (n.size() < MAX_PATH - 1 ? n.size() : MAX_PATH - 1) * sizeof(wchar_t));
}

static FileObj* FileFrom(HANDLE h)
{
    return (FileObj*)FromHandle(h, Kind::File);
}

static bool MkdirParents(const String& p)
{
    (void)p;
    return true;
}

}  // namespace sk8w

using namespace sk8w;

BOOL sk8w_CloseFileObject(Object* o)
{
    if (o->kind == Kind::File)
    {
        FileObj* f = (FileObj*)o;
        if (f->fd >= 0)
            close(f->fd);
        f->fd = -1;
    }
    else if (o->kind == Kind::Find)
    {
        FindObj* f = (FindObj*)o;
        if (f->dir)
            closedir(f->dir);
        f->dir = nullptr;
    }
    Release(o);
    return TRUE;
}

extern "C" {

// ---- handles -------------------------------------------------------------------------------------------
HANDLE WINAPI CreateFileA(LPCSTR name, DWORD access, DWORD, LPSECURITY_ATTRIBUTES, DWORD disposition, DWORD flags,
                          HANDLE)
{
    const bool write = (access & (GENERIC_WRITE | GENERIC_ALL | FILE_WRITE_DATA | FILE_APPEND_DATA)) != 0 ||
                       disposition == CREATE_ALWAYS || disposition == CREATE_NEW || disposition == TRUNCATE_EXISTING;
    String path;
    if (!MapPath(name, write, &path))
    {
        SetErrnoError(errno);
        return INVALID_HANDLE_VALUE;
    }
    int of = 0;
    const bool rd = (access & (GENERIC_READ | GENERIC_ALL | FILE_READ_DATA)) != 0;
    of = write ? (rd ? O_RDWR : O_WRONLY) : O_RDONLY;
    switch (disposition)
    {
        case CREATE_NEW: of |= O_CREAT | O_EXCL; break;
        case CREATE_ALWAYS: of |= O_CREAT | O_TRUNC; break;
        case OPEN_ALWAYS: of |= O_CREAT; break;
        case TRUNCATE_EXISTING: of |= O_TRUNC; break;
        default: break;
    }
    struct stat st;
    const bool existed = stat(path.c_str(), &st) == 0;
    if (existed && S_ISDIR(st.st_mode))
    {
        if (!(flags & FILE_FLAG_BACKUP_SEMANTICS))
        {
            SetLastError(ERROR_ACCESS_DENIED);
            return INVALID_HANDLE_VALUE;
        }
        of = O_RDONLY | O_DIRECTORY;
    }
    int fd = open(path.c_str(), of | O_CLOEXEC, 0644);
    if (fd < 0)
    {
        SetErrnoError(errno == EEXIST ? EEXIST : errno);
        if (errno == EEXIST)
            SetLastError(ERROR_FILE_EXISTS);
        return INVALID_HANDLE_VALUE;
    }
    if (flags & FILE_FLAG_DELETE_ON_CLOSE)
        unlink(path.c_str());
    FileObj* f = new FileObj;
    f->fd = fd;
    f->path = path;
    // Win32 sets ERROR_ALREADY_EXISTS on a successful CREATE_ALWAYS / OPEN_ALWAYS of an existing file.
    SetLastError(existed && (disposition == CREATE_ALWAYS || disposition == OPEN_ALWAYS) ? ERROR_ALREADY_EXISTS : 0);
    return ToHandle(f);
}

HANDLE WINAPI CreateFileW(LPCWSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa, DWORD disposition,
                          DWORD flags, HANDLE t)
{
    return CreateFileA(WideToUtf8(name).c_str(), access, share, sa, disposition, flags, t);
}

static HANDLE gStd[3];
HANDLE WINAPI GetStdHandle(DWORD which)
{
    int idx = which == STD_INPUT_HANDLE ? 0 : which == STD_OUTPUT_HANDLE ? 1 : which == STD_ERROR_HANDLE ? 2 : -1;
    if (idx < 0)
        return INVALID_HANDLE_VALUE;
    if (!gStd[idx])
    {
        FileObj* f = new FileObj;
        f->fd = idx;
        f->refs = 1 << 20;   // never closed
        gStd[idx] = ToHandle(f);
    }
    return gStd[idx];
}

BOOL WINAPI ReadFile(HANDLE h, LPVOID buf, DWORD n, LPDWORD got, LPOVERLAPPED ov)
{
    FileObj* f = FileFrom(h);
    if (!f)
    {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    ssize_t r;
    // Overlapped requests complete synchronously (positional read at the request's offset): the caller sees an
    // immediate completion, which Win32 allows.
    if (ov)
    {
        off_t off = (off_t)(((unsigned long long)ov->OffsetHigh << 32) | ov->Offset);
        size_t done = 0;
        do
        {
            r = pread(f->fd, (char*)buf + done, n - done, off + (off_t)done);
            if (r > 0)
                done += (size_t)r;
        } while ((r > 0 && done < n) || (r < 0 && errno == EINTR));
        if (r < 0)
        {
            SetErrnoError(errno);
            ov->Internal = (ULONG_PTR)0xC0000185;   // STATUS_IO_DEVICE_ERROR
            return FALSE;
        }
        ov->Internal = 0;
        ov->InternalHigh = done;
        if (got)
            *got = (DWORD)done;
        if (ov->hEvent)
            SetEvent((HANDLE)((ULONG_PTR)ov->hEvent & ~(ULONG_PTR)1));
        if (done == 0 && n > 0)
        {
            SetLastError(ERROR_HANDLE_EOF);
            return FALSE;
        }
        return TRUE;
    }
    size_t done = 0;
    do
    {
        r = read(f->fd, (char*)buf + done, n - done);
        if (r > 0)
            done += (size_t)r;
    } while ((r > 0 && done < n) || (r < 0 && errno == EINTR));
    if (got)
        *got = (DWORD)done;
    if (r < 0)
    {
        SetErrnoError(errno);
        return FALSE;
    }
    return TRUE;
}

BOOL WINAPI WriteFile(HANDLE h, LPCVOID buf, DWORD n, LPDWORD put, LPOVERLAPPED ov)
{
    FileObj* f = FileFrom(h);
    if (!f)
    {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    size_t done = 0;
    ssize_t r = 0;
    off_t off = ov ? (off_t)(((unsigned long long)ov->OffsetHigh << 32) | ov->Offset) : 0;
    while (done < n)
    {
        r = ov ? pwrite(f->fd, (const char*)buf + done, n - done, off + (off_t)done)
               : write(f->fd, (const char*)buf + done, n - done);
        if (r < 0 && errno == EINTR)
            continue;
        if (r <= 0)
            break;
        done += (size_t)r;
    }
    if (put)
        *put = (DWORD)done;
    if (ov)
    {
        ov->Internal = 0;
        ov->InternalHigh = done;
        if (ov->hEvent)
            SetEvent((HANDLE)((ULONG_PTR)ov->hEvent & ~(ULONG_PTR)1));
    }
    if (r < 0)
    {
        SetErrnoError(errno);
        return FALSE;
    }
    return TRUE;
}

BOOL WINAPI ReadFileEx(HANDLE h, LPVOID buf, DWORD n, LPOVERLAPPED ov, LPOVERLAPPED_COMPLETION_ROUTINE done)
{
    DWORD got = 0;
    BOOL ok = ReadFile(h, buf, n, &got, ov);
    if (done)
        done(ok ? 0 : GetLastError(), got, ov);
    return ok || GetLastError() == ERROR_HANDLE_EOF;
}

BOOL WINAPI GetOverlappedResult(HANDLE, LPOVERLAPPED ov, LPDWORD n, BOOL)
{
    if (n)
        *n = (DWORD)ov->InternalHigh;
    if (ov->Internal != 0)
    {
        SetLastError(ERROR_GEN_FAILURE);
        return FALSE;
    }
    if (ov->InternalHigh == 0)
    {
        SetLastError(ERROR_HANDLE_EOF);
        return FALSE;
    }
    return TRUE;
}

BOOL WINAPI CancelIo(HANDLE)
{
    return TRUE;
}

BOOL WINAPI FlushFileBuffers(HANDLE h)
{
    FileObj* f = FileFrom(h);
    return f && fsync(f->fd) == 0;
}

DWORD WINAPI SetFilePointer(HANDLE h, LONG lo, PLONG hi, DWORD method)
{
    FileObj* f = FileFrom(h);
    if (!f)
    {
        SetLastError(ERROR_INVALID_HANDLE);
        return INVALID_SET_FILE_POINTER;
    }
    long long d = hi ? (((long long)*hi << 32) | (unsigned long)lo) : (long long)lo;
    off_t r = lseek(f->fd, (off_t)d, method == FILE_BEGIN ? SEEK_SET : method == FILE_CURRENT ? SEEK_CUR : SEEK_END);
    if (r < 0)
    {
        SetLastError(ERROR_NEGATIVE_SEEK);
        return INVALID_SET_FILE_POINTER;
    }
    if (hi)
        *hi = (LONG)((unsigned long long)r >> 32);
    SetLastError(0);
    return (DWORD)r;
}

BOOL WINAPI SetFilePointerEx(HANDLE h, LARGE_INTEGER d, PLARGE_INTEGER out, DWORD method)
{
    FileObj* f = FileFrom(h);
    if (!f)
        return FALSE;
    off_t r = lseek(f->fd, (off_t)d.QuadPart,
                    method == FILE_BEGIN ? SEEK_SET : method == FILE_CURRENT ? SEEK_CUR : SEEK_END);
    if (r < 0)
    {
        SetErrnoError(errno);
        return FALSE;
    }
    if (out)
        out->QuadPart = r;
    return TRUE;
}

BOOL WINAPI SetEndOfFile(HANDLE h)
{
    FileObj* f = FileFrom(h);
    if (!f)
        return FALSE;
    off_t pos = lseek(f->fd, 0, SEEK_CUR);
    return ftruncate(f->fd, pos) == 0;
}

DWORD WINAPI GetFileSize(HANDLE h, LPDWORD hi)
{
    FileObj* f = FileFrom(h);
    struct stat st;
    if (!f || fstat(f->fd, &st) != 0)
    {
        SetLastError(ERROR_INVALID_HANDLE);
        return INVALID_FILE_SIZE;
    }
    if (hi)
        *hi = (DWORD)((unsigned long long)st.st_size >> 32);
    return (DWORD)st.st_size;
}

BOOL WINAPI GetFileSizeEx(HANDLE h, PLARGE_INTEGER size)
{
    FileObj* f = FileFrom(h);
    struct stat st;
    if (!f || fstat(f->fd, &st) != 0)
        return FALSE;
    size->QuadPart = st.st_size;
    return TRUE;
}

DWORD WINAPI GetFileType(HANDLE h)
{
    FileObj* f = FileFrom(h);
    struct stat st;
    if (!f || fstat(f->fd, &st) != 0)
        return FILE_TYPE_UNKNOWN;
    if (S_ISREG(st.st_mode) || S_ISDIR(st.st_mode))
        return FILE_TYPE_DISK;
    if (S_ISCHR(st.st_mode))
        return FILE_TYPE_CHAR;
    return FILE_TYPE_PIPE;
}

BOOL WINAPI GetFileTime(HANDLE h, LPFILETIME c, LPFILETIME a, LPFILETIME w)
{
    FileObj* f = FileFrom(h);
    struct stat st;
    if (!f || fstat(f->fd, &st) != 0)
        return FALSE;
    if (c)
        *c = ToFileTime(st.st_mtim);
    if (a)
        *a = ToFileTime(st.st_atim);
    if (w)
        *w = ToFileTime(st.st_mtim);
    return TRUE;
}

BOOL WINAPI SetFileTime(HANDLE, const FILETIME*, const FILETIME*, const FILETIME*)
{
    return TRUE;
}

// ---- names ---------------------------------------------------------------------------------------------
BOOL WINAPI DeleteFileA(LPCSTR name)
{
    String p;
    if (!MapPath(name, true, &p) || unlink(p.c_str()) != 0)
    {
        SetErrnoError(errno);
        return FALSE;
    }
    return TRUE;
}
BOOL WINAPI DeleteFileW(LPCWSTR name)
{
    return DeleteFileA(WideToUtf8(name).c_str());
}
BOOL WINAPI CopyFileA(LPCSTR from, LPCSTR to, BOOL failIfExists)
{
    String a, b;
    if (!MapPath(from, false, &a) || !MapPath(to, true, &b))
    {
        SetErrnoError(errno);
        return FALSE;
    }
    int in = open(a.c_str(), O_RDONLY | O_CLOEXEC);
    if (in < 0)
    {
        SetErrnoError(errno);
        return FALSE;
    }
    int out = open(b.c_str(), O_WRONLY | O_CREAT | O_CLOEXEC | (failIfExists ? O_EXCL : O_TRUNC), 0644);
    if (out < 0)
    {
        SetErrnoError(errno);
        close(in);
        return FALSE;
    }
    char buf[65536];
    ssize_t r;
    bool ok = true;
    while ((r = read(in, buf, sizeof(buf))) > 0)
        if (write(out, buf, (size_t)r) != r)
        {
            ok = false;
            break;
        }
    close(in);
    close(out);
    return ok && r >= 0;
}
BOOL WINAPI MoveFileExA(LPCSTR from, LPCSTR to, DWORD flags)
{
    String a, b;
    if (!MapPath(from, true, &a) || !MapPath(to, true, &b))
    {
        SetErrnoError(errno);
        return FALSE;
    }
    struct stat st;
    if (!(flags & MOVEFILE_REPLACE_EXISTING) && stat(b.c_str(), &st) == 0)
    {
        SetLastError(ERROR_ALREADY_EXISTS);
        return FALSE;
    }
    if (rename(a.c_str(), b.c_str()) != 0)
    {
        SetErrnoError(errno);
        return FALSE;
    }
    if (flags & MOVEFILE_WRITE_THROUGH)
        sync();
    return TRUE;
}
BOOL WINAPI MoveFileA(LPCSTR from, LPCSTR to)
{
    return MoveFileExA(from, to, 0);
}
BOOL WINAPI MoveFileW(LPCWSTR from, LPCWSTR to)
{
    return MoveFileExA(WideToUtf8(from).c_str(), WideToUtf8(to).c_str(), 0);
}
BOOL WINAPI MoveFileExW(LPCWSTR from, LPCWSTR to, DWORD flags)
{
    return MoveFileExA(WideToUtf8(from).c_str(), WideToUtf8(to).c_str(), flags);
}
BOOL WINAPI CreateDirectoryA(LPCSTR name, LPSECURITY_ATTRIBUTES)
{
    String p;
    if (!MapPath(name, true, &p))
    {
        SetErrnoError(errno);
        return FALSE;
    }
    if (mkdir(p.c_str(), 0755) != 0)
    {
        SetErrnoError(errno);
        return FALSE;
    }
    return TRUE;
}
BOOL WINAPI CreateDirectoryW(LPCWSTR name, LPSECURITY_ATTRIBUTES sa)
{
    return CreateDirectoryA(WideToUtf8(name).c_str(), sa);
}
BOOL WINAPI RemoveDirectoryA(LPCSTR name)
{
    String p;
    if (!MapPath(name, true, &p) || rmdir(p.c_str()) != 0)
    {
        SetErrnoError(errno);
        return FALSE;
    }
    return TRUE;
}
BOOL WINAPI RemoveDirectoryW(LPCWSTR name)
{
    return RemoveDirectoryA(WideToUtf8(name).c_str());
}
DWORD WINAPI GetFileAttributesA(LPCSTR name)
{
    String p;
    struct stat st;
    if (!MapPath(name, false, &p) || stat(p.c_str(), &st) != 0)
    {
        SetErrnoError(errno);
        return INVALID_FILE_ATTRIBUTES;
    }
    const char* base = strrchr(p.c_str(), '/');
    return AttributesOf(st, base ? base + 1 : p.c_str());
}
DWORD WINAPI GetFileAttributesW(LPCWSTR name)
{
    return GetFileAttributesA(WideToUtf8(name).c_str());
}
BOOL WINAPI GetFileAttributesExA(LPCSTR name, GET_FILEEX_INFO_LEVELS, LPVOID info)
{
    String p;
    struct stat st;
    if (!MapPath(name, false, &p) || stat(p.c_str(), &st) != 0)
    {
        SetErrnoError(errno);
        return FALSE;
    }
    WIN32_FILE_ATTRIBUTE_DATA* d = (WIN32_FILE_ATTRIBUTE_DATA*)info;
    const char* base = strrchr(p.c_str(), '/');
    d->dwFileAttributes = AttributesOf(st, base ? base + 1 : p.c_str());
    d->ftCreationTime = ToFileTime(st.st_mtim);
    d->ftLastAccessTime = ToFileTime(st.st_atim);
    d->ftLastWriteTime = ToFileTime(st.st_mtim);
    d->nFileSizeHigh = (DWORD)((unsigned long long)st.st_size >> 32);
    d->nFileSizeLow = (DWORD)st.st_size;
    return TRUE;
}
BOOL WINAPI GetFileAttributesExW(LPCWSTR name, GET_FILEEX_INFO_LEVELS l, LPVOID info)
{
    return GetFileAttributesExA(WideToUtf8(name).c_str(), l, info);
}
BOOL WINAPI SetFileAttributesA(LPCSTR name, DWORD attrs)
{
    String p;
    struct stat st;
    if (!MapPath(name, true, &p) || stat(p.c_str(), &st) != 0)
        return FALSE;
    mode_t m = st.st_mode & 07777;
    m = (attrs & FILE_ATTRIBUTE_READONLY) ? (m & ~0222) : (m | S_IWUSR);
    return chmod(p.c_str(), m) == 0;
}

HANDLE WINAPI FindFirstFileA(LPCSTR spec, LPWIN32_FIND_DATAA fd)
{
    // The whole spec goes through the path filter (a save package's "rmcsave:\*" maps as a unit), then splits.
    String mapped;
    if (!MapPath(spec ? spec : "", false, &mapped))
    {
        SetErrnoError(errno);
        return INVALID_HANDLE_VALUE;
    }
    size_t slash = mapped.find_last_of('/');
    String path = slash == String::npos ? String(".") : mapped.substr(0, slash);
    String pattern = slash == String::npos ? mapped : mapped.substr(slash + 1);
    if (path.empty())
        path = "/";
    FindObj* f = new FindObj;
    f->dir = opendir(path.c_str());
    if (!f->dir)
    {
        SetLastError(errno == ENOENT ? ERROR_PATH_NOT_FOUND : ErrnoToWin32(errno));
        delete f;
        return INVALID_HANDLE_VALUE;
    }
    f->dirPath = path;
    f->pattern = pattern;
    f->spec = spec ? spec : "";
    if (!FindNext(f, fd))
    {
        closedir(f->dir);
        delete f;
        SetLastError(ERROR_FILE_NOT_FOUND);
        return INVALID_HANDLE_VALUE;
    }
    return ToHandle(f);
}
BOOL WINAPI FindNextFileA(HANDLE h, LPWIN32_FIND_DATAA fd)
{
    FindObj* f = (FindObj*)FromHandle(h, Kind::Find);
    if (!f || !FindNext(f, fd))
    {
        SetLastError(ERROR_NO_MORE_FILES);
        return FALSE;
    }
    return TRUE;
}
HANDLE WINAPI FindFirstFileW(LPCWSTR spec, LPWIN32_FIND_DATAW fd)
{
    WIN32_FIND_DATAA a;
    HANDLE h = FindFirstFileA(WideToUtf8(spec).c_str(), &a);
    if (h != INVALID_HANDLE_VALUE)
        FindToWide(a, fd);
    return h;
}
BOOL WINAPI FindNextFileW(HANDLE h, LPWIN32_FIND_DATAW fd)
{
    WIN32_FIND_DATAA a;
    if (!FindNextFileA(h, &a))
        return FALSE;
    FindToWide(a, fd);
    return TRUE;
}
BOOL WINAPI FindClose(HANDLE h)
{
    Object* o = (Object*)FromHandle(h, Kind::Find);
    return o ? sk8w_CloseFileObject(o) : FALSE;
}

DWORD WINAPI GetFullPathNameA(LPCSTR name, DWORD n, LPSTR buf, LPSTR* filePart)
{
    String p(name ? name : "");
    for (char& c : p)
        if (c == '\\')
            c = '/';
    if (p.empty() || p[0] != '/')
    {
        char cwd[4096];
        if (getcwd(cwd, sizeof(cwd)))
            p = String(cwd) + "/" + p;
    }
    if (p.size() + 1 > n)
        return (DWORD)p.size() + 1;
    memcpy(buf, p.c_str(), p.size() + 1);
    if (filePart)
    {
        char* s = strrchr(buf, '/');
        *filePart = s ? s + 1 : buf;
    }
    return (DWORD)p.size();
}
DWORD WINAPI GetCurrentDirectoryA(DWORD n, LPSTR buf)
{
    char cwd[4096];
    if (!getcwd(cwd, sizeof(cwd)))
        return 0;
    DWORD len = (DWORD)strlen(cwd);
    if (len + 1 > n)
        return len + 1;
    memcpy(buf, cwd, len + 1);
    return len;
}
BOOL WINAPI SetCurrentDirectoryA(LPCSTR name)
{
    String p;
    return MapPath(name, false, &p) && chdir(p.c_str()) == 0;
}
DWORD WINAPI GetTempPathA(DWORD n, LPSTR buf)
{
    const char* t = getenv("TMPDIR");
    String p = String(t && *t ? t : "/tmp") + "/";
    if (p.size() + 1 > n)
        return (DWORD)p.size() + 1;
    memcpy(buf, p.c_str(), p.size() + 1);
    return (DWORD)p.size();
}
BOOL WINAPI GetDiskFreeSpaceExA(LPCSTR dir, PULARGE_INTEGER avail, PULARGE_INTEGER total, PULARGE_INTEGER freeBytes)
{
    String p;
    struct statvfs v;
    if (!MapPath(dir ? dir : ".", false, &p) || statvfs(p.c_str(), &v) != 0)
        return FALSE;
    if (avail)
        avail->QuadPart = (ULONGLONG)v.f_bavail * v.f_frsize;
    if (total)
        total->QuadPart = (ULONGLONG)v.f_blocks * v.f_frsize;
    if (freeBytes)
        freeBytes->QuadPart = (ULONGLONG)v.f_bfree * v.f_frsize;
    return TRUE;
}

// ---- MSVC CRT file functions ---------------------------------------------------------------------------
FILE* _sk8_fopen(const char* name, const char* mode)
{
    const bool write = mode && (strchr(mode, 'w') || strchr(mode, 'a') || strchr(mode, '+'));
    String p;
    if (!MapPath(name, write, &p))
        return nullptr;
    // MSVC mode letters glibc does not know: 't' (text), 'c' / 'n' (commit), 'S' / 'R' / 'T' / 'D' (hints)
    char m[16];
    size_t k = 0;
    for (const char* c = mode; c && *c && k < sizeof(m) - 1; ++c)
        if (strchr("rwab+x", *c))
            m[k++] = *c;
    m[k] = 0;
    return fopen(p.c_str(), m);
}
FILE* _fsopen(const char* name, const char* mode, int)
{
    return _sk8_fopen(name, mode);
}
int _sk8_remove(const char* name)
{
    String p;
    return MapPath(name, true, &p) ? remove(p.c_str()) : -1;
}
int _sk8_rename(const char* a, const char* b)
{
    String x, y;
    return MapPath(a, true, &x) && MapPath(b, true, &y) ? rename(x.c_str(), y.c_str()) : -1;
}
int _access(const char* name, int mode)
{
    String p;
    if (!MapPath(name, (mode & 2) != 0, &p))
        return -1;
    return access(p.c_str(), (mode & 2 ? W_OK : 0) | (mode & 4 ? R_OK : 0) | F_OK);
}
int _mkdir(const char* name)
{
    String p;
    return MapPath(name, true, &p) ? mkdir(p.c_str(), 0755) : -1;
}
int _rmdir(const char* name)
{
    String p;
    return MapPath(name, true, &p) ? rmdir(p.c_str()) : -1;
}
int _chdir(const char* name)
{
    String p;
    return MapPath(name, false, &p) ? chdir(p.c_str()) : -1;
}
char* _getcwd(char* buf, int size)
{
    return getcwd(buf, (size_t)size);
}
int _unlink(const char* name)
{
    String p;
    return MapPath(name, true, &p) ? unlink(p.c_str()) : -1;
}
static int OpenFlags(int f)
{
    int o = (f & _O_RDWR) ? O_RDWR : (f & _O_WRONLY) ? O_WRONLY : O_RDONLY;
    if (f & _O_APPEND)
        o |= O_APPEND;
    if (f & _O_CREAT)
        o |= O_CREAT;
    if (f & _O_TRUNC)
        o |= O_TRUNC;
    if (f & _O_EXCL)
        o |= O_EXCL;
    return o | O_CLOEXEC;
}
int _open(const char* name, int flags, ...)
{
    String p;
    if (!MapPath(name, (flags & (_O_WRONLY | _O_RDWR | _O_CREAT | _O_TRUNC)) != 0, &p))
        return -1;
    return open(p.c_str(), OpenFlags(flags), 0644);
}
int _sopen(const char* name, int flags, int, ...)
{
    return _open(name, flags);
}
int _read(int fd, void* buf, unsigned int n)
{
    return (int)read(fd, buf, n);
}
int _write(int fd, const void* buf, unsigned int n)
{
    return (int)write(fd, buf, n);
}
int _close(int fd)
{
    return close(fd);
}
long _lseek(int fd, long off, int whence)
{
    return (long)lseek(fd, off, whence);
}
long long _lseeki64(int fd, long long off, int whence)
{
    return (long long)lseek(fd, (off_t)off, whence);
}
long _tell(int fd)
{
    return (long)lseek(fd, 0, SEEK_CUR);
}
long _filelength(int fd)
{
    struct stat st;
    return fstat(fd, &st) == 0 ? (long)st.st_size : -1;
}
int _eof(int fd)
{
    struct stat st;
    if (fstat(fd, &st) != 0)
        return -1;
    return lseek(fd, 0, SEEK_CUR) >= st.st_size;
}
int _fileno(FILE* f)
{
    return fileno(f);
}
FILE* _fdopen(int fd, const char* mode)
{
    return fdopen(fd, mode);
}
int _fseeki64(FILE* f, long long off, int whence)
{
    return fseeko(f, (off_t)off, whence);
}
long long _ftelli64(FILE* f)
{
    return (long long)ftello(f);
}
static void ToMsStat(const struct stat& s, struct _stat64i32* o)
{
    memset(o, 0, sizeof(*o));
    o->st_dev = (unsigned)s.st_dev;
    o->st_ino = (unsigned short)s.st_ino;
    o->st_mode = (unsigned short)((S_ISDIR(s.st_mode) ? _S_IFDIR : S_ISREG(s.st_mode) ? _S_IFREG : 0) |
                                  (s.st_mode & S_IRUSR ? _S_IREAD : 0) | (s.st_mode & S_IWUSR ? _S_IWRITE : 0));
    o->st_nlink = (short)s.st_nlink;
    o->st_size = (long)s.st_size;
    o->st_atime = s.st_atim.tv_sec;
    o->st_mtime = s.st_mtim.tv_sec;
    o->st_ctime = s.st_ctim.tv_sec;
}
int _sk8_stat(const char* name, struct _stat64i32* st)
{
    String p;
    struct stat s;
    if (!MapPath(name, false, &p) || stat(p.c_str(), &s) != 0)
        return -1;
    ToMsStat(s, st);
    return 0;
}
int _sk8_fstat(int fd, struct _stat64i32* st)
{
    struct stat s;
    if (fstat(fd, &s) != 0)
        return -1;
    ToMsStat(s, st);
    return 0;
}

}  // extern "C"
