// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The debug menu items of the camera shot editor (declared in ShotEditorWidgets.h): shot groups that create
/// shots, the editors of float, toggle and shot choice parameters, on/off options and the shot, save, exit and
/// mirror functions. The widget context of every call is the ShotEditor.

#include "ShotEditorWidgets.h"

#include "gamecameracontroller.h"
#include "shotdatabase.h"
#include "shotdefinition.h"
#include "shoteditor.h"
#include "shotinstance.h"
#include "shotmanager.h"
#include "generated/attribsys/classes/camera.h"
#include "generated/eventsys/messages/cmsgsetshoteditorstate.h"
#include "main/pauseman.h"
#include "presentation/presentation.h"
#include "rw/math/vpu/scalar.h"
#include "rw/math/vpu/vector2.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define EDITOR_COLLECTION_KEY   0x844B635FFF81B46Aull   // Attrib::StringToKey("editor"): the shot editor's camera settings

namespace Sk8 {
namespace Camera {

typedef SingletonHolder<ShotParameterFactory, DynamicMemorySingletonTypeTraits<ShotParameterFactory> > ShotParameterFactorySingleton;
typedef SingletonHolder<PauseMan, DynamicMemorySingletonTypeTraits<PauseMan> > PauseManSingleton;

/**
  \brief Names the group's functions: 0 opens or closes the group, 1 creates a shot in it.
  \param context        The shot editor.
  \param functionIndex  The function.
  \param name           Receives the name.
  \return               name, or NULL past the last function.
*/
// 0x82993C38
char *ShotGroupMenuItemWidget::GetFunctionName(const Sk8::Debug::IWidgetContext *context, int functionIndex, char *name)
{
    switch (functionIndex)
    {
    case 0:
        return Sk8::Debug::GroupMenuItemWidget::GetFunctionName(context, functionIndex, name);

    case 1:
        {
            // The name the new shot will get: the editor's default shot name, made unique in the database.
            Attrib::Gen::camera attribs(EDITOR_COLLECTION_KEY, 0);
            char uniqueName[ShotParameter::mMaxNameLength];
            const ShotDatabase *shotDatabase = static_cast<const ShotEditor *>(context)->GetGameCameraController()->GetShotManager()->GetShotDatabase();
            shotDatabase->GetUniqueName(attribs.NewShotName(), uniqueName);
            sprintf(name, "Create shot \"%s\"", uniqueName);
            return name;
        }
    }

    return NULL;
}

/**
  \brief Runs a function of the group: 0 opens or closes it, 1 creates a shot in it.
  \param context        The shot editor.
  \param functionIndex  The function.
*/
// 0x829AC6E8
void ShotGroupMenuItemWidget::OnFunction(Sk8::Debug::IWidgetContext *context, int functionIndex)
{
    switch (functionIndex)
    {
    case 0:
        Sk8::Debug::GroupMenuItemWidget::OnFunction(context, functionIndex);
        break;

    case 1:
        static_cast<ShotEditor *>(context)->CreateShot(mShotGroup);
        break;
    }
}

// 0x8296BFD0
ToggleMenuItemWidget::ToggleMenuItemWidget(Sk8::Debug::GroupMenuItemWidget *group)
: Sk8::Debug::MenuItemWidget(group, &Sk8::Debug::defaultWidgetSettings),
  mEditAmountWasZero(true)
{
}

/**
  \brief Constructs the option with its texts.
  \param group         The menu group the item belongs to.
  \param trueText      Text shown while the option is on (shorter than mMaxTextLength).
  \param falseText     Text shown while it is off (shorter than mMaxTextLength).
  \param description   Description of the option (shorter than mMaxDescriptionLength).
  \param defaultValue  The initial value.
*/
// 0x8296C0A8
// (#line: body on lines 77-86 as in the original file; the asserts report lines 78, 79 and 84.)
ToggleOptionMenuItemWidget::ToggleOptionMenuItemWidget(Sk8::Debug::GroupMenuItemWidget *group, const char *trueText, const char *falseText, const char *description, bool defaultValue)
: Sk8::Debug::MenuItemWidget(group, &Sk8::Debug::defaultWidgetSettings),
  mValue(defaultValue)
#line 77
{
    XCORE_ASSERT(strlen( trueText ) < mMaxTextLength);
    XCORE_ASSERT(strlen( falseText ) < mMaxTextLength);

    strcpy(mTrueText, trueText);
    strcpy(mFalseText, falseText);

    XCORE_ASSERT(int(strlen( description) ) < mMaxDescriptionLength);
    strcpy(mDescription, description);
}

/**
  \brief Changes the parameter with the analog stick: the push outside the dead zone, times the frame time and the
         increment rate (times the value too for a proportional delta), is added to the value. Continuing a push in
         the same direction stops at the detents it crosses; the value then wraps around or is clamped to the limits.
  \param context  The shot editor.
  \param dT       Frame time.
  \param amount   Sideways stick position, -1 to 1.
*/
// 0x8297DF90
void FloatParameterMenuItemWidget::OnEdit(Sk8::Debug::IWidgetContext *context, float dT, float amount)
{
    amount = ShotEditor::ApplyDeadzone(Sk8::Debug::defaultWidgetSettings.mAnalogDeadZone, amount);
    amount *= dT;

    const float oldValue = GetFloatShotParameter()->Get();
    if (mProportionalDelta)
        amount *= oldValue;

    float newValue = oldValue + mIncRate * amount;

    // The detents only hold a push that goes on in the same direction as the last frame's.
    if (mLastEditAmount != 0.0f && rw::math::vpu::Sgn(mLastEditAmount) == rw::math::vpu::Sgn(amount))
    {
        for (unsigned int detentIndex = 0; detentIndex < mNumDetents; ++detentIndex)
            newValue = ProcessDetent(mDetents[detentIndex], oldValue, newValue);
    }

    if (mWrap)
    {
        if (newValue > mHighLimit)
            newValue = newValue - mHighLimit + mLowLimit;
        else if (newValue <= mLowLimit)
            newValue = mHighLimit - (mLowLimit - newValue);
    }

    GetFloatShotParameter()->Set(newValue);
    ProcessLimits();
    mLastEditAmount = amount;
}

/**
  \brief Clamps the parameter to the limits that are in use.
*/
// 0x8296C300
void FloatParameterMenuItemWidget::ProcessLimits()
{
    FloatShotParameter *parameter = GetFloatShotParameter();
    const float value = parameter->Get();

    if (mUseHighLimit && value > mHighLimit)
        parameter->Set(mHighLimit);

    if (mUseLowLimit && value < mLowLimit)
        parameter->Set(mLowLimit);
}

// 0x8296C3C0
void FloatParameterMenuItemWidget::OnShoulderEdit(Sk8::Debug::IWidgetContext *context, float dT, float amount)
{
}

/**
  \brief Stops a value at a detent it crosses.
  \param detent    The detent.
  \param oldValue  The value before the edit.
  \param newValue  The value after the edit.
  \return          detent when the edit went from one side of it (or from it) to beyond it, otherwise newValue.
*/
// 0x8296C3C8
float FloatParameterMenuItemWidget::ProcessDetent(float detent, float oldValue, float newValue)
{
    if ((oldValue <= detent && newValue > detent) || (oldValue >= detent && newValue < detent))
        return detent;

    return newValue;
}

/**
  \brief Draws the parameter's name and, at the first tab stop, its value and units; with both limits in use, a bar
         at the second tab stop shows where the value lies between them.
  \param x      Left edge of the item.
  \param y      Top edge of the item.
  \param state  Whether the item is selected or disabled (sets the colour).
*/
// 0x82993D20
void FloatParameterMenuItemWidget::Draw(int x, int y, Sk8::Debug::Widget::State state)
{
    const ShotParameterFactory &factory = ShotParameterFactorySingleton::Get();
    const xcore::tRGBA rgba = GetRGBAByState(state);
    Sk8::Debug::WidgetRenderer::DrawText2D(x, y, rgba, factory.GetParameterName(mParameter->GetID()));

    char debugText[100];
    mParameter->GetValueString(debugText);
    Sk8::Debug::WidgetRenderer::DrawText2D(mSettings->mTabX1, y, rgba, "%s%s", debugText, factory.GetUnitsString(mParameter->GetID()));

    if (mUseHighLimit && mUseLowLimit)
    {
        const float kBarWidth = 60.0f;
        const float fraction = (GetFloatShotParameter()->Get() - mLowLimit) / (mHighLimit - mLowLimit);
        const float left = float(mSettings->mTabX2);
        const float right = left + kBarWidth;
        const float top = float(y) - 10.0f;
        const float bottom = float(y) - 2.0f;

        // The filled part, then the outline of the whole bar.
        Sk8::Debug::WidgetRenderer::DrawRectangle(rw::math::vpu::Vector2(left, top), rw::math::vpu::Vector2(left + fraction * kBarWidth, bottom), rgba);
        Sk8::Debug::WidgetRenderer::DrawLine2D(rw::math::vpu::Vector2(left, top), rw::math::vpu::Vector2(right, top), rgba);
        Sk8::Debug::WidgetRenderer::DrawLine2D(rw::math::vpu::Vector2(right, top), rw::math::vpu::Vector2(right, bottom), rgba);
        Sk8::Debug::WidgetRenderer::DrawLine2D(rw::math::vpu::Vector2(right, bottom), rw::math::vpu::Vector2(left, bottom), rgba);
        Sk8::Debug::WidgetRenderer::DrawLine2D(rw::math::vpu::Vector2(left, bottom), rw::math::vpu::Vector2(left, top), rgba);
    }
}

/**
  \brief Draws the parameter's name and, at the first tab stop, its value.
  \param x      Left edge of the item.
  \param y      Top edge of the item.
  \param state  Whether the item is selected or disabled (sets the colour).
*/
// 0x829941A8
void ToggleParameterMenuItemWidget::Draw(int x, int y, Sk8::Debug::Widget::State state)
{
    const xcore::tRGBA rgba = GetRGBAByState(state);
    const ShotParameterFactory &factory = ShotParameterFactorySingleton::Get();
    Sk8::Debug::WidgetRenderer::DrawText2D(x, y, rgba, factory.GetParameterName(mParameter->GetID()));

    char debugText[100];
    mParameter->GetValueString(debugText);
    Sk8::Debug::WidgetRenderer::DrawText2D(mSettings->mTabX1, y, rgba, debugText);
}

/**
  \brief Runs function 0 (the toggle) once per sideways push of the stick.
  \param context  The shot editor.
  \param dT       Frame time.
  \param amount   Sideways stick position, -1 to 1.
*/
// 0x8296C400
void ToggleMenuItemWidget::OnEdit(Sk8::Debug::IWidgetContext *context, float dT, float amount)
{
    // Inside the dead zone the stick counts as centred.
    if (fabsf(amount) < Sk8::Debug::defaultWidgetSettings.mDigitalXDeadZone)
        amount = 0.0f;

    if (amount == 0.0f)
    {
        // The stick is back in the centre: the next push acts again.
        mEditAmountWasZero = true;
    }
    else if (mEditAmountWasZero)
    {
        OnFunction(context, 0);
        mEditAmountWasZero = false;
    }
}

/**
  \brief Toggles the parameter.
  \param context        The shot editor.
  \param functionIndex  The function (there is only one).
*/
// 0x8297E268
void ToggleParameterMenuItemWidget::OnFunction(Sk8::Debug::IWidgetContext *context, int functionIndex)
{
    DiscreteShotParameter<bool> *parameter = GetBoolShotParameter();
    parameter->Set(!parameter->Get());
}

/**
  \brief Toggles the option.
  \param context        The shot editor.
  \param functionIndex  The function (there is only one).
*/
// 0x8296C4A8
void ToggleOptionMenuItemWidget::OnFunction(Sk8::Debug::IWidgetContext *context, int functionIndex)
{
    mValue = !mValue;
}

/**
  \brief Draws the option's true or false text.
  \param x      Left edge of the item.
  \param y      Top edge of the item.
  \param state  Whether the item is selected or disabled (sets the colour).
*/
// 0x8297E288
void ToggleOptionMenuItemWidget::Draw(int x, int y, Sk8::Debug::Widget::State state)
{
    const xcore::tRGBA rgba = GetRGBAByState(state);
    Sk8::Debug::WidgetRenderer::DrawText2D(x, y, rgba, mValue ? mTrueText : mFalseText);
}

/**
  \brief Shows the shot when the item gets the focus (the menus stay as they are).
  \param context  The shot editor.
*/
// 0x829A9C78
void ChooseShotFunctionMenuItemWidget::OnFocus(Sk8::Debug::IWidgetContext *context)
{
    static_cast<ShotEditor *>(context)->GoToShot(mShot, false);
}

/**
  \brief Names the functions of a shot: 0 goes to it, 1 renames it, 2 duplicates it, 3 deletes it.
  \param context        The shot editor.
  \param functionIndex  The function.
  \param name           Receives the name.
  \return               name, or NULL past the last function.
*/
// 0x829942C8
char *ChooseShotFunctionMenuItemWidget::GetFunctionName(const Sk8::Debug::IWidgetContext *context, int functionIndex, char *name)
{
    switch (functionIndex)
    {
    case 0:
        strcpy(name, "Go to this shot");
        return name;

    case 1:
        {
            // Renaming and duplicating give the shot the editor's default shot name, made unique in the database.
            Attrib::Gen::camera attribs(EDITOR_COLLECTION_KEY, 0);
            char uniqueName[ShotParameter::mMaxNameLength];
            const ShotDatabase *shotDatabase = static_cast<const ShotEditor *>(context)->GetGameCameraController()->GetShotManager()->GetShotDatabase();
            shotDatabase->GetUniqueName(attribs.NewShotName(), uniqueName);
            sprintf(name, "Rename to \"%s\"", uniqueName);
            return name;
        }

    case 2:
        {
            Attrib::Gen::camera attribs(EDITOR_COLLECTION_KEY, 0);
            char uniqueName[ShotParameter::mMaxNameLength];
            const ShotDatabase *shotDatabase = static_cast<const ShotEditor *>(context)->GetGameCameraController()->GetShotManager()->GetShotDatabase();
            shotDatabase->GetUniqueName(attribs.NewShotName(), uniqueName);
            sprintf(name, "Duplicate  as \"%s\"", uniqueName);
            return name;
        }

    case 3:
        strcpy(name, "Delete");
        return name;
    }

    return NULL;
}

/**
  \brief Runs a function of the shot: 0 closes the shot groups (the shot stays), 1 renames the edited shot, 2 creates
         a shot in the shot's group, 3 (delete) only says it is not implemented.
  \param context        The shot editor.
  \param functionIndex  The function.
*/
// 0x829AC720
void ChooseShotFunctionMenuItemWidget::OnFunction(Sk8::Debug::IWidgetContext *context, int functionIndex)
{
    ShotEditor *shotEditor = static_cast<ShotEditor *>(context);
    switch (functionIndex)
    {
    case 0:
        shotEditor->CloseShotGroups();
        break;

    case 1:
        shotEditor->RenameShot();
        break;

    case 2:
        shotEditor->CreateShot(static_cast<ShotGroupMenuItemWidget *>(GetGroup())->GetShotGroup());
        break;

    case 3:
        shotEditor->ShowModalDialog("Not yet implemented.", NULL, NULL);
        break;
    }
}

// 0x8296C4C8
void ChooseShotFunctionMenuItemWidget::Draw(int x, int y, Sk8::Debug::Widget::State state)
{
    Sk8::Debug::FunctionMenuItemWidget::Draw(x, y, state);
}

/**
  \brief Writes the shot database to disk and says whether that worked.
  \param context        The shot editor.
  \param functionIndex  The function (there is only one).
*/
// 0x829A5878
void SaveFunctionMenuItemWidget::OnFunction(Sk8::Debug::IWidgetContext *context, int functionIndex)
{
    ShotEditor *shotEditor = static_cast<ShotEditor *>(context);
    if (shotEditor->WriteAllShots())
        shotEditor->ShowModalDialog("File saved.", NULL, NULL);
    else
        shotEditor->ShowModalDialog("Could not write file.\nThe file may not be checked out.", NULL, NULL);
}

/**
  \brief Leaves the shot editor: lifts its pause and tells the presentation to turn the editor off.
  \param context        The shot editor.
  \param functionIndex  The function (there is only one).
*/
// 0x8299E200
void ExitFunctionMenuItemWidget::OnFunction(Sk8::Debug::IWidgetContext *context, int functionIndex)
{
    Presentation *presentation = Presentation::Get();
    PauseManSingleton::Get().Pull(kPAUSE_STATE_SHOTEDIT);

    cMsgSetShotEditorState msg(false);
    presentation->GetBroadcaster().SendMsg(msg);
}

/**
  \brief Mirrors the edited shot.
  \param context        The shot editor.
  \param functionIndex  The function (there is only one).
*/
// 0x829944A8
void MirrorFunctionMenuItemWidget::OnFunction(Sk8::Debug::IWidgetContext *context, int functionIndex)
{
    static_cast<ShotEditor *>(context)->MirrorShot();
}

// 0x8296C4D0
ShotChoiceParameterMenuItemWidget::ShotChoiceParameterMenuItemWidget(Sk8::Debug::GroupMenuItemWidget *group)
: ShotParameterMenuItemWidget(group),
  mEditAmountWasZero(true)
{
}

/**
  \brief Function 0 goes to the chosen shot (and resets the menus).
  \param context        The shot editor.
  \param functionIndex  The function.
*/
// 0x829A9C98
void ShotChoiceParameterMenuItemWidget::OnFunction(Sk8::Debug::IWidgetContext *context, int functionIndex)
{
    if (functionIndex == 0)
    {
        ShotChoiceShotParameter *parameter = GetShotChoiceShotParameter();
        static_cast<ShotEditor *>(context)->GoToShot(parameter->Get(), true);
    }
}

/**
  \brief Names function 0.
  \param context        The shot editor.
  \param functionIndex  The function.
  \param name           Receives the name.
  \return               name, or NULL past the last function.
*/
// 0x8296C5B8
char *ShotChoiceParameterMenuItemWidget::GetFunctionName(const Sk8::Debug::IWidgetContext *context, int functionIndex, char *name)
{
    switch (functionIndex)
    {
    case 0:
        strcpy(name, "Go to this shot");
        return name;
    }

    return NULL;
}

/**
  \brief Chooses the next shot of the database's list (stick pushed right) or the previous one (left), once per push;
         shots that depend on the current shot are skipped, since choosing one would make a loop.
  \param context  The shot editor.
  \param dT       Frame time.
  \param amount   Sideways stick position, -1 to 1.
*/
// 0x8299E2F0
void ShotChoiceParameterMenuItemWidget::OnEdit(Sk8::Debug::IWidgetContext *context, float dT, float amount)
{
    // Inside the dead zone the stick counts as centred.
    if (fabsf(amount) < Sk8::Debug::defaultWidgetSettings.mDigitalXDeadZone)
        amount = 0.0f;

    if (amount == 0.0f)
    {
        // The stick is back in the centre: the next push steps again.
        mEditAmountWasZero = true;
    }
    else if (mEditAmountWasZero)
    {
        ShotChoiceShotParameter *parameter = GetShotChoiceShotParameter();
        ShotDefinition *shot = parameter->Get();

        ShotManager *shotManager = static_cast<ShotEditor *>(context)->GetGameCameraController()->GetShotManager();
        ShotDatabase *shotDatabase = shotManager->GetShotDatabase();

        do
        {
            if (amount < 0.0f)
                shot = shotDatabase->GetPrevShotInList(shot);
            else
                shot = shotDatabase->GetNextShotInList(shot);
        }
        while (shot != NULL && shot->GetDependsOn(const_cast<ShotDefinition *>(shotManager->GetCurrentShot()->GetShotDefinitionConst())));

        parameter->Set(shot);
        mEditAmountWasZero = false;
    }
}

/**
  \brief Draws the parameter's name and, at the first tab stop, the name of the chosen shot ("<none>" without one).
  \param x      Left edge of the item.
  \param y      Top edge of the item.
  \param state  Whether the item is selected or disabled (sets the colour).
*/
// 0x829944B8
void ShotChoiceParameterMenuItemWidget::Draw(int x, int y, Sk8::Debug::Widget::State state)
{
    const xcore::tRGBA rgba = GetRGBAByState(state);
    const ShotParameterFactory &factory = ShotParameterFactorySingleton::Get();
    Sk8::Debug::WidgetRenderer::DrawText2D(x, y, rgba, factory.GetParameterName(mParameter->GetID()));

    const ShotDefinition *shot = GetShotChoiceShotParameter()->Get();
    Sk8::Debug::WidgetRenderer::DrawText2D(Sk8::Debug::defaultWidgetSettings.mTabX1, y, rgba, shot != NULL ? shot->GetName() : "<none>");
}

} // namespace Camera
} // namespace Sk8
