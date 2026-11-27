// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The debug menu items of the camera shot editor: shot groups, editors for each kind of shot parameter, toggles,
/// the shot chooser and the save, exit and mirror functions.

#ifndef CAMERA_CONTROLLERS_GAME_SHOTEDITORWIDGETS_H
#define CAMERA_CONTROLLERS_GAME_SHOTEDITORWIDGETS_H

#if defined _MSC_VER
    #pragma once
#endif

#include <math.h>
#include <string.h>
#include "shotparameter.h"
#include "shotparameterfactory.h"
#include "shotdatabase.h"
#include "shotdefinition.h"
#include "debug/widget/menuitemwidget.h"
#include "debug/widget/widgetrenderer.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/assert.h"

namespace Sk8 {
namespace Camera {

class ShotDefinition;
class ShotGroup;

/// Menu group of a shot group of the shot database: its children are the shots and subgroups of the group; its
/// functions open or close it and create a new shot in it.
class ShotGroupMenuItemWidget : public Sk8::Debug::GroupMenuItemWidget
{
    ShotGroup *mShotGroup;

public:
    ShotGroupMenuItemWidget(Sk8::Debug::GroupMenuItemWidget *group, ShotGroup *shotGroup)
    : Sk8::Debug::GroupMenuItemWidget(group, shotGroup->GetName(), &Sk8::Debug::defaultWidgetSettings),
      mShotGroup(shotGroup)
    {
    }

    virtual char *GetFunctionName(const Sk8::Debug::IWidgetContext *context, int functionIndex, char *name);

    virtual void OnFunction(Sk8::Debug::IWidgetContext *context, int functionIndex);

    ShotGroup *GetShotGroup()
    {
        return mShotGroup;
    }
};

/// Base of the menu items that are switched with a sideways push of the stick: OnEdit acts once per push (the stick
/// has to come back to the centre before it acts again).
class ToggleMenuItemWidget : public Sk8::Debug::MenuItemWidget
{
    bool mEditAmountWasZero;

public:
    ToggleMenuItemWidget(Sk8::Debug::GroupMenuItemWidget *group);

    virtual void OnEdit(Sk8::Debug::IWidgetContext *context, float dT, float amount);
};

/// Menu item holding an on/off option of the shot editor, shown with its true or false text.
class ToggleOptionMenuItemWidget : public Sk8::Debug::MenuItemWidget
{
    static const unsigned int mMaxTextLength = 64;
    bool mValue;
    char mTrueText[64];
    char mFalseText[64];
    char mDescription[100];

public:
    ToggleOptionMenuItemWidget(Sk8::Debug::GroupMenuItemWidget *group, const char *trueText, const char *falseText, const char *description, bool defaultValue);

    virtual void Draw(int x, int y, Sk8::Debug::Widget::State state);

    virtual void OnFunction(Sk8::Debug::IWidgetContext *context, int functionIndex);

    bool GetValue()
    {
        return mValue;
    }

    void SetValue(bool value)
    {
        mValue = value;
    }

    virtual const char *GetDescription()
    {
        return mDescription;
    }
};

/// Menu item that only leaves a gap between the items of the shot editor menu (none of its members is in the
/// binary).
class SpacerMenuItemWidget : public Sk8::Debug::MenuItemWidget
{
public:
    SpacerMenuItemWidget(Sk8::Debug::GroupMenuItemWidget *group);

    virtual const char *GetDescription();
};

/// Base of the menu items that edit one parameter of the edited shot (mParameter); the derived classes cast it to
/// their parameter class.
class ShotParameterMenuItemWidget : public Sk8::Debug::MenuItemWidget
{
protected:
    ShotParameter *mParameter;

public:
    ShotParameterMenuItemWidget(Sk8::Debug::GroupMenuItemWidget *group)
    : Sk8::Debug::MenuItemWidget(group, &Sk8::Debug::defaultWidgetSettings),
      mParameter(NULL)
    {
    }

    void SetShotParameter(ShotParameter *param)
    {
        mParameter = param;
    }
};

/// Menu item editing a float (or angle) shot parameter with the stick: an increment rate, optional limits (clamped
/// or wrapped) and up to mMaxDetents detents where the value stops.
class FloatParameterMenuItemWidget : public ShotParameterMenuItemWidget
{
    static const int mMaxDetents = 10;
    float mIncRate;
    float mLastEditAmount;
    unsigned int mNumDetents;
    float mDetents[10];
    float mHighLimit;
    float mLowLimit;
    bool mUseHighLimit;
    bool mUseLowLimit;
    bool mWrap;
    bool mHasDuration;
    bool mProportionalDelta;

public:
    FloatParameterMenuItemWidget(Sk8::Debug::GroupMenuItemWidget *group, float incRate, bool hasDuration)
    : ShotParameterMenuItemWidget(group),
      mIncRate(incRate),
      mLastEditAmount(0.0f),
      mNumDetents(0),
      mUseHighLimit(false),
      mUseLowLimit(false),
      mWrap(false),
      mHasDuration(hasDuration),
      mProportionalDelta(false)
    {
    }

    virtual void Draw(int x, int y, Sk8::Debug::Widget::State state);

    virtual void OnEdit(Sk8::Debug::IWidgetContext *context, float dT, float amount);

    virtual void OnShoulderEdit(Sk8::Debug::IWidgetContext *context, float dT, float amount);

    FloatShotParameter *GetFloatShotParameter()
    {
        return static_cast<FloatShotParameter *>(mParameter);
    }

    void SetNumDetents(unsigned int numDetents)
    {
// The asserts pass the lines of the original header.
#line 103
        XCORE_ASSERT(int(numDetents) <= mMaxDetents);
        mNumDetents = numDetents;
    }

    void SetDetent(unsigned int index, float value)
    {
#line 104
        XCORE_ASSERT(int(index) < mMaxDetents);
        mDetents[index] = value;
    }

    void SetHighLimit(float highLimit)
    {
        mHighLimit = highLimit;
        mUseHighLimit = true;
    }

    void SetLowLimit(float lowLimit)
    {
        mLowLimit = lowLimit;
        mUseLowLimit = true;
    }

    void ResetLimits();

    void SetWrap(bool wrap)
    {
        mWrap = wrap;
    }

    void SetProportionalDelta(bool proportionalDelta)
    {
        mProportionalDelta = proportionalDelta;
    }

    virtual const char *GetDescription()
    {
        const ShotParameter *parameter = mParameter;
        return SingletonHolder<ShotParameterFactory, DynamicMemorySingletonTypeTraits<ShotParameterFactory> >::Get().GetDescription(parameter->GetID());
    }

    void ProcessLimits();

private:
    float ProcessDetent(float detent, float oldValue, float newValue);
};

/// Menu item editing a toggle (bool) shot parameter.
class ToggleParameterMenuItemWidget : public ShotParameterMenuItemWidget
{
public:
    ToggleParameterMenuItemWidget(Sk8::Debug::GroupMenuItemWidget *group)
    : ShotParameterMenuItemWidget(group)
    {
    }

    virtual void Draw(int x, int y, Sk8::Debug::Widget::State state);

    virtual void OnFunction(Sk8::Debug::IWidgetContext *context, int functionIndex);

    DiscreteShotParameter<bool> *GetBoolShotParameter()
    {
        return static_cast<DiscreteShotParameter<bool> *>(mParameter);
    }

    virtual const char *GetDescription()
    {
        const ShotParameter *parameter = mParameter;
        return SingletonHolder<ShotParameterFactory, DynamicMemorySingletonTypeTraits<ShotParameterFactory> >::Get().GetDescription(parameter->GetID());
    }
};

/// Menu item editing a shot choice parameter (the shot a blend or a sequence uses), chosen from the shot database.
class ShotChoiceParameterMenuItemWidget : public ShotParameterMenuItemWidget
{
    bool mEditAmountWasZero;

public:
    ShotChoiceParameterMenuItemWidget(Sk8::Debug::GroupMenuItemWidget *group);

    virtual void Draw(int x, int y, Sk8::Debug::Widget::State state);

    virtual void OnFunction(Sk8::Debug::IWidgetContext *context, int functionIndex);

    virtual char *GetFunctionName(const Sk8::Debug::IWidgetContext *context, int functionIndex, char *name);

    virtual void OnEdit(Sk8::Debug::IWidgetContext *context, float dT, float amount);

    ShotChoiceShotParameter *GetShotChoiceShotParameter()
    {
        return static_cast<ShotChoiceShotParameter *>(mParameter);
    }

    virtual const char *GetDescription()
    {
        const ShotParameter *parameter = mParameter;
        return SingletonHolder<ShotParameterFactory, DynamicMemorySingletonTypeTraits<ShotParameterFactory> >::Get().GetDescription(parameter->GetID());
    }
};

/// Menu item editing a discrete shot parameter (an enum: ShotTypeID, AnchorID, CompassNorthID, CollisionHint,
/// BlendTypeID). The caller names the values (SetEnumSize, SetEnumText); a sideways push of the stick steps to the
/// next or previous value, wrapping around, and each value is also a function that selects it.
template <typename T>
class DiscreteParameterMenuItemWidget : public ShotParameterMenuItemWidget
{
    static const int mMaxEnumSize = 17;
    static const int mMaxEnumTextLength = 25;
    int mEnumSize;
    char mEnumText[17][25];
    bool mEditAmountWasZero;

public:
    DiscreteParameterMenuItemWidget(Sk8::Debug::GroupMenuItemWidget *group);

    virtual void Draw(int x, int y, Sk8::Debug::Widget::State state);

    virtual void OnEdit(Sk8::Debug::IWidgetContext *context, float dT, float amount);

    virtual void OnFunction(Sk8::Debug::IWidgetContext *context, int functionIndex);

    virtual char *GetFunctionName(const Sk8::Debug::IWidgetContext *context, int functionIndex, char *name);

    void SetEnumSize(int size);

    void SetEnumText(int index, const char *text);

    DiscreteShotParameter<T> *GetDiscreteShotParameter();

    virtual const char *GetDescription();
};

/// Menu function that makes a shot of the shot database the edited shot; labelled with the shot's name.
class ChooseShotFunctionMenuItemWidget : public Sk8::Debug::FunctionMenuItemWidget
{
    ShotDefinition *mShot;

public:
    ChooseShotFunctionMenuItemWidget(Sk8::Debug::GroupMenuItemWidget *group, ShotDefinition *shot)
    : Sk8::Debug::FunctionMenuItemWidget(group, shot->GetName(), &Sk8::Debug::defaultWidgetSettings),
      mShot(shot)
    {
    }

    virtual void OnFocus(Sk8::Debug::IWidgetContext *context);

    virtual void OnFunction(Sk8::Debug::IWidgetContext *context, int functionIndex);

    virtual char *GetFunctionName(const Sk8::Debug::IWidgetContext *context, int functionIndex, char *name);

    virtual void Draw(int x, int y, Sk8::Debug::Widget::State state);

    virtual const char *GetDescription()
    {
        return "Select this shot.";
    }

    ShotDefinition *GetShot()
    {
        return mShot;
    }

    void SetShot(ShotDefinition *shot)
    {
        mShot = shot;
        SetLabel(shot->GetName());
    }
};

/// Menu function that saves the shot database to disk.
class SaveFunctionMenuItemWidget : public Sk8::Debug::FunctionMenuItemWidget
{
public:
    SaveFunctionMenuItemWidget(Sk8::Debug::GroupMenuItemWidget *group, const char *label)
    : Sk8::Debug::FunctionMenuItemWidget(group, label, &Sk8::Debug::defaultWidgetSettings)
    {
    }

    virtual void OnFunction(Sk8::Debug::IWidgetContext *context, int functionIndex);

    virtual const char *GetDescription()
    {
        return "Save all shots in memory to disk";
    }
};

/// Menu function that leaves the shot editor.
class ExitFunctionMenuItemWidget : public Sk8::Debug::FunctionMenuItemWidget
{
public:
    ExitFunctionMenuItemWidget(Sk8::Debug::GroupMenuItemWidget *group, const char *label)
    : Sk8::Debug::FunctionMenuItemWidget(group, label, &Sk8::Debug::defaultWidgetSettings)
    {
    }

    virtual void OnFunction(Sk8::Debug::IWidgetContext *context, int functionIndex);

    virtual const char *GetDescription()
    {
        return "Exit back to the game";
    }
};

/// Menu function that mirrors the edited shot's camera from left to right.
class MirrorFunctionMenuItemWidget : public Sk8::Debug::FunctionMenuItemWidget
{
public:
    MirrorFunctionMenuItemWidget(Sk8::Debug::GroupMenuItemWidget *group, const char *label)
    : Sk8::Debug::FunctionMenuItemWidget(group, label, &Sk8::Debug::defaultWidgetSettings)
    {
    }

    virtual void OnFunction(Sk8::Debug::IWidgetContext *context, int functionIndex);

    virtual const char *GetDescription()
    {
        return "Mirror camera position and orientation left to right";
    }
};

// 0x8296D220: DiscreteParameterMenuItemWidget<ShotTypeID>
// 0x8296D398: DiscreteParameterMenuItemWidget<AnchorID>
// 0x8296D510: DiscreteParameterMenuItemWidget<CompassNorthID>
// 0x8296D688: DiscreteParameterMenuItemWidget<CollisionHint>
// 0x8296D800: DiscreteParameterMenuItemWidget<BlendTypeID>
template <typename T>
inline DiscreteParameterMenuItemWidget<T>::DiscreteParameterMenuItemWidget(Sk8::Debug::GroupMenuItemWidget *group)
: ShotParameterMenuItemWidget(group),
  mEditAmountWasZero(true)
{
}

/**
  \brief Draws the parameter's name and, at the first tab stop, the name of its value.
  \param x      Left edge of the item.
  \param y      Top edge of the item.
  \param state  Whether the item is selected or disabled (sets the colour).
*/
// 0x8297EB08: DiscreteParameterMenuItemWidget<ShotTypeID>
// 0x8297EDC0: DiscreteParameterMenuItemWidget<AnchorID>
// 0x8297F078: DiscreteParameterMenuItemWidget<CompassNorthID>
// 0x8297F330: DiscreteParameterMenuItemWidget<CollisionHint>
// 0x8297F5E8: DiscreteParameterMenuItemWidget<BlendTypeID>
template <typename T>
inline void DiscreteParameterMenuItemWidget<T>::Draw(int x, int y, Sk8::Debug::Widget::State state)
{
    const xcore::tRGBA rgba = GetRGBAByState(state);
    const ShotParameterFactory &factory = SingletonHolder<ShotParameterFactory, DynamicMemorySingletonTypeTraits<ShotParameterFactory> >::Get();
    Sk8::Debug::WidgetRenderer::DrawText2D(x, y, rgba, factory.GetParameterName(mParameter->GetID()));
    const char *valueName = mEnumText[GetDiscreteShotParameter()->Get()];
    Sk8::Debug::WidgetRenderer::DrawText2D(Sk8::Debug::defaultWidgetSettings.mTabX1, y, rgba, valueName);
}

/**
  \brief Steps the parameter to the next value (stick pushed right) or the previous one (left), wrapping around at
         the ends; once per push.
  \param context  The shot editor.
  \param dT       Frame time.
  \param amount   Sideways stick position, -1 to 1.
*/
// 0x8297EC20: DiscreteParameterMenuItemWidget<ShotTypeID>
// 0x8297EED8: DiscreteParameterMenuItemWidget<AnchorID>
// 0x8297F190: DiscreteParameterMenuItemWidget<CompassNorthID>
// 0x8297F448: DiscreteParameterMenuItemWidget<CollisionHint>
// 0x8297F700: DiscreteParameterMenuItemWidget<BlendTypeID>
template <typename T>
inline void DiscreteParameterMenuItemWidget<T>::OnEdit(Sk8::Debug::IWidgetContext *context, float dT, float amount)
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
        DiscreteShotParameter<T> *parameter = GetDiscreteShotParameter();
        if (amount < 0.0f)
            parameter->Set(static_cast<T>((parameter->Get() + mEnumSize - 1) % mEnumSize));
        else
            parameter->Set(static_cast<T>((parameter->Get() + 1) % mEnumSize));
        mEditAmountWasZero = false;
    }
}

/**
  \brief Sets the parameter to the value of the pressed function.
  \param context        The shot editor.
  \param functionIndex  The function, one per value.
*/
// 0x8297ED08: DiscreteParameterMenuItemWidget<ShotTypeID>
// 0x8297EFC0: DiscreteParameterMenuItemWidget<AnchorID>
// 0x8297F278: DiscreteParameterMenuItemWidget<CompassNorthID>
// 0x8297F530: DiscreteParameterMenuItemWidget<CollisionHint>
// 0x8297F7E8: DiscreteParameterMenuItemWidget<BlendTypeID>
template <typename T>
inline void DiscreteParameterMenuItemWidget<T>::OnFunction(Sk8::Debug::IWidgetContext *context, int functionIndex)
{
    if (functionIndex < mEnumSize)
        GetDiscreteShotParameter()->Set(static_cast<T>(functionIndex));
}

/**
  \brief Names a function: the name of the value it selects.
  \param context        The shot editor.
  \param functionIndex  The function, one per value.
  \param name           Receives the name.
  \return               name, or NULL past the last value.
*/
// 0x8296D290: DiscreteParameterMenuItemWidget<ShotTypeID>
// 0x8296D408: DiscreteParameterMenuItemWidget<AnchorID>
// 0x8296D580: DiscreteParameterMenuItemWidget<CompassNorthID>
// 0x8296D6F8: DiscreteParameterMenuItemWidget<CollisionHint>
// 0x8296D870: DiscreteParameterMenuItemWidget<BlendTypeID>
template <typename T>
inline char *DiscreteParameterMenuItemWidget<T>::GetFunctionName(const Sk8::Debug::IWidgetContext *context, int functionIndex, char *name)
{
    if (functionIndex < mEnumSize)
    {
        strcpy(name, mEnumText[functionIndex]);
        return name;
    }
    return NULL;
}

// 0x8296D2E8: DiscreteParameterMenuItemWidget<ShotTypeID>
// 0x8296D460: DiscreteParameterMenuItemWidget<AnchorID>
// 0x8296D5D8: DiscreteParameterMenuItemWidget<CompassNorthID>
// 0x8296D750: DiscreteParameterMenuItemWidget<CollisionHint>
// 0x8296D8C8: DiscreteParameterMenuItemWidget<BlendTypeID>
template <typename T>
inline void DiscreteParameterMenuItemWidget<T>::SetEnumSize(int size)
{
// The assert passes the line of the original header.
#line 238
    XCORE_ASSERT(size <= mMaxEnumSize);
    mEnumSize = size;
}

// 0x8296D360: DiscreteParameterMenuItemWidget<ShotTypeID>
// 0x8296D4D8: DiscreteParameterMenuItemWidget<AnchorID>
// 0x8296D650: DiscreteParameterMenuItemWidget<CompassNorthID>
// 0x8296D7C8: DiscreteParameterMenuItemWidget<CollisionHint>
// 0x8296D940: DiscreteParameterMenuItemWidget<BlendTypeID>
template <typename T>
inline void DiscreteParameterMenuItemWidget<T>::SetEnumText(int index, const char *text)
{
    strcpy(mEnumText[index], text);
}

// 0x8296DFF0: DiscreteParameterMenuItemWidget<ShotTypeID>
// 0x8296E000: DiscreteParameterMenuItemWidget<AnchorID>
// 0x8296E010: DiscreteParameterMenuItemWidget<CompassNorthID>
// 0x8296E020: DiscreteParameterMenuItemWidget<CollisionHint>
// 0x8296D978: DiscreteParameterMenuItemWidget<BlendTypeID>
template <typename T>
inline DiscreteShotParameter<T> *DiscreteParameterMenuItemWidget<T>::GetDiscreteShotParameter()
{
    return static_cast<DiscreteShotParameter<T> *>(mParameter);
}

// 0x8297ED28: DiscreteParameterMenuItemWidget<ShotTypeID>
// 0x8297EFE0: DiscreteParameterMenuItemWidget<AnchorID>
// 0x8297F298: DiscreteParameterMenuItemWidget<CompassNorthID>
// 0x8297F550: DiscreteParameterMenuItemWidget<CollisionHint>
// 0x8297F808: DiscreteParameterMenuItemWidget<BlendTypeID>
template <typename T>
inline const char *DiscreteParameterMenuItemWidget<T>::GetDescription()
{
    const ShotParameter *parameter = mParameter;
    return SingletonHolder<ShotParameterFactory, DynamicMemorySingletonTypeTraits<ShotParameterFactory> >::Get().GetDescription(parameter->GetID());
}

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_SHOTEDITORWIDGETS_H
