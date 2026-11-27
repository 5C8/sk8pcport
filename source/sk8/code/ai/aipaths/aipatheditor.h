// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIPath::PathEditor: debug editor for AI paths (node widths, trimming, path selection).

#ifndef AI_AIPATHS_AIPATHEDITOR_H
#define AI_AIPATHS_AIPATHEDITOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aipathfilter.h"

namespace Sk8 {
namespace AIPath {

class Path;

} // namespace AIPath

namespace Debug {

class DebugOverlay;

} // namespace Debug

namespace Input {

class InputSK8;

} // namespace Input

namespace AIPath {

/// Debug editor for AI paths: edits the half-width of the nodes of a path (EditWidths, AutoWiden), trims the start or
/// the end of a path, and selects the path to edit with the debug camera, by cycling through the paths at runtime,
/// or both. Update reads the controller; Draw shows the selected node, trim and path info on the debug overlay.
class PathEditor
{
    EEditMode mEditMode;
    AIPathID mPathId;
    int mCurrentNodeIndex;
    float mCurrentNodeRatio;
    unsigned int mSubsetPathIndex;
    unsigned int mSubsetPathIndexRange;
    unsigned int mPreviousNodeButtonHoldCount;
    unsigned int mNextNodeButtonHoldCount;

public:
    PathEditor();

    ~PathEditor();

    void EditWidths(const AIPathID &id);

private:
    void AutoWiden(Path *path, int defaultWidth);

public:
    void AutoWiden(const AIPathID &id, int defaultWidth);

    void TrimStart(const AIPathID &id);

    void TrimEnd(const AIPathID &id);

    void SelectPathWithDebugCamera();

    void SelectPathWithRuntimeCycling();

    void SelectPathWithCameraAndRuntimeCycling();

    void ConfirmEdit();

    void CancelEdit();

    bool IsEditing() const;

    bool IsSelectingPath() const;

    bool CanCancelEditing() const;

    void Update();

    void Draw(Sk8::Debug::DebugOverlay &debugOverlay, bool isPathDrawingEnabled) const;

private:
    void DrawTrim(Sk8::Debug::DebugOverlay &debugOverlay, const Path *path) const;

    void DrawSelectedNode(Sk8::Debug::DebugOverlay &debugOverlay, const Path *path) const;

    void DrawPathSelectionInfo(Sk8::Debug::DebugOverlay &debugOverlay, const Path *path) const;

    void PathUpdated(Path *path);

    void UpdateTrim(Sk8::Input::InputSK8 *controllerInput, Path *path);

    void UpdateEditWidths(Sk8::Input::InputSK8 *controllerInput, Path *path);

    void UpdateSelectPathWithRuntimeCycling(Sk8::Input::InputSK8 *controllerInput);

    void UpdateSelectPathWithCamera();

    void HandleSelectPathWithCameraAndRuntimeCyclingInput(Sk8::Input::InputSK8 *controllerInput);

    void UpdateSelectPathWithCameraAndRuntimeCycling(Sk8::Input::InputSK8 *controllerInput);
};

bool IsManualCamActive();

bool FilterButtonRepeat(bool buttonValue, unsigned int &buttonPressCount);

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_AIPATHEDITOR_H
