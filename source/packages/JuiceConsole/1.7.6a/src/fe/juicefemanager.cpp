// (c) Electronic Arts. All Rights Reserved.

/// \file
/// FEManager: the Juice manager for front-end navigation (FeNav) automation. Reports the game's
/// front-end contexts and attribute values to the server and presses the buttons it sends.

#include "fe/juicefemanager.h"
#include "juicecore/juicecom.h"
#include "juicecore/juiceextension.h"
#include "juicecore/juicepad.h"
#include "juicecore/juicemgraccess.h"

namespace Juice {

FEManager *(*FEManager::Instance)() = FEManager::InstanceFunction;

/// How long a button press from the server is held (JuicePad script button duration).
enum { kButtonPressDuration = 250 };

/**
  \brief Starts disabled and not initialized (the server enables it with FE_ENABLE).
*/
// 0x83703968
FEManager::FEManager()
{
    mEnabled = false;
    mInitialized = false;
}

/**
  \brief Returns the FE manager, constructing it on first use, and registers it in
         JuiceMgrAccess.
*/
// 0x837039C0
FEManager *FEManager::InstanceFunction()
{
    static FEManager feManagerInstance;

    JuiceMgrAccess::pJuiceFeMgr = &feManagerInstance;
    return &feManagerInstance;
}

/**
  \brief Takes the communicator and asks the server for the FE settings (FE_MANAGER_INIT).
  \param communicator  The Juice communicator.
*/
// 0x83703A48
void FEManager::Initialize(cJuiceCom *communicator)
{
    Processor::Initialize(communicator);
    mCom->NewMsg(FE_MANAGER_INIT);
    mCom->EndMsg();
    mCom->Send();
}

/**
  \brief Handles a message from the server.

  FE_ENABLE and FE_RE_INITIALIZE_FROM_SERVER (re)start the extension's FE navigation and answer
  FE_INIT_COMPLETE; FE_BUTTON_PRESS_FROM_SERVER carries a mask of eJuiceButtonNames (bit
  button - 1) followed by one float value per set bit, pressed through JuicePad's script buttons;
  FE_TRANSITION_DELIMITER_FROM_SERVER is echoed back.

  \param message  A Command of the FE block.
*/
// 0x83703AA0
void FEManager::ProcessMessage(const int message)
{
    switch (message)
    {
        case FE_ENABLE:
            mEnabled = true;
            mInitialized = true;
            IExtension::ActiveExtension()->FeNavInit();
            mCom->NewMsg(FE_INIT_COMPLETE);
            mCom->EndMsg();
            mCom->Send();
            break;

        case FE_DISABLE:
            mEnabled = false;
            mInitialized = true;
            break;

        case FE_TRANSITION_DELIMITER_FROM_SERVER:
            mCom->NewMsg(FE_TRANSITION_DELIMITER_FROM_CONSOLE);
            mCom->EndMsg();
            mCom->Send();
            break;

        case FE_BUTTON_PRESS_FROM_SERVER:
        {
            int mask = mCom->GetInt();

            for (int i = JUICEPAD_DPADUP; i < LAST_BUTTON; ++i)
            {
                int buttonHolder = 1;
                buttonHolder <<= i - 1;

                if (buttonHolder & mask)
                    JuicePad::Instance()->SetScriptButton(static_cast<eJuiceButtonNames>(i), mCom->GetFloat(), kButtonPressDuration);
            }

            break;
        }

        case FE_RE_INITIALIZE_FROM_SERVER:
            IExtension::ActiveExtension()->FeNavInit();
            mCom->NewMsg(FE_INIT_COMPLETE);
            mCom->EndMsg();
            mCom->Send();
            break;
    }
}

/**
  \brief Sends an attribute value of the current front-end screen and passes it to the extension.
  \param attribute  The attribute.
  \param value      Its value.
*/
// 0x83703CD8
void FEManager::SendAttributeValue(char *attribute, char *value)
{
    mCom->NewMsg(FE_ATTRIBUTE_VALUE);
    mCom->PutString(attribute);
    mCom->PutString(value);
    mCom->EndMsg();
    mCom->Send();
    IExtension::ActiveExtension()->HandleFeAttributeChange(attribute, value);
}

/**
  \brief Sends the current front-end screen and passes it to the extension.
  \param category  The screen's category.
  \param name      The screen.
*/
// 0x83703D70
void FEManager::SetContext(char *category, char *name)
{
    mCom->NewMsg(FE_SET_CONTEXT);
    mCom->PutString(category);
    mCom->PutString(name);
    mCom->EndMsg();
    mCom->Send();
    IExtension::ActiveExtension()->HandleFeContextChange(category, name);
}

/**
  \brief Registers a context category with its relevant attributes (sent with the next send).
  \param contextCategory     The category.
  \param relevantAttributes  Its attributes.
*/
// 0x83703E08
void FEManager::FeDefineContextCategory(char *contextCategory, char *relevantAttributes)
{
    mCom->NewMsg(FE_CONTEXT_CATEGORY_REGISTRATION);
    mCom->PutString(contextCategory);
    mCom->PutString(relevantAttributes);
    mCom->EndMsg();
}

/**
  \brief Registers a context with its relevant attributes (sent with the next send).
  \param context             The context.
  \param relevantAttributes  Its attributes.
*/
// 0x83703E70
void FEManager::FeDefineContext(char *context, char *relevantAttributes)
{
    mCom->NewMsg(FE_CONTEXT_REGISTRATION);
    mCom->PutString(context);
    mCom->PutString(relevantAttributes);
    mCom->EndMsg();
}

/**
  \brief Nothing to update.
*/
// 0x83703ED8
void FEManager::Update()
{
}

/**
  \brief Nothing to turn off.
*/
// 0x83703EE0
void FEManager::Disable()
{
}

} // namespace Juice
