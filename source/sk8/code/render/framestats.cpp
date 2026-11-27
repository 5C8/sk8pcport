// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render debug overlays drawn with the debug font: heap and small block allocator memory, the small
/// object allocator's buckets, memory per category, render metrics, the frame rate and the game version.

#include "framestats.h"

#include "graphicsman.h"
#include "renderman.h"
#include "xbox2graphicsman.h"
#include "debug/manager.h"
#include "debug/widget/widgetrenderer.h"
#include "render/font/font.h"
#include "render/font/fontmanager.h"
#include "rw/core/stdc/string.h"
#include "rw/math/vpu/scalar.h"
#include "scaffold/singletons/thexallocator.h"
#include "xcore/impl/dynamicsoa.h"
#include "xcore/impl/xallocator.h"

#include <math.h>

namespace Sk8 {
namespace Render {

/**
  \brief Shows the free memory of each heap and of the small block allocator (verbose: also the heap
         sizes, the small block fragmentation and reserved size), in yellow; the text is kept on screen.
  \param fStartX   Left edge.
  \param fStartY   Top of the first line (moved up when the lines would run off the screen).
  \param bVerbose  Whether to show the sizes too.
*/
// 0x82F3DE88
void DisplayMemAvail(float fStartX, float fStartY, bool bVerbose)
{
#line 27
    XCORE_ASSERT(GfxMan->GetCurrentCameraIndex()==CAMERAIDX_ORTHO_SCREENSPACE);

    cFont *font = GfxMan->fontMan->GetDebugFont();
    font->SetColor(xcore::tRGBA::kYellow);
    font->SetDrawShadow(true);

    const unsigned int numHeaps = TheXAllocator::Get().GetNumHeaps();

    // One line per heap and one for the small block allocator, all above the bottom of the screen.
    const float lineHeight = font->GetMaxCharHeight();
    const float maxStartY = ((float)GfxMan->GetScreenHeight() / lineHeight - (float)(numHeaps + 2)) * lineHeight;
    if (fStartY > maxStartY)
        fStartY = maxStartY;

    if (bVerbose)
    {
        for (unsigned int heap = 0; heap < numHeaps; ++heap)
        {
            const char *heapName = TheXAllocator::Get().GetHeapName(heap);
            const unsigned int heapSize = TheXAllocator::Get().GetHeapSize(heap);
            const unsigned int heapSizeAlloced = TheXAllocator::Get().GetHeapSizeAlloced(heap);
            font->Printf(fStartX, fStartY, "%16s = %dkB of %dkB", heapName, (heapSize - heapSizeAlloced) >> 10, heapSize >> 10);
            fStartY += lineHeight;
        }

        font->Printf(fStartX, fStartY, "%16s = %dkB (%3.2f) of %dKB", "SmallBlock",
                     (TheXAllocator::Get().GetSmallBlockTotalSizeReserved() - TheXAllocator::Get().GetSmallBlockAllocs()) >> 10,
                     TheXAllocator::Get().GetSmallBlockFragmentation(),
                     TheXAllocator::Get().GetSmallBlockTotalSizeReserved() >> 10);
    }
    else
    {
        for (unsigned int heap = 0; heap < numHeaps; ++heap)
        {
            const char *heapName = TheXAllocator::Get().GetHeapName(heap);
            const unsigned int heapSize = TheXAllocator::Get().GetHeapSize(heap);
            const unsigned int heapSizeAlloced = TheXAllocator::Get().GetHeapSizeAlloced(heap);
            font->Printf(fStartX, fStartY, "%16s = %dkB", heapName, (heapSize - heapSizeAlloced) >> 10);
            fStartY += lineHeight;
        }

        font->Printf(fStartX, fStartY, "%16s = %dkB", "SmallBlock",
                     (TheXAllocator::Get().GetSmallBlockTotalSizeReserved() - TheXAllocator::Get().GetSmallBlockAllocs()) >> 10);
    }

    font->SetDrawShadow(false);
}

/**
  \brief Shows the small object allocator's buckets on a grey panel, one line each: block size, blocks
         in use (pages), most blocks used (pages), per-block sizing waste (total kB), blocks per page and
         unused bytes per page; then the free space, sizing error, page overhead and usage totals.
  \param fStartX   Left edge.
  \param fStartY   Top of the header line.
  \param bVerbose  Unused.
*/
// 0x82F3E488
void DisplaySOAStatus(float fStartX, float fStartY, bool bVerbose)
{
    const xcore::tRGBA panelColour(0.5f, 0.5f, 0.5f, 0.6f);
    cFont *font = GfxMan->fontMan->GetDebugFont();
    const float lineHeight = font->GetMaxCharHeight() - 2.0f;

    // The panel spans 28 lines (header, the buckets and the totals) and 600 pixels, with a 16 pixel border.
    const float panelHeight = lineHeight * 28.0f;
    Sk8::Debug::WidgetRenderer::DrawRectangle(rw::math::vpu::Vector2(fStartX - 16.0f, fStartY - 16.0f),
                                              rw::math::vpu::Vector2(fStartX + 600.0f - 16.0f, fStartY + panelHeight - 16.0f),
                                              panelColour);

    font->SetColor(xcore::tRGBA::kYellow);
    font->Printf(fStartX, fStartY, "Bytes");
    font->Printf(fStartX + 50.0f, fStartY, "Allocs(pages)");
    font->Printf(fStartX + 175.0f, fStartY, "Free (pages)");
    font->Printf(fStartX + 300.0f, fStartY, "Waste (total)");
    font->Printf(fStartX + 400.0f, fStartY, "Max/Page");
    font->Printf(fStartX + 500.0f, fStartY, "Overhead");
    font->SetColor(xcore::tRGBA::kWhite);

    int overhead = 0;
    int freeSpace = 0;
    int sizingError = 0;
    int line = 1;
    for (unsigned int bin = 0; bin < (unsigned int)EA::Allocator::DynamicSmallOjbectAllocator::kNumBuckets; ++bin, ++line)
    {
        const int binCount = TheXAllocator::Get().GetBinCount(bin);
        const int maxBinCount = TheXAllocator::Get().GetMaxBinCount(bin);
        const int spillCount = TheXAllocator::Get().GetSpillCount(bin);
        const float y = (float)line * lineHeight + fStartY;

        const int bucketSize = EA::Allocator::DynamicSmallOjbectAllocator::GetBucketSize(bin);
        font->Printf(fStartX, y, "%d", bucketSize);

        const int allocsPerPage = EA::Allocator::DynamicSmallOjbectAllocator::GetAllocsPerPage(bucketSize);
        int numPages = (int)rw::math::vpu::Ceil((float)(binCount / allocsPerPage)).GetFloat();
        font->Printf(fStartX + 50.0f, y, "%d (%d)", binCount, numPages);
        font->Printf(fStartX + 175.0f, y, "%d (%d p)", maxBinCount, maxBinCount / allocsPerPage);
        freeSpace += bucketSize * maxBinCount;

        const int binWaste = -((spillCount - bucketSize) * binCount);
        font->Printf(fStartX + 300.0f, y, "%d(%d kb)", spillCount - bucketSize, binWaste / 1024);
        sizingError += binWaste;

        font->Printf(fStartX + 400.0f, y, "%d", allocsPerPage);
        const int pageOverhead = EA::Allocator::DynamicSmallOjbectAllocator::kPageSize - allocsPerPage * bucketSize;
        font->Printf(fStartX + 500.0f, y, "%d", pageOverhead);
        overhead += pageOverhead * numPages;
    }

    const float usedKB = (float)(TheXAllocator::Get().GetSmallBlockAllocs() >> 10);
    const float reservedKB = (float)(TheXAllocator::Get().GetSmallBlockTotalSizeReserved() >> 10);
    const int overheadKB = overhead / 1024;
    const int freeSpaceKB = freeSpace / 1024;
    const int sizingErrorKB = sizingError / 1024;
    font->Printf(fStartX, (float)(line + 1) * lineHeight + fStartY, "FreeSpace in pages = %d kb   Overhead = %d kb (%2.1f%%)",
                 freeSpaceKB, overheadKB, (float)overheadKB / reservedKB * 100.0f);
    font->Printf(fStartX, (float)(line + 2) * lineHeight + fStartY, "Sizing Error = %d kb   Total Wastage = %d kb ",
                 sizingErrorKB, sizingErrorKB + freeSpaceKB + overheadKB);
    font->Printf(fStartX, (float)(line + 3) * lineHeight + fStartY, "Usage %4.0f kb / %4.0f kb used (%2.2f%%)",
                 usedKB, reservedKB, usedKB / reservedKB * 100.0f);
}

/**
  \brief Shows the memory of each category, at three quarters of the debug font's scale: name, total
         allocated and limit (verbose: high water marks, heap, small block and physical sizes and the
         number of live allocations), in red for a category over its limit, then the totals.
  \param fStartX   Left edge.
  \param fStartY   Top of the header line.
  \param bVerbose  Whether to show the detail columns.
*/
// 0x82F3ED68
void DisplayCategoryStats(float fStartX, float fStartY, bool bVerbose)
{
    enum { kColumnWidth = 100 };

    cFont *font = GfxMan->fontMan->GetDebugFont();
    const rw::math::vpu::Vector2 origScale = font->GetScale();
    font->SetScale(origScale * 0.75f);

    const float lineHeight = font->GetMaxCharHeight() - 3.0f;
    float y = fStartY - lineHeight;

#line 260
    XCORE_ASSERT(GfxMan->GetCurrentCameraIndex()==CAMERAIDX_ORTHO_SCREENSPACE);
    font->SetDrawShadow(true);

    y += lineHeight;
    font->SetColor(xcore::tRGBA::kRed);
    float x = fStartX;
    font->Printf(x, y, "Category");
    x += kColumnWidth;
    font->Printf(x, y, "TotalMem");
    x += kColumnWidth;
    font->Printf(x, y, "MemLimit");
    if (bVerbose)
    {
        x += kColumnWidth;
        font->Printf(x, y, "HighWater");
        x += kColumnWidth;
        font->Printf(x, y, "HighWaterPhys");
        x += kColumnWidth;
        font->Printf(x, y, "HighWaterSOA");
        x += kColumnWidth;
        font->Printf(x, y, "HeapSize");
        x += kColumnWidth;
        font->Printf(x, y, "SmallBlock");
        x += kColumnWidth;
        font->Printf(x, y, "PhysSize");
        x += kColumnWidth;
        font->Printf(x, y, "NumAllocs");
    }

    unsigned int totalHeap = 0;
    unsigned int totalSmallBlock = 0;
    unsigned int totalPhys = 0;
    unsigned int totalLimit = 0;
    unsigned int totalHighWater = 0;
    unsigned int totalHighWaterPhys = 0;
    unsigned int totalHighWaterSmallBlock = 0;
    int totalNumAllocs = 0;

    font->SetColor(xcore::tRGBA::kOrange);
    const unsigned int numCategories = TheXAllocator::Get().GetNumCategories();
    for (unsigned int category = 0; category < numCategories; ++category)
    {
        const xcore::tCategoryInfo *info = TheXAllocator::Get().GetCategoryInfo(category);
        const xcore::tCategoryInfo::tMemStats &heapStats = info->mMemStats[xcore::kMemType_Heap];
        const xcore::tCategoryInfo::tMemStats &physStats = info->mMemStats[xcore::kMemType_Physical];
        const xcore::tCategoryInfo::tMemStats &smallBlockStats = info->mMemStatsSmallBlock;

        const unsigned int allocSize = heapStats.mAllocSize + physStats.mAllocSize + smallBlockStats.mAllocSize;
        const int numAllocs = (heapStats.mNumAllocs - heapStats.mNumFrees) + (physStats.mNumAllocs - physStats.mNumFrees) +
                              (smallBlockStats.mNumAllocs - smallBlockStats.mNumFrees);
        const unsigned int highWater = heapStats.mHighWaterSize + physStats.mHighWaterSize + smallBlockStats.mHighWaterSize;

        // A category over its limit (now or at its high water mark) is shown in red.
        font->SetColor((info->mLimit != 0 && (allocSize > info->mLimit || highWater > info->mLimit)) ? xcore::tRGBA::kRed : xcore::tRGBA::kOrange);

        y += lineHeight;
        x = fStartX;
        font->Printf(x, y, "%s", info->mName);
        x += kColumnWidth;
        font->Printf(x, y, "%d kB", allocSize >> 10);
        x += kColumnWidth;
        font->Printf(x, y, "/ %d kB", info->mLimit >> 10);
        if (bVerbose)
        {
            x += kColumnWidth;
            font->Printf(x, y, "%d kB", highWater >> 10);
            x += kColumnWidth;
            font->Printf(x, y, "%d kB", physStats.mHighWaterSize >> 10);
            x += kColumnWidth;
            font->Printf(x, y, "%d kB", smallBlockStats.mHighWaterSize >> 10);
            x += kColumnWidth;
            font->Printf(x, y, "%d kB", heapStats.mAllocSize >> 10);
            x += kColumnWidth;
            font->Printf(x, y, "%d kB", smallBlockStats.mAllocSize >> 10);
            x += kColumnWidth;
            font->Printf(x, y, "%d kB", physStats.mAllocSize >> 10);
            x += kColumnWidth;
            font->Printf(x, y, "[%d]", numAllocs);
        }

        totalHighWater += highWater;
        totalHighWaterPhys += physStats.mHighWaterSize;
        totalHighWaterSmallBlock += smallBlockStats.mHighWaterSize;
        totalHeap += heapStats.mAllocSize;
        totalSmallBlock += smallBlockStats.mAllocSize;
        totalPhys += physStats.mAllocSize;
        totalLimit += info->mLimit;
        totalNumAllocs += numAllocs;
    }

    y += lineHeight;
    font->SetColor(xcore::tRGBA::kRed);
    x = fStartX;
    font->Printf(x, y, "Total");
    x += kColumnWidth;
    font->Printf(x, y, "%d kB", (totalPhys + totalSmallBlock + totalHeap) >> 10);
    x += kColumnWidth;
    font->Printf(x, y, "/ %d kB", totalLimit >> 10);
    if (bVerbose)
    {
        x += kColumnWidth;
        font->Printf(x, y, "%d kB", totalHighWater >> 10);
        x += kColumnWidth;
        font->Printf(x, y, "%d kB", totalHighWaterPhys >> 10);
        x += kColumnWidth;
        font->Printf(x, y, "%d kB", totalHighWaterSmallBlock >> 10);
        x += kColumnWidth;
        font->Printf(x, y, "%d kB", totalHeap >> 10);
        x += kColumnWidth;
        font->Printf(x, y, "%d kB", totalSmallBlock >> 10);
        x += kColumnWidth;
        font->Printf(x, y, "%d kB", totalPhys >> 10);
        x += kColumnWidth;
        font->Printf(x, y, "[%d]", totalNumAllocs);
    }

    font->SetDrawShadow(false);
    font->SetScale(origScale);
}

/**
  \brief Shows the main view's draw calls and polygons for the world and for the characters, in yellow.
  \param fStartX                    Left edge.
  \param fStartY                    Top of the first line (moved up to keep both lines on screen).
  \param uiDrawMeshCallsMainWorld   World mesh draw calls.
  \param uiDrawMeshCallsMainChar    Character mesh draw calls.
  \param uiTrisMainWorld            World triangles.
  \param uiTrisMainChar             Character triangles.
*/
// 0x82F3F8D0
void DisplayRenderMetrics(float fStartX, float fStartY, const unsigned int uiDrawMeshCallsMainWorld, const unsigned int uiDrawMeshCallsMainChar, const unsigned int uiTrisMainWorld, const unsigned int uiTrisMainChar)
{
#line 419
    XCORE_ASSERT(GfxMan->GetCurrentCameraIndex()==CAMERAIDX_ORTHO_SCREENSPACE);

    cFont *font = GfxMan->fontMan->GetDebugFont();
    font->SetColor(xcore::tRGBA::kYellow);

    const float lineHeight = font->GetMaxCharHeight();
    const float maxStartY = ((float)GfxMan->GetScreenHeight() / lineHeight - 4.0f) * lineHeight;
    if (fStartY > maxStartY)
        fStartY = maxStartY;

    font->Printf(fStartX, fStartY, "World:        draw calls = %4d, polys = %7d", uiDrawMeshCallsMainWorld, uiTrisMainWorld);
    font->Printf(fStartX, lineHeight + fStartY, "Characters: draw calls = %4d, polys = %7d", uiDrawMeshCallsMainChar, uiTrisMainChar);
}

/**
  \brief Shows the frame rate in white.
  \param fStartX  Left edge.
  \param fStartY  Top of the line (moved up to keep it on screen).
  \param iFPS     Frames per second.
*/
// 0x82F3FAC0
void DisplayFPS(float fStartX, float fStartY, const int iFPS)
{
#line 462
    XCORE_ASSERT(GfxMan->GetCurrentCameraIndex()==CAMERAIDX_ORTHO_SCREENSPACE);

    cFont *font = GfxMan->fontMan->GetDebugFont();
    font->SetDrawShadow(true);
    font->SetColor(xcore::tRGBA::kWhite);

    const float lineHeight = font->GetMaxCharHeight();
    const float maxStartY = ((float)GfxMan->GetScreenHeight() / lineHeight - 3.0f) * lineHeight;
    if (fStartY > maxStartY)
        fStartY = maxStartY;

    font->Printf(fStartX, fStartY, "FPS: %4d", iFPS);
    font->SetDrawShadow(false);
}

/**
  \brief Shows the game version (verbose: and its build date) in white.
  \param fCentreX  Centre of the text (bCentred), else its left edge.
  \param fStartY   Top of the line (moved up to keep it on screen).
  \param bCentred  Whether to centre the text on fCentreX.
  \param bVerbose  Whether to add the build date.
*/
// 0x82F3FC60
void DisplayGameVersion(float fCentreX, float fStartY, bool bCentred, bool bVerbose)
{
#line 496
    XCORE_ASSERT(GfxMan->GetCurrentCameraIndex()==CAMERAIDX_ORTHO_SCREENSPACE);

    cFont *font = GfxMan->fontMan->GetDebugFont();
    font->SetDrawShadow(true);
    font->SetColor(xcore::tRGBA::kWhite);

    const float lineHeight = font->GetMaxCharHeight();
    const float maxStartY = ((float)GfxMan->GetScreenHeight() / lineHeight - 3.0f) * lineHeight;
    if (fStartY > maxStartY)
        fStartY = maxStartY;

    char versionString[128];
    if (bVerbose)
        rw::core::stdc::Snprintf(versionString, sizeof(versionString), "Version: %s  Build Date: %s", Sk8::GetGameVersionString(), Sk8::GetGameBuildDate());
    else
        rw::core::stdc::Snprintf(versionString, sizeof(versionString), "Version: %s", Sk8::GetGameVersionString());

    if (bCentred)
        font->CenterText(fCentreX, fStartY, versionString);
    else
        font->Text(fCentreX, fStartY, versionString);

    font->SetDrawShadow(false);
}

} // namespace Render
} // namespace Sk8
