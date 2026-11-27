// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Debug::Widget: base class of the debug menu widgets, and the WidgetSettings that lay them out.

#ifndef DEBUG_WIDGET_WIDGET_H
#define DEBUG_WIDGET_WIDGET_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>
#include "interfaces/irenderobject.h"

namespace Sk8 {
namespace Debug {

/// Object the debug widgets edit and render for (the camera ShotEditor).
class IWidgetContext : public Sk8::Render::IRenderObject
{
};

} // namespace Debug
} // namespace Sk8

namespace Sk8 {
namespace Debug {

class IWidgetContext;
struct WidgetSettings;

/// Base class of the debug menu widgets: a position, a visibility flag and the layout settings, with empty
/// handlers for drawing and for the controller input (focus, function buttons, stick edits) that the menu
/// items override.
class Widget
{
public:
    /// How a widget is drawn: normal, as the selected item, or greyed out.
    enum State
    {
        DESELECTED = 0,
        SELECTED = 1,
        DISABLED = 2,
    };

protected:
    const WidgetSettings *mSettings;
    int mX;
    int mY;
    bool mVisible;

public:
    Widget(const WidgetSettings *settings)
    : mSettings(settings),
      mX(0),
      mY(0),
      mVisible(true)
    {
    }

    virtual ~Widget()
    {
    }

    virtual void Draw(int x, int y, Widget::State state)
    {
    }

    virtual void OnFocus(IWidgetContext *context)
    {
    }

    virtual void OnFunction(IWidgetContext *context, int functionIndex)
    {
    }

    virtual void OnEdit(IWidgetContext *context, float dT, float amount)
    {
    }

    virtual void OnShoulderEdit(IWidgetContext *context, float dT, float amount)
    {
    }

    virtual char *GetFunctionName(const IWidgetContext *context, int functionIndex, char *name)
    {
        return NULL;
    }
};

/// Layout and input settings of the debug menu widgets (positions in pixels, stick dead zones); the menu items
/// use defaultWidgetSettings.
struct WidgetSettings
{
    bool mShadowText;
    int mIndent;
    int mTabX1;
    int mTabX2;
    int mLineEnd;
    int mSpacerHeight;
    int mItemWidth;
    int mItemHeight;
    float mDigitalXDeadZone;
    float mDigitalYDeadZone;
    float mAnalogDeadZone;

    WidgetSettings()
    : mShadowText(false),
      mIndent(20),
      mTabX1(250),
      mTabX2(400),
      mLineEnd(460),
      mSpacerHeight(14),
      mItemWidth(450),
      mItemHeight(16),
      mDigitalXDeadZone(0.7f),
      mDigitalYDeadZone(0.9f),
      mAnalogDeadZone(0.5f)
    {
    }
};

} // namespace Debug
} // namespace Sk8

#endif // DEBUG_WIDGET_WIDGET_H
