// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Util::CreateBasicMasteringVoice: creates the standard mastering voice (a SubMix into a Dac).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name is the Skate 2 PDB's (rwaudiocore 4.04.00 source\cmn\createbasicmastervoice.cpp), which fits the
/// bulk unit's alphabetical order (after cpuloadbalancer.cpp, before fastfirengine.cpp). The names of the locals
/// are reconstructions.

#include "rw/audio/core/plugins/dac.h"
#include "rw/audio/core/plugins/submix.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"
#include "rw/audio/core/voice.h"

namespace rw {
namespace audio {
namespace core {

/// Processing stage of the mastering voice, the last one the mixer runs (PROCESSINGSTAGE_MASTERINGVOICE in the
/// rwaudiocore 2.11.00 reference's voice.h).
enum
{
    PROCESSINGSTAGE_MASTERINGVOICE = 255
};

/**
  \brief Registers the SubMix and Dac plug-ins and creates the mastering voice: a 5.1 SubMix named "Master" (the
         system's mastering submix) feeding a Dac, which is set to 5.1 and started.
  \return  The voice's Dac, or NULL when the voice could not be created.
*/
// 0x8318A290
Dac *Util::CreateBasicMasteringVoice()
{
    System *pSystem = System::GetInstance();
    PlugInRegistry *pPlugInRegistry = pSystem->GetPlugInRegistry();

    PlugInDescRunTime *pSubMixHandle = pPlugInRegistry->RegisterPlugInRunTime(SubMix::GetPlugInDescRunTime());
    PlugInDescRunTime *pDacHandle = pPlugInRegistry->RegisterPlugInRunTime(Dac::GetPlugInDescRunTime());

    SubMix::ConstructorParams subMixParams;
    PlugInConfig plugInConfigs[2];
    plugInConfigs[0].plugInHandle = pSubMixHandle;
    plugInConfigs[1].plugInHandle = pDacHandle;
    subMixParams.pName = "Master";
    plugInConfigs[0].pConstructorParams = &subMixParams;
    plugInConfigs[0].outputChannels = 6;
    plugInConfigs[1].pConstructorParams = 0;
    plugInConfigs[1].outputChannels = 0;

    PlugIn **ppCreatedPlugIns;
    if (!Voice::CreateInstance(PROCESSINGSTAGE_MASTERINGVOICE, 2, plugInConfigs, &ppCreatedPlugIns, System::GetInstance()))
        return 0;

    PlugIn **ppPlugIns = ppCreatedPlugIns;
    pSystem->SetMasteringSubMix(ppPlugIns[0]);

    Dac::SetModeParams setModeParams;
    setModeParams.mode = static_cast<float>(Dac::MODE_5POINT1);
    ppPlugIns[1]->Event(Dac::EVENT_SETMODE, &setModeParams);
    ppPlugIns[1]->Event(Dac::EVENT_START, 0);
    return static_cast<Dac *>(ppPlugIns[1]);
}

} // namespace core
} // namespace audio
} // namespace rw
