// sk8grain_test: converter test of the grain banks. For every shipped bank, the converter's output (<name>.converted,
// sk8convert fmt-convert) must equal grain_check.py's little-endian image and pass the PC check
// (AudBoard::CheckConverted, as AudBoard::Initialze calls it); then the bank is read as Initialze does and checks every part with SndPlayer1::GetFileInfo (the real header reader):
// a known rate, a sample count, and the parts' total length against the bank's sample length.
//   sk8grain_test <dir of grain_check.py ... <out dir>>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

#include "grainplayer/audboard.h"
#include "rw/audio/core/plugins/sndplayer1.h"

static std::vector<char> Read(const std::string &p)
{
    std::vector<char> d;
    FILE *f = fopen(p.c_str(), "rb");
    if (!f)
        return d;
    fseek(f, 0, SEEK_END);
    d.resize(ftell(f));
    fseek(f, 0, SEEK_SET);
    fread(d.data(), 1, d.size(), f);
    fclose(f);
    return d;
}

int main(int argc, char **argv)
{
    if (argc < 2)
        return 1;
    const std::string dir = argv[1];
    FILE *l = fopen((dir + "/list.txt").c_str(), "r");
    if (!l)
        return 2;
    char name[256];
    int n = 0, bad = 0, parts = 0;
    while (fscanf(l, "%255s", name) == 1)
    {
        std::vector<char> b = Read(dir + "/" + name + ".converted"), e = Read(dir + "/" + name + ".expected");
        ++n;
        AudBoard::CheckConverted(b.data());   // logs a bank that is not little-endian
        if (b.size() != e.size() || memcmp(b.data(), e.data(), e.size()) != 0)
        {
            printf("%s: differs from the expected image\n", name);
            ++bad;
            continue;
        }
        // Initialze's reads
        float *pBank = reinterpret_cast<float *>(b.data());
        const float grainSize = *pBank++;
        const float fileLength = *pBank++;
        const int numParts = *reinterpret_cast<int *>(pBank);
        pBank += 2;
        const int *mapping = reinterpret_cast<const int *>(pBank);
        char *sndData = reinterpret_cast<char *>(const_cast<int *>(mapping + numParts));
        double seconds = 0;
        bool ok = grainSize > 0 && fileLength > 0 && numParts > 0;
        for (int i = 0; i < numParts && ok; ++i)
        {
            ok = mapping[i] >= 0 && sndData + mapping[i] + 8 <= b.data() + b.size();
            if (!ok)
                break;
            rw::audio::core::SndPlayer1::FileInfo info;
            rw::audio::core::SndPlayer1::GetFileInfo(sndData + mapping[i], &info);
            ok = info.numChannels == 1 && info.sampleRate >= 8000 && info.sampleRate <= 48000 && info.numSamples > 0;
            seconds += double(info.numSamples) / info.sampleRate;
        }
        if (ok && fabs(seconds - fileLength) > 0.05 * fileLength + grainSize)
            ok = false;
        parts += numParts;
        if (!ok)
        {
            printf("%s: inconsistent (grain %.3f s, length %.3f s, %d parts, parts %.3f s)\n", name, grainSize, fileLength, numParts, seconds);
            ++bad;
        }
    }
    printf("%d grain banks, %d parts, %d bad\n", n, parts, bad);
    return bad ? 3 : 0;
}
