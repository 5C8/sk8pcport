// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::InGameProfiler: builds a call tree from the profile events of each frame and draws the
/// children of the current scope as an on-screen table.

#include "ingameprofiler.h"

#include "EASTL/algorithm.h"
#include "input/inputsk8.h"
#include "physics/phystypes.h"
#include "render/font/font.h"
#include "render/font/fontmanager.h"
#include "render/graphicsman.h"
#include "render/renderman.h"

namespace Sk8 {

/**
  \brief Constructs the profiler (it draws itself): the "Root" scope is shown, nothing is selected.
  \param name  Name of the profiler.
*/
// 0x82C0BC70
#line 20
InGameProfiler::InGameProfiler(const char *name) : BaseProfiler(name, true), mRootHandle("Root")
{
    // Profile::Handle() is ("", "", 0) (default arguments: its PDB type has a __dflt_ctor_closure).

    mCurrHandle = mRootHandle; mSelHandle = Profile::Handle();
}

/**
  \brief Moves through the call tree with the pad: step out to the previous scope, step into the
         selected child, or select the next or previous child of the current scope.
  \param input  The pad input of the profiler.
*/
// 0x82C0BE88
#line 28
void InGameProfiler::InputImpl(Input::InputSK8 *input)
{
    ProfileData *currData = FindProfileData(mCurrHandle);
    if (currData == NULL)
    {
        return;
    }

    if (input->getProfileStepOutValue())
    {
        // Back to the scope shown before the last step in.
        if (!mPrevHandle.empty())
        {
            mCurrHandle = mPrevHandle.back();
            mPrevHandle.pop_back();
        }
    }
    else if (input->getProfileStepInValue())
    {
        // Show the selected child; the current scope is remembered for stepping out.
        mPrevHandle.push_back(mCurrHandle);

        mCurrHandle = mSelHandle; mSelHandle = Profile::Handle();
    }
    else if (input->getProfileNextChildValue())
    {
        // The child after the selected one, wrapping round to the first.
        HandleVector::iterator child = eastl::find(currData->children.begin(), currData->children.end(), mSelHandle);
        if (child != currData->children.end())
        {
            ++child;
            if (child == currData->children.end())
                child = currData->children.begin();

            mSelHandle = *child;
        }
    }
    else if (input->getProfilePrevChildValue())
    {
        // The child before the selected one, wrapping round to the last (the binary tests for the
        // first child before stepping back).
        HandleVector::iterator child = eastl::find(currData->children.begin(), currData->children.end(), mSelHandle);
        if (child != currData->children.end())
        {
            if (child == currData->children.begin())
                child = currData->children.end();

            --child;
            mSelHandle = *child;
        }
    }
}

/**
  \brief Draws the profile of the current scope with the debug font: the frame time, a header, the
         scope's own row and one row per child (calls, inclusive and exclusive milliseconds, share
         of the parent and of the frame, L2 misses, allocations and bytes allocated).
*/
// 0x82C04B28
#line 83
void InGameProfiler::DrawImpl()
{
    ProfileData *data = FindProfileData(mCurrHandle);
    if (data == NULL)
    {
        return;
    }

    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);

    // The children of the shown scope, one table row each.
    HandleVector::const_iterator child = data->children.begin();
    HandleVector::const_iterator childEnd = data->children.end();

    Render::cFont *font = Render::GfxMan->fontMan->GetDebugFont();

    // Text is white; the frame time is green within one update (kUpdateTime) and red over it; the
    // selected child is yellow.
    const xcore::tRGBA colWhite(1.0f, 1.0f, 1.0f, 1.0f);
    const xcore::tRGBA colSel(1.0f, 1.0f, 0.0f, 1.0f);
    const xcore::tRGBA colGood(0.0f, 1.0f, 0.0f, 1.0f);
    const xcore::tRGBA colBad(1.0f, 0.0f, 0.0f, 1.0f);

    // The root scope's total is the whole frame.
#line 118
    ProfileData *rootData = FindProfileData(mRootHandle);
    XCORE_ASSERT(rootData);

    // Frame time.
    font->SetColor(rootData->total.GetTime() > kUpdateTime ? colBad : colGood);
    font->Printf(50.0f, 250.0f, "Frame Time: %0.2f ms", rootData->total.GetTime() * 1000.0f);

    // Header. The scope's name is passed to a format that does not print it (as in the binary).
    font->SetColor(colWhite);
    font->Printf(50.0f, 270.0f, "Function", mCurrHandle.GetName());
    font->Text(500.0f, 270.0f, "Calls");
    font->Text(550.0f, 270.0f, "Inclusive");
    font->Text(650.0f, 270.0f, "Exclusive");
    font->Text(775.0f, 270.0f, "%Parent/%Total");
    font->Text(900.0f, 270.0f, "L2 Misses");
    font->Text(1000.0f, 270.0f, "Allocs");
    font->Text(1100.0f, 270.0f, "Bytes");

    // The current scope's own row, in green; a name wider than its column is right-aligned to the
    // column's end, so its start is cut off rather than running into the numbers.
    font->SetColor(xcore::tRGBA(0.0f, 1.0f, 0.0f, 1.0f));

    // Its name: right-aligned to the column's end when wider than the column.
    const float totalWidth = font->TextExtentf("Total: %s", data->handle.GetName());

    if (totalWidth > 450.0f)
    {
        font->RightTextf(490.0f, 290.0f, "Total: %s", data->handle.GetName());
    }
    else
    {
        font->Printf(50.0f, 290.0f, "Total: %s", data->handle.GetName());
    }

    // Calls.
    font->Printf(500.0f, 290.0f, "%d", data->numCalls);

    // Inclusive milliseconds: the scope with everything it called.
    const float inclusiveMs = data->total.GetTime() * 1000.0f;
    font->Printf(550.0f, 290.0f, "%0.4f", inclusiveMs);

    // Exclusive milliseconds: without its children (the root has no time of its own, so it shows
    // none).
    if (data != rootData)
    {
        font->Printf(650.0f, 290.0f, "%0.4f", inclusiveMs - data->childTotal.GetTime() * 1000.0f);
    }

    // The scope's own row shows only its share of the frame in the %Parent/%Total
    // column.
    font->Printf(775.0f, 290.0f, "%.2f", data->total.GetTime() / rootData->total.GetTime() * 100.0f);

    // L2 misses, allocations and bytes allocated.

    font->Printf(900.0f, 290.0f, "%d", data->total.GetChannel(Profile::Channel_L2Misses));



    font->Printf(1000.0f, 290.0f, "%d", data->total.GetChannel(Profile::Channel_Allocations));


    font->Printf(1100.0f, 290.0f, "%d", data->total.GetChannel(Profile::Channel_BytesAllocated));

    int y = 310;
    for (; child != childEnd; ++child, y += 20)
    {
        ProfileData *childData = FindProfileData(*child);
        XCORE_ASSERT(childData);

        // The selected child is highlighted.
        font->SetColor(childData->handle == mSelHandle ? colSel : colWhite);

        // Name: right-aligned to the column's end when wider than the column.

        const float nameWidth = font->TextExtent(childData->handle.GetName());

        if (nameWidth > 450.0f)
        {
            font->RightText(490.0f, static_cast<float>(y), childData->handle.GetName());
        }
        else
        {
            font->Text(50.0f, static_cast<float>(y), childData->handle.GetName());
        }

        // Calls.
        font->Printf(500.0f, static_cast<float>(y), "%d", childData->numCalls);

        // Inclusive milliseconds.
        const float childInclusiveMs = childData->total.GetTime() * 1000.0f;
        font->Printf(550.0f, static_cast<float>(y), "%0.4f", childInclusiveMs);

        // Exclusive milliseconds.

        font->Printf(650.0f, static_cast<float>(y), "%0.4f", childInclusiveMs - childData->childTotal.GetTime() * 1000.0f);

        // Share of the current scope and of the frame.
        const float childTime = childData->total.GetTime();

        font->Printf(775.0f, static_cast<float>(y), "%.2f/%.2f", childTime / data->total.GetTime() * 100.0f,
                     childTime / rootData->total.GetTime() * 100.0f);

        // L2 misses, allocations and bytes allocated.
        font->Printf(900.0f, static_cast<float>(y), "%d", childData->total.GetChannel(Profile::Channel_L2Misses));



        font->Printf(1000.0f, static_cast<float>(y), "%d", childData->total.GetChannel(Profile::Channel_Allocations));


        font->Printf(1100.0f, static_cast<float>(y), "%d", childData->total.GetChannel(Profile::Channel_BytesAllocated));
    }
}

/**
  \brief Builds the call tree of a frame: one ProfileData per scope (handle) with its calls, total
         and child total, and the scopes it called. Top-level scopes are children of the "Root"
         scope, whose total is the sum of theirs. The shown and selected scopes are kept when they
         still exist, else the root is shown and its first child selected.
  \param events  The profile events of the frame.
*/
// 0x82C1A108
#line 234
void InGameProfiler::AnalyzeImpl(const Profile::Queue<enum Profile::Event,Profile::Counter,Profile::Handle> &events)
{
    mData.clear();
    mStack.clear();

    // The root scope: one call, the sum of the top-level scopes.
    ProfileData rootData;
    rootData.handle = mRootHandle;
    rootData.numCalls = 1;

    const Profile::Queue<enum Profile::Event,Profile::Counter,Profile::Handle>::EventData *eventEnd = events.EventEnd();
    for (const Profile::Queue<enum Profile::Event,Profile::Counter,Profile::Handle>::EventData *event = events.EventBegin();
         event != eventEnd; ++event)
    {
        // Enter and leave events nest: the stack holds the scopes entered and not yet left.
        switch (event->GetType())
        {
        case Profile::Event_Enter:
            {
                BuildData buildData;
                buildData.data.handle = event->GetID();
                buildData.data.numCalls = 1;
                buildData.start = event;
                buildData.end = NULL;
                mStack.push_back(buildData);
            }
            break;

        case Profile::Event_Leave:
            if (!mStack.empty())
            {
                BuildData &top = mStack.back();
                // The scope's counts run from its enter event to this one.
                top.end = event;
                top.data.total = Profile::Info(top.start->GetData(), event->GetData());

                // Count it into its parent, the scope below it on the stack, or into the root.
                if (mStack.size() > 1)
                {
                    BuildData &parent = *(mStack.end() - 2);
                    parent.data.childTotal += top.data.total;
                    if (eastl::find(parent.data.children.begin(), parent.data.children.end(), top.data.handle) == parent.data.children.end())
                    {
                        parent.data.children.push_back(top.data.handle);
                    }
                }
                else
                {
                    // Binary bug, kept: the handle is pushed before the duplicate check, which then always
                    // finds it, so every top-level call adds another copy to the root's children.
                    rootData.childTotal += top.data.total;
                    rootData.children.push_back(top.data.handle);
                    if (eastl::find(rootData.children.begin(), rootData.children.end(), top.data.handle) == rootData.children.end())
                    {
                        rootData.children.push_back(top.data.handle);
                    }
                }
                // Merge it into the scope's statistics (all calls of a scope share one entry).
                AddProfileData(top.data);
                mStack.pop_back();
            }
            break;

        default:
            XCORE_ASSERT(0);
        }
    }
    // The root's time is the time of the scopes it called.
    rootData.total = rootData.childTotal;
    AddProfileData(rootData);
    XCORE_ASSERT(mStack.empty());

    // A scope that did not run this frame cannot be shown: back to the root.
    if (FindProfileData(mCurrHandle) == NULL)
    {
        mCurrHandle = mRootHandle;
        mSelHandle = Profile::Handle();
    }

    // Select the first child when the selection is not a child of the shown scope.
    ProfileData *currData = FindProfileData(mCurrHandle);
    if (currData != NULL && !currData->children.empty() && eastl::find(currData->children.begin(), currData->children.end(), mSelHandle) == currData->children.end())
    {
        mSelHandle = currData->children.front();
    }
}

/**
  \brief Finds the statistics of a scope.
  \param handle  The scope.
  \return        Its ProfileData, or NULL when it has none this frame.
*/
// 0x82BF4A88
#line 323
InGameProfiler::ProfileData *InGameProfiler::FindProfileData(const Profile::Handle &handle)
{
    for (ProfileDataList::iterator data = mData.begin(), dataEnd = mData.end();
         data != dataEnd; ++data)
    {
        if (data->handle == handle)
        {
            return data;
        }
    }
    return NULL;
}

/**
  \brief Adds a scope's statistics: a new entry, or summed into the scope's entry (calls, totals,
         and the children it does not list yet).
  \param data  The statistics of one call of the scope.
*/
// 0x82C19E88
#line 338
void InGameProfiler::AddProfileData(const InGameProfiler::ProfileData &data)
{
    ProfileData *existing = FindProfileData(data.handle);

    if (existing == NULL)
    {
        mData.push_back(data);
    }
    else
    {
        existing->childTotal += data.childTotal;
        existing->total += data.total;
        existing->numCalls += data.numCalls;

        for (HandleVector::const_iterator child = data.children.begin(), childEnd = data.children.end();
             child != childEnd; ++child)
        {
            if (eastl::find(existing->children.begin(), existing->children.end(), *child) ==
                existing->children.end())
            {
                existing->children.push_back(*child);
            }
        }
    }
}

} // namespace Sk8
