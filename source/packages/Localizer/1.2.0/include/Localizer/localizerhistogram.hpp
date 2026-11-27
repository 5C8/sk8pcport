// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA Localizer: LocalizerHistogram, the character table that maps 16-bit wide strings to 8-bit packed strings.

#ifndef LOCALIZER_LOCALIZERHISTOGRAM_HPP
#define LOCALIZER_LOCALIZERHISTOGRAM_HPP

#if defined _MSC_VER
    #pragma once
#endif

#define MAX_WIDE_CHAR_HISTOGRAM_ENTRIES (3072)

namespace EA {
namespace Localizer {

/// Character histogram loaded from the language data: packs 16-bit wide strings into 8-bit
/// strings and back. Codes 0-127 stand for themselves; mEntryTable maps codes 128-255 to single-byte
/// entries or to the first byte of double-byte entries, 256 and up to double-byte entries.
class LocalizerHistogram
{
protected:
    int mNumEntries;
    unsigned short mEntryTable[MAX_WIDE_CHAR_HISTOGRAM_ENTRIES];

public:
    void EndianSwap();

    bool PackString(char *string, int string_size, const unsigned short *wide_string);

    bool UnpackString(unsigned short *wide_string, int wide_string_size, const char *string);

    void AddEntry(unsigned short wide_char);
};

/// Builds a LocalizerHistogram from character frequencies (the language extractor tool
/// side): AddEntry counts a character, BuildTable fills the entry table, most frequent first.
class LocalizerHistogramBuilder : public LocalizerHistogram
{
    int mTotalFrequency;
    int mFrequencyTable[65536];

public:
    LocalizerHistogramBuilder();

    void AddEntry(unsigned short wide_char);

    void BuildTable();
};

} // namespace Localizer
} // namespace EA

#endif // LOCALIZER_LOCALIZERHISTOGRAM_HPP
