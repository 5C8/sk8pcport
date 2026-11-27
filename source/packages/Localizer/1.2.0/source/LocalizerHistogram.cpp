// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LocalizerHistogram (packing of wide strings into 8-bit strings) and LocalizerHistogramBuilder.

#include "Localizer/localizerhistogram.hpp"
#include "Localizer/localizer.hpp"
#include "user/LocalizerUserInclude.h"

// MAX_WIDE_CHAR_HISTOGRAM_ENTRIES (the size of mEntryTable, checked by AddEntry) comes from localizerhistogram.hpp.

/// Debug switch: packing then passes characters 128-255 through and drops the others.
int DisableWideStringHistogram = 0;

namespace EA {
namespace Localizer {

// 0x830FD2C0
void LocalizerHistogram::EndianSwap()
{
    EndianSwap::SwapEndian(mNumEntries);
    for (int n = 0; n < mNumEntries; n++)
    {
        EndianSwap::SwapEndian(mEntryTable[n]);
    }
}

// 0x830FD330
bool LocalizerHistogram::PackString(char *string, int string_size, const unsigned short *wide_string)
{
    bool error = false;
    int string_pos = 0;
    int wide_string_pos = 0;
    while (string_pos < string_size)
    {
        unsigned short wide_char = wide_string[wide_string_pos++];

        if (wide_char >= 0xff80)
        {
            wide_char = wide_char - 0xff00;
        }

        if (wide_char < 128)
        {
            // Values < 128 are not in the histogram
            string[string_pos++] = (char)wide_char;
        }
        else if (DisableWideStringHistogram)
        {
            // Histogram disabled.
            if (wide_char < 256)
            {
                string[string_pos++] = (char)wide_char;
            }
        }
        else
        {
            // Search the histogram
            int histogram_index;
            for (histogram_index = 128; histogram_index < mNumEntries; histogram_index++)
            {
                if (mEntryTable[histogram_index] == wide_char)
                {
                    break;
                }
            }

            if (histogram_index == mNumEntries)
            {
                // Not found.
                error = true;
            }
            else if (histogram_index < 256)
            {
                // Single byte histogram entry
                string[string_pos++] = (char)histogram_index;
            }
            else
            {
                // Double byte histogram entry
                int index128;
                for (index128 = 128; index128 < 256; index128++)
                {
                    if (mEntryTable[index128] == histogram_index / 128)
                    {
                        string[string_pos++] = index128;
                        string[string_pos++] = (histogram_index % 128) + 128;
                        break;
                    }
                }
                if (index128 == 256)
                {
                    // This should not be possible.
                    error = true;
                }
            }
        }
        if (wide_char == 0)
        {
            break;
        }
    }
    return !error;
}

// 0x830FD5B0
bool LocalizerHistogram::UnpackString(unsigned short *wide_string, int wide_string_size, const char *string)
{
    bool error = false;
    int wide_string_pos = 0;
    int string_pos = 0;
    while (wide_string_pos < wide_string_size)
    {
        unsigned short wide_char;
        unsigned char c1 = string[string_pos++];
        if (c1 < 128)
        {
            // Values < 128 are not in the histogram
            wide_char = c1;
        }
        else if (DisableWideStringHistogram)
        {
            // Histogram disabled
            // The byte is the character: c1 is unsigned, so bytes above 127 are not
            // sign-extended
            wide_char = c1;
        }
        else
        {
            unsigned short index = mEntryTable[c1];
            if (index >= 128)
            {
                // Single byte histogram entry
                wide_char = index;
            }
            else if (index == 0)
            {
                // Error.  This char 'c1' has no entry in the histogram.
                // The best thing to do is pass it straight through.
                wide_char = c1;
            }
            else
            {
                // Double byte histogram entry
                unsigned char c2 = string[string_pos++];
                if (c2 < 128)
                {
                    // Error
                    wide_char = 0;
                }
                else
                {
                    wide_char = mEntryTable[index * 128 + c2 - 128];
                }
            }
            if (wide_char == 0)
            {
                // Entry was not in the table.
                error = true;
                wide_char = '_';    // Pick a default character?
            }
        }

        wide_string[wide_string_pos++] = wide_char;

        if (wide_char == 0)
        {
            break;
        }
    }
    return !error;
}

// 0x830FD748
void LocalizerHistogram::AddEntry(unsigned short wide_char)
{
    // Do we have it already?
    unsigned short wide_string[2] = {wide_char, 0};
    char string[4];
    if (PackString(string, sizeof(string), wide_string))
    {
        // We have it already
        return;
    }

    if (wide_char >= 0xff80)
    {
        wide_char = wide_char - 0xff00;
    }

    // See if we can also add this new entry in the 'single byte' histogram range.
    if ((wide_char < 256) && (mEntryTable[wide_char] == 0))
    {
        // Single byte histogram entry
        mEntryTable[wide_char] = wide_char;
        return;
    }

    // See if there is still space in the single byte range
    // This will save memory, but it makes the code a little more complicated.
    int index128;
    for (index128 = 128; index128 < 256; index128++)
    {
        if (mEntryTable[index128] == 0)
        {
            mEntryTable[index128] = wide_char;
            return;
        }
    }

    // Double byte histogram entry
    USER_LOCALIZER_ASSERT(mNumEntries < MAX_WIDE_CHAR_HISTOGRAM_ENTRIES, "Table too small.");
    mEntryTable[mNumEntries++] = wide_char;
}

// 0x830FD8E0
void LocalizerHistogramBuilder::AddEntry(unsigned short wide_char)
{
    if (wide_char >= 0xff80)
    {
        wide_char = wide_char - 0xff00;
    }

    mFrequencyTable[wide_char]++;

    mTotalFrequency++;
}

// 0x830FD958
void LocalizerHistogramBuilder::BuildTable()
{
    mNumEntries = 256;
    USER_LOCALIZER_MEMSET(mEntryTable, 0, sizeof(mEntryTable));

    // Create the single byte histogram entries
    int index128;
    for (index128 = 128; index128 < 256; index128++)
    {
        if (mFrequencyTable[index128])
        {
            mEntryTable[index128] = index128;
        }
    }

    // Count how many double byte histogram entries we will need.
    int num_double_byte_entries = 0;
    for (int wide_char = 256; wide_char < 65536; wide_char++)
    {
        if (mFrequencyTable[wide_char])
        {
            num_double_byte_entries++;
        }
    }

    // We need to reserve this many slots between 128 -> 256 to handle the double byte histogram entries.
    int num_double_byte_indicies = (num_double_byte_entries + 127) / 128;
    for (index128 = 128; (index128 < 256) && num_double_byte_indicies; index128++)
    {
        if (mEntryTable[index128] == 0)
        {
            num_double_byte_indicies--;
            mEntryTable[index128] = num_double_byte_indicies + 2;   // +2 because we start at 256
        }
    }

    // Todo - handle this case gracefully.
    // This happens if we have too many characters in the 128 -> 256 range and there isn't enough room
    // to create the double byte indicies.
    USER_LOCALIZER_ASSERT(num_double_byte_indicies == 0, "Entry not found");


    // Add entries, starting with the highest frequency first.
    // We go through this loop as many times as there are unique frequencies
    int current_frequency = 0x7fffffff;
    while (current_frequency > 0)
    {
        int next_frequency = 0;
        for (int wide_char = 256; wide_char < 65536; wide_char++)
        {
            int frequency = mFrequencyTable[wide_char];
            if (frequency > current_frequency)
            {
                // We've already handled this one
            }
            else if (frequency == current_frequency)
            {
                LocalizerHistogram::AddEntry(wide_char);
            }
            else if (frequency > next_frequency)
            {
                next_frequency = frequency;
            }
        }
        current_frequency = next_frequency;
    }
}

} // namespace Localizer
} // namespace EA
