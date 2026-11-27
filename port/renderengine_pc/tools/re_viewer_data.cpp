// re_viewer_data.cpp: see re_viewer_data.h. Uses the converter library's BIG / RefPack / stream readers.
#include "re_viewer_data.h"

#include "sk8conv/big.h"
#include "sk8conv/io.h"
#include "sk8conv/stream.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <map>
#include <memory>

namespace re_viewer {

namespace {

std::string Norm(std::string s)
{
    for (char &c : s)
        c = c == '/' ? static_cast<char>(92) : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::map<std::string, std::unique_ptr<sk8::BigArchive>> g_bigs;

uint32_t Crc(const uint8_t *p, size_t n, uint32_t crc = 0xFFFFFFFFu)
{
    static uint32_t table[256];
    static bool init = false;
    if (!init)
    {
        for (uint32_t i = 0; i < 256; ++i)
        {
            uint32_t c = i;
            for (int k = 0; k < 8; ++k)
                c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[i] = c;
        }
        init = true;
    }
    for (size_t i = 0; i < n; ++i)
        crc = table[(crc ^ p[i]) & 0xFF] ^ (crc >> 8);
    return crc;
}

void Be32(std::vector<uint8_t> &v, uint32_t x)
{
    v.push_back(uint8_t(x >> 24));
    v.push_back(uint8_t(x >> 16));
    v.push_back(uint8_t(x >> 8));
    v.push_back(uint8_t(x));
}

void Chunk(std::vector<uint8_t> &png, const char *type, const std::vector<uint8_t> &data)
{
    Be32(png, uint32_t(data.size()));
    std::vector<uint8_t> td(type, type + 4);
    td.insert(td.end(), data.begin(), data.end());
    png.insert(png.end(), td.begin(), td.end());
    Be32(png, Crc(td.data(), td.size()) ^ 0xFFFFFFFFu);
}

} // namespace

bool ReadBigMember(const std::string &bigPath, const std::string &name, std::vector<uint8_t> *out)
{
    try
    {
        auto &big = g_bigs[bigPath];
        if (!big)
        {
            big.reset(new sk8::BigArchive());
            big->open(bigPath);
        }
        const std::string want = Norm(name);
        for (size_t i = 0; i < big->entries.size(); ++i)
        {
            if (Norm(big->entries[i].name) == want)
            {
                *out = big->read(i);
                return true;
            }
        }
    }
    catch (const std::exception &e)
    {
        std::fprintf(stderr, "ReadBigMember %s: %s\n", bigPath.c_str(), e.what());
    }
    return false;
}

bool ReadFile(const std::string &path, std::vector<uint8_t> *out)
{
    FILE *f = std::fopen(path.c_str(), "rb");
    if (f == nullptr)
        return false;
    std::fseek(f, 0, SEEK_END);
    const long n = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    out->resize(size_t(n));
    const size_t got = n > 0 ? std::fread(out->data(), 1, size_t(n), f) : 0;
    std::fclose(f);
    return got == size_t(n);
}

bool ListStream(const std::string &csfPath, std::vector<StreamRecord> *records)
{
    try
    {
        sk8::InputFile f;
        f.open(csfPath);
        const sk8::XsfFile x = sk8::XsfFile::scan(f, sk8::kLittle);
        records->clear();
        for (size_t i = 0; i < x.records.size(); ++i)
            records->push_back(StreamRecord{x.records[i].id, uint32_t(i), x.records[i].size});
        return true;
    }
    catch (const std::exception &e)
    {
        std::fprintf(stderr, "ListStream %s: %s\n", csfPath.c_str(), e.what());
        return false;
    }
}

bool ReadStreamRecord(const std::string &csfPath, uint32_t index, std::vector<uint8_t> *out)
{
    try
    {
        sk8::InputFile f;
        f.open(csfPath);
        const sk8::XsfFile x = sk8::XsfFile::scan(f, sk8::kLittle);
        if (index >= x.records.size())
            return false;
        *out = x.read_asset(f, x.records[index]);
        return true;
    }
    catch (const std::exception &e)
    {
        std::fprintf(stderr, "ReadStreamRecord %s: %s\n", csfPath.c_str(), e.what());
        return false;
    }
}

bool ForEachStreamRecord(const std::string &csfPath, const std::function<bool(uint32_t, uint64_t, const std::vector<uint8_t> &)> &f)
{
    try
    {
        sk8::InputFile file;
        file.open(csfPath);
        const sk8::XsfFile x = sk8::XsfFile::scan(file, sk8::kLittle);
        for (size_t i = 0; i < x.records.size(); ++i)
        {
            const std::vector<uint8_t> bytes = x.read_asset(file, x.records[i]);
            if (!f(uint32_t(i), x.records[i].id, bytes))
                break;
        }
        return true;
    }
    catch (const std::exception &e)
    {
        std::fprintf(stderr, "ForEachStreamRecord %s: %s\n", csfPath.c_str(), e.what());
        return false;
    }
}

bool WritePng(const std::string &path, const uint8_t *rgba, uint32_t width, uint32_t height)
{
    std::vector<uint8_t> raw;
    raw.reserve(size_t(height) * (width * 4 + 1));
    for (uint32_t y = 0; y < height; ++y)
    {
        raw.push_back(0);
        raw.insert(raw.end(), rgba + size_t(y) * width * 4, rgba + size_t(y + 1) * width * 4);
    }
    // zlib stream of stored deflate blocks
    std::vector<uint8_t> z = {0x78, 0x01};
    uint32_t a = 1, b = 0;
    for (uint8_t c : raw)
    {
        a = (a + c) % 65521;
        b = (b + a) % 65521;
    }
    size_t pos = 0;
    while (pos < raw.size() || raw.empty())
    {
        const size_t n = std::min<size_t>(65535, raw.size() - pos);
        const bool last = pos + n >= raw.size();
        z.push_back(last ? 1 : 0);
        z.push_back(uint8_t(n));
        z.push_back(uint8_t(n >> 8));
        z.push_back(uint8_t(~n));
        z.push_back(uint8_t(~n >> 8));
        z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n);
        pos += n;
        if (raw.empty())
            break;
    }
    Be32(z, (b << 16) | a);

    std::vector<uint8_t> png = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    std::vector<uint8_t> ihdr;
    Be32(ihdr, width);
    Be32(ihdr, height);
    ihdr.push_back(8);
    ihdr.push_back(6);
    ihdr.push_back(0);
    ihdr.push_back(0);
    ihdr.push_back(0);
    Chunk(png, "IHDR", ihdr);
    Chunk(png, "IDAT", z);
    Chunk(png, "IEND", {});
    FILE *f = std::fopen(path.c_str(), "wb");
    if (f == nullptr)
        return false;
    std::fwrite(png.data(), 1, png.size(), f);
    std::fclose(f);
    return true;
}

} // namespace re_viewer
