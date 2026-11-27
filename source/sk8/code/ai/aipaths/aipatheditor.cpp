// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AI path editor: debug editing of node widths, trimming paths and selecting the path to edit.

#include "aipatheditor.h"

#include "aipath.h"
#include "aipathdebug.h"
#include "aipathmanager.h"
#include "aipathnode.h"
#include "aipathpreprocessor.h"
#include "debug/debugoverlay.h"
#include "input/inputsk8.h"
#include "main/sk8appman.h"
#include "presentation/presentation.h"

namespace Sk8 {
namespace AIPath {

// Analog shoulder buttons below this value are ignored; above it they are rescaled to 0..1.
#define AIPATHEDITOR_TRIGGER_DEAD_ZONE 0.1f

enum
{
    /// Frames a held shoulder button waits before it repeats (FilterButtonRepeat).
    kButtonRepeatDelay = 20,

    /// Most paths UpdateSelectPathWithCameraAndRuntimeCycling cycles through.
    kMaxSelectablePaths = 32,

    /// Screen position of the editor's debug text.
    kTextX = 440,
    kTextY = 240
};

/**
    \brief Rescales an analog shoulder value past the dead zone to 0..1.
    \param value  The shoulder value (above the dead zone).
    \return       The rescaled value.
*/
#define AIPATHEDITOR_SCALE_TRIGGER(value) \
    (((value) - AIPATHEDITOR_TRIGGER_DEAD_ZONE) * (1.0f / (1.0f - AIPATHEDITOR_TRIGGER_DEAD_ZONE)))

// 0x827F49D0
#line 30
PathEditor::PathEditor()
: mEditMode(eEditModeNone)
{
    mCurrentNodeRatio = 0.0f;
    mCurrentNodeIndex = 0;
    mSubsetPathIndex = 0;
    mPreviousNodeButtonHoldCount = 0;
    mNextNodeButtonHoldCount = 0;
}

// 0x827F4A18
#line 36
PathEditor::~PathEditor()
{
}

/**
    \brief Starts editing the node widths of a path.
    \param id  The path.
*/
// 0x82827250
#line 41
void PathEditor::EditWidths(const AIPathID &id)
{
    if (ThePathManager::Get().GetAIPath(id) != NULL)
    {
        mEditMode = eEditModeEditWidths;
        mPathId = id;
        mCurrentNodeRatio = 0.0f;
        mCurrentNodeIndex = 0;
        mPreviousNodeButtonHoldCount = 0;
        mNextNodeButtonHoldCount = 0;
    }
    else
    {
        char pathName[64];
        id.GetFriendlyString(pathName, sizeof(pathName), false);
#line 59
        AIPATH_WARNING(0, "Couldn't find path '%s' for width altering", pathName);
    }
}

/**
    \brief Gives every node of a path the default half-width, except nodes inside a trick (other than
           ground grabs and coffins) and nodes just before a non-grab trick starts, which get no width;
           then saves and preprocesses the path again.
    \param path          The path.
    \param defaultWidth  The half-width in centimetres.
*/
// 0x82835D10
#line 64
void PathEditor::AutoWiden(Path *path, int defaultWidth)
{
    Score::EScorableID trickScorable = Score::eScorableID_INVALID;
    const int nodeCount = path->GetNodeCount();

    for (int nodeIndex = 0; nodeIndex < nodeCount; ++nodeIndex)
    {
        Node *node = path->GetNode(nodeIndex);

        // A trick (other than a grab) starting at the next node: the skater must not drift off the line.
        const bool isBeforeTrick = nodeIndex + 1 < nodeCount
                                && path->GetNode(nodeIndex + 1)->GetEventType() == eNodeEventTypeStartTrick
                                && path->GetNode(nodeIndex + 1)->GetTrickType() != Score::eTrickTypeGrab;

        if (node->GetEventType() == eNodeEventTypeStartTrick)
            trickScorable = node->GetTrickScorable();

        // Inside a trick; ground grabs and coffins can be done anywhere across the path.
        bool isInTrick;
        if (node->GetEventType() == eNodeEventTypeEndTrick)
        {
            trickScorable = Score::eScorableID_INVALID;
            isInTrick = false;
        }
        else
        {
            isInTrick = trickScorable != Score::eScorableID_INVALID
                     && trickScorable != Score::eScorableID_coffin
                     && trickScorable != Score::eScorableID_gnd_bsgrab
                     && trickScorable != Score::eScorableID_gnd_dblgrab
                     && trickScorable != Score::eScorableID_gnd_fsgrab;
        }

        if (isInTrick || isBeforeTrick)
            node->SetHalfWidthInCentimeters(0);
        else
            node->SetHalfWidthInCentimeters(static_cast<unsigned char>(defaultWidth));
    }

    PathUpdated(path);
}

/**
    \brief Auto-widens a path (see the Path overload).
    \param id            The path.
    \param defaultWidth  The half-width in centimetres.
*/
// 0x82835FA8
#line 110
void PathEditor::AutoWiden(const AIPathID &id, int defaultWidth)
{
    Path *path = ThePathManager::Get().GetAIPath(id);

    if (path != NULL)
    {
        AutoWiden(path, defaultWidth);
    }
    else
    {
        char pathName[64];
        id.GetFriendlyString(pathName, sizeof(pathName), false);
#line 122
        AIPATH_WARNING(0, "Couldn't find path '%s' for auto widening", pathName);
    }
}

/**
    \brief Starts trimming the start of a path.
    \param id  The path.
*/
// 0x82827390
#line 127
void PathEditor::TrimStart(const AIPathID &id)
{
    if (ThePathManager::Get().GetAIPath(id) != NULL)
    {
        mEditMode = eEditModeTrimStart;
        mPathId = id;
        mCurrentNodeRatio = 0.0f;
        mCurrentNodeIndex = 0;
    }
    else
    {
        char pathName[64];
        id.GetFriendlyString(pathName, sizeof(pathName), false);
#line 142
        AIPATH_WARNING(0, "Couldn't find path '%s' for trimming", pathName);
    }
}

/**
    \brief Starts trimming the end of a path (from its last node).
    \param id  The path.
*/
// 0x828274C8
#line 147
void PathEditor::TrimEnd(const AIPathID &id)
{
    Path *path = ThePathManager::Get().GetAIPath(id);

    if (path != NULL)
    {
        mEditMode = eEditModeTrimEnd;
        mPathId = id;
        mCurrentNodeIndex = path->GetNodeCount() - 1;
        mCurrentNodeRatio = 0.0f;
    }
    else
    {
        char pathName[64];
        id.GetFriendlyString(pathName, sizeof(pathName), false);
#line 163
        AIPATH_WARNING(0, "Couldn't find path '%s' for trimming", pathName);
    }
}

// 0x827F4A20
#line 168
void PathEditor::SelectPathWithDebugCamera()
{
    mEditMode = eEditModeSelectPathWithCamera;
}

// 0x827F4A30
#line 174
void PathEditor::SelectPathWithRuntimeCycling()
{
    mEditMode = eEditModeSelectPathWithRuntimeCycling;
}

// 0x827F4A40
#line 180
void PathEditor::SelectPathWithCameraAndRuntimeCycling()
{
    mSubsetPathIndex = 0;
    mSubsetPathIndexRange = 0;
    mEditMode = eEditModeSelectPathWithCameraAndRuntimeCycling;
}

/**
    \brief Saves an edited path and preprocesses the paths of its progression path again.
    \param path  The path.
*/
// 0x82834D70
#line 189
void PathEditor::PathUpdated(Path *path)
{
    path->Save();
    PathPreProcessor::ComputeBoundingVolume(path);
    ThePathManager::Get().PreProcessPaths(path->GetID().GetProgressionPath());
}

/**
    \brief Applies the current edit (trim or widths) to the path and stops editing.
*/
// 0x82834E10
#line 197
void PathEditor::ConfirmEdit()
{
    Path *path = ThePathManager::Get().GetAIPath(mPathId);

    if (path != NULL)
    {
        switch (mEditMode)
        {
            case eEditModeTrimStart:
                path->TrimStart(mCurrentNodeIndex, mCurrentNodeRatio);
                PathUpdated(path);
                break;

            case eEditModeTrimEnd:
                path->TrimEnd(mCurrentNodeIndex, mCurrentNodeRatio);
                PathUpdated(path);
                break;

            case eEditModeEditWidths:
                // The widths were changed in place.
                PathUpdated(path);
                break;

            case eEditModeSelectPathWithCamera:
            case eEditModeSelectPathWithRuntimeCycling:
            case eEditModeSelectPathWithCameraAndRuntimeCycling:
                break;

            default:
#line 236
                AIPATH_WARNING(0, "Unexpected Edit Mode for ConfirmEdit() - %d", mEditMode);
                break;
        }
    }

    mEditMode = eEditModeNone;
    mPathId = AIPathID::GetNullID();
}

/**
    \brief Stops editing without applying the edit (width edits are applied in place and cannot be cancelled).
*/
// 0x827F4A60
#line 245
void PathEditor::CancelEdit()
{
    XCORE_ASSERT(mEditMode != eEditModeEditWidths);
    mEditMode = eEditModeNone;
    mPathId = AIPathID::GetNullID();
}

// 0x827F4AE8
#line 254
bool PathEditor::IsEditing() const
{
    return mEditMode != eEditModeNone;
}

// 0x827F4B08
#line 260
bool PathEditor::IsSelectingPath() const
{
    return mEditMode == eEditModeSelectPathWithCamera
        || mEditMode == eEditModeSelectPathWithRuntimeCycling
        || mEditMode == eEditModeSelectPathWithCameraAndRuntimeCycling;
}

// 0x827F4B40
#line 268
bool PathEditor::CanCancelEditing() const
{
    return mEditMode != eEditModeNone && mEditMode != eEditModeEditWidths;
}

/**
    \brief Tests whether the manual (debug) camera is on.
    \return  True if it is.
*/
// 0x827F4B70
#line 274
bool IsManualCamActive()
{
    Presentation *presentation = Presentation::Get();
    XCORE_ASSERT(presentation);
    return presentation->GetManualCamState() == MCS_On;
}

/**
    \brief Reads the controller and updates the current edit. The second controller does the path
           selection while the manual camera is on.
*/
// 0x828318A0
#line 290
void PathEditor::Update()
{
    if (mEditMode == eEditModeNone)
        return;

    Input::InputSK8 *input = SK8App->GetSimInput(0);
    Input::InputSK8 *secondInput = SK8App->GetSimInput(1);
    Input::InputSK8 *selectionInput = (secondInput->IsActive() && IsManualCamActive()) ? secondInput : input;

    switch (mEditMode)
    {
        case eEditModeTrimStart:
        case eEditModeTrimEnd:
        case eEditModeEditWidths:
        {
            Path *path = ThePathManager::Get().GetAIPath(mPathId);

            if (path != NULL && input != NULL && input->IsActive())
            {
                switch (mEditMode)
                {
                    case eEditModeTrimStart:
                    case eEditModeTrimEnd:
                        UpdateTrim(input, path);
                        return;

                    case eEditModeEditWidths:
                        UpdateEditWidths(input, path);
                        return;

                    default:
#line 334
                        XCORE_ASSERT(0);
                        break;
                }
            }

            // No break (binary): without the path or an active pad the editor selects a path with the camera.
        }

        case eEditModeSelectPathWithCamera:
            UpdateSelectPathWithCamera();
            break;

        case eEditModeSelectPathWithRuntimeCycling:
            if (selectionInput != NULL && selectionInput->IsActive())
                UpdateSelectPathWithRuntimeCycling(selectionInput);
            break;

        case eEditModeSelectPathWithCameraAndRuntimeCycling:
            if (selectionInput != NULL && selectionInput->IsActive())
                UpdateSelectPathWithCameraAndRuntimeCycling(selectionInput);
            break;

        default:
#line 362
            XCORE_ASSERT(0);
            break;
    }
}

/**
    \brief Moves the trim point: the left shoulder rewinds it along the path, the right one advances it.
    \param controllerInput  The controller.
    \param path             The path being trimmed.
*/
// 0x827F4BE8
#line 368
void PathEditor::UpdateTrim(Sk8::Input::InputSK8 *controllerInput, Path *path)
{
    const float rewind = controllerInput->getLeftAnalogShoulderValue();
    const float advance = controllerInput->getRightAnalogShoulderValue();

    if (rewind > AIPATHEDITOR_TRIGGER_DEAD_ZONE)
        mCurrentNodeIndex = path->GetPastNodeIndex(mCurrentNodeIndex, mCurrentNodeRatio, AIPATHEDITOR_SCALE_TRIGGER(rewind));
    else if (advance > AIPATHEDITOR_TRIGGER_DEAD_ZONE)
        mCurrentNodeIndex = path->GetFutureNodeIndex(mCurrentNodeIndex, mCurrentNodeRatio, AIPATHEDITOR_SCALE_TRIGGER(advance));
}

/**
    \brief Turns a held button into presses: one when it goes down, then one per frame once it has
           been held for kButtonRepeatDelay frames.
    \param buttonValue       Whether the button is down.
    \param buttonPressCount  The frames the button has been held (updated).
    \return                  True if the button counts as pressed this frame.
*/
// 0x827F4CF8
#line 390
bool FilterButtonRepeat(bool buttonValue, unsigned int &buttonPressCount)
{
    bool isPressed = false;

    if (buttonValue)
    {
        if (buttonPressCount == 0 || buttonPressCount >= kButtonRepeatDelay)
            isPressed = true;

        if (buttonPressCount < kButtonRepeatDelay)
            ++buttonPressCount;
    }
    else
    {
        buttonPressCount = 0;
    }

    return isPressed;
}

/**
    \brief Edits the node widths: the top shoulder buttons select the previous or next node, the left
           analog shoulder narrows the node and the right one widens it.
    \param controllerInput  The controller.
    \param path             The path being edited.
*/
// 0x827F4D58
#line 420
void PathEditor::UpdateEditWidths(Sk8::Input::InputSK8 *controllerInput, Path *path)
{
    const float narrow = controllerInput->getLeftAnalogShoulderValue();
    const float widen = controllerInput->getRightAnalogShoulderValue();
    const bool previousNode = controllerInput->getTopLeftShoulderHeldValue() > 0.5f;
    const bool nextNode = controllerInput->getTopRightShoulderHeldValue() > 0.5f;

    if (FilterButtonRepeat(previousNode, mPreviousNodeButtonHoldCount) && mCurrentNodeIndex > 0)
        --mCurrentNodeIndex;

    if (FilterButtonRepeat(nextNode, mNextNodeButtonHoldCount) && mCurrentNodeIndex < path->GetNodeCount() - 1)
        ++mCurrentNodeIndex;

    // Up to 10 cm per frame.
    Node *node = path->GetNode(mCurrentNodeIndex);
    const unsigned char halfWidth = node->GetHalfWidthInCentimeters();
    if (narrow > AIPATHEDITOR_TRIGGER_DEAD_ZONE)
        node->SetHalfWidthInCentimeters(halfWidth - static_cast<unsigned char>(AIPATHEDITOR_SCALE_TRIGGER(narrow) * 10.0f));
    else if (widen > AIPATHEDITOR_TRIGGER_DEAD_ZONE)
        node->SetHalfWidthInCentimeters(halfWidth - static_cast<unsigned char>(AIPATHEDITOR_SCALE_TRIGGER(widen) * -10.0f));
}

/**
    \brief Selects the previous or next path (top shoulder buttons) in the path manager's list.
    \param controllerInput  The controller.
*/
// 0x82827608
#line 467
void PathEditor::UpdateSelectPathWithRuntimeCycling(Sk8::Input::InputSK8 *controllerInput)
{
    PathManager &pathManager = ThePathManager::Get();
    const bool previousPath = controllerInput->getTopLeftShoulderHeldValue() > 0.5f;
    const bool nextPath = controllerInput->getTopRightShoulderHeldValue() > 0.5f;
    int pathIndex = pathManager.GetCurrentSelectedPathIndex();

    if (FilterButtonRepeat(previousPath, mPreviousNodeButtonHoldCount) && pathIndex > 0)
        pathManager.SetCurrentSelectedPathIndex(--pathIndex);

    if (FilterButtonRepeat(nextPath, mNextNodeButtonHoldCount) && pathIndex < pathManager.GetPathCount() - 1)
        pathManager.SetCurrentSelectedPathIndex(++pathIndex);

    const Path *path = pathManager.GetAIPathByIndex(pathIndex);
    if (path != NULL)
        mPathId = path->GetID();
}

/**
    \brief Selects the path nearest to a point 2 m in front of the camera.
*/
// 0x8282EC40
#line 503
void PathEditor::UpdateSelectPathWithCamera()
{
    PathManager &pathManager = ThePathManager::Get();
    const rw::math::vpu::Matrix44Affine cameraMatrix = Presentation::Get()->GetCameraPresentation().GetMatrix();
    const rw::math::vpu::Vector3 cameraPos = cameraMatrix.GetW() + cameraMatrix.GetZ() * 2.0f;
    PathQueryResult pathQueryResult;

    if (pathManager.GetNearestPath(cameraPos, &pathQueryResult, ePathQueryTypeAny, NULL, NULL))
    {
        const Path *path = pathQueryResult.path;
        mPathId = path->GetID();

        const int pathIndex = pathManager.GetAIPathIndex(path);
        if (pathIndex >= 0)
            pathManager.SetCurrentSelectedPathIndex(pathIndex);
    }
}

/**
    \brief Cycles through the paths near the camera (top shoulder buttons; wraps around).
    \param controllerInput  The controller.
*/
// 0x827F5028
#line 532
void PathEditor::HandleSelectPathWithCameraAndRuntimeCyclingInput(Sk8::Input::InputSK8 *controllerInput)
{
    const bool previousPath = controllerInput->getTopLeftShoulderHeldValue() > 0.5f;
    const bool nextPath = controllerInput->getTopRightShoulderHeldValue() > 0.5f;

    if (FilterButtonRepeat(previousPath, mPreviousNodeButtonHoldCount))
    {
        if (mSubsetPathIndex > 0)
            --mSubsetPathIndex;
        else if (mSubsetPathIndexRange > 0)
            mSubsetPathIndex = mSubsetPathIndexRange - 1;
    }

    if (FilterButtonRepeat(nextPath, mNextNodeButtonHoldCount))
    {
        if (mSubsetPathIndex + 1 < mSubsetPathIndexRange)
            ++mSubsetPathIndex;
        else
            mSubsetPathIndex = 0;
    }
}

/**
    \brief Selects one of the paths within 3 m of a point 2.5 m in front of the camera; the controller
           cycles through them.
    \param controllerInput  The controller.
*/
// 0x8282ED80
#line 563
void PathEditor::UpdateSelectPathWithCameraAndRuntimeCycling(Sk8::Input::InputSK8 *controllerInput)
{
    PathManager &pathManager = ThePathManager::Get();
    CameraPresentation &cameraPresentation = Presentation::Get()->GetCameraPresentation();

    HandleSelectPathWithCameraAndRuntimeCyclingInput(controllerInput);

    const rw::math::vpu::Matrix44Affine cameraMatrix = cameraPresentation.GetMatrix();
    const rw::math::vpu::Vector3 cameraPos = cameraMatrix.GetW() + cameraMatrix.GetZ() * 2.5f;
    PathQueryResult pathQueryResults[kMaxSelectablePaths];

    mSubsetPathIndexRange = pathManager.GetPathsInRadius(cameraPos, 3.0f, pathQueryResults, kMaxSelectablePaths, ePathQueryTypeAny, NULL, NULL);
    if (mSubsetPathIndexRange != 0)
    {
        if (mSubsetPathIndex >= mSubsetPathIndexRange)
            mSubsetPathIndex = mSubsetPathIndexRange - 1;

        const Path *path = pathQueryResults[mSubsetPathIndex].path;
        mPathId = path->GetID();

        const int pathIndex = pathManager.GetAIPathIndex(path);
        if (pathIndex >= 0)
            pathManager.SetCurrentSelectedPathIndex(pathIndex);
    }
}

/**
    \brief Draws the trim point (a node interpolated at the current ratio) and its info text.
    \param debugOverlay  The debug overlay.
    \param path          The path being trimmed.
*/
// 0x8281EA78
#line 599
void PathEditor::DrawTrim(Sk8::Debug::DebugOverlay &debugOverlay, const Path *path) const
{
    Node interpolatedNode;
    const int nodeCount = path->GetNodeCount();

    if (mCurrentNodeIndex + 1 < nodeCount)
        interpolatedNode.SetTrimmed(path->GetNode(mCurrentNodeIndex), path->GetNode(mCurrentNodeIndex + 1), mCurrentNodeRatio, mEditMode == eEditModeTrimStart);
    else
        interpolatedNode.Set(path->GetNode(nodeCount - 1));

    interpolatedNode.Draw(debugOverlay, 0, 0.25f, xcore::tRGBA::kTransparent);
    debugOverlay.DrawText2DOutlined(kTextX, kTextY, xcore::tRGBA::kWhite, xcore::tRGBA::kBlack,
                                    "Trim %s Node: %2.2f of %d (halfwidth: %2.2fm)",
                                    mEditMode == eEditModeTrimStart ? "Start" : "End",
                                    mCurrentNodeRatio + (static_cast<float>(mCurrentNodeIndex) + 1.0f),
                                    nodeCount,
                                    interpolatedNode.GetHalfWidthInMeters());
}

/**
    \brief Draws the node whose width is being edited and its info text.
    \param debugOverlay  The debug overlay.
    \param path          The path being edited.
*/
// 0x828125A8
#line 627
void PathEditor::DrawSelectedNode(Sk8::Debug::DebugOverlay &debugOverlay, const Path *path) const
{
    const Node *node = path->GetNode(mCurrentNodeIndex);

    node->Draw(debugOverlay, 0, 0.25f, xcore::tRGBA::kTransparent);
    debugOverlay.DrawText2DOutlined(kTextX, kTextY, xcore::tRGBA::kWhite, xcore::tRGBA::kBlack,
                                    "Edit Width Node: %d of %d (halfwidth: %2.2fm)",
                                    mCurrentNodeIndex + 1, path->GetNodeCount(), node->GetHalfWidthInMeters());
}

/**
    \brief Draws the name of the selected path and its position in the list being cycled through.
    \param debugOverlay  The debug overlay.
    \param path          The selected path, or NULL.
*/
// 0x82827838
#line 638
void PathEditor::DrawPathSelectionInfo(Sk8::Debug::DebugOverlay &debugOverlay, const Path *path) const
{
    PathManager &pathManager = ThePathManager::Get();
    char pathNameString[64];

    AIPathID::GetFriendlyString(path, pathNameString, sizeof(pathNameString));

    unsigned int pathNumber = 0;
    unsigned int pathCount = 0;

    switch (mEditMode)
    {
        case eEditModeSelectPathWithCamera:
        case eEditModeSelectPathWithRuntimeCycling:
            pathNumber = pathManager.GetAIPathIndex(path) + 1;
            pathCount = pathManager.GetPathCount();
            break;

        case eEditModeSelectPathWithCameraAndRuntimeCycling:
            pathNumber = mSubsetPathIndex + 1;
            pathCount = mSubsetPathIndexRange;
            break;

        default:
#line 667
            XCORE_ASSERT(0);
            break;
    }

    debugOverlay.DrawText2DOutlined(kTextX, kTextY, xcore::tRGBA::kWhite, xcore::tRGBA::kBlack,
                                    "Selected Path: '%s' (%u of %u)", pathNameString, pathNumber, pathCount);
}

/**
    \brief Draws the current edit, and the edited path unless the paths are drawn anyway.
    \param debugOverlay          The debug overlay.
    \param isPathDrawingEnabled  Whether the path manager draws the paths itself.
*/
// 0x8282EF10
#line 674
void PathEditor::Draw(Sk8::Debug::DebugOverlay &debugOverlay, bool isPathDrawingEnabled) const
{
    if (mEditMode == eEditModeNone)
        return;

    const Path *path = ThePathManager::Get().GetAIPath(mPathId);
    if (path == NULL)
        return;

    switch (mEditMode)
    {
        case eEditModeTrimStart:
        case eEditModeTrimEnd:
            DrawTrim(debugOverlay, path);
            break;

        case eEditModeEditWidths:
            DrawSelectedNode(debugOverlay, path);
            break;

        case eEditModeSelectPathWithCamera:
        case eEditModeSelectPathWithRuntimeCycling:
        case eEditModeSelectPathWithCameraAndRuntimeCycling:
            DrawPathSelectionInfo(debugOverlay, path);
            break;

        default:
#line 708
            AIPATH_WARNING(0, "Unexpected Edit Mode for Draw() - %d", mEditMode);
            break;
    }

    if (!isPathDrawingEnabled)
        path->Draw(debugOverlay, rw::math::vpu::GetVector3_Zero(), true);
}

} // namespace AIPath
} // namespace Sk8
