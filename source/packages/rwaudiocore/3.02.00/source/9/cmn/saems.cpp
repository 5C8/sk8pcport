// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AEMS, the Snd9 module player: runs the modules of the added module banks (bytecode over component states,
/// driven by the variable timer), creates and destroys module instances as their Csis classes are constructed
/// and destroyed, plays samples through the sample player factory, and removes module banks.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the rwaudiocore 4.04.00 line numbers of the Skate 2 PDB and the Skate It DWARF
/// (the binary's emission runs agree), and the names of statics and locals are reconstructions where neither
/// names them.

#include "eabase/eabase.h"   // EA_SYSTEM_LITTLE_ENDIAN: PlayerPlay's azimuth layout (first in BB_runtime.rwaudiocore.cpp after s3dpos.cpp)
#include <string.h>
#include "snd/sndo.h"
#include "csis/csis.h"
#include "rw/audio/core/plugin.h"
#include "rw/audio/core/system.h"
#include "../extern/aemsdef.h"
#include "saemsi.h"
#include "saemssp.h"
#include "sndcmn.h"
#if defined(SK8_PC)
#include "sk8pc/log.h"
#endif
#if !defined(EA_SYSTEM_LITTLE_ENDIAN) && !defined(EA_SYSTEM_BIG_ENDIAN)
#error "saems.cpp: EABase gives no byte order (PlayerPlay's azimuth read depends on it)"
#endif

namespace Snd9 {

/// Command that removes a module bank from the bank list on the mixer thread (RemoveModuleBankHandler).
struct RemoveModuleBankCommand : public rw::audio::core::Command
{
    int moduleBankHandle;
};

} // namespace Snd9

/// Play control of a player component.
enum
{
    kPlayControlStop = 0,
    kPlayControlPlay = 1,
    kPlayControlPause = 2
};

/// Control input of an envelope component.
enum
{
    kEnvelopeControlOff = 0,
    kEnvelopeControlOn = 1,       ///< Starts the envelope (from off) and runs it.
    kEnvelopeControlHold = 2,     ///< Holds the current value.
    kEnvelopeControlRelease = 3   ///< Jumps to the release segment and runs it.
};

/// Waveform of an oscillator component.
enum
{
    kWaveformSine = 0,
    kWaveformSquare = 1,
    kWaveformSawtooth = 2,
    kWaveformTriangle = 3
};

/// Bytecode constants of InterpretModule.
enum
{
    kEndOfModule = 0xFF,   ///< Component type that ends a module's bytecode.
    kRouteOutput = -1      ///< Route source: the component's output (else an offset into the module data).
};

static Snd9::AemsStandardSamplePlayerFactory gAemsStandardSamplePlayerFactory;

/// The sample player factory AEMS players use (Aems::SetSamplePlayerFactory).
static Snd9::IAemsSamplePlayerFactory *gAemsSamplePlayerFactory = &gAemsStandardSamplePlayerFactory;

static rw::audio::core::PlugIn *gpAemsFxBusSubMix;
static rw::audio::core::PlugIn *gpAemsDrySubMix;

/// Speaker azimuths per output channel configuration in the 8.8 units of IAemsSamplePlayer::SetAzimuth, made
/// from gAzimuthSpacingsLut by the first SNDAEMSI_resolvemodulebank.
static int gLegacyAzimuths[6][6];
static bool gAreLegacyAzimuthsInitialized;

/**
  \brief Clamps a value to a range.
  \param value     The value.
  \param minValue  Lower end of the range.
  \param maxValue  Upper end of the range.
  \return          The clamped value.
*/
static inline int Clamp(int value, int minValue, int maxValue)
{
    if (value < minValue)
        return minValue;
    if (value > maxValue)
        return maxValue;
    return value;
}

/**
  \brief The module bank a bank list node belongs to.
  \param pNode  The bank's ln.
  \return       The module bank.
*/
static inline AemsDef::ModuleBank *GetModuleBank(CListDNode *pNode)
{
    return reinterpret_cast<AemsDef::ModuleBank *>(reinterpret_cast<char *>(pNode) - offsetof(AemsDef::ModuleBank, ln));
}

/**
  \brief The next module of a module bank: a module is followed by one data offset per player and class controller.
  \param pModule  A module.
  \return         The module after it.
*/
static inline AemsDef::Module *GetNextModule(AemsDef::Module *pModule)
{
    return reinterpret_cast<AemsDef::Module *>(reinterpret_cast<char *>(pModule) + sizeof(AemsDef::Module) +
                                               (pModule->numPlayers + pModule->numClassControllers) * sizeof(int));
}

/**
  \brief Sets the sample player factory AEMS players are created with.
  \param playerFactory  The factory.
*/
// 0x83128B08
void Snd9::Aems::SetSamplePlayerFactory(Snd9::IAemsSamplePlayerFactory *playerFactory)
{
    gAemsSamplePlayerFactory = playerFactory;
}

/**
  \brief Sets the submix AEMS players send their effects (wet) signal to; ignored while Snd9 is not installed.
  \param pSubMix  The submix plug-in.
*/
// 0x83128B18
void Snd9::Aems::SetFxBusSubMix(rw::audio::core::PlugIn *pSubMix)
{
    if (sndgs.installed)
        gpAemsFxBusSubMix = pSubMix;
}

/**
  \brief The submix AEMS players send their effects signal to.
  \return  The submix, NULL while Snd9 is not installed.
*/
// 0x83128B38
rw::audio::core::PlugIn *Snd9::Aems::GetFxBusSubMix()
{
    if (!sndgs.installed)
        return 0;
    return gpAemsFxBusSubMix;
}

/**
  \brief Sets the submix AEMS players send their dry signal to; ignored while Snd9 is not installed.
  \param pSubMix  The submix plug-in.
*/
// 0x83128B60
void Snd9::Aems::SetDrySubMix(rw::audio::core::PlugIn *pSubMix)
{
    if (sndgs.installed)
        gpAemsDrySubMix = pSubMix;
}

/**
  \brief The submix AEMS players send their dry signal to.
  \return  The submix, NULL while Snd9 is not installed.
*/
// 0x83128B80
rw::audio::core::PlugIn *Snd9::Aems::GetDrySubMix()
{
    if (!sndgs.installed)
        return 0;
    return gpAemsDrySubMix;
}

namespace Snd9 {

/**
  \brief Finds a sample in a Snd10 sample bank: the sample offsets follow the bank header.
  \param pSampleBank   The sample bank (Snd10SampleBankHeader).
  \param sampleNum     Number of the sample.
  \param ppSampleData  Receives the sample.
*/
// 0x83177E78
void GetSampleInfoFromBank(void *pSampleBank, int sampleNum, void **ppSampleData)
{
    const int *pSampleOffsets = reinterpret_cast<const int *>(static_cast<AemsDef::Snd10SampleBankHeader *>(pSampleBank) + 1);
    *ppSampleData = static_cast<char *>(pSampleBank) + pSampleOffsets[sampleNum];
}

/**
  \brief Sends an AEMS player input to the sample player: the pitch multiplier clamped to 16 bits, the azimuth
         with the legacy speaker azimuths, the other inputs (and the user inputs) as they are.
  \param pSamplePlayer  The sample player; nothing happens for NULL.
  \param input          The input.
  \param value          Its value.
*/
// 0x83128BA8
static void PlayerSetInput(IAemsSamplePlayer *pSamplePlayer, IAemsSamplePlayer::InputSelector input, int value)
{
    if (!pSamplePlayer)
        return;

    switch (input)
    {
        case IAemsSamplePlayer::PLAYER_INPUT_PITCHMULT:
            if (value < 0)
                value = 0;
            else if (value > 0xFFFF)
                value = 0xFFFF;
            pSamplePlayer->SetInput(input, value);
            break;

        case IAemsSamplePlayer::PLAYER_INPUT_AZIMUTH:
            pSamplePlayer->SetAzimuth(value, &gLegacyAzimuths);
            break;

        case IAemsSamplePlayer::PLAYER_INPUT_TIMEMULT:
        case IAemsSamplePlayer::PLAYER_INPUT_VOL:
        case IAemsSamplePlayer::PLAYER_INPUT_ELEVATION:
        case IAemsSamplePlayer::PLAYER_INPUT_FXWET0:
        case IAemsSamplePlayer::PLAYER_INPUT_LOWPASS:
        case IAemsSamplePlayer::PLAYER_INPUT_HIGHPASS:
        case IAemsSamplePlayer::PLAYER_INPUT_DRYLEVEL:
            pSamplePlayer->SetInput(input, value);
            break;

        default:
            if (input >= IAemsSamplePlayer::PLAYER_INPUT_USER_FIRST && input <= IAemsSamplePlayer::PLAYER_INPUT_USER_LAST)
                pSamplePlayer->SetInput(input, value);
            break;
    }
}

/**
  \brief Makes the accessor of a player's inputs that the sample player factory gets.
  \param numInputs    Number of inputs.
  \param inputStates  The inputs (PLAYERINPUTSTATE array).
  \return             The accessor.
*/
// 0x83128CE0
inline AemsPlayerInputAccessor MakeAemsPlayerInputAccessor(unsigned int numInputs, void *inputStates)
{
    return AemsPlayerInputAccessor(numInputs, inputStates);
}

/**
  \brief Starts a sample: creates its sample player with the factory and sends it the player's inputs.
  \param pPlayerState       The player.
  \param pSnd10SampleEntry  The sample.
  \return                   The sample player, NULL when there is no factory or it made none (the player's
                            outputs are then reset).
*/
// 0x83177E90
static IAemsSamplePlayer *PlayerPlay(AemsDef::PLAYERSTATE *pPlayerState, const AemsDef::Snd10SampleEntry &pSnd10SampleEntry)
{
    AemsDef::PLAYERINPUTSTATE *pPlayerInputState = reinterpret_cast<AemsDef::PLAYERINPUTSTATE *>(pPlayerState + 1);

    if (gAemsSamplePlayerFactory)
    {
        AemsDef::ModuleBank *pModuleBank = pPlayerState->settings.pModuleBank;

        void *pRamSample;
        GetSampleInfoFromBank(pModuleBank->pSnd10SampleBankHeader, pSnd10SampleEntry.sampleNum, &pRamSample);

        // Six azimuths are read from the five the entry has: the sixth is the top byte of streamFileOffset.
        int sampleAzimuths[6];
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
        // PC: the bank is little-endian on disk (the converter, port/converter/src/fmt_aud_aems.cpp), so the
        // top byte of streamFileOffset is its last byte, not the one after azimuth[4].
        for (int i = 0; i < 5; ++i)
            sampleAzimuths[i] = pSnd10SampleEntry.azimuth[i] << 8;
        sampleAzimuths[5] = (static_cast<unsigned int>(pSnd10SampleEntry.streamFileOffset) >> 24) << 8;
#else
        for (int i = 0; i < 6; ++i)
            sampleAzimuths[i] = pSnd10SampleEntry.azimuth[i] << 8;
#endif

        AemsPlayerInputAccessor inputAccessor = MakeAemsPlayerInputAccessor(pPlayerState->settings.numinputs, pPlayerInputState);

        IAemsSamplePlayer *pSamplePlayer = gAemsSamplePlayerFactory->CreateInstance(
            pRamSample, pSnd10SampleEntry.priority, sampleAzimuths, pModuleBank->streamfilepath,
            pModuleBank->streamfileoffset + pSnd10SampleEntry.streamFileOffset, &inputAccessor);

        if (pSamplePlayer)
        {
            for (int i = 0; i < pPlayerState->settings.numinputs; ++i)
            {
                PlayerSetInput(pSamplePlayer, static_cast<IAemsSamplePlayer::InputSelector>(pPlayerInputState->settings.type),
                               pPlayerInputState->value);
                pPlayerInputState->settings.prevvalue = pPlayerInputState->value;
                ++pPlayerInputState;
            }
            return pSamplePlayer;
        }
    }

    SNDAEMSI_playerresetoutputs(pPlayerState);
    return 0;
}

/**
  \brief Releases a player's sample player (which must exist). No code calls it.
  \param pPlayerState  The player.
*/
// 0x83128CF0
static void PlayerStop(AemsDef::PLAYERSTATE *pPlayerState)
{
    static_cast<IAemsSamplePlayer *>(pPlayerState->settings.pSamplePlayer)->Release();
    pPlayerState->settings.pSamplePlayer = 0;
}

/**
  \brief Updates a playing sample: sends the changed inputs, then reads the sample player's outputs into the
         player's outputs; a sample player that stopped is released.
  \param pPlayerState  The player (with a sample player).
  \return              1 while playing, 0 once the sample stopped.
*/
// 0x83164E30
static int PlayerUpdate(AemsDef::PLAYERSTATE *pPlayerState)
{
    AemsDef::PLAYERINPUTSTATE *pplayerinputstate = reinterpret_cast<AemsDef::PLAYERINPUTSTATE *>(pPlayerState + 1);

    for (int i = 0; i < pPlayerState->settings.numinputs; ++i, ++pplayerinputstate)
    {
        if (pplayerinputstate->value != pplayerinputstate->settings.prevvalue)
        {
            PlayerSetInput(static_cast<IAemsSamplePlayer *>(pPlayerState->settings.pSamplePlayer),
                           static_cast<IAemsSamplePlayer::InputSelector>(pplayerinputstate->settings.type), pplayerinputstate->value);
            pplayerinputstate->settings.prevvalue = pplayerinputstate->value;
        }
    }

    int playerOutputs[IAemsSamplePlayer::PLAYER_OUTPUT_USER_LAST + 1];
    IAemsSamplePlayer *pSamplePlayer = static_cast<IAemsSamplePlayer *>(pPlayerState->settings.pSamplePlayer);
    pSamplePlayer->GetOutputs(IAemsSamplePlayer::PLAYER_OUTPUT_USER_LAST + 1, playerOutputs);

    if (!playerOutputs[IAemsSamplePlayer::PLAYER_OUTPUT_CONTROL])
        return SNDAEMSI_playerresetoutputs(pPlayerState);

    // The outputs follow the inputs.
    int *pOutput = reinterpret_cast<int *>(pplayerinputstate);
    if (pPlayerState->settings.updateoutputs)
    {
        AemsDef::PLAYEROUTPUTS *pPlayerOutputs = reinterpret_cast<AemsDef::PLAYEROUTPUTS *>(pOutput);
        pPlayerOutputs->timeleft = playerOutputs[IAemsSamplePlayer::PLAYER_OUTPUT_REMAININGTIME];
        pPlayerOutputs->timecurr = playerOutputs[IAemsSamplePlayer::PLAYER_OUTPUT_CURRENTTIME];
        pOutput = reinterpret_cast<int *>(pPlayerOutputs + 1);
    }
    if (pPlayerState->settings.numuseroutputs)
    {
        AemsDef::PLAYERUSEROUTPUTS *pPlayerUserOutputs = reinterpret_cast<AemsDef::PLAYERUSEROUTPUTS *>(pOutput);
        for (int i = 0; i < AemsDef::PLAYERUSEROUTPUTS::MAX_NUMBER_OF_OUTPUTS; ++i)
            pPlayerUserOutputs->user[i] = playerOutputs[IAemsSamplePlayer::PLAYER_OUTPUT_USER_FIRST + i];
    }
    return 1;
}

} // namespace Snd9

/**
  \brief The type (IAemsSamplePlayer::InputSelector) of an input.
  \param index  Index of the input.
  \return       Its type, 0 for an invalid index.
*/
// 0x83128D38
int Snd9::AemsPlayerInputAccessor::GetType(unsigned int index) const
{
    const AemsDef::PLAYERINPUTSTATE *pInputStates = static_cast<const AemsDef::PLAYERINPUTSTATE *>(mInputStates);

    if (index < mNumInputs && pInputStates)
        return pInputStates[index].settings.type;
    return 0;
}

/**
  \brief The value of an input.
  \param index  Index of the input.
  \return       Its value, 0 for an invalid index.
*/
// 0x83128D70
int Snd9::AemsPlayerInputAccessor::GetValue(unsigned int index) const
{
    if (index < mNumInputs && mInputStates)
        return static_cast<const AemsDef::PLAYERINPUTSTATE *>(mInputStates)[index].value;
    return 0;
}

/**
  \brief Whether the player has an input of a type.
  \param type  The input type (IAemsSamplePlayer::InputSelector).
  \return      True when one of the inputs has that type.
*/
// 0x83128DA8
bool Snd9::AemsPlayerInputAccessor::IsConnected(unsigned int type) const
{
    if (!mNumInputs || !mInputStates)
        return false;

    const AemsDef::PLAYERINPUTSTATE *pInputStates = static_cast<const AemsDef::PLAYERINPUTSTATE *>(mInputStates);

    for (unsigned int i = 0; i < mNumInputs; ++i)
    {
        if (pInputStates[i].settings.type == type)
            return true;
    }
    return false;
}

/**
  \brief The value of the player's input of a type.
  \param type  The input type (IAemsSamplePlayer::InputSelector).
  \return      The value of the first input of that type, 0 when there is none.
*/
// 0x83128DF8
int Snd9::AemsPlayerInputAccessor::GetValueByType(unsigned int type) const
{
    if (!mNumInputs || !mInputStates)
        return 0;

    const AemsDef::PLAYERINPUTSTATE *pInputStates = static_cast<const AemsDef::PLAYERINPUTSTATE *>(mInputStates);

    for (unsigned int i = 0; i < mNumInputs; ++i)
    {
        if (pInputStates[i].settings.type == type)
            return pInputStates[i].value;
    }
    return 0;
}

/**
  \brief Class destructor component: outputs whether the class instance was destroyed since the last update.
  \param pClassDestructorState  The component.
  \return                       1 once after the destruction, else 0.
*/
// 0x83128E60
int SNDAEMSI_UpdateClassDestructor(AemsDef::ClassDestructorState *pClassDestructorState)
{
    int triggered = pClassDestructorState->settings.triggered;
    pClassDestructorState->settings.triggered = 0;
    return triggered;
}

/**
  \brief Class data component.
  \param pClassDataState  The component.
  \return                 The first member data value (the others are outputs read by routes).
*/
// 0x83128E78
int SNDAEMSI_UpdateClassData(AemsDef::ClassDataState *pClassDataState)
{
    return pClassDataState->outputs.value[0];
}

/**
  \brief Global variable component.
  \param pGlobalVariableState  The component.
  \return                      The global variable's value.
*/
// 0x83128E80
int SNDAEMSI_UpdateGlobalVariable(AemsDef::GlobalVariableState *pGlobalVariableState)
{
    return pGlobalVariableState->settings.globalValue;
}

/**
  \brief Create component: outputs its trigger once (set when the module instance is created).
  \param pcreatestate  The component.
  \return              1 on the first update, then 0.
*/
// 0x83128E88
int SNDAEMSI_updatecreate(AemsDef::CREATESTATE *pcreatestate)
{
    int triggered = pcreatestate->settings.triggered;
    pcreatestate->settings.triggered = 0;
    return triggered;
}

/**
  \brief Destroy component: when triggered, destroys its module instance: unlinks it, ends its Csis
         subscriptions, releases its sample players and controlled class instances and frees it.
  \param pds  The component.
  \return     0.
*/
// 0x83164F88
int SNDAEMSI_updatedestroy(AemsDef::DESTROYSTATE *pds)
{
    if (pds->triggered)
    {
        pds->settings.pModule->moduleInstance.Remove(&pds->settings.pModuleInstance->ln);
        sndaems.timerclient.Remove(&pds->settings.pModuleInstance->timerclient.ln);

        // The subscription records lead the instance data, in the order SNDAEMSI_CreateModuleInstance made them.
        char *pSubscription = reinterpret_cast<char *>(pds->settings.pModuleInstance + 1);

        if (pds->settings.pModule->classDestructorPresent)
        {
            pds->settings.pClass->UnsubscribeDestructorFast(reinterpret_cast<Csis::ClassDestructorClient *>(pSubscription));
            pSubscription += sizeof(AemsDef::ClassDestructorState);
        }

        for (int i = 0; i < pds->settings.pModule->numGlobals; ++i)
        {
            AemsDef::GlobalVariableState *pGlobalVariableState = reinterpret_cast<AemsDef::GlobalVariableState *>(pSubscription);
            Csis::GlobalVariable::UnsubscribeFast(&pGlobalVariableState->settings.globalVariableHandle, &pGlobalVariableState->settings.client);
            pSubscription += sizeof(AemsDef::GlobalVariableState);
        }

        if (pds->settings.pModule->classDataPresent)
        {
            AemsDef::ClassDataState *pClassDataState = reinterpret_cast<AemsDef::ClassDataState *>(pSubscription);
            pds->settings.pClass->UnsubscribeMemberDataFast(&pClassDataState->settings.client);
            pSubscription += sizeof(AemsDef::ClassDataSettings) + pClassDataState->settings.numOutputs * sizeof(int);
        }

        for (int i = 0; i < pds->settings.pModule->numFunctions; ++i)
        {
            AemsDef::FunctionState *pFunctionState = reinterpret_cast<AemsDef::FunctionState *>(pSubscription);
            Csis::Function::UnsubscribeFast(&pFunctionState->settings.functionHandle, &pFunctionState->settings.client);
            pSubscription += sizeof(AemsDef::FunctionSettings) + pFunctionState->settings.numParameters * sizeof(int);
        }

        // The module lists the data offsets of its players, then of its class controllers.
        const int *pDataOffset = reinterpret_cast<const int *>(pds->settings.pModule + 1);

        for (int i = 0; i < pds->settings.pModule->numPlayers; ++i)
        {
            AemsDef::PLAYERSTATE *pPlayerState = reinterpret_cast<AemsDef::PLAYERSTATE *>(
                reinterpret_cast<char *>(pds->settings.pModuleInstance) + *pDataOffset++);

            if (pPlayerState->settings.pSamplePlayer)
            {
                static_cast<Snd9::IAemsSamplePlayer *>(pPlayerState->settings.pSamplePlayer)->Release();
                pPlayerState->settings.pSamplePlayer = 0;
            }
        }

        for (int i = 0; i < pds->settings.pModule->numClassControllers; ++i)
        {
            AemsDef::ControlClassState *pControlClassState = reinterpret_cast<AemsDef::ControlClassState *>(
                reinterpret_cast<char *>(pds->settings.pModuleInstance) + *pDataOffset++);

            if (pControlClassState->settings.pClass)
                pControlClassState->settings.pClass->Release();
        }

        --pds->settings.pModule->curinstances;
        SNDMEMI_free(pds->settings.pModuleInstance);
    }
    return 0;
}

/**
  \brief Call function component: calls its Csis function with its (clamped) parameter inputs while triggered.
  \param pCallFunctionState  The component.
  \return                    0.
*/
// 0x83128EA0
int UpdateCallFunction(AemsDef::CallFunctionState *pCallFunctionState)
{
    AemsDef::CallFunctionInputs *pInputs;

    if (pCallFunctionState->settings.clampParameters)
    {
        // The clamp ranges sit between the settings and the inputs.
        AemsDef::ParameterClampDesc *pParameterClampDesc = reinterpret_cast<AemsDef::ParameterClampDesc *>(pCallFunctionState + 1);
        pInputs = reinterpret_cast<AemsDef::CallFunctionInputs *>(pParameterClampDesc + pCallFunctionState->settings.numParameters);
        for (int i = 0; i < pCallFunctionState->settings.numParameters; ++i)
            pInputs->parameter[i] = Clamp(pInputs->parameter[i], pParameterClampDesc[i].minVal, pParameterClampDesc[i].maxVal);
    }
    else
    {
        pInputs = reinterpret_cast<AemsDef::CallFunctionInputs *>(pCallFunctionState + 1);
    }

    if (pInputs->triggered)
        Csis::Function::CallFast(&pCallFunctionState->settings.functionHandle, pInputs->parameter);
    return 0;
}

/**
  \brief Control class component: creates an instance of its Csis class with its (clamped) parameter inputs on
         the constructor trigger, updates the instance's member data while it exists and releases it on the
         destructor trigger.
  \param pControlClassState  The component.
  \return                    The instance's reference count, 0 without an instance.
*/
// 0x83128F50
int UpdateControlClass(AemsDef::ControlClassState *pControlClassState)
{
    AemsDef::ParameterClampDesc *pParameterClampDesc = 0;
    AemsDef::ControlClassInputs *pInputs;

    if (pControlClassState->settings.clampParameters)
    {
        pParameterClampDesc = reinterpret_cast<AemsDef::ParameterClampDesc *>(pControlClassState + 1);
        pInputs = reinterpret_cast<AemsDef::ControlClassInputs *>(pParameterClampDesc + pControlClassState->settings.numParameters);
    }
    else
    {
        pInputs = reinterpret_cast<AemsDef::ControlClassInputs *>(pControlClassState + 1);
    }

    if (pInputs->destructorTriggered)
    {
        if (pControlClassState->settings.pClass)
        {
            pControlClassState->settings.pClass->Release();
            pControlClassState->settings.pClass = 0;
        }
    }
    else if (pInputs->constructorTriggered)
    {
        if (!pControlClassState->settings.pClass)
        {
            if (pControlClassState->settings.clampParameters)
            {
                for (int i = 0; i < pControlClassState->settings.numParameters; ++i)
                    pInputs->parameter[i] = Clamp(pInputs->parameter[i], pParameterClampDesc[i].minVal, pParameterClampDesc[i].maxVal);
            }

            if (Csis::Class::CreateInstanceFast(&pControlClassState->settings.classHandle, pInputs->parameter,
                                                &pControlClassState->settings.pClass) < 0)
                pControlClassState->settings.pClass = 0;
        }
    }
    else if (pControlClassState->settings.pClass)
    {
        if (pControlClassState->settings.clampParameters)
        {
            for (int i = 0; i < pControlClassState->settings.numParameters; ++i)
                pInputs->parameter[i] = Clamp(pInputs->parameter[i], pParameterClampDesc[i].minVal, pParameterClampDesc[i].maxVal);
        }

        pControlClassState->settings.pClass->SetMemberDataFast(pInputs->parameter);
    }

    if (pControlClassState->settings.pClass)
    {
        int refCount;
        pControlClassState->settings.pClass->GetRefCount(&refCount);
        return refCount;
    }
    return 0;
}

/**
  \brief Set global variable component: writes its input, clamped to the variable's range, to its Csis global
         variable whenever the input changes.
  \param pSetGlobalVariableState  The component.
  \return                         0.
*/
// 0x831290F8
int UpdateSetGlobalVariable(AemsDef::SetGlobalVariableState *pSetGlobalVariableState)
{
    if (pSetGlobalVariableState->settings.prevValue != pSetGlobalVariableState->inputs.value)
    {
        pSetGlobalVariableState->settings.prevValue = pSetGlobalVariableState->inputs.value;

        int value = Clamp(pSetGlobalVariableState->inputs.value, pSetGlobalVariableState->settings.minValue,
                          pSetGlobalVariableState->settings.maxValue);

        Csis::GlobalVariable::SetFast(&pSetGlobalVariableState->settings.globalVariableHandle, &value);
    }
    return 0;
}

/**
  \brief Counter component: outputs its override input while that is in the counter's range; otherwise steps by
         direction on each trigger, wrapping between minvalue and maxvalue.
  \param pcounterstate  The component.
  \return               The override or the count.
*/
// 0x83129160
int SNDAEMSI_updatecounter(AemsDef::COUNTERSTATE *pcounterstate)
{
    int override = pcounterstate->override;

    if (override < pcounterstate->settings.minvalue || override > pcounterstate->settings.maxvalue)
    {
        if (pcounterstate->triggered > 0)
        {
            pcounterstate->settings.value += pcounterstate->settings.direction;

            if (pcounterstate->settings.value > pcounterstate->settings.maxvalue)
            {
                pcounterstate->settings.value = pcounterstate->settings.minvalue;
                return pcounterstate->settings.minvalue;
            }
            if (pcounterstate->settings.value < pcounterstate->settings.minvalue)
                pcounterstate->settings.value = pcounterstate->settings.maxvalue;
        }
        return pcounterstate->settings.value;
    }
    return override;
}

/**
  \brief Random component: a new random number in [minvalue, minvalue + range) on each trigger.
  \param prandomstate  The component.
  \return              The current number.
*/
// 0x831651E8
int SNDAEMSI_updaterandom(AemsDef::RANDOMSTATE *prandomstate)
{
    if (!prandomstate->triggered)
        return prandomstate->settings.outputcurrent;

    prandomstate->settings.outputcurrent = iSNDrandom() % prandomstate->settings.range + prandomstate->settings.minvalue;
    return prandomstate->settings.outputcurrent;
}

/**
  \brief Random shuffle component: on each trigger deals the next number of a shuffled set (a random pick from
         the numbers not dealt yet, swapped to the dealt part); after a full round the last number dealt is
         kept out of the first pick of the next round.
  \param prandomshufflestate  The component.
  \return                     minvalue plus the number dealt.
*/
// 0x83165258
int SNDAEMSI_updaterandomshuffle(AemsDef::RANDOMSHUFFLESTATE *prandomshufflestate)
{
    AemsDef::RANDOMSHUFFLESETTINGS &settings = prandomshufflestate->settings;
    const AemsDef::RANDOMSHUFFLEINPUTS *pInputs = reinterpret_cast<const AemsDef::RANDOMSHUFFLEINPUTS *>(
        reinterpret_cast<char *>(prandomshufflestate) + settings.inputoffset);

    if (!pInputs->triggered)
        return settings.outputcurrent;

    int index = settings.numbersetindex;
    int pick = iSNDrandom() % (settings.range - settings.avoidrepeat - index) + index;

    if (settings.sizeofnumbersetentry == 1)
    {
        settings.outputcurrent = settings.numberset.setu8[pick];
        settings.numberset.setu8[pick] = settings.numberset.setu8[index];
        settings.numberset.setu8[settings.numbersetindex] = static_cast<unsigned char>(settings.outputcurrent);
    }
    else
    {
        settings.outputcurrent = settings.numberset.setu16[pick];
        settings.numberset.setu16[pick] = settings.numberset.setu16[index];
        settings.numberset.setu16[settings.numbersetindex] = static_cast<unsigned short>(settings.outputcurrent);
    }

    settings.outputcurrent = settings.minvalue + settings.outputcurrent;

    ++settings.numbersetindex;
    if (settings.numbersetindex >= settings.range)
    {
        settings.numbersetindex = 0;
        settings.avoidrepeat = 1;
    }
    else
    {
        settings.avoidrepeat = 0;
    }
    return settings.outputcurrent;
}

/**
  \brief Random weighted component: on each trigger picks minvalue + i with the odds the table's weights
         (percent per entry) give.
  \param prandomweightedstate  The component.
  \return                      The current pick.
*/
// 0x83165388
int SNDAEMSI_updaterandomweighted(AemsDef::RANDOMWEIGHTEDSTATE *prandomweightedstate)
{
    if (prandomweightedstate->triggered)
    {
        unsigned int weightSum = 0;
        unsigned int percent = iSNDrandom() % 100;

        for (int i = 0; i < prandomweightedstate->settings.range; ++i)
        {
            weightSum += prandomweightedstate->settings.ptable->table.entry8[i];
            if (weightSum > percent)
            {
                prandomweightedstate->settings.outputcurrent = prandomweightedstate->settings.minvalue + i;
                break;
            }
        }
    }
    return prandomweightedstate->settings.outputcurrent;
}

/**
  \brief Range trigger component: triggers once when the input enters the trip range; it rearms when the input
         enters the reset range.
  \param prangetrigstate  The component.
  \return                 1 on the update the input entered the trip range, else 0.
*/
// 0x831291D0
int SNDAEMSI_updaterangetrig(AemsDef::RANGETRIGSTATE *prangetrigstate)
{
    int input = prangetrigstate->input;

    if (input >= prangetrigstate->settings.tripgte && input <= prangetrigstate->settings.triplte)
    {
        if (!prangetrigstate->settings.hastripped)
        {
            prangetrigstate->settings.hastripped = 1;
            prangetrigstate->settings.output = 1;
            return 1;
        }
    }
    else if (input >= prangetrigstate->settings.resetgte && input <= prangetrigstate->settings.resetlte)
    {
        prangetrigstate->settings.hastripped = 0;
    }

    prangetrigstate->settings.output = 0;
    return 0;
}

/**
  \brief Delay trigger component: triggers delaytime seconds after its trigger input (a new trigger restarts
         the delay); curtime is negative while idle.
  \param pdelaytrigstate  The component.
  \return                 1 on the update the delay ran out, else 0.
*/
// 0x83129240
int SNDAEMSI_updatedelaytrig(AemsDef::DELAYTRIGSTATE *pdelaytrigstate)
{
    if (pdelaytrigstate->triggered)
        pdelaytrigstate->settings.curtime = 0.0f;

    if (pdelaytrigstate->settings.curtime >= 0.0f)
    {
        if (pdelaytrigstate->settings.curtime >= static_cast<float>(pdelaytrigstate->delaytime))
        {
            pdelaytrigstate->settings.curtime = -1.0f;
            pdelaytrigstate->settings.output = 1;
            return 1;
        }
        pdelaytrigstate->settings.curtime += Snd9::gVariableTimerPeriod;
    }

    pdelaytrigstate->settings.output = 0;
    return 0;
}

/**
  \brief State generator component: outputs the value that belongs to the first triggered input; keeps its
         output while none triggers.
  \param pstategenstate  The component.
  \return                The current value.
*/
// 0x831292D0
int SNDAEMSI_updatestategen(AemsDef::STATEGENSTATE *pstategenstate)
{
    const AemsDef::STATEGENINPUTS *pInputs = reinterpret_cast<const AemsDef::STATEGENINPUTS *>(
        reinterpret_cast<char *>(pstategenstate) + pstategenstate->settings.inputoffset);

    for (int i = 0; i < pstategenstate->settings.numinputs; ++i)
    {
        if (pInputs->triggered[i])
        {
            pstategenstate->settings.outputcurrent = pstategenstate->settings.outputvalue[i];
            break;
        }
    }
    return pstategenstate->settings.outputcurrent;
}

/**
  \brief Merge trigger component.
  \param pmergetrigstate  The component.
  \return                 1 when any input triggered, else 0.
*/
// 0x83129328
int SNDAEMSI_updatemerge(AemsDef::MERGETRIGSTATE *pmergetrigstate)
{
    for (int i = 0; i < pmergetrigstate->settings.numinputs; ++i)
    {
        if (pmergetrigstate->triggered[i])
            return 1;
    }
    return 0;
}

/**
  \brief Starts the envelope's current segment: its duration, and the step per timer period from the current
         value to the segment's target value.
  \param penvelopestate  The component.
*/
// 0x83129368
void SNDAEMSI_envelopeprogramsegment(AemsDef::ENVELOPESTATE *penvelopestate)
{
    AemsDef::ENVELOPESETTINGS &settings = penvelopestate->settings;

    settings.segmentremaining = settings.segment[settings.cursegment].duration;
    settings.delta = (settings.segment[settings.cursegment].targetvalue - settings.outputvalue) / settings.segmentremaining;
    settings.delta = settings.delta * Snd9::gVariableTimerPeriod;
}

/**
  \brief Envelope component: switching on starts it at its initial value, release jumps to the release segment;
         while on or released it runs through its segments, and outputs 0 once they are done or while off.
  \param penvelopestate  The component.
  \return                The envelope value, rounded.
*/
// 0x831293B0
int SNDAEMSI_updateenvelope(AemsDef::ENVELOPESTATE *penvelopestate)
{
    AemsDef::ENVELOPESETTINGS &settings = penvelopestate->settings;
    const AemsDef::ENVELOPEINPUTS *pInputs = reinterpret_cast<const AemsDef::ENVELOPEINPUTS *>(
        reinterpret_cast<char *>(penvelopestate) + settings.inputoffset);
    int control = pInputs->control;

    if (control == kEnvelopeControlOn && settings.prevcontrol == kEnvelopeControlOff)
    {
        settings.cursegment = 0;
        settings.outputvalue = settings.initialvalue;
        SNDAEMSI_envelopeprogramsegment(penvelopestate);
    }
    else if (control == kEnvelopeControlRelease && settings.prevcontrol != kEnvelopeControlRelease &&
             settings.cursegment < settings.releasesegment)
    {
        settings.cursegment = static_cast<unsigned char>(settings.releasesegment);
        SNDAEMSI_envelopeprogramsegment(penvelopestate);
    }
    else if ((control == kEnvelopeControlOn || control == kEnvelopeControlRelease) && settings.cursegment < settings.numsegments)
    {
        settings.segmentremaining -= Snd9::gVariableTimerPeriod;
        if (settings.segmentremaining > 0.0f)
        {
            settings.outputvalue += settings.delta;
        }
        else
        {
            // The segment is done: land on its target and start the next one.
            settings.outputvalue = settings.segment[settings.cursegment].targetvalue;
            ++settings.cursegment;
            if (settings.cursegment < settings.numsegments)
                SNDAEMSI_envelopeprogramsegment(penvelopestate);
            else
                settings.outputvalue = 0.0f;
        }
    }
    else if (control != kEnvelopeControlHold)
    {
        settings.outputvalue = 0.0f;
    }

    settings.prevcontrol = static_cast<signed char>(pInputs->control);
    return RoundToInt(settings.outputvalue);
}

/**
  \brief Table component: maps its input (clamped to the table's range) through the table; with a resolution
         other than 1 it interpolates linearly between the two nearest entries. Recomputed only when the input
         changes.
  \param ptablestate  The component.
  \return             The table value.
*/
// 0x83129590
int SNDAEMSI_updatetable(AemsDef::TABLESTATE *ptablestate)
{
    int inputvalue = ptablestate->inputvalue;

    if (inputvalue == ptablestate->settings.previnputvalue)
        return ptablestate->settings.outputvalue;

    const AemsDef::TABLE *ptable = ptablestate->settings.ptable;
    ptablestate->settings.previnputvalue = inputvalue;

    int index = Clamp(inputvalue, ptable->minvalue, ptable->maxvalue) - ptable->minvalue;

    if (ptable->resolution == 1.0f)
    {
        int outputvalue;
        if (ptable->sizeofentry == 2)
            outputvalue = ptable->table.entry16[index];
        else if (ptable->sizeofentry == 1)
            outputvalue = ptable->table.entry8[index];
        else
            outputvalue = ptable->table.entry32[index];

        ptablestate->settings.outputvalue = outputvalue;
        return outputvalue;
    }

    float position = static_cast<float>(index) * ptable->resolution;
    int lower = RoundToInt(position - 0.5f);
    int upper = lower + 1;
    float fraction = position - static_cast<float>(lower);

    if (upper >= ptable->numentries)
        upper = ptable->numentries - 1;

    int lowerValue;
    int upperValue;
    if (ptable->sizeofentry == 2)
    {
        lowerValue = ptable->table.entry16[lower];
        upperValue = ptable->table.entry16[upper];
    }
    else if (ptable->sizeofentry == 1)
    {
        lowerValue = ptable->table.entry8[lower];
        upperValue = ptable->table.entry8[upper];
    }
    else
    {
        lowerValue = ptable->table.entry32[lower];
        upperValue = ptable->table.entry32[upper];
    }

    float lowerFloat = static_cast<float>(lowerValue);
    ptablestate->settings.outputvalue = RoundToInt((static_cast<float>(upperValue) - lowerFloat) * fraction + lowerFloat);
    return ptablestate->settings.outputvalue;
}

/**
  \brief Delay line component: outputs its input delayed by delaytime seconds, in whole timer periods (at most
         maxslots - 1).
  \param pdelaylinestate  The component.
  \return                 The input of delaytime ago.
*/
// 0x831297B0
int SNDAEMSI_updatedelayline(AemsDef::DELAYLINESTATE *pdelaylinestate)
{
    AemsDef::DELAYLINESETTINGS &settings = pdelaylinestate->settings;
    AemsDef::DELAYLINEINPUTS *pInputs = reinterpret_cast<AemsDef::DELAYLINEINPUTS *>(
        reinterpret_cast<char *>(pdelaylinestate) + settings.inputoffset);

    if (pInputs->delaytime != settings.prevdelaytime)
    {
        settings.prevdelaytime = pInputs->delaytime;
        if (pInputs->delaytime < 0)
            pInputs->delaytime = 0;

        int delaySlots = static_cast<int>(static_cast<float>(pInputs->delaytime) / Snd9::gVariableTimerPeriod + 0.5f);
        if (delaySlots >= settings.maxslots)
            delaySlots = settings.maxslots - 1;

        settings.inputslot = static_cast<unsigned short>(settings.outputslot + delaySlots);
    }

    // The slots wrap around the line.
    if (settings.inputslot >= settings.maxslots)
        settings.inputslot = settings.inputslot - settings.maxslots;
    if (settings.outputslot >= settings.maxslots)
        settings.outputslot = 0;

    settings.delayline[settings.inputslot] = pInputs->inputvalue;
    int output = settings.delayline[settings.outputslot];
    ++settings.inputslot;
    ++settings.outputslot;
    return output;
}

/**
  \brief Multiplexer component.
  \param pmuxstate  The component.
  \return           The input the control (1-based) selects, 0 for a control out of range.
*/
// 0x831298A8
int SNDAEMSI_updatemux(AemsDef::MUXSTATE *pmuxstate)
{
    int control = pmuxstate->u.control;

    // inputvalue[0] is the control itself, so the inputs are inputvalue[1..numinputs].
    if (control <= 0 || control > pmuxstate->settings.numinputs)
        return 0;
    return pmuxstate->u.inputvalue[control];
}

/**
  \brief Demultiplexer component: clears the output selected before, then routes the value to the output the
         control (1-based) selects.
  \param pdemuxstate  The component.
  \return             The first output.
*/
// 0x831298D8
int SNDAEMSI_updatedemux(AemsDef::DEMUXSTATE *pdemuxstate)
{
    // With no previous selection (0) this clears inputs.value, the word before the outputs.
    pdemuxstate->outputs.value[pdemuxstate->settings.prevcontrol - 1] = 0;

    int control = pdemuxstate->inputs.control;
    if (control > 0 && control <= pdemuxstate->settings.numoutputs)
    {
        pdemuxstate->outputs.value[control - 1] = pdemuxstate->inputs.value;
        pdemuxstate->settings.prevcontrol = static_cast<short>(pdemuxstate->inputs.control);
    }
    return pdemuxstate->outputs.value[0];
}

/**
  \brief Minimum component.
  \param pminstate  The component.
  \return           The smallest input.
*/
// 0x83129930
int SNDAEMSI_updatemin(AemsDef::MINSTATE *pminstate)
{
    int minimum = pminstate->input[0];

    for (int i = 1; i < pminstate->settings.numinputs; ++i)
    {
        if (pminstate->input[i] < minimum)
            minimum = pminstate->input[i];
    }
    return minimum;
}

/**
  \brief Minimum of two component.
  \param pmin2state  The component.
  \return            The smaller input.
*/
// 0x83129970
int SNDAEMSI_updatemin2(AemsDef::MIN2STATE *pmin2state)
{
    return pmin2state->inputa < pmin2state->inputb ? pmin2state->inputa : pmin2state->inputb;
}

/**
  \brief Maximum component.
  \param pmaxstate  The component.
  \return           The largest input.
*/
// 0x83129990
int SNDAEMSI_updatemax(AemsDef::MAXSTATE *pmaxstate)
{
    int maximum = pmaxstate->input[0];

    for (int i = 1; i < pmaxstate->settings.numinputs; ++i)
    {
        if (pmaxstate->input[i] > maximum)
            maximum = pmaxstate->input[i];
    }
    return maximum;
}

/**
  \brief Maximum of two component.
  \param pmax2state  The component.
  \return            The larger input.
*/
// 0x831299D0
int SNDAEMSI_updatemax2(AemsDef::MAX2STATE *pmax2state)
{
    return pmax2state->inputa > pmax2state->inputb ? pmax2state->inputa : pmax2state->inputb;
}

/**
  \brief Scale component.
  \param pscalestate  The component.
  \return             The product of the inputs times scalereciprocal, rounded.
*/
// 0x831299F0
int SNDAEMSI_updatescale(AemsDef::SCALESTATE *pscalestate)
{
    float product = static_cast<float>(pscalestate->input[0]);

    for (int i = 1; i < pscalestate->settings.numinputs; ++i)
        product = static_cast<float>(pscalestate->input[i]) * product;

    return RoundToInt(pscalestate->settings.scalereciprocal * product);
}

/**
  \brief Scale of two component.
  \param pscale2state  The component.
  \return              inputa * inputb * scalereciprocal, rounded.
*/
// 0x83129B48
int SNDAEMSI_updatescale2(AemsDef::SCALE2STATE *pscale2state)
{
    return RoundToInt(static_cast<float>(pscale2state->inputb) * static_cast<float>(pscale2state->inputa) *
                      pscale2state->settings.scalereciprocal);
}

/**
  \brief Add component.
  \param paddstate  The component.
  \return           The sum of the inputs.
*/
// 0x83129BC8
int SNDAEMSI_updateadd(AemsDef::ADDSTATE *paddstate)
{
    int sum = paddstate->input[0];

    for (int i = 1; i < paddstate->settings.numinputs; ++i)
        sum += paddstate->input[i];
    return sum;
}

/**
  \brief Add of two component.
  \param padd2state  The component.
  \return            inputa + inputb.
*/
// 0x83129C00
int SNDAEMSI_updateadd2(AemsDef::ADD2STATE *padd2state)
{
    return padd2state->inputa + padd2state->inputb;
}

/**
  \brief Subtract component.
  \param psubtractstate  The component.
  \return                inputa - inputb.
*/
// 0x83129C10
int SNDAEMSI_updatesubtract(AemsDef::SUBTRACTSTATE *psubtractstate)
{
    return psubtractstate->inputa - psubtractstate->inputb;
}

/**
  \brief Multiply component.
  \param pmultiplystate  The component.
  \return                inputa * inputb.
*/
// 0x83129C20
int SNDAEMSI_updatemultiply(AemsDef::MULTIPLYSTATE *pmultiplystate)
{
    return pmultiplystate->inputa * pmultiplystate->inputb;
}

/**
  \brief Divide component.
  \param pdividestate  The component.
  \return              inputa / inputb, 0 for inputb 0.
*/
// 0x83129C30
int SNDAEMSI_updatedivide(AemsDef::DIVIDESTATE *pdividestate)
{
    if (pdividestate->inputb)
        return pdividestate->inputa / pdividestate->inputb;
    return 0;
}

/**
  \brief Modulo component.
  \param pmodulostate  The component.
  \return              inputa % inputb, 0 for inputb 0.
*/
// 0x83129C68
int SNDAEMSI_updatemodulo(AemsDef::MODULOSTATE *pmodulostate)
{
    if (pmodulostate->inputb)
        return pmodulostate->inputa % pmodulostate->inputb;
    return 0;
}

/**
  \brief Releases a player's sample player and clears the player's time outputs.
  \param pplayerstate  The player.
  \return              0.
*/
// 0x83129CA8
int SNDAEMSI_playerresetoutputs(AemsDef::PLAYERSTATE *pplayerstate)
{
    if (pplayerstate->settings.pSamplePlayer)
    {
        static_cast<Snd9::IAemsSamplePlayer *>(pplayerstate->settings.pSamplePlayer)->Release();
        pplayerstate->settings.pSamplePlayer = 0;
    }

    if (pplayerstate->settings.updateoutputs)
    {
        // The outputs follow the inputs.
        AemsDef::PLAYEROUTPUTS *pPlayerOutputs = reinterpret_cast<AemsDef::PLAYEROUTPUTS *>(
            reinterpret_cast<AemsDef::PLAYERINPUTSTATE *>(pplayerstate + 1) + pplayerstate->settings.numinputs);
        pPlayerOutputs->timecurr = 0;
        pPlayerOutputs->timeleft = 0;
    }
    return 0;
}

/**
  \brief Player component: its play control (clamped to stop, play, pause) starts a sample of its group
         (sampleselect, clamped to the group), pauses, resumes or stops it; while playing it updates the sample
         player.
  \param pplayerstate  The component.
  \return              The play control while a sample player exists (1 only while the sample plays), else 0.
*/
// 0x83177FC0
int SNDAEMSI_updateplayer(AemsDef::PLAYERSTATE *pplayerstate)
{
    int playcontrol = pplayerstate->playcontrol;
    if (playcontrol < kPlayControlStop)
        playcontrol = kPlayControlStop;
    else if (playcontrol > kPlayControlPause)
        playcontrol = kPlayControlPause;

    int prevplaycontrol = pplayerstate->settings.prevplaycontrol[0];
    if (playcontrol != prevplaycontrol)
    {
        Snd9::IAemsSamplePlayer *pSamplePlayer = static_cast<Snd9::IAemsSamplePlayer *>(pplayerstate->settings.pSamplePlayer);

        if (playcontrol == kPlayControlStop)
        {
            if (pSamplePlayer)
            {
                pSamplePlayer->Release();
                pplayerstate->settings.pSamplePlayer = 0;
                SNDAEMSI_playerresetoutputs(pplayerstate);
            }
        }
        else if (playcontrol == kPlayControlPlay)
        {
            if (pSamplePlayer)
            {
                pSamplePlayer->Unpause();
            }
            else if (prevplaycontrol != kPlayControlPause || pplayerstate->settings.prevplaycontrol[1] != kPlayControlPlay)
            {
                // A new sample, except when resuming a sample that ended during the pause.
                AemsDef::SAMPLEGROUP *psamplegroup = pplayerstate->settings.psamplegroup;
                int sampleselect = pplayerstate->sampleselect;
                if (sampleselect >= psamplegroup->numentries)
                    sampleselect = psamplegroup->numentries - 1;
                else if (sampleselect < 0)
                    sampleselect = 0;

                const AemsDef::Snd10SampleEntry &sampleEntry = psamplegroup->entry[sampleselect];
                if (sampleEntry.sampleNum == -1)
                {
                    // An empty entry: silence.
                    pplayerstate->settings.pSamplePlayer = 0;
                    SNDAEMSI_playerresetoutputs(pplayerstate);
                }
                else
                {
                    pplayerstate->settings.pSamplePlayer = Snd9::PlayerPlay(pplayerstate, sampleEntry);
                }
            }
        }
        else if (pSamplePlayer)
        {
            pSamplePlayer->Pause();
        }

        pplayerstate->settings.prevplaycontrol[1] = pplayerstate->settings.prevplaycontrol[0];
        pplayerstate->settings.prevplaycontrol[0] = static_cast<signed char>(playcontrol);
    }

    if (playcontrol == kPlayControlPlay && pplayerstate->settings.pSamplePlayer)
        playcontrol = Snd9::PlayerUpdate(pplayerstate);

    if (pplayerstate->settings.pSamplePlayer)
        return playcontrol;
    return 0;
}

/**
  \brief Oscillator component: a sine, square, sawtooth or triangle wave of amplitude amplitude and period
         period seconds; percentofcycle is the phase.
  \param poscillatorstate  The component.
  \return                  The wave's value, rounded; 0 for a period of 0 or less.
*/
// 0x83165438
int SNDAEMSI_updateoscillator(AemsDef::OSCILLATORSTATE *poscillatorstate)
{
    if (poscillatorstate->period <= 0)
        return 0;

    float amplitude = static_cast<float>(poscillatorstate->amplitude);
    float phaseStep = Snd9::gVariableTimerPeriod / static_cast<float>(poscillatorstate->period);

    while (poscillatorstate->settings.percentofcycle >= 1.0f)
        poscillatorstate->settings.percentofcycle -= 1.0f;

    float phase = poscillatorstate->settings.percentofcycle;
    float value;
    if (poscillatorstate->settings.waveform == kWaveformSine)
    {
        // iSNDsin: 1024 per cycle, result with 16 fraction bits.
        value = static_cast<float>(iSNDsin(RoundToInt(phase * 1024.0f))) * amplitude * (1.0f / 65536.0f);
    }
    else if (poscillatorstate->settings.waveform == kWaveformSquare)
    {
        value = phase < 0.5f ? 0.0f : amplitude;
    }
    else if (poscillatorstate->settings.waveform == kWaveformSawtooth)
    {
        value = phase * amplitude;
    }
    else
    {
        // kWaveformTriangle
        value = (phase < 0.5f ? phase * amplitude : (1.0f - phase) * amplitude) * 2.0f;
    }

    poscillatorstate->settings.percentofcycle = phase + phaseStep;
    return RoundToInt(value);
}

/**
  \brief Ramp component: moves its output towards targetvalue so that it gets there in duration seconds; a new
         target or duration restarts the ramp, a duration of 0 or less jumps. scale (4.12 fixed point) scales the
         step.
  \param prampstate  The component.
  \return            The current value, rounded.
*/
// 0x83129D28
int SNDAEMSI_updateramp(AemsDef::RAMPSTATE *prampstate)
{
    float currentvalue = prampstate->settings.currentvalue;
    float targetvalue = static_cast<float>(prampstate->targetvalue);

    if (targetvalue == currentvalue)
        return prampstate->targetvalue;

    if (prampstate->targetvalue != prampstate->settings.prevtargetvalue || prampstate->duration != prampstate->settings.prevduration)
    {
        prampstate->settings.prevtargetvalue = prampstate->targetvalue;
        prampstate->settings.prevduration = prampstate->duration;

        if (prampstate->duration <= 0)
        {
            prampstate->settings.currentvalue = targetvalue;
            return prampstate->targetvalue;
        }

        prampstate->settings.delta = targetvalue - currentvalue;
        prampstate->settings.delta = prampstate->settings.delta / static_cast<float>(prampstate->duration) *
                                     Snd9::gVariableTimerPeriod * (1.0f / 4096.0f);
    }

    prampstate->settings.currentvalue = static_cast<float>(prampstate->scale) * prampstate->settings.delta + currentvalue;

    // Stop at the target.
    if (prampstate->settings.delta < 0.0f)
    {
        if (prampstate->settings.currentvalue < targetvalue)
            prampstate->settings.currentvalue = targetvalue;
    }
    else if (prampstate->settings.currentvalue > targetvalue)
    {
        prampstate->settings.currentvalue = targetvalue;
    }

    return RoundToInt(prampstate->settings.currentvalue);
}

/**
  \brief Add with maximum component.
  \param paddmaxstate  The component.
  \return              The sum of the inputs, at most maxvalue.
*/
// 0x83129E58
int SNDAEMSI_updateaddmax(AemsDef::ADDMAXSTATE *paddmaxstate)
{
    int sum = paddmaxstate->input[0];

    for (int i = 1; i < paddmaxstate->settings.numinputs; ++i)
        sum += paddmaxstate->input[i];

    return sum <= paddmaxstate->settings.maxvalue ? sum : paddmaxstate->settings.maxvalue;
}

/**
  \brief Subtract with minimum component.
  \param psubtractminstate  The component.
  \return                   inputa - inputb, at least minvalue.
*/
// 0x83129EA0
int SNDAEMSI_updatesubtractmin(AemsDef::SUBTRACTMINSTATE *psubtractminstate)
{
    int difference = psubtractminstate->inputa - psubtractminstate->inputb;
    return difference < psubtractminstate->settings.minvalue ? psubtractminstate->settings.minvalue : difference;
}

/**
  \brief Multiply with maximum component.
  \param pmultiplymaxstate  The component.
  \return                   inputa * inputb, at most maxvalue.
*/
// 0x83129EC0
int SNDAEMSI_updatemultiplymax(AemsDef::MULTIPLYMAXSTATE *pmultiplymaxstate)
{
    int product = pmultiplymaxstate->inputb * pmultiplymaxstate->inputa;
    return product > pmultiplymaxstate->settings.maxvalue ? pmultiplymaxstate->settings.maxvalue : product;
}

/**
  \brief Function component: outputs whether its Csis function was called since the last update (the call's
         parameters are its other outputs).
  \param pFunctionState  The component.
  \return                1 once after a call, else 0.
*/
// 0x83129EE0
int UpdateFunction(AemsDef::FunctionState *pFunctionState)
{
    int triggered = pFunctionState->settings.triggered;
    pFunctionState->settings.triggered = 0;
    return triggered;
}

/// The component update functions by component type (InterpretModule; SNDAEMSI_resolvemodulebank resolves the
/// bank's function fixups with it).
unsigned int sndaemsfuncs[40] =
{
    reinterpret_cast<unsigned int>(SNDAEMSI_UpdateClassDestructor),
    reinterpret_cast<unsigned int>(SNDAEMSI_UpdateClassData),
    reinterpret_cast<unsigned int>(SNDAEMSI_UpdateGlobalVariable),
    reinterpret_cast<unsigned int>(SNDAEMSI_updatecreate),
    reinterpret_cast<unsigned int>(SNDAEMSI_updatedestroy),
    reinterpret_cast<unsigned int>(UpdateCallFunction),
    reinterpret_cast<unsigned int>(SNDAEMSI_updatecounter),
    reinterpret_cast<unsigned int>(SNDAEMSI_updaterandom),
    reinterpret_cast<unsigned int>(SNDAEMSI_updaterandomshuffle),
    reinterpret_cast<unsigned int>(SNDAEMSI_updaterandomweighted),
    reinterpret_cast<unsigned int>(SNDAEMSI_updaterangetrig),
    reinterpret_cast<unsigned int>(SNDAEMSI_updatedelaytrig),
    reinterpret_cast<unsigned int>(SNDAEMSI_updatestategen),
    reinterpret_cast<unsigned int>(SNDAEMSI_updatemerge),
    reinterpret_cast<unsigned int>(SNDAEMSI_updateenvelope),
    reinterpret_cast<unsigned int>(SNDAEMSI_updatetable),
    reinterpret_cast<unsigned int>(SNDAEMSI_updatedelayline),
    reinterpret_cast<unsigned int>(SNDAEMSI_updatemux),
    reinterpret_cast<unsigned int>(SNDAEMSI_updatedemux),
    reinterpret_cast<unsigned int>(SNDAEMSI_updatemin),
    reinterpret_cast<unsigned int>(SNDAEMSI_updatemax),
    reinterpret_cast<unsigned int>(SNDAEMSI_updatescale),
    reinterpret_cast<unsigned int>(SNDAEMSI_updateadd),
    reinterpret_cast<unsigned int>(SNDAEMSI_updatesubtract),
    reinterpret_cast<unsigned int>(SNDAEMSI_updatemultiply),
    reinterpret_cast<unsigned int>(SNDAEMSI_updatedivide),
    reinterpret_cast<unsigned int>(SNDAEMSI_updatemodulo),
    reinterpret_cast<unsigned int>(SNDAEMSI_updateplayer),
    reinterpret_cast<unsigned int>(SNDAEMSI_updateoscillator),
    reinterpret_cast<unsigned int>(SNDAEMSI_updateramp),
    reinterpret_cast<unsigned int>(SNDAEMSI_updateaddmax),
    reinterpret_cast<unsigned int>(SNDAEMSI_updatesubtractmin),
    reinterpret_cast<unsigned int>(SNDAEMSI_updatemultiplymax),
    reinterpret_cast<unsigned int>(SNDAEMSI_updatemin2),
    reinterpret_cast<unsigned int>(SNDAEMSI_updatemax2),
    reinterpret_cast<unsigned int>(SNDAEMSI_updatescale2),
    reinterpret_cast<unsigned int>(SNDAEMSI_updateadd2),
    reinterpret_cast<unsigned int>(UpdateFunction),
    reinterpret_cast<unsigned int>(UpdateControlClass),
    reinterpret_cast<unsigned int>(UpdateSetGlobalVariable),
};

/**
  \brief Csis client: a global variable a global variable component follows changed.
  \param pParameter   The new value.
  \param pClientData  The component (GlobalVariableState).
*/
// 0x83129EF8
void SNDAEMSI_SetGlobalVariable(Csis::Parameter *pParameter, void *pClientData)
{
    static_cast<AemsDef::GlobalVariableState *>(pClientData)->settings.globalValue = pParameter->iVal;
}

/**
  \brief Csis client: the class instance of a module instance was destroyed; its class destructor component
         triggers.
  \param pClass       The class instance.
  \param pClientData  The component (ClassDestructorState).
*/
// 0x83129F08
void SNDAEMSI_SetClassDestructor(Csis::Class *pClass, void *pClientData)
{
    static_cast<AemsDef::ClassDestructorState *>(pClientData)->settings.triggered = 1;
}

/**
  \brief Csis client: the member data of a module instance's class instance changed; its class data component
         takes the new values.
  \param pParameters  The member data.
  \param pClientData  The component (ClassDataState).
*/
// 0x83129F18
void SNDAEMSI_SetClassData(Csis::Parameter *pParameters, void *pClientData)
{
    AemsDef::ClassDataState *pClassDataState = static_cast<AemsDef::ClassDataState *>(pClientData);

    for (int i = 0; i < pClassDataState->settings.numOutputs; ++i)
        pClassDataState->outputs.value[i] = pParameters[i].iVal;
}

/**
  \brief Csis client: a function a function component follows was called; the component takes the parameters
         and triggers.
  \param pParameters  The call's parameters.
  \param pClientData  The component (FunctionState).
*/
// 0x83129F58
void CsisFunctionCallback(Csis::Parameter *pParameters, void *pClientData)
{
    AemsDef::FunctionState *pFunctionState = static_cast<AemsDef::FunctionState *>(pClientData);

    for (int i = 0; i < pFunctionState->settings.numParameters; ++i)
        pFunctionState->outputs.value[i] = pParameters[i].iVal;

    pFunctionState->settings.triggered = 1;
}

/**
  \brief Csis client: an instance of a module's class was constructed. Creates the module instance (up to the
         module's maximum): copies the module's data, links the instance to its module and to the AEMS timer, and
         subscribes its class destructor, global variable, class data and function components to Csis.
  \param pClass       The class instance.
  \param pParameters  The construction parameters (not used).
  \param pclientdata  The module.
*/
// 0x83178130
void SNDAEMSI_CreateModuleInstance(Csis::Class *pClass, Csis::Parameter *pParameters, void *pclientdata)
{
    rw::audio::core::System::GetInstance()->Lock();

    AemsDef::Module *pModule = static_cast<AemsDef::Module *>(pclientdata);
    if (pModule->curinstances < pModule->maxinstances)
    {
        AemsDef::MODULEINSTANCE *pModuleInstance = static_cast<AemsDef::MODULEINSTANCE *>(SNDMEMI_alloc("AEMS Module Instance", pModule->datasize));
        if (pModuleInstance)
        {
            memcpy(pModuleInstance, pModule->pdata, pModule->datasize);

            AemsDef::DESTROYSTATE *pds = reinterpret_cast<AemsDef::DESTROYSTATE *>(reinterpret_cast<char *>(pModuleInstance) + pModule->destroydataoffset);
            pds->settings.pModule = pModule;
            pds->settings.pModuleInstance = pModuleInstance;
            pds->settings.pClass = pClass;

            pModule->moduleInstance.Push(&pModuleInstance->ln);

            // The module's bytecode runs on the instance data every timer period; the subscription records
            // lead the instance data.
            char *pSubscription = reinterpret_cast<char *>(pModuleInstance + 1);
            pModuleInstance->timerclient.pclientdata = pSubscription;
            pModuleInstance->timerclient.pclientfn = pModule->pcode;
            sndaems.timerclient.Push(&pModuleInstance->timerclient.ln);

            if (pModule->classDestructorPresent)
            {
                AemsDef::ClassDestructorState *pClassDestructorState = reinterpret_cast<AemsDef::ClassDestructorState *>(pSubscription);
                pClassDestructorState->settings.client.pClientData = pClassDestructorState;
                pClassDestructorState->settings.client.pClientFunc = SNDAEMSI_SetClassDestructor;
                pClass->SubscribeDestructorFast(&pClassDestructorState->settings.client);
                pSubscription += sizeof(AemsDef::ClassDestructorState);
            }

            for (int i = 0; i < pModule->numGlobals; ++i)
            {
                AemsDef::GlobalVariableState *pGlobalVariableState = reinterpret_cast<AemsDef::GlobalVariableState *>(pSubscription);
                pGlobalVariableState->settings.client.pClientData = pGlobalVariableState;
                pGlobalVariableState->settings.client.pClientFunc = SNDAEMSI_SetGlobalVariable;
                Csis::GlobalVariable::SubscribeFast(&pGlobalVariableState->settings.globalVariableHandle, &pGlobalVariableState->settings.client);
                pSubscription += sizeof(AemsDef::GlobalVariableState);
            }

            if (pModule->classDataPresent)
            {
                AemsDef::ClassDataState *pClassDataState = reinterpret_cast<AemsDef::ClassDataState *>(pSubscription);
                pClassDataState->settings.client.pClientData = pClassDataState;
                pClassDataState->settings.client.pClientFunc = SNDAEMSI_SetClassData;
                pClass->SubscribeMemberDataFast(&pClassDataState->settings.client);
                pSubscription += sizeof(AemsDef::ClassDataSettings) + pClassDataState->settings.numOutputs * sizeof(int);
            }

            for (int i = 0; i < pModule->numFunctions; ++i)
            {
                AemsDef::FunctionState *pFunctionState = reinterpret_cast<AemsDef::FunctionState *>(pSubscription);
                pFunctionState->settings.client.pClientData = pFunctionState;
                pFunctionState->settings.client.pClientFunc = CsisFunctionCallback;
                Csis::Function::SubscribeFast(&pFunctionState->settings.functionHandle, &pFunctionState->settings.client);
                pSubscription += sizeof(AemsDef::FunctionSettings) + pFunctionState->settings.numParameters * sizeof(int);
            }

            ++pModule->curinstances;
        }
    }

    rw::audio::core::System::GetInstance()->Unlock();
}

/**
  \brief Snd9 restore hook (sndgs.aemsrestore): releases the sample player factory and puts the standard one
         back, releasing it as well.
*/
// 0x83129FA0
void SNDAEMSI_restore()
{
    if (gAemsSamplePlayerFactory)
    {
        gAemsSamplePlayerFactory->Release();
        if (gAemsSamplePlayerFactory != &gAemsStandardSamplePlayerFactory)
        {
            gAemsSamplePlayerFactory = &gAemsStandardSamplePlayerFactory;
            gAemsSamplePlayerFactory->Release();
        }
    }
}

/**
  \brief Command handler (mixer thread): takes a module bank out of the bank list; with the last bank AEMS
         leaves the variable timer.
  \param pCommand  The RemoveModuleBankCommand.
  \return          The command's size.
*/
// 0x8312A010
int Snd9::RemoveModuleBankHandler(rw::audio::core::Command *pCommand)
{
    RemoveModuleBankCommand *pRemoveModuleBankCommand = static_cast<RemoveModuleBankCommand *>(pCommand);

    for (CListDNode *pNode = sndaems.modulebank.GetHead(); pNode; )
    {
        AemsDef::ModuleBank *pModuleBank = GetModuleBank(pNode);
        if (pRemoveModuleBankCommand->moduleBankHandle == pModuleBank->modulebankhandle)
        {
            sndaems.modulebank.Remove(&pModuleBank->ln);
            if (sndaems.modulebank.IsEmpty())
                Util::RemoveVariableTimerClient(&sndaems.variabletimerclient);
            break;
        }
        pNode = pModuleBank->ln.GetNext();
    }
    return sizeof(RemoveModuleBankCommand);
}

/**
  \brief Starts removing a module bank: destroys its module instances now and queues its removal from the bank
         list to the mixer thread (IsModuleBankRemoved tells when it is done).
  \param moduleBankHandle  The bank's handle (SNDAEMS_addmodulebank).
  \return                  RESULT_OK, RESULT_ERR_INVPARAM for an unknown handle.
*/
// 0x831655C8
Snd9::Result Snd9::Aems::BeginRemoveModuleBank(int moduleBankHandle)
{
    rw::audio::core::System *pSystem = rw::audio::core::System::GetInstance();
    pSystem->Lock();

    for (CListDNode *pNode = sndaems.modulebank.GetHead(); pNode; )
    {
        AemsDef::ModuleBank *pModuleBank = GetModuleBank(pNode);
        if (moduleBankHandle == pModuleBank->modulebankhandle)
        {
            // Destroy the bank's module instances and stop creating new ones.
            AemsDef::Module *pModule = reinterpret_cast<AemsDef::Module *>(reinterpret_cast<char *>(pModuleBank) + pModuleBank->moduleoffset);
            for (int i = 0; i < pModuleBank->nummodules; ++i)
            {
                Csis::Class::UnsubscribeConstructorFast(&pModule->classHandle, &pModule->constructorClient);

                CListDNode *pInstanceNode = pModule->moduleInstance.GetHead();
                while (pInstanceNode)
                {
                    CListDNode *pNextInstanceNode = pInstanceNode->GetNext();

                    // The instance header (MODULEINSTANCE) starts with ln.
                    AemsDef::DESTROYSTATE *pds = reinterpret_cast<AemsDef::DESTROYSTATE *>(reinterpret_cast<char *>(pInstanceNode) + pModule->destroydataoffset);
                    pds->triggered = 1;
                    SNDAEMSI_updatedestroy(pds);

                    pInstanceNode = pNextInstanceNode;
                }

                pModule = GetNextModule(pModule);
            }

            if (pModuleBank->streamfilepath)
                SNDMEMI_free(pModuleBank->streamfilepath);

            // 3.02.00 uses midibhandle as the bank's removed flag.
            pModuleBank->midibhandle = 1;

            RemoveModuleBankCommand *pCommand = static_cast<RemoveModuleBankCommand *>(pSystem->GetCommandSlot(sizeof(RemoveModuleBankCommand)));
            pCommand->handler = RemoveModuleBankHandler;
            pCommand->moduleBankHandle = moduleBankHandle;
            pCommand->pObject = 0;

            pSystem->Unlock();
            return RESULT_OK;
        }
        pNode = pModuleBank->ln.GetNext();
    }

    pSystem->Unlock();
    return RESULT_ERR_INVPARAM;
}

/**
  \brief Whether a module bank is gone from the bank list.
  \param moduleBankHandle  The bank's handle.
  \return                  True once removed (or never added), and while Snd9 is not installed.
*/
// 0x83165778
bool Snd9::Aems::IsModuleBankRemoved(int moduleBankHandle)
{
    if (!sndgs.installed)
        return true;

    rw::audio::core::System *pSystem = rw::audio::core::System::GetInstance();
    pSystem->Lock();

    for (CListDNode *pNode = sndaems.modulebank.GetHead(); pNode; )
    {
        AemsDef::ModuleBank *pModuleBank = GetModuleBank(pNode);
        if (moduleBankHandle == pModuleBank->modulebankhandle)
        {
            pSystem->Unlock();
            return false;
        }
        pNode = pModuleBank->ln.GetNext();
    }

    pSystem->Unlock();
    return true;
}

#if defined(SK8_PC)
/**
  \brief PC: whether new data may be read into [pMemory, pMemory + size): no module bank of the bank list lives there.
         Banks still listed there are put on their way out (BeginRemoveModuleBank, logged) and the caller waits for
         them, as for its own slot's bank. Seen 2026-12-02 (render thread frozen in free skate): the bank list
         ended in a node whose next was itself, the bank in emitter swap slot 4, so every later walk of the list
         (IsModuleBankRemoved) spun forever with the system locked. That is a bank pushed again while it was
         still the list's head: data loaded (and added) over memory a listed bank still lived in. Removals run on
         the mixer thread, so a bank's removal is not done the moment it starts; at the PC's frame rates the next
         load can begin before it is.
  \param pMemory  Where the data will be read.
  \param size     Bytes it will take.
  \return         True when nothing listed overlaps the range.
*/
bool Snd9::Aems::IsMemoryFreeOfModuleBanks(const void *pMemory, int size)
{
    if (!sndgs.installed)
        return true;

    const char *pStart = static_cast<const char *>(pMemory);
    const char *pEnd = pStart + size;
    enum { kMaxToRemove = 8 };
    int toRemove[kMaxToRemove];
    int numToRemove = 0;
    bool isFree = true;

    rw::audio::core::System *pSystem = rw::audio::core::System::GetInstance();
    pSystem->Lock();
    for (CListDNode *pNode = sndaems.modulebank.GetHead(); pNode; )
    {
        AemsDef::ModuleBank *pModuleBank = GetModuleBank(pNode);
        const char *pBank = reinterpret_cast<const char *>(pModuleBank);
        if (pBank < pEnd && pBank + pModuleBank->totalsize > pStart)
        {
            isFree = false;
            // midibhandle is the bank's removed flag (BeginRemoveModuleBank): 0 while nobody removes it.
            if (pModuleBank->midibhandle == 0 && numToRemove < kMaxToRemove)
                toRemove[numToRemove++] = pModuleBank->modulebankhandle;
        }
        pNode = pModuleBank->ln.GetNext();
    }
    pSystem->Unlock();

    for (int i = 0; i < numToRemove; ++i)
    {
        sk8pc::Logf("[sk8pc] audio: module bank %d still in AEMS where %p..%p is about to be loaded: removing it first\n",
                    toRemove[i], pMemory, pEnd);
        BeginRemoveModuleBank(toRemove[i]);
    }
    return isFree;
}
#endif

/**
  \brief Removes a module bank at once: as BeginRemoveModuleBank, but runs the removal command here instead of
         queueing it. No code calls it.
  \param moduleBankHandle  The bank's handle.
  \return                  0, -1 for an unknown handle.
*/
// 0x83165868
int Snd9::RemoveModuleBankImmediate(int moduleBankHandle)
{
    rw::audio::core::System *pSystem = rw::audio::core::System::GetInstance();
    pSystem->Lock();

    for (CListDNode *pNode = sndaems.modulebank.GetHead(); pNode; )
    {
        AemsDef::ModuleBank *pModuleBank = GetModuleBank(pNode);
        if (moduleBankHandle == pModuleBank->modulebankhandle)
        {
            // Destroy the bank's module instances and stop creating new ones.
            AemsDef::Module *pModule = reinterpret_cast<AemsDef::Module *>(reinterpret_cast<char *>(pModuleBank) + pModuleBank->moduleoffset);
            for (int i = 0; i < pModuleBank->nummodules; ++i)
            {
                Csis::Class::UnsubscribeConstructorFast(&pModule->classHandle, &pModule->constructorClient);

                CListDNode *pInstanceNode = pModule->moduleInstance.GetHead();
                while (pInstanceNode)
                {
                    CListDNode *pNextInstanceNode = pInstanceNode->GetNext();

                    // The instance header (MODULEINSTANCE) starts with ln.
                    AemsDef::DESTROYSTATE *pds = reinterpret_cast<AemsDef::DESTROYSTATE *>(reinterpret_cast<char *>(pInstanceNode) + pModule->destroydataoffset);
                    pds->triggered = 1;
                    SNDAEMSI_updatedestroy(pds);

                    pInstanceNode = pNextInstanceNode;
                }

                pModule = GetNextModule(pModule);
            }

            if (pModuleBank->streamfilepath)
                SNDMEMI_free(pModuleBank->streamfilepath);

            // 3.02.00 uses midibhandle as the bank's removed flag.
            pModuleBank->midibhandle = 1;

            // Only moduleBankHandle is read by the handler.
            RemoveModuleBankCommand command;
            command.moduleBankHandle = moduleBankHandle;
            RemoveModuleBankHandler(&command);

            pSystem->Unlock();
            return 0;
        }
        pNode = pModuleBank->ln.GetNext();
    }

    pSystem->Unlock();
    return -1;
}

/**
  \brief Makes a new module bank handle: positive, counting up and wrapping to 1.
  \return  The handle.
*/
// 0x8312A0E8
int SNDAEMSI_createmodulebankhandle()
{
    static int moduleBankHandle;

    if (++moduleBankHandle < 0)
        moduleBankHandle = 1;
    return moduleBankHandle;
}

/**
  \brief Readies an added module bank: links it into the bank list, resolves its function fixups (component
         type to function), static data fixups (offset to address) and Csis interfaces, subscribes each module to
         its class's construction, keeps a copy of the stream file path, and with the first bank puts AEMS on the
         variable timer. The fixup tables are read from the bank image (the resident copy may not hold them).
  \param pModuleBank       The resident module bank.
  \param pfuncfixupheader  The function fixups in the bank image.
  \param streamfilename    Stream file of the bank's streamed samples, or NULL.
  \param streamfileoffset  Offset of the bank's data in the stream file.
*/
// 0x83178370
void SNDAEMSI_resolvemodulebank(AemsDef::ModuleBank *pModuleBank, AemsDef::FUNCFIXUPHEADER *pfuncfixupheader, char *streamfilename, int streamfileoffset)
{
    if (!gAreLegacyAzimuthsInitialized)
    {
        const unsigned char *pSpacing = &Snd9::gAzimuthSpacingsLut[0][0];
        int *pAzimuth = &gLegacyAzimuths[0][0];
        for (int i = 0; i < 6 * 6; ++i)
            pAzimuth[i] = pSpacing[i] << 8;
        gAreLegacyAzimuthsInitialized = true;
    }

    sndgs.aemsrestore = SNDAEMSI_restore;

    rw::audio::core::System::GetInstance()->Lock();

    bool firstModuleBank = sndaems.modulebank.IsEmpty();
    sndaems.modulebank.Push(&pModuleBank->ln);
    pModuleBank->midibhandle = 0;

    for (int i = 0; i < pfuncfixupheader->numfixups; ++i)
    {
        // The word holds a component type; it becomes the update function's address relative to the next word.
        unsigned int *pFixup = reinterpret_cast<unsigned int *>(reinterpret_cast<char *>(pModuleBank) + pfuncfixupheader->fixup[i]);
        *pFixup = sndaemsfuncs[*pFixup] - reinterpret_cast<unsigned int>(pFixup) - 4;
    }

    char *pImage = reinterpret_cast<char *>(pfuncfixupheader) - pModuleBank->funcfixupoffset;

    const AemsDef::STATICDATAFIXUPHEADER *pstaticdatafixupheader = reinterpret_cast<const AemsDef::STATICDATAFIXUPHEADER *>(pImage + pModuleBank->staticdatafixupoffset);
    for (int i = 0; i < pstaticdatafixupheader->numfixups; ++i)
        *reinterpret_cast<int *>(reinterpret_cast<char *>(pModuleBank) + pstaticdatafixupheader->fixup[i]) += reinterpret_cast<int>(pModuleBank);

    const AemsDef::InterfaceFixupHeader *pInterfaceFixupHeader = reinterpret_cast<const AemsDef::InterfaceFixupHeader *>(pImage + pModuleBank->interfaceOffset);
    for (int i = 0; i < pInterfaceFixupHeader->numFixups; ++i)
    {
        const AemsDef::InterfaceReference &reference = pInterfaceFixupHeader->reference[i];

        // The ID in the image: the two CRCs, then the name.
        const short *pID = reinterpret_cast<const short *>(pImage + reference.IDOffset);
        Csis::InterfaceId interfaceId;
        interfaceId.systemCrc = pID[0];
        interfaceId.pString = reinterpret_cast<const char *>(pID + 2);
        interfaceId.interfaceCrc = pID[1];

        void *pHandle = reinterpret_cast<char *>(pModuleBank) + reference.handleOffset;
        if (reference.type == AemsDef::INTERFACETYPE_GLOBALVARIABLE)
            static_cast<Csis::GlobalVariableHandle *>(pHandle)->SetFast(&interfaceId);
        else if (reference.type == AemsDef::INTERFACETYPE_CLASS)
            static_cast<Csis::ClassHandle *>(pHandle)->SetFast(&interfaceId);
        else
            static_cast<Csis::FunctionHandle *>(pHandle)->SetFast(&interfaceId);
    }

    AemsDef::Module *pModule = reinterpret_cast<AemsDef::Module *>(reinterpret_cast<char *>(pModuleBank) + pModuleBank->moduleoffset);
    for (int i = 0; i < pModuleBank->nummodules; ++i)
    {
        pModule->constructorClient.pClientData = pModule;
        pModule->constructorClient.pClientFunc = SNDAEMSI_CreateModuleInstance;
        pModule->pcode = reinterpret_cast<char *>(pModuleBank) + reinterpret_cast<int>(pModule->pcode);
        pModule->pdata = reinterpret_cast<char *>(pModuleBank) + reinterpret_cast<int>(pModule->pdata);
        Csis::Class::SubscribeConstructorFast(&pModule->classHandle, &pModule->constructorClient);

        // Each player of the module data plays from this bank.
        const int *pPlayerOffset = reinterpret_cast<const int *>(pModule + 1);
        for (int player = 0; player < pModule->numPlayers; ++player)
        {
            AemsDef::PLAYERSTATE *pPlayerState = reinterpret_cast<AemsDef::PLAYERSTATE *>(static_cast<char *>(pModule->pdata) + *pPlayerOffset++);
            pPlayerState->settings.pModuleBank = pModuleBank;
        }

        pModule = GetNextModule(pModule);
    }

    if (streamfilename && *streamfilename)
    {
        pModuleBank->streamfilepath = static_cast<char *>(SNDMEMI_alloc("AEMS Stream File Path", static_cast<int>(strlen(streamfilename) + 1)));
        strcpy(pModuleBank->streamfilepath, streamfilename);
        pModuleBank->streamfileoffset = streamfileoffset;
    }
    else
    {
        pModuleBank->streamfilepath = 0;
    }

    if (firstModuleBank)
    {
        sndaems.variabletimerclient.pClientFunc = SNDAEMSI_timerupdate;
        Snd9::Util::AddVariableTimerClient(&sndaems.variabletimerclient);
    }

    rw::audio::core::System::GetInstance()->Unlock();
}

/**
  \brief Variable timer client of AEMS: runs every module instance's bytecode.
*/
// 0x8312A288
void SNDAEMSI_timerupdate(void *)
{
    CListDNode *pNode = sndaems.timerclient.GetHead();
    while (pNode)
    {
        CListDNode *pNext = pNode->GetNext();

        AemsDef::TIMERCLIENT *pTimerClient = reinterpret_cast<AemsDef::TIMERCLIENT *>(pNode);
        Snd9::InterpretModule(pTimerClient->pclientfn, pTimerClient->pclientdata);

        pNode = pNext;
    }
}

/**
  \brief Runs a module's bytecode on a module instance's data. Each instruction is a component type, a route
         count and two pad bytes, then the routes (source, destination: offsets from the component's data, or
         the source kRouteOutput for the component's output), then the size of the component's data; the type
         kEndOfModule ends the module.
  \param pCode  The module's bytecode.
  \param pData  The instance data, starting at the first component.
*/
// 0x8312A110
void Snd9::InterpretModule(void *pCode, void *pData)
{
    const unsigned char *pInstruction = static_cast<const unsigned char *>(pCode);
    char *pComponent = static_cast<char *>(pData);

    while (pInstruction[0] != kEndOfModule)
    {
        int output = reinterpret_cast<int (*)(void *)>(sndaemsfuncs[pInstruction[0]])(pComponent);

        const int *pRoute = reinterpret_cast<const int *>(pInstruction + 4);
        for (int i = 0; i < pInstruction[1]; ++i, pRoute += 2)
        {
            int *pDestination = reinterpret_cast<int *>(pComponent + pRoute[1]);
            if (pRoute[0] == kRouteOutput)
                *pDestination = output;
            else
                *pDestination = *reinterpret_cast<int *>(pComponent + pRoute[0]);
        }

        pComponent += pRoute[0];
        pInstruction = reinterpret_cast<const unsigned char *>(pRoute + 1);
    }
}
