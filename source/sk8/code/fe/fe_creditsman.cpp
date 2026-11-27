// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cCreditsManager: loads data\fe\credits\credits.txt (scroll settings, then one credit entry per line).

#include "fe_creditsman.h"

#include "textparser.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/print.h"
#include "xcore/impl/xallocator.h"

#include <string.h>

/// Fonts a credit entry selects by index.
static const char *kFontNames[4] = { "Arial", "Times New Roman", "indynote_04", "ssxHelvBlkCond" };

namespace Sk8 {
namespace FE {

// 0x838094A8
#line 21
cCreditsManager::cCreditsManager()
{
    ParseCreditEntries();
}

// 0x83809508
cCreditsManager::~cCreditsManager()
{
    CleanCreditEntryVector();
}

// 0x83809550
/**
  \brief Loads the credits file and parses its settings and credit entries.
*/
#line 34
void cCreditsManager::ParseCreditEntries()
{

    unsigned int nLength = 0;


    char *pchFileBuffer = (char *)SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get().SyncLoad(
        "data\\fe\\credits\\credits.txt", &nLength, EA::Allocator::MEM_PERM, 16,
        &SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetCoreAllocator(kMemCategory_FE));
    XCORE_ASSERT(pchFileBuffer);


    Sk8::cTextParser tp;



    XCORE_PRINT("FE", "The length of the file is %d\n", nLength);
    tp.Init(pchFileBuffer, nLength);


    ExtractSettings(&tp);



    while (!tp.IsEOF())
    {
        ExtractCreditEntry(&tp);
    }

    // Scalar delete of the char buffer (as the binary does).
    delete pchFileBuffer;
}

// 0x83809678
/**
  \brief Reads the four start/end points and the three scroll speeds.
*/
void cCreditsManager::ExtractSettings(Sk8::cTextParser *ptp)
{
    for (int i = 0; i < 4; ++i)
        m_aStartEndPoints[i] = ptp->GetInteger();
    for (int i = 0; i < 3; ++i)
        m_aCreditSpeeds[i] = ptp->GetFloat();
}

// 0x83809728
/**
  \brief Reads one credit entry (font index, font size, line spacing, text) and keeps it if the text is not empty.
*/
void cCreditsManager::ExtractCreditEntry(Sk8::cTextParser *ptp)
{
    int kFontNameIndex = ptp->GetInteger();
    int nFontSize = ptp->GetInteger();
    float fLineSpace = ptp->GetFloat();
    const char *text = ptp->GetTokenStripQuotes();

    if (strlen(text) != 0)
    {
        int curLineOffset = 0;
        tCreditEntry *creditEntry = new (kMemCategory_FE, "credit-entry", EA::Allocator::MEM_PERM) tCreditEntry;
        creditEntry->m_strFont = kFontNames[kFontNameIndex];
        creditEntry->m_nFontSize = nFontSize;
        creditEntry->m_fLineSpacing = fLineSpace;
        creditEntry->m_strText = text;
        creditEntry->m_nLineOffset = curLineOffset;
        m_vData.push_back(creditEntry);
    }
}

// 0x83809848
/**
  \brief Deletes every credit entry and empties the list.
*/
void cCreditsManager::CleanCreditEntryVector()
{
    for (unsigned int i = 0; i < m_vData.size(); ++i)
    {
        tCreditEntry *pCreditEntry = m_vData[i];
        if (pCreditEntry != NULL)
            delete pCreditEntry;
    }

    m_vData.clear();
}

} // namespace FE
} // namespace Sk8
