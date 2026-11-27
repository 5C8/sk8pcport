// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The default scripting commands: the game pad RPCs of the namespaces Ctrl (master pad) and Ctrl2
/// (per-pad), and the namespace Juice (screen name, debug IP, button delta, automation reboot
/// options, channel levels, heart beat rate).

#include "scripting/juicedefaultscripting.h"

#include "juicecore/juicecore.h"
#include "juicecore/juiceextension.h"
#include "juicecore/juicemonkey.h"
#include "juicecore/juicepad.h"
#include "juicecore/juiceutil.h"
#include "system/juicesystemmanager.h"

#include <string.h>

namespace Juice {
namespace Scripting {

/// Value of a Ctrl button press when the script gives none (the full analog range).
#define DEFAULT_CTRL_BUTTON_VALUE 255.0f

/// Value of a Ctrl2 button press when the script gives none.
enum { kDefaultCtrl2ButtonValue = 255 };

/**
  \brief Creates the Ctrl namespace (RemoteProcedureManager::Initialize has the instance).
*/
// 0x83703EE8
Controller::Controller()
{
}

/**
  \brief Registers the Ctrl RPCs: the IController ones (AutoRegister), then JuiceMonkey and the
         four analog axes.
*/
// 0x83703F28
void Controller::RegisterRPCs()
{
    AutoRegister();
    Register(this, &Controller::JuiceMonkey, "JuiceMonkey", "string mode, ...; statusOrSeed (Modes: disable/enable/sequential/random. Takes 'int seed' as optional param, which equals systemTimer value by default. When [enable], RPC returns the random seed used");
    Register(this, &Controller::LeftAnalogUpDown, "LeftAnalogUpDown", "...; boolStatus (Takes 'float value, int duration' as optional params. Value between +/-255.0 and duration in ms)");
    Register(this, &Controller::LeftAnalogLeftRight, "LeftAnalogLeftRight", "...; boolStatus (Takes 'float value, int duration' as optional params. Value between +/-255.0 and duration in ms)");
    Register(this, &Controller::RightAnalogUpDown, "RightAnalogUpDown", "...; boolStatus (Takes 'float value, int duration' as optional params. Value between +/-255.0 and duration in ms)");
    Register(this, &Controller::RightAnalogLeftRight, "RightAnalogLeftRight", "...; boolStatus (Takes 'float value, int duration' as optional params. Value between +/-255.0 and duration in ms)");
}

/**
  \return  The namespace scripts call these RPCs in ("Ctrl").
*/
// 0x83704000
const char *Controller::GetNamespaceName() const
{
    return "Ctrl";
}

/**
  \brief Ctrl.DpadUp: holds d-pad up on the master pad.
  \param args  Optional float value (default 255.0) and int duration in ms (default 0).
  \return      1.
*/
// 0x83704010
const int Controller::DpadUp(VarArgs &args)
{
    float f = DEFAULT_CTRL_BUTTON_VALUE;
    args.GetFloat(f);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButton(JUICEPAD_DPADUP, f, duration);
    return 1;
}

/**
  \brief Ctrl.DpadDown: holds d-pad down on the master pad (arguments as DpadUp).
*/
// 0x83704098
const int Controller::DpadDown(VarArgs &args)
{
    float f = DEFAULT_CTRL_BUTTON_VALUE;
    args.GetFloat(f);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButton(JUICEPAD_DPADDOWN, f, duration);
    return 1;
}

/**
  \brief Ctrl.DpadLeft: holds d-pad left on the master pad (arguments as DpadUp).
*/
// 0x83704120
const int Controller::DpadLeft(VarArgs &args)
{
    float f = DEFAULT_CTRL_BUTTON_VALUE;
    args.GetFloat(f);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButton(JUICEPAD_DPADLEFT, f, duration);
    return 1;
}

/**
  \brief Ctrl.DpadRight: holds d-pad right on the master pad (arguments as DpadUp).
*/
// 0x837041A8
const int Controller::DpadRight(VarArgs &args)
{
    float f = DEFAULT_CTRL_BUTTON_VALUE;
    args.GetFloat(f);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButton(JUICEPAD_DPADRIGHT, f, duration);
    return 1;
}

/**
  \brief Ctrl.LeftAnalog: presses the left stick in (L3) on the master pad (arguments as DpadUp).
*/
// 0x83704230
const int Controller::LeftAnalog(VarArgs &args)
{
    float f = DEFAULT_CTRL_BUTTON_VALUE;
    args.GetFloat(f);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButton(JUICEPAD_BUTTONL3, f, duration);
    return 0;
}

/**
  \brief Ctrl.RightAnalog: presses the right stick in (R3) on the master pad (arguments as DpadUp).
*/
// 0x837042B8
const int Controller::RightAnalog(VarArgs &args)
{
    float f = DEFAULT_CTRL_BUTTON_VALUE;
    args.GetFloat(f);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButton(JUICEPAD_BUTTONR3, f, duration);
    return 0;
}

/**
  \brief Ctrl.Button1: holds button 1 on the master pad (arguments as DpadUp).
*/
// 0x83704340
const int Controller::Button1(VarArgs &args)
{
    float f = DEFAULT_CTRL_BUTTON_VALUE;
    args.GetFloat(f);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButton(JUICEPAD_BUTTON1, f, duration);
    return 1;
}

/**
  \brief Ctrl.Button2: holds button 2 on the master pad (arguments as DpadUp).
*/
// 0x837043C8
const int Controller::Button2(VarArgs &args)
{
    float f = DEFAULT_CTRL_BUTTON_VALUE;
    args.GetFloat(f);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButton(JUICEPAD_BUTTON2, f, duration);
    return 1;
}

/**
  \brief Ctrl.Button3: holds button 3 on the master pad (arguments as DpadUp).
*/
// 0x83704450
const int Controller::Button3(VarArgs &args)
{
    float f = DEFAULT_CTRL_BUTTON_VALUE;
    args.GetFloat(f);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButton(JUICEPAD_BUTTON3, f, duration);
    return 1;
}

/**
  \brief Ctrl.Button4: holds button 4 on the master pad (arguments as DpadUp).
*/
// 0x837044D8
const int Controller::Button4(VarArgs &args)
{
    float f = DEFAULT_CTRL_BUTTON_VALUE;
    args.GetFloat(f);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButton(JUICEPAD_BUTTON4, f, duration);
    return 1;
}

/**
  \brief Ctrl.ButtonL1: holds L1 on the master pad (arguments as DpadUp).
*/
// 0x83704560
const int Controller::ButtonL1(VarArgs &args)
{
    float f = DEFAULT_CTRL_BUTTON_VALUE;
    args.GetFloat(f);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButton(JUICEPAD_BUTTONL1, f, duration);
    return 1;
}

/**
  \brief Ctrl.ButtonR1: holds R1 on the master pad (arguments as DpadUp).
*/
// 0x837045E8
const int Controller::ButtonR1(VarArgs &args)
{
    float f = DEFAULT_CTRL_BUTTON_VALUE;
    args.GetFloat(f);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButton(JUICEPAD_BUTTONR1, f, duration);
    return 1;
}

/**
  \brief Ctrl.ButtonL2: holds L2 on the master pad (arguments as DpadUp).
*/
// 0x83704670
const int Controller::ButtonL2(VarArgs &args)
{
    float f = DEFAULT_CTRL_BUTTON_VALUE;
    args.GetFloat(f);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButton(JUICEPAD_BUTTONL2, f, duration);
    return 1;
}

/**
  \brief Ctrl.ButtonR2: holds R2 on the master pad (arguments as DpadUp).
*/
// 0x837046F8
const int Controller::ButtonR2(VarArgs &args)
{
    float f = DEFAULT_CTRL_BUTTON_VALUE;
    args.GetFloat(f);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButton(JUICEPAD_BUTTONR2, f, duration);
    return 1;
}

/**
  \brief Ctrl.ButtonL3: presses the left stick in on the master pad (arguments as DpadUp).
*/
// 0x83704780
const int Controller::ButtonL3(VarArgs &args)
{
    float f = DEFAULT_CTRL_BUTTON_VALUE;
    args.GetFloat(f);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButton(JUICEPAD_BUTTONL3, f, duration);
    return 1;
}

/**
  \brief Ctrl.ButtonR3: presses the right stick in on the master pad (arguments as DpadUp).
*/
// 0x83704808
const int Controller::ButtonR3(VarArgs &args)
{
    float f = DEFAULT_CTRL_BUTTON_VALUE;
    args.GetFloat(f);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButton(JUICEPAD_BUTTONR3, f, duration);
    return 1;
}

/**
  \brief Ctrl.ButtonStart: holds Start on the master pad (arguments as DpadUp).
*/
// 0x83704890
const int Controller::ButtonStart(VarArgs &args)
{
    float f = DEFAULT_CTRL_BUTTON_VALUE;
    args.GetFloat(f);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButton(JUICEPAD_BUTTONSTART, f, duration);
    return 1;
}

/**
  \brief Ctrl.ButtonSelect: holds Select (Back) on the master pad (arguments as DpadUp).
*/
// 0x83704918
const int Controller::ButtonSelect(VarArgs &args)
{
    float f = DEFAULT_CTRL_BUTTON_VALUE;
    args.GetFloat(f);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButton(JUICEPAD_BUTTONSELECT, f, duration);
    return 1;
}

/**
  \brief Ctrl.JuiceButtonPress: holds several master pad buttons at once.
  \param args  Optional int button mask (bit button - 1 per eJuiceButtonNames, default 0) and int
               duration in ms (default 0).
  \return      1.
*/
// 0x837049A0
const int Controller::JuiceButtonPress(VarArgs &args)
{
    int i = 0;
    args.GetInt(i);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButtonMask(i, duration);
    return 1;
}

/**
  \brief Ctrl.LeftAnalogUpDown: moves the left stick along its vertical axis on the master pad.
  \param args  Float value (between -255.0 and 255.0) and optional int duration in ms (default 0).
  \return      1.
*/
// 0x83704A18
const int Controller::LeftAnalogUpDown(VarArgs &args)
{
    // Shipped as is: value has no default, so a call without arguments uses an uninitialized value.
    float value;
    args.GetFloat(value);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButton(JUICEPAD_LEFTANALOG_UPDOWN, value, duration);
    return 1;
}

/**
  \brief Ctrl.LeftAnalogLeftRight: moves the left stick along its horizontal axis on the master
         pad (arguments as LeftAnalogUpDown, value likewise without a default).
*/
// 0x83704A90
const int Controller::LeftAnalogLeftRight(VarArgs &args)
{
    float value;
    args.GetFloat(value);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButton(JUICEPAD_LEFTANALOG_LEFTRIGHT, value, duration);
    return 1;
}

/**
  \brief Ctrl.RightAnalogUpDown: moves the right stick along its vertical axis on the master pad
         (arguments as LeftAnalogUpDown, value likewise without a default).
*/
// 0x83704B08
const int Controller::RightAnalogUpDown(VarArgs &args)
{
    float value;
    args.GetFloat(value);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButton(JUICEPAD_RIGHTANALOG_UPDOWN, value, duration);
    return 1;
}

/**
  \brief Ctrl.RightAnalogLeftRight: moves the right stick along its horizontal axis on the master
         pad (arguments as LeftAnalogUpDown, value likewise without a default).
*/
// 0x83704B80
const int Controller::RightAnalogLeftRight(VarArgs &args)
{
    float value;
    args.GetFloat(value);
    int duration = 0;
    args.GetInt(duration);
    JuicePad::Instance()->SetScriptButton(JUICEPAD_RIGHTANALOG_LEFTRIGHT, value, duration);
    return 1;
}

/**
  \brief Ctrl.JuiceMonkey: controls JuiceMonkey, the random pad input generator.
  \param args  The mode: "random" or "sequential" (input pattern), "disable", or "enable" with an
               optional int seed (default: the current system time).
  \return      The seed for "enable", 0 for an unknown mode, otherwise 1 (also without a mode).
*/
// 0x83704BF8
const int Controller::JuiceMonkey(VarArgs &args)
{
    int ret = 1;
    char buffer[256];

    if (args.GetString(buffer, sizeof(buffer)))
    {
        // Juice::JuiceMonkey is qualified: in here JuiceMonkey names this RPC.
        if (stricmp(buffer, "random") == 0)
        {
            Juice::JuiceMonkey::Instance()->SetMonkeyState(MONKEY_RANDOM);
        }
        else if (stricmp(buffer, "sequential") == 0)
        {
            Juice::JuiceMonkey::Instance()->SetMonkeyState(MONKEY_SEQUENTIAL);
        }
        else if (stricmp(buffer, "disable") == 0)
        {
            Juice::JuiceMonkey::Instance()->DeactivatePadMonkey();
        }
        else if (stricmp(buffer, "enable") == 0)
        {
            unsigned int randSeed = 0;
            if (!args.GetInt(reinterpret_cast<int &>(randSeed)))
                randSeed = SystemManager::Instance()->GetCurrentSystemTime();

            Juice::JuiceMonkey::Instance()->ActivatePadMonkey(randSeed);
            ret = randSeed;
        }
        else
        {
            ret = 0;
        }
    }

    return ret;
}

/**
  \brief Creates the Ctrl2 namespace (RemoteProcedureManager::Initialize has the instance).
*/
// 0x83704D60
Controller2::Controller2()
{
}

/**
  \brief Registers the IController RPCs of Ctrl2 (as AutoRegister does, with "void" as their
         argument lists; the analog axis RPCs are not registered).
*/
// 0x83704DA0
void Controller2::RegisterRPCs()
{
    Register(this, &Controller2::DpadDown, "DpadDown", "void");
    Register(this, &Controller2::DpadUp, "DpadUp", "void");
    Register(this, &Controller2::DpadLeft, "DpadLeft", "void");
    Register(this, &Controller2::DpadRight, "DpadRight", "void");
    Register(this, &Controller2::LeftAnalog, "LeftAnalog", "void");
    Register(this, &Controller2::RightAnalog, "RightAnalog", "void");
    Register(this, &Controller2::Button1, "Button1", "void");
    Register(this, &Controller2::Button2, "Button2", "void");
    Register(this, &Controller2::Button3, "Button3", "void");
    Register(this, &Controller2::Button4, "Button4", "void");
    Register(this, &Controller2::ButtonL1, "ButtonL1", "void");
    Register(this, &Controller2::ButtonL2, "ButtonL2", "void");
    Register(this, &Controller2::ButtonL3, "ButtonL3", "void");
    Register(this, &Controller2::ButtonR1, "ButtonR1", "void");
    Register(this, &Controller2::ButtonR2, "ButtonR2", "void");
    Register(this, &Controller2::ButtonR3, "ButtonR3", "void");
    Register(this, &Controller2::ButtonStart, "ButtonStart", "void");
    Register(this, &Controller2::ButtonSelect, "ButtonSelect", "void");
    Register(this, &Controller2::JuiceButtonPress, "JuiceButtonPress", "void");
}

/**
  \return  The namespace scripts call these RPCs in ("Ctrl2").
*/
// 0x83705020
const char *Controller2::GetNamespaceName() const
{
    return "Ctrl2";
}

/**
  \brief Ctrl2.DpadUp: holds d-pad up on one of the JuicePad game pads.
  \param args  Optional int value (default 255), int duration in ms (default 0) and int pad
               number (eJuicePadNum, default JUICEPAD1).
  \return      1.
*/
// 0x83705030
const int Controller2::DpadUp(VarArgs &args)
{
    int f = kDefaultCtrl2ButtonValue;
    args.GetInt(f);
    int duration = 0;
    args.GetInt(duration);
    int padNum = JUICEPAD1;
    args.GetInt(padNum);
    JuicePad::Instance()->GetGamePad(static_cast<eJuicePadNum>(padNum))->SetButton(JUICEPAD_DPADUP, static_cast<short>(f), duration);
    return 1;
}

/**
  \brief Ctrl2.DpadDown: holds d-pad down on a game pad (arguments as DpadUp).
*/
// 0x837050B8
const int Controller2::DpadDown(VarArgs &args)
{
    int f = kDefaultCtrl2ButtonValue;
    args.GetInt(f);
    int duration = 0;
    args.GetInt(duration);
    int padNum = JUICEPAD1;
    args.GetInt(padNum);
    JuicePad::Instance()->GetGamePad(static_cast<eJuicePadNum>(padNum))->SetButton(JUICEPAD_DPADDOWN, static_cast<short>(f), duration);
    return 1;
}

/**
  \brief Ctrl2.DpadLeft: holds d-pad left on a game pad (arguments as DpadUp).
*/
// 0x83705140
const int Controller2::DpadLeft(VarArgs &args)
{
    int f = kDefaultCtrl2ButtonValue;
    args.GetInt(f);
    int duration = 0;
    args.GetInt(duration);
    int padNum = JUICEPAD1;
    args.GetInt(padNum);
    JuicePad::Instance()->GetGamePad(static_cast<eJuicePadNum>(padNum))->SetButton(JUICEPAD_DPADLEFT, static_cast<short>(f), duration);
    return 1;
}

/**
  \brief Ctrl2.DpadRight: holds d-pad right on a game pad (arguments as DpadUp).
*/
// 0x837051C8
const int Controller2::DpadRight(VarArgs &args)
{
    int f = kDefaultCtrl2ButtonValue;
    args.GetInt(f);
    int duration = 0;
    args.GetInt(duration);
    int padNum = JUICEPAD1;
    args.GetInt(padNum);
    JuicePad::Instance()->GetGamePad(static_cast<eJuicePadNum>(padNum))->SetButton(JUICEPAD_DPADRIGHT, static_cast<short>(f), duration);
    return 1;
}

/**
  \brief Ctrl2.LeftAnalog: presses the left stick in (L3) on a game pad (arguments as DpadUp).
  \return  0.
*/
// 0x83705250
const int Controller2::LeftAnalog(VarArgs &args)
{
    int f = kDefaultCtrl2ButtonValue;
    args.GetInt(f);
    int duration = 0;
    args.GetInt(duration);
    int padNum = JUICEPAD1;
    args.GetInt(padNum);

    // Shipped as is: the only Ctrl2 RPC that checks the pad number lets LAST_PAD through, and it
    // returns 0 where the others return 1.
    if (padNum <= LAST_PAD)
    {
        JuicePad::Instance()->GetGamePad(static_cast<eJuicePadNum>(padNum))->SetButton(JUICEPAD_BUTTONL3, static_cast<short>(f), duration);
    }

    return 0;
}

/**
  \brief Ctrl2.RightAnalog: presses the right stick in (R3) on a game pad (arguments as DpadUp).
  \return  0 (shipped as is, the other buttons return 1).
*/
// 0x837052E8
const int Controller2::RightAnalog(VarArgs &args)
{
    int f = kDefaultCtrl2ButtonValue;
    args.GetInt(f);
    int duration = 0;
    args.GetInt(duration);
    int padNum = JUICEPAD1;
    args.GetInt(padNum);
    JuicePad::Instance()->GetGamePad(static_cast<eJuicePadNum>(padNum))->SetButton(JUICEPAD_BUTTONR3, static_cast<short>(f), duration);
    return 0;
}

/**
  \brief Ctrl2.Button1: holds button 1 on a game pad (arguments as DpadUp).
*/
// 0x83705370
const int Controller2::Button1(VarArgs &args)
{
    int f = kDefaultCtrl2ButtonValue;
    args.GetInt(f);
    int duration = 0;
    args.GetInt(duration);
    int padNum = JUICEPAD1;
    args.GetInt(padNum);
    JuicePad::Instance()->GetGamePad(static_cast<eJuicePadNum>(padNum))->SetButton(JUICEPAD_BUTTON1, static_cast<short>(f), duration);
    return 1;
}

/**
  \brief Ctrl2.Button2: holds button 2 on a game pad (arguments as DpadUp).
*/
// 0x837053F8
const int Controller2::Button2(VarArgs &args)
{
    int f = kDefaultCtrl2ButtonValue;
    args.GetInt(f);
    int duration = 0;
    args.GetInt(duration);
    int padNum = JUICEPAD1;
    args.GetInt(padNum);
    JuicePad::Instance()->GetGamePad(static_cast<eJuicePadNum>(padNum))->SetButton(JUICEPAD_BUTTON2, static_cast<short>(f), duration);
    return 1;
}

/**
  \brief Ctrl2.Button3: holds button 3 on a game pad (arguments as DpadUp).
*/
// 0x83705480
const int Controller2::Button3(VarArgs &args)
{
    int f = kDefaultCtrl2ButtonValue;
    args.GetInt(f);
    int duration = 0;
    args.GetInt(duration);
    int padNum = JUICEPAD1;
    args.GetInt(padNum);
    JuicePad::Instance()->GetGamePad(static_cast<eJuicePadNum>(padNum))->SetButton(JUICEPAD_BUTTON3, static_cast<short>(f), duration);
    return 1;
}

/**
  \brief Ctrl2.Button4: holds button 4 on a game pad (arguments as DpadUp).
*/
// 0x83705508
const int Controller2::Button4(VarArgs &args)
{
    int f = kDefaultCtrl2ButtonValue;
    args.GetInt(f);
    int duration = 0;
    args.GetInt(duration);
    int padNum = JUICEPAD1;
    args.GetInt(padNum);
    JuicePad::Instance()->GetGamePad(static_cast<eJuicePadNum>(padNum))->SetButton(JUICEPAD_BUTTON4, static_cast<short>(f), duration);
    return 1;
}

/**
  \brief Ctrl2.ButtonL1: holds L1 on a game pad (arguments as DpadUp).
*/
// 0x83705590
const int Controller2::ButtonL1(VarArgs &args)
{
    int f = kDefaultCtrl2ButtonValue;
    args.GetInt(f);
    int duration = 0;
    args.GetInt(duration);
    int padNum = JUICEPAD1;
    args.GetInt(padNum);
    JuicePad::Instance()->GetGamePad(static_cast<eJuicePadNum>(padNum))->SetButton(JUICEPAD_BUTTONL1, static_cast<short>(f), duration);
    return 1;
}

/**
  \brief Ctrl2.ButtonR1: holds R1 on a game pad (arguments as DpadUp).
*/
// 0x83705618
const int Controller2::ButtonR1(VarArgs &args)
{
    int f = kDefaultCtrl2ButtonValue;
    args.GetInt(f);
    int duration = 0;
    args.GetInt(duration);
    int padNum = JUICEPAD1;
    args.GetInt(padNum);
    JuicePad::Instance()->GetGamePad(static_cast<eJuicePadNum>(padNum))->SetButton(JUICEPAD_BUTTONR1, static_cast<short>(f), duration);
    return 1;
}

/**
  \brief Ctrl2.ButtonL2: holds L2 on a game pad (arguments as DpadUp).
*/
// 0x837056A0
const int Controller2::ButtonL2(VarArgs &args)
{
    int f = kDefaultCtrl2ButtonValue;
    args.GetInt(f);
    int duration = 0;
    args.GetInt(duration);
    int padNum = JUICEPAD1;
    args.GetInt(padNum);
    JuicePad::Instance()->GetGamePad(static_cast<eJuicePadNum>(padNum))->SetButton(JUICEPAD_BUTTONL2, static_cast<short>(f), duration);
    return 1;
}

/**
  \brief Ctrl2.ButtonR2: holds R2 on a game pad (arguments as DpadUp).
*/
// 0x83705728
const int Controller2::ButtonR2(VarArgs &args)
{
    int f = kDefaultCtrl2ButtonValue;
    args.GetInt(f);
    int duration = 0;
    args.GetInt(duration);
    int padNum = JUICEPAD1;
    args.GetInt(padNum);
    JuicePad::Instance()->GetGamePad(static_cast<eJuicePadNum>(padNum))->SetButton(JUICEPAD_BUTTONR2, static_cast<short>(f), duration);
    return 1;
}

/**
  \brief Ctrl2.ButtonL3: presses the left stick in on a game pad (arguments as DpadUp).
*/
// 0x837057B0
const int Controller2::ButtonL3(VarArgs &args)
{
    int f = kDefaultCtrl2ButtonValue;
    args.GetInt(f);
    int duration = 0;
    args.GetInt(duration);
    int padNum = JUICEPAD1;
    args.GetInt(padNum);
    JuicePad::Instance()->GetGamePad(static_cast<eJuicePadNum>(padNum))->SetButton(JUICEPAD_BUTTONL3, static_cast<short>(f), duration);
    return 1;
}

/**
  \brief Ctrl2.ButtonR3: presses the right stick in on a game pad (arguments as DpadUp).
*/
// 0x83705838
const int Controller2::ButtonR3(VarArgs &args)
{
    int f = kDefaultCtrl2ButtonValue;
    args.GetInt(f);
    int duration = 0;
    args.GetInt(duration);
    int padNum = JUICEPAD1;
    args.GetInt(padNum);
    JuicePad::Instance()->GetGamePad(static_cast<eJuicePadNum>(padNum))->SetButton(JUICEPAD_BUTTONR3, static_cast<short>(f), duration);
    return 1;
}

/**
  \brief Ctrl2.ButtonStart: holds Start on a game pad (arguments as DpadUp).
*/
// 0x837058C0
const int Controller2::ButtonStart(VarArgs &args)
{
    int f = kDefaultCtrl2ButtonValue;
    args.GetInt(f);
    int duration = 0;
    args.GetInt(duration);
    int padNum = JUICEPAD1;
    args.GetInt(padNum);
    JuicePad::Instance()->GetGamePad(static_cast<eJuicePadNum>(padNum))->SetButton(JUICEPAD_BUTTONSTART, static_cast<short>(f), duration);
    return 1;
}

/**
  \brief Ctrl2.ButtonSelect: holds Select (Back) on a game pad (arguments as DpadUp).
*/
// 0x83705948
const int Controller2::ButtonSelect(VarArgs &args)
{
    int f = kDefaultCtrl2ButtonValue;
    args.GetInt(f);
    int duration = 0;
    args.GetInt(duration);
    int padNum = JUICEPAD1;
    args.GetInt(padNum);
    JuicePad::Instance()->GetGamePad(static_cast<eJuicePadNum>(padNum))->SetButton(JUICEPAD_BUTTONSELECT, static_cast<short>(f), duration);
    return 1;
}

/**
  \brief Ctrl2.JuiceButtonPress: holds several buttons at once.
  \param args  Optional int button mask (bit button - 1 per eJuiceButtonNames, default 0), int
               duration in ms (default 0) and int pad number (default 0).
  \return      1.
*/
// 0x837059D0
const int Controller2::JuiceButtonPress(VarArgs &args)
{
    int i = 0;
    args.GetInt(i);
    int duration = 0;
    args.GetInt(duration);
    int padNum = 0;
    args.GetInt(padNum);

    // Shipped as is: the pad number is read but not used; the mask goes to the master pad as in
    // Ctrl.JuiceButtonPress.
    JuicePad::Instance()->SetScriptButtonMask(i, duration);
    return 1;
}

/**
  \brief Ctrl2.LeftAnalogUpDown: moves the left stick along its vertical axis on a game pad.
  \param args  Int value, optional int duration in ms (default 0) and int pad number (default
               JUICEPAD1).
  \return      1.
*/
// 0x83705A60
const int Controller2::LeftAnalogUpDown(VarArgs &args)
{
    // Shipped as is: value has no default, so a call without arguments uses an uninitialized value.
    int value;
    args.GetInt(value);
    int duration = 0;
    args.GetInt(duration);
    int padNum = JUICEPAD1;
    args.GetInt(padNum);
    JuicePad::Instance()->GetGamePad(static_cast<eJuicePadNum>(padNum))->SetButton(JUICEPAD_LEFTANALOG_UPDOWN, static_cast<short>(value), duration);
    return 1;
}

/**
  \brief Ctrl2.LeftAnalogLeftRight: moves the left stick along its horizontal axis on a game pad
         (arguments as LeftAnalogUpDown, value likewise without a default).
*/
// 0x83705AE0
const int Controller2::LeftAnalogLeftRight(VarArgs &args)
{
    int value;
    args.GetInt(value);
    int duration = 0;
    args.GetInt(duration);
    int padNum = JUICEPAD1;
    args.GetInt(padNum);
    JuicePad::Instance()->GetGamePad(static_cast<eJuicePadNum>(padNum))->SetButton(JUICEPAD_LEFTANALOG_LEFTRIGHT, static_cast<short>(value), duration);
    return 1;
}

/**
  \brief Ctrl2.RightAnalogUpDown: moves the right stick along its vertical axis on a game pad
         (arguments as LeftAnalogUpDown, value likewise without a default).
*/
// 0x83705B60
const int Controller2::RightAnalogUpDown(VarArgs &args)
{
    int value;
    args.GetInt(value);
    int duration = 0;
    args.GetInt(duration);
    int padNum = JUICEPAD1;
    args.GetInt(padNum);
    JuicePad::Instance()->GetGamePad(static_cast<eJuicePadNum>(padNum))->SetButton(JUICEPAD_RIGHTANALOG_UPDOWN, static_cast<short>(value), duration);
    return 1;
}

/**
  \brief Ctrl2.RightAnalogLeftRight: moves the right stick along its horizontal axis on a game pad
         (arguments as LeftAnalogUpDown, value likewise without a default).
*/
// 0x83705BE0
const int Controller2::RightAnalogLeftRight(VarArgs &args)
{
    int value;
    args.GetInt(value);
    int duration = 0;
    args.GetInt(duration);
    int padNum = JUICEPAD1;
    args.GetInt(padNum);
    JuicePad::Instance()->GetGamePad(static_cast<eJuicePadNum>(padNum))->SetButton(JUICEPAD_RIGHTANALOG_LEFTRIGHT, static_cast<short>(value), duration);
    return 1;
}

/**
  \brief Creates the Juice namespace (RemoteProcedureManager::Initialize has the instance).
*/
// 0x83705C60
Commands::Commands()
{
}

/**
  \return  The namespace scripts call these RPCs in ("Juice").
*/
// 0x83705CA0
const char *Commands::GetNamespaceName() const
{
    return "Juice";
}

/**
  \brief Registers the Juice RPCs (after AutoRegister).
*/
// 0x83705CB0
void Commands::RegisterRPCs()
{
    AutoRegister();
    Register(this, &Commands::GetScreenName, "GetScreenName", "void; ScreenName (returns current screen name)");
    Register(this, &Commands::GetXboxDebugIP, "GetXboxDebugIP", "void; DebugIP (returns the XBOX debug IP)");
    Register(this, &Commands::SetScriptButtonDelta, "SetScriptButtonDelta", "int buttonDelta; boolStatus (delta value in ms)");
    Register(this, &Commands::StopScriptButtonDelta, "StopScriptButtonDelta", "void; boolStatus (stops button-hold delta)");
    Register(this, &Commands::EnableAutomationCrashReboot, "EnableAutomationCrashReboot", "void; boolStatus (Enable console reboot when crashed during automation)");
    Register(this, &Commands::DisableAutomationCrashReboot, "DisableAutomationCrashReboot", "void; boolStatus (Disable console reboot when crashed during automation)");
    Register(this, &Commands::EnableAutomationDisconnectReboot, "EnableAutomationDisconnectReboot", "void; boolStatus (Enable console reboot when disconnected during automation)");
    Register(this, &Commands::DisableAutomationDisconnectReboot, "DisableAutomationDisconnectReboot", "void; boolStatus (Disable console reboot when disconnected during automation)");
    Register(this, &Commands::SetLevel, "SetLevel", "int group, int channel, int level; boolStatus");
    Register(this, &Commands::SetHeartBeatRate, "SetHeartBeatRate", "int heartBeatRate; boolStatus (rate in ms)");
    Register(this, &Commands::GetHeartBeatRate, "GetHeartBeatRate", "void; HearBeatRate (rate in ms)");
}

/**
  \brief Juice.SetLevel: sets the level of a channel of a group (JuiceHook::SetChannel).
  \param args  Int group, int channel and int level.
  \return      SetChannel's result, or 0 when an argument is missing.
*/
// 0x83705E48
const int Commands::SetLevel(VarArgs &args)
{
    int group;
    int channel;
    int level;

    if (args.GetInt(group) && args.GetInt(channel) && args.GetInt(level))
        return JuiceHook::Instance()->SetChannel(group, channel, level);

    return 0;
}

/**
  \brief Juice.GetScreenName.
  \return  The game's current screen name (IExtension::GetScreenName).
*/
// 0x83705ED8
const char *Commands::GetScreenName(VarArgs &)
{
    return IExtension::ActiveExtension()->GetScreenName();
}

/**
  \brief Juice.GetXboxDebugIP.
  \return  The console's debug IP address.
*/
// 0x83705F20
const char *Commands::GetXboxDebugIP(VarArgs &)
{
    return Util::GetXboxDebugIP();
}

/**
  \brief Juice.SetScriptButtonDelta: sets the JuicePad script button delta.
  \param args  Int delta in ms.
  \return      1, or 0 when the argument is missing.
*/
// 0x83705F48
const int Commands::SetScriptButtonDelta(VarArgs &args)
{
    int delta;

    if (args.GetInt(delta))
    {
        JuicePad::Instance()->SetScriptButtonDelta(delta);
        return 1;
    }

    return 0;
}

/**
  \brief Juice.StopScriptButtonDelta: stops the JuicePad script button delta.
  \return  1.
*/
// 0x83705FA8
const int Commands::StopScriptButtonDelta(VarArgs &)
{
    JuicePad::Instance()->StopScriptButtonDelta();
    return 1;
}

/**
  \brief Juice.EnableAutomationCrashReboot: the console reboots when it crashes during automation.
  \return  1.
*/
// 0x83705FD8
const int Commands::EnableAutomationCrashReboot(VarArgs &)
{
    SystemManager::Instance()->SetAutomationCrashOption(1);
    return 1;
}

/**
  \brief Juice.DisableAutomationCrashReboot: the console does not reboot when it crashes during
         automation.
  \return  1.
*/
// 0x83706028
const int Commands::DisableAutomationCrashReboot(VarArgs &)
{
    SystemManager::Instance()->SetAutomationCrashOption(0);
    return 1;
}

/**
  \brief Juice.EnableAutomationDisconnectReboot: the console reboots when the server disconnects
         during automation.
  \return  1.
*/
// 0x83706078
const int Commands::EnableAutomationDisconnectReboot(VarArgs &)
{
    SystemManager::Instance()->SetAutomationDisconnectOption(1);
    return 1;
}

/**
  \brief Juice.DisableAutomationDisconnectReboot: the console does not reboot when the server
         disconnects during automation.
  \return  1.
*/
// 0x837060C8
const int Commands::DisableAutomationDisconnectReboot(VarArgs &)
{
    SystemManager::Instance()->SetAutomationDisconnectOption(0);
    return 1;
}

/**
  \brief Juice.SetHeartBeatRate: sets the rate of the heart beat messages to the server.
  \param args  Int rate in ms, at least SystemManager::MIN_HEART_BEAT_RATE.
  \return      1, or 0 when the argument is missing or below the minimum.
*/
// 0x83706118
const int Commands::SetHeartBeatRate(VarArgs &args)
{
    int heartBeatRate = 0;

    // Compared signed: a negative rate is refused too.
    if (args.GetInt(heartBeatRate) && heartBeatRate >= static_cast<int>(SystemManager::MIN_HEART_BEAT_RATE))
    {
        SystemManager::Instance()->SetHeartBeatRate(heartBeatRate);
        return 1;
    }

    return 0;
}

/**
  \brief Juice.GetHeartBeatRate.
  \return  The heart beat rate in ms.
*/
// 0x83706180
const int Commands::GetHeartBeatRate(VarArgs &)
{
    return SystemManager::Instance()->GetHeartBeatRate();
}

} // namespace Scripting
} // namespace Juice
