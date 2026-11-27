// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice scripting: the RPC arguments (VarArgs), the registration and invocation of RPCs and async
/// events (ICommands), and the game pad and mouse/keyboard RPC interfaces' default registrations.

#include "scripting/juicescripting.h"

#include "juicecore/juicecom.h"
#include "juicecore/juicecore.h"
#include "juicecore/juicedebugsystem.h"
#include "juicecore/juicemgraccess.h"

#include <string.h>

namespace Juice {
namespace Scripting {

/// The argument types of an RPC call as the server sends them (the values of ICommands' JTL_INT,
/// JTL_FLOAT and JTL_STRING, which are private to ICommands).
enum
{
    kArgInt = 0,
    kArgFloat = 1,
    kArgString = 2
};

/// The argument list IController::AutoRegister gives the server for every game pad RPC.
#define CONTROLLER_ARG_LIST "...; boolStatus (Takes 'float value, int duration' as optional params. Value between +/-255.0 and duration in ms)"

/**
  \brief Starts reading the arguments of the RPC call being received: their count and the type of
         the first one.
*/
// 0x83706548
VarArgs::VarArgs()
{
    cJuiceCom *juicy = JuiceHook::Instance()->GetJuiceCom();

    mNumberOfArgs = juicy->GetInt();
    mNextType = juicy->GetInt();
}

/**
  \return  How many arguments are left to read.
*/
// 0x837065C0
const int VarArgs::GetNumberOfRemainingArgs() const
{
    return mNumberOfArgs;
}

/**
  \brief Reads the next argument as an int.
  \param val  Receives the argument; left as it is when nothing is read.
  \return     1, or 0 when no argument is left or the next one is not an int.
*/
// 0x837065D0
const int VarArgs::GetInt(int &val)
{
    if (mNumberOfArgs == 0 || mNextType != kArgInt)
        return 0;

    cJuiceCom *juicy = JuiceHook::Instance()->GetJuiceCom();

    val = juicy->GetInt();
    mNextType = juicy->GetInt();
    --mNumberOfArgs;
    return 1;
}

/**
  \brief Reads the next argument as a float (an int argument is converted).
  \param val  Receives the argument; left as it is when nothing is read.
  \return     1, or 0 when no argument is left or the next one is a string.
*/
// 0x83706678
const int VarArgs::GetFloat(float &val)
{
    if (mNumberOfArgs == 0 || (mNextType != kArgFloat && mNextType != kArgInt))
        return 0;

    cJuiceCom *juicy = JuiceHook::Instance()->GetJuiceCom();

    if (mNextType == kArgInt)
        val = static_cast<float>(juicy->GetInt());
    else
        val = juicy->GetFloat();

    mNextType = juicy->GetInt();
    --mNumberOfArgs;
    return 1;
}

/**
  \brief Reads the next argument as a string.
  \param buffer   Receives the string.
  \param maxSize  The size of buffer; a longer string is skipped (with a message) instead.
  \return         1, or 0 when no argument is left, the next one is not a string or it was skipped.
*/
// 0x83706770
const int VarArgs::GetString(char *buffer, unsigned int maxSize)
{
    if (mNumberOfArgs == 0 || mNextType != kArgString)
        return 0;

    cJuiceCom *juicy = JuiceHook::Instance()->GetJuiceCom();
    const char *string = juicy->GetString();
    unsigned int length = strlen(string);

    if (length >= maxSize)
    {
        DebugSystem::WinPrint("JUICE: Error Reading from varArg object actual string length is %d, maxSize is %d. \n Reading this value skipped.\n", length, maxSize);
        mNextType = juicy->GetInt();
        --mNumberOfArgs;
        return 0;
    }

    strcpy(buffer, string);
    mNextType = juicy->GetInt();
    --mNumberOfArgs;
    return 1;
}

/**
  \brief Skips the next argument if it is a string.
  \return  1, or 0 when no argument is left or the next one is not a string.
*/
// 0x83706888
const int VarArgs::ConsumeString()
{
    if (mNumberOfArgs == 0 || mNextType != kArgString)
        return 0;

    cJuiceCom *juicy = JuiceHook::Instance()->GetJuiceCom();

    juicy->GetString();
    mNextType = juicy->GetInt();
    --mNumberOfArgs;
    return 1;
}

/**
  \brief Reads off the arguments the RPC did not take, so the next message starts where it should.
*/
// 0x83706928
VarArgs::~VarArgs()
{
    if (mNumberOfArgs != 0)
    {
        int i;
        float f;

        while (GetInt(i) || GetFloat(f) || ConsumeString())
        {
        }
    }
}

// 0x837069A8
ICommands::ICommands()
{
}

// 0x837069C8
ICommands::~ICommands()
{
}

/**
  \brief Registers the RPCs every object of the class has; none here.
*/
// 0x837069E0
void ICommands::AutoRegister() const
{
}

/**
  \brief Runs the RPC call the server sent (RPC_EXECUTE) and answers with its result (RPC_RESULT).

  The message carries the call's handle (sent back with the result), the RPC's return type, the
  object and the bytes of the member function pointer that SendMethod registered, then the
  arguments, which a VarArgs reads while the RPC runs.
*/
// 0x837069E8
void ICommands::InvokeCommand()
{
    cJuiceCom *const juicy = JuiceHook::Instance()->GetJuiceCom();
    char handle[256];

    strcpy(handle, juicy->GetString());

    const int type = juicy->GetInt();
    const int rawobj = juicy->GetInt();
    ICommands *const obj = reinterpret_cast<ICommands *>(rawobj);

    switch (type)
    {
        case JTL_INT:
        {
            const int bytes = sizeof(IntRPC);
            IntRPC method;
            memcpy(&method, juicy->GetNBytes(bytes), bytes);

            VarArgs args;
            const int i = (obj->*method)(args);

            juicy->NewMsg(RPC_RESULT);
            juicy->PutString(handle);
            juicy->PutInt(JTL_INT);
            juicy->PutInt(i);
            break;
        }

        case JTL_FLOAT:
        {
            const int bytes = sizeof(FloatRPC);
            FloatRPC method;
            memcpy(&method, juicy->GetNBytes(bytes), bytes);

            VarArgs args;
            const float f = (obj->*method)(args);

            juicy->NewMsg(RPC_RESULT);
            juicy->PutString(handle);
            juicy->PutInt(JTL_FLOAT);
            juicy->PutFloat(f);
            break;
        }

        case JTL_STRING:
        {
            const int bytes = sizeof(StringRPC);
            StringRPC method;
            memcpy(&method, juicy->GetNBytes(bytes), bytes);

            VarArgs args;
            const char *s = (obj->*method)(args);

            juicy->NewMsg(RPC_RESULT);
            juicy->PutString(handle);
            juicy->PutInt(JTL_STRING);
            juicy->PutString(s);
            break;
        }

        default:
            DebugSystem::Break();
            break;
    }

    juicy->EndMsg();
    juicy->Send();
}

/**
  \brief Sends an async event to the server (JTL_ASYNC_EVENT), which runs the script registered
         for it; nothing happens unless the RPC manager exists and Juice is connected.
  \param eventName   The event.
  \param parameters  Its parameters.
*/
// 0x83706C38
void ICommands::SendAsyncEvent(const char *eventName, const char *parameters)
{
    cJuiceCom *juicy = JuiceHook::Instance()->GetJuiceCom();

    if (juicy != NULL && JuiceMgrAccess::pJuiceRPCMgr != NULL && juicy->IsConnected())
    {
        juicy->NewMsg(JTL_ASYNC_EVENT);
        juicy->PutString(eventName);
        juicy->PutString(parameters);
        juicy->EndMsg();
        juicy->Send();
    }
}

/**
  \brief Registers the script the server runs for an async event (JTL_REGISTER_ASYNC_EVENT);
         nothing happens unless the RPC manager exists and Juice is connected.
  \param eventName   The event.
  \param scriptName  The script.
*/
// 0x83706CE0
void ICommands::RegisterAsyncEvent(const char *eventName, const char *scriptName)
{
    cJuiceCom *juicy = JuiceHook::Instance()->GetJuiceCom();

    if (juicy != NULL && JuiceMgrAccess::pJuiceRPCMgr != NULL && juicy->IsConnected())
    {
        juicy->NewMsg(JTL_REGISTER_ASYNC_EVENT);
        juicy->PutString(eventName);
        juicy->PutString(scriptName);
        juicy->EndMsg();
        juicy->Send();
    }
}

/**
  \brief Unregisters an async event's script (JTL_UNREGISTER_ASYNC_EVENT); nothing happens unless
         the RPC manager exists and Juice is connected.
  \param eventName  The event.
*/
// 0x83706D88
void ICommands::UnregisterAsyncEvent(const char *eventName)
{
    cJuiceCom *juicy = JuiceHook::Instance()->GetJuiceCom();

    if (juicy != NULL && JuiceMgrAccess::pJuiceRPCMgr != NULL && juicy->IsConnected())
    {
        juicy->NewMsg(JTL_UNREGISTER_ASYNC_EVENT);
        juicy->PutString(eventName);
        juicy->EndMsg();
        juicy->Send();
    }
}

/**
  \brief Registers an RPC with the server (RPC_REGISTER): the object's namespace, the object, the
         return type, the name, the member function pointer's bytes and the argument list. The
         message is not sent here; nothing happens unless the RPC manager exists and Juice is
         connected.
  \param type        The RPC's return type (JTL_INT, JTL_FLOAT or JTL_STRING).
  \param obj         The object the RPC is called on.
  \param methodName  The name scripts call it by.
  \param methodSize  The size of the member function pointer.
  \param rawMethod   The member function pointer.
  \param argList     The argument list, as the server shows it.
*/
// 0x83706E20
void ICommands::SendMethod(const int type, const ICommands *obj, const char *methodName, const int methodSize, const void *rawMethod, const char *argList)
{
    cJuiceCom *juicy = JuiceHook::Instance()->GetJuiceCom();

    if (juicy != NULL && JuiceMgrAccess::pJuiceRPCMgr != NULL && juicy->IsConnected())
    {
        juicy->NewMsg(RPC_REGISTER);
        juicy->PutString(obj->GetNamespaceName());
        juicy->PutInt(reinterpret_cast<int>(obj));
        juicy->PutInt(type);
        juicy->PutString(methodName);
        juicy->PutBytes(methodSize, static_cast<const char *>(rawMethod));
        juicy->PutString(argList);
        juicy->EndMsg();
    }
}

// 0x83706F18
IController::IController()
{
}

// 0x83706F58
IController::~IController()
{
}

/**
  \brief Registers the game pad RPCs, then the Xbox 360 names some of them also go by
         (XenonButtonA ... XenonButtonBack, ButtonGoBack).
*/
// 0x83706F90
void IController::AutoRegister() const
{
    Register(this, &IController::DpadDown, "DpadDown", CONTROLLER_ARG_LIST);
    Register(this, &IController::DpadUp, "DpadUp", CONTROLLER_ARG_LIST);
    Register(this, &IController::DpadLeft, "DpadLeft", CONTROLLER_ARG_LIST);
    Register(this, &IController::DpadRight, "DpadRight", CONTROLLER_ARG_LIST);
    Register(this, &IController::LeftAnalog, "LeftAnalog", CONTROLLER_ARG_LIST);
    Register(this, &IController::RightAnalog, "RightAnalog", CONTROLLER_ARG_LIST);
    Register(this, &IController::Button1, "Button1", CONTROLLER_ARG_LIST);
    Register(this, &IController::Button2, "Button2", CONTROLLER_ARG_LIST);
    Register(this, &IController::Button3, "Button3", CONTROLLER_ARG_LIST);
    Register(this, &IController::Button4, "Button4", CONTROLLER_ARG_LIST);
    Register(this, &IController::ButtonL1, "ButtonL1", CONTROLLER_ARG_LIST);
    Register(this, &IController::ButtonL2, "ButtonL2", CONTROLLER_ARG_LIST);
    Register(this, &IController::ButtonL3, "ButtonL3", CONTROLLER_ARG_LIST);
    Register(this, &IController::ButtonR1, "ButtonR1", CONTROLLER_ARG_LIST);
    Register(this, &IController::ButtonR2, "ButtonR2", CONTROLLER_ARG_LIST);
    Register(this, &IController::ButtonR3, "ButtonR3", CONTROLLER_ARG_LIST);
    Register(this, &IController::ButtonStart, "ButtonStart", CONTROLLER_ARG_LIST);
    Register(this, &IController::ButtonSelect, "ButtonSelect", CONTROLLER_ARG_LIST);
    Register(this, &IController::JuiceButtonPress, "JuiceButtonPress", CONTROLLER_ARG_LIST);

    // Xbox 360 names.
    Register(this, &IController::Button1, "XenonButtonA", CONTROLLER_ARG_LIST);
    Register(this, &IController::Button2, "XenonButtonB", CONTROLLER_ARG_LIST);
    Register(this, &IController::Button3, "XenonButtonY", CONTROLLER_ARG_LIST);
    Register(this, &IController::Button4, "XenonButtonX", CONTROLLER_ARG_LIST);
    Register(this, &IController::ButtonL1, "XenonButtonL1", CONTROLLER_ARG_LIST);
    Register(this, &IController::ButtonL2, "XenonButtonWhite", CONTROLLER_ARG_LIST);
    Register(this, &IController::ButtonL3, "XenonLeftAnalogDown", CONTROLLER_ARG_LIST);
    Register(this, &IController::ButtonR1, "XenonButtonR1", CONTROLLER_ARG_LIST);
    Register(this, &IController::ButtonR2, "XenonButtonBlack", CONTROLLER_ARG_LIST);
    Register(this, &IController::ButtonR3, "XenonRightAnalogDown", CONTROLLER_ARG_LIST);
    Register(this, &IController::ButtonStart, "XenonButtonStart", CONTROLLER_ARG_LIST);
    Register(this, &IController::ButtonSelect, "XenonButtonBack", CONTROLLER_ARG_LIST);
    Register(this, &IController::Button2, "ButtonGoBack", CONTROLLER_ARG_LIST);
}

// 0x837073B0
IMouseAndKeyboard::IMouseAndKeyboard()
{
}

// 0x837073F0
IMouseAndKeyboard::~IMouseAndKeyboard()
{
}

/**
  \brief Registers the mouse and keyboard RPCs (with "void" as their argument lists).
*/
// 0x83707428
void IMouseAndKeyboard::AutoRegister() const
{
    Register(this, &IMouseAndKeyboard::MouseLeftClick, "MouseLeftClick", "void");
    Register(this, &IMouseAndKeyboard::MouseRightClick, "MouseRightClick", "void");
    Register(this, &IMouseAndKeyboard::MouseMiddleClick, "MouseMiddleClick", "void");
    Register(this, &IMouseAndKeyboard::MouseScrollUp, "MouseScrollUp", "void");
    Register(this, &IMouseAndKeyboard::MouseScrollDown, "MouseScrollDown", "void");
    Register(this, &IMouseAndKeyboard::MouseMove, "MouseMove", "void");
    Register(this, &IMouseAndKeyboard::KeyboardPress, "KeyboardPress", "void");
}

} // namespace Scripting
} // namespace Juice
