// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice scripting: the game's remote procedure calls (RPCs), which Juice scripts on the server
/// call by name.

#ifndef SCRIPTING_JUICESCRIPTING_H
#define SCRIPTING_JUICESCRIPTING_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Juice {
namespace Scripting {

/**
  \brief The arguments of one RPC call, read in order from the message that carries the call.

  Each argument is its type (ICommands' JTL_INT, JTL_FLOAT or JTL_STRING) followed by its value.
  A Get function returns 0 and reads nothing when no argument is left or the next one has
  another type. Only ICommands::InvokeCommand creates these.
*/
class VarArgs
{
    friend class ICommands;

    int mNextType;
    int mNumberOfArgs;

public:
    const int GetNumberOfRemainingArgs() const;

    const int GetInt(int &val);

    const int GetFloat(float &val);

    const int GetString(char *buffer, unsigned int maxSize);

private:
    VarArgs();

    const int ConsumeString();

    virtual ~VarArgs();
};

/**
  \brief Base of a namespace of RPCs (GetNamespaceName) that Juice scripts can call.

  A derived class registers each of its RPC member functions with the server in AutoRegister,
  through Register: the server gets the namespace, the object, the return type, the function's
  name, the member function pointer itself and the argument list (RPC_REGISTER). To call one,
  the server sends back the name, return type, object and pointer, followed by the arguments
  (RPC_EXECUTE); InvokeCommand calls the member function with the call's VarArgs and answers
  with its result (RPC_RESULT).
*/
class ICommands
{
    typedef const int (ICommands::*IntRPC)(VarArgs &);
    typedef const float (ICommands::*FloatRPC)(VarArgs &);
    typedef const char *(ICommands::*StringRPC)(VarArgs &);
    static const int JTL_INT = 0;       ///< An RPC returning int (IntRPC).
    static const int JTL_FLOAT = 1;     ///< An RPC returning float (FloatRPC).
    static const int JTL_STRING = 2;    ///< An RPC returning a string (StringRPC).

public:
    static void InvokeCommand();

    static void SendAsyncEvent(const char *eventName, const char *parameters);

    static void RegisterAsyncEvent(const char *eventName, const char *scriptName);

    static void UnregisterAsyncEvent(const char *eventName);

protected:
    ICommands();

    virtual ~ICommands();

    virtual void AutoRegister() const;

    virtual const char *GetNamespaceName() const = 0;

    template <class T>
    static void Register(const ICommands *obj, const int (T::*const method)(VarArgs &), const char *methodName, const char *argList);

    template <class T>
    static void Register(const ICommands *obj, const float (T::*const method)(VarArgs &), const char *methodName, const char *argList);

    template <class T>
    static void Register(const ICommands *obj, const char *(T::*const method)(VarArgs &), const char *methodName, const char *argList);

private:
    static void SendMethod(const int type, const ICommands *obj, const char *methodName, const int methodSize, const void *rawMethod, const char *argList);
};

/**
  \brief Registers obj's RPC method, which returns int, with the server.
  \param obj         The object the RPC is called on (a T).
  \param method      The RPC.
  \param methodName  The name scripts call it by.
  \param argList     Its argument list, as the server shows it.
*/
// 0x82A99AD0: <Juice::Scripting::CommonScripting>
// 0x82A99B20: <Juice::Scripting::JuiceUtilScripting>
// 0x82A99D50: <Juice::Scripting::Debug>
// 0x82A99DF0: <Juice::Scripting::JuiceGameScripting>
// 0x82CC99C8: <Sk8::Net::JuicePlasmaRPCHandler>
// 0x8371C518: <Juice::Scripting::Controller>
// 0x8371C568: <Juice::Scripting::Controller2>
// 0x8371C608: <Juice::Scripting::Commands>
// 0x8371C658: <Juice::Scripting::IController>
// 0x8371C6A8: <Juice::Scripting::IMouseAndKeyboard>
template <class T>
inline void ICommands::Register(const ICommands *obj, const int (T::*const method)(VarArgs &), const char *methodName, const char *argList)
{
    // The server keeps the member function pointer's bytes and hands them back to InvokeCommand,
    // which calls it as a member of ICommands.
    IntRPC rpc = static_cast<IntRPC>(method);
    SendMethod(JTL_INT, obj, methodName, sizeof(rpc), &rpc, argList);
}

/**
  \brief Registers obj's RPC method, which returns float, with the server (see the int form).
*/
// 0x82A99A80: <Juice::Scripting::CommonScripting>
// 0x82A99D00: <Juice::Scripting::Debug>
template <class T>
inline void ICommands::Register(const ICommands *obj, const float (T::*const method)(VarArgs &), const char *methodName, const char *argList)
{
    FloatRPC rpc = static_cast<FloatRPC>(method);
    SendMethod(JTL_FLOAT, obj, methodName, sizeof(rpc), &rpc, argList);
}

/**
  \brief Registers obj's RPC method, which returns a string, with the server (see the int form).
*/
// 0x82A99A30: <Juice::Scripting::CommonScripting>
// 0x82A99CB0: <Juice::Scripting::Debug>
// 0x82A99DA0: <Juice::Scripting::JuiceGameScripting>
// 0x8371C5B8: <Juice::Scripting::Commands>
template <class T>
inline void ICommands::Register(const ICommands *obj, const char *(T::*const method)(VarArgs &), const char *methodName, const char *argList)
{
    StringRPC rpc = static_cast<StringRPC>(method);
    SendMethod(JTL_STRING, obj, methodName, sizeof(rpc), &rpc, argList);
}

/// The game pad RPCs (registered as DpadDown ... JuiceButtonPress, in declaration order).
class IController : public ICommands
{
protected:
    IController();

    virtual ~IController();

    virtual void AutoRegister() const;

    virtual const int DpadDown(VarArgs &) = 0;

    virtual const int DpadUp(VarArgs &) = 0;

    virtual const int DpadLeft(VarArgs &) = 0;

    virtual const int DpadRight(VarArgs &) = 0;

    virtual const int LeftAnalog(VarArgs &) = 0;

    virtual const int RightAnalog(VarArgs &) = 0;

    virtual const int Button1(VarArgs &) = 0;

    virtual const int Button2(VarArgs &) = 0;

    virtual const int Button3(VarArgs &) = 0;

    virtual const int Button4(VarArgs &) = 0;

    virtual const int ButtonL1(VarArgs &) = 0;

    virtual const int ButtonL2(VarArgs &) = 0;

    virtual const int ButtonL3(VarArgs &) = 0;

    virtual const int ButtonR1(VarArgs &) = 0;

    virtual const int ButtonR2(VarArgs &) = 0;

    virtual const int ButtonR3(VarArgs &) = 0;

    virtual const int ButtonStart(VarArgs &) = 0;

    virtual const int ButtonSelect(VarArgs &) = 0;

    virtual const int JuiceButtonPress(VarArgs &) = 0;
};

/// The mouse and keyboard RPCs (registered as MouseLeftClick ... KeyboardPress).
class IMouseAndKeyboard : public ICommands
{
protected:
    IMouseAndKeyboard();

    virtual ~IMouseAndKeyboard();

    virtual void AutoRegister() const;

    virtual const int MouseLeftClick(VarArgs &) = 0;

    virtual const int MouseRightClick(VarArgs &) = 0;

    virtual const int MouseMiddleClick(VarArgs &) = 0;

    virtual const int MouseScrollUp(VarArgs &) = 0;

    virtual const int MouseScrollDown(VarArgs &) = 0;

    virtual const int MouseMove(VarArgs &) = 0;

    virtual const int KeyboardPress(VarArgs &) = 0;
};

} // namespace Scripting
} // namespace Juice

#endif // SCRIPTING_JUICESCRIPTING_H
