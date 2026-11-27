// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The credits manager: loads the credits text file into a list of credit entries and scroll settings.

#ifndef FE_FE_CREDITSMAN_H
#define FE_FE_CREDITSMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/allocator.h"
#include "EASTL/vector.h"
#include "EASTL/string.h"
#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace FE {

/// One line of the credits: its text, font, font size, line offset and line spacing.
struct tCreditEntry
{
    eastl::basic_string<char,eastl::allocator> m_strText;
    eastl::basic_string<char,eastl::allocator> m_strFont;
    int m_nFontSize;
    int m_nLineOffset;
    float m_fLineSpacing;
};

} // namespace FE
} // namespace Sk8

namespace Sk8 {

class cTextParser;

namespace FE {

/// Credits data for the credits screen: the parsed credit entries (text, font, size, spacing), the three
/// scroll speeds and the four start/end points read from the credits file.
class cCreditsManager
{
    eastl::vector<tCreditEntry *,eastl::allocator> m_vData;
    float m_aCreditSpeeds[3];
    int m_aStartEndPoints[4];

public:
    cCreditsManager();

    virtual ~cCreditsManager();

private:
    void ParseCreditEntries();

    void ExtractSettings(Sk8::cTextParser *ptp);

    void ExtractCreditEntry(Sk8::cTextParser *ptp);

    void CleanCreditEntryVector();

public:
    int GetNumberOfCreditEntries()
    {
        return m_vData.size();
    }

    tCreditEntry *GetEntry(int nIndex)
    {
        return m_vData[nIndex];
    }

    float *GetSpeeds()
    {
        return m_aCreditSpeeds;
    }

    int *GetPoints()
    {
        return m_aStartEndPoints;
    }
};

} // namespace FE
} // namespace Sk8

#endif // FE_FE_CREDITSMAN_H
