// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AEMS data definitions: the layout of an AEMS module bank (the modules a sound designer built in the AEMS
/// tool, their bytecode and data, the Csis interfaces they connect to and the sample bank they play) and the
/// state record of every AEMS component that SNDAEMSI_update* functions run on.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name and the
/// types come from the Skate 2 PDB (rwaudiocore 4.04.00, source\9\extern\aemsdef.h); every offset the 3.02.00
/// code reads was checked against the Skate 1 assembly. Where 3.02.00 differs it is noted (SAMPLEGROUP); types
/// no 3.02.00 code uses are not reproduced.

#ifndef AEMSDEF_H
#define AEMSDEF_H

#if defined _MSC_VER
    #pragma once
#endif

#include "csis/csis.h"
#include "../cmn/slinklist.h"

namespace AemsDef {

//
// Module bank format.
//

/// Kind of Csis interface an InterfaceReference resolves.
enum InterfaceType
{
    INTERFACETYPE_GLOBALVARIABLE = 0,
    INTERFACETYPE_CLASS = 1,
    INTERFACETYPE_FUNCTION = 2,
};

/// One Csis interface a module bank uses: where its handle sits in the bank and where its ID (CRCs and name)
/// sits in the bank image.
struct InterfaceReference
{
    int handleOffset;
    int IDOffset;
    unsigned char type;
    char pad[3];
};

/// The bank's interface references.
struct InterfaceFixupHeader
{
    int numFixups;
    AemsDef::InterfaceReference reference[1];
};

/// Offsets of the words in the bank that hold an index into sndaemsfuncs, resolved to a branch displacement.
struct FUNCFIXUPHEADER
{
    int numfixups;
    unsigned int fixup[1];
};

/// Offsets of the words in the bank that hold a bank offset, relocated to an address.
struct STATICDATAFIXUPHEADER
{
    int numfixups;
    unsigned int fixup[1];
};

/// Range a Csis parameter is clamped to.
struct ParameterClampDesc
{
    int minVal;
    int maxVal;
};

/// Timer client of a module instance: SNDAEMSI_timerupdate runs pclientfn's bytecode on pclientdata.
struct TIMERCLIENT
{
    CListDNode ln;
    void *pclientfn;
    void *pclientdata;
};

/// Header of a module instance (in its module's moduleInstance list); the instance's data follows it.
struct MODULEINSTANCE
{
    CListDNode ln;
    AemsDef::TIMERCLIENT timerclient;
};

/// An AEMS module: a Csis class whose instances run the module's bytecode. Followed in the bank by one offset
/// (into the instance data) per player and per class controller.
struct Module
{
    int id;
    Csis::ClassHandle classHandle;
    Csis::ClassConstructorClient constructorClient;
    short curinstances;
    short maxinstances;
    unsigned short numGlobals;
    unsigned short numFunctions;
    unsigned char numPlayers;
    unsigned char classDestructorPresent;
    unsigned char classDataPresent;
    unsigned char numClassControllers;
    void *pcode;
    void *pdata;
    int datasize;
    int destroydataoffset;
    CListDStack moduleInstance;
};

/// Header of the sample bank (Snd10 format) inside a module bank; numSamples sample offsets follow it.
struct Snd10SampleBankHeader
{
    unsigned char id[4];
    unsigned char version;
    char pad;
    unsigned short serialNumber;
    int numSamples;
};

/// One sample an AEMS player can play: its number in the sample bank, priority and speaker azimuths, and its
/// offset in the bank's stream file.
struct Snd10SampleEntry
{
    short sampleNum;
    unsigned char priority;
    unsigned char azimuth[5];
    int streamFileOffset;
};

/// Header of tweak data (live tuning) in a module bank.
struct TWEAKHEADER
{
    char id[4];
    unsigned char ver;
    unsigned char platform;
    char pad[2];
    int crc;
    int numcomponents;
};

/// An AEMS module bank: header of the bank image SNDAEMS_addmodulebank adds. Offsets are from the bank start.
struct ModuleBank
{
    char id[4];
    unsigned char ver;
    unsigned char veraimexmajor;
    unsigned char veraimexminor;
    unsigned char veraimexpatch;
    unsigned char platform;
    unsigned char targetType;
    unsigned short nummodules;
    int debugcrc;
    int uniqueid;
    int totalsize;
    int residentsize;
    int moduleoffset;
    int sfxbankoffset;
    int sfxbanksizepadded;
    int midibankoffset;
    int midibanksizepadded;
    int funcfixupoffset;
    int staticdatafixupoffset;
    int interfaceOffset;
    int modulebankhandle;
    AemsDef::Snd10SampleBankHeader *pSnd10SampleBankHeader;
    int midibhandle;
    char *streamfilepath;
    int streamfileoffset;
    CListDNode ln;
    AemsDef::TWEAKHEADER *ptweakheader;
};

//
// Component states. Each SNDAEMSI_update* function gets its component's state and returns the component's
// output; InterpretModule routes outputs into other components' inputs.
//

/// Create: outputs its trigger once.
struct CREATESETTINGS
{
    int triggered;
};

struct CREATESTATE
{
    AemsDef::CREATESETTINGS settings;
};

/// Destroy: destroys the module instance it belongs to when triggered.
struct DESTROYSETTINGS
{
    AemsDef::Module *pModule;
    AemsDef::MODULEINSTANCE *pModuleInstance;
    Csis::Class *pClass;
};

struct DESTROYSTATE
{
    AemsDef::DESTROYSETTINGS settings;
    int triggered;
};

/// Class destructor: triggers when the instance's Csis class is destroyed.
struct ClassDestructorSettings
{
    Csis::ClassDestructorClient client;
    int triggered;
};

struct ClassDestructorState
{
    AemsDef::ClassDestructorSettings settings;
};

/// Class data: outputs the Csis class instance's member data.
struct ClassDataOutputs
{
    int value[1];
};

struct ClassDataSettings
{
    Csis::FunctionClient client;
    unsigned char numOutputs;
    char pad[3];
};

struct ClassDataState
{
    AemsDef::ClassDataSettings settings;
    AemsDef::ClassDataOutputs outputs;
};

/// Global variable: outputs a Csis global variable.
struct GlobalVariableSettings
{
    Csis::GlobalVariableHandle globalVariableHandle;
    Csis::FunctionClient client;
    int globalValue;
};

struct GlobalVariableState
{
    AemsDef::GlobalVariableSettings settings;
};

/// Set global variable: writes its input, clamped, to a Csis global variable when it changes.
struct SetGlobalVariableInputs
{
    int value;
};

struct SetGlobalVariableSettings
{
    Csis::GlobalVariableHandle globalVariableHandle;
    int minValue;
    int maxValue;
    int prevValue;
};

struct SetGlobalVariableState
{
    AemsDef::SetGlobalVariableSettings settings;
    AemsDef::SetGlobalVariableInputs inputs;
};

/// Call function: calls a Csis function with its parameter inputs while triggered. Followed by numParameters
/// ParameterClampDesc when clampParameters is set, then the CallFunctionInputs.
struct CallFunctionInputs
{
    int triggered;
    int parameter[1];
};

struct CallFunctionSettings
{
    Csis::FunctionHandle functionHandle;
    unsigned char clampParameters;
    unsigned char numParameters;
    char pad[2];
};

struct CallFunctionState
{
    AemsDef::CallFunctionSettings settings;
};

/// Control class: creates, updates and releases an instance of a Csis class. Followed by numParameters
/// ParameterClampDesc when clampParameters is set, then the ControlClassInputs.
struct ControlClassInputs
{
    int constructorTriggered;
    int destructorTriggered;
    int parameter[1];
};

struct ControlClassSettings
{
    Csis::ClassHandle classHandle;
    Csis::Class *pClass;
    unsigned char clampParameters;
    unsigned char numParameters;
    char pad[2];
};

struct ControlClassState
{
    AemsDef::ControlClassSettings settings;
};

/// Function: triggers when a Csis function is called and outputs its parameters.
struct FunctionOutputs
{
    int value[1];
};

struct FunctionSettings
{
    Csis::FunctionHandle functionHandle;
    Csis::FunctionClient client;
    unsigned char numParameters;
    unsigned char triggered;
    char pad[2];
};

struct FunctionState
{
    AemsDef::FunctionSettings settings;
    AemsDef::FunctionOutputs outputs;
};

/// Counter: steps between minvalue and maxvalue (wrapping) when triggered, unless override is in range.
struct COUNTERSETTINGS
{
    int minvalue;
    int maxvalue;
    int value;
    signed char direction;
    char pad[3];
};

struct COUNTERSTATE
{
    AemsDef::COUNTERSETTINGS settings;
    int triggered;
    int override;
};

/// Random: a new random number in [minvalue, minvalue + range) when triggered.
struct RANDOMSETTINGS
{
    int minvalue;
    int range;
    int outputcurrent;
};

struct RANDOMSTATE
{
    AemsDef::RANDOMSETTINGS settings;
    int triggered;
};

/// Random shuffle: deals the numbers of a shuffled set without repeats.
struct RANDOMSHUFFLEINPUTS
{
    int triggered;
};

struct RANDOMSHUFFLESETTINGS
{
    unsigned short inputoffset;
    unsigned char sizeofnumbersetentry;
    signed char avoidrepeat;
    int minvalue;
    unsigned short numbersetindex;
    unsigned short range;
    int outputcurrent;
    union
    {
        unsigned char setu8[4];
        unsigned short setu16[2];
    } numberset;
};

struct RANDOMSHUFFLESTATE
{
    AemsDef::RANDOMSHUFFLESETTINGS settings;
};

/// Table: maps its input through a table, interpolating between entries.
struct TABLE
{
    unsigned char sizeofentry;
    char pad[1];
    unsigned short numentries;
    int minvalue;
    int maxvalue;
    float resolution;
    union
    {
        signed char entry8[4];
        short entry16[2];
        int entry32[1];
    } table;
};

struct TABLESETTINGS
{
    AemsDef::TABLE *ptable;
    int previnputvalue;
    int outputvalue;
};

struct TABLESTATE
{
    AemsDef::TABLESETTINGS settings;
    int inputvalue;
};

/// Random weighted: a random number whose odds the table's entry8 weights (percent) give.
struct RANDOMWEIGHTEDSETTINGS
{
    AemsDef::TABLE *ptable;
    int minvalue;
    int range;
    int outputcurrent;
};

struct RANDOMWEIGHTEDSTATE
{
    AemsDef::RANDOMWEIGHTEDSETTINGS settings;
    int triggered;
};

/// Range trigger: triggers once when the input enters [tripgte, triplte]; rearms in [resetgte, resetlte].
struct RANGETRIGSETTINGS
{
    int tripgte;
    int triplte;
    int resetgte;
    int resetlte;
    signed char hastripped;
    signed char output;
    char pad[2];
};

struct RANGETRIGSTATE
{
    AemsDef::RANGETRIGSETTINGS settings;
    int input;
};

/// Delay trigger: triggers delaytime after its trigger input.
struct DELAYTRIGSETTINGS
{
    float curtime;
    signed char output;
    char pad[3];
};

struct DELAYTRIGSTATE
{
    AemsDef::DELAYTRIGSETTINGS settings;
    int triggered;
    int delaytime;
};

/// State generator: outputs the value of the first triggered input.
struct STATEGENINPUTS
{
    int triggered[1];
};

struct STATEGENSETTINGS
{
    unsigned short inputoffset;
    unsigned char numinputs;
    char pad;
    int outputcurrent;
    int outputvalue[1];
};

struct STATEGENSTATE
{
    AemsDef::STATEGENSETTINGS settings;
};

/// Merge trigger: triggers when any input triggers.
struct MERGETRIGSETTINGS
{
    unsigned char numinputs;
    char pad[3];
};

struct MERGETRIGSTATE
{
    AemsDef::MERGETRIGSETTINGS settings;
    int triggered[1];
};

/// Envelope: runs through segments (duration, target value) while its control is on, jumping to the release
/// segment on release.
struct ENVELOPEINPUTS
{
    int control;
};

struct ENVELOPESEGMENT
{
    float duration;
    float targetvalue;
};

struct ENVELOPESETTINGS
{
    unsigned short inputoffset;
    signed char prevcontrol;
    unsigned char cursegment;
    float segmentremaining;
    float delta;
    float outputvalue;
    unsigned char numsegments;
    char pad;
    short releasesegment;
    float initialvalue;
    AemsDef::ENVELOPESEGMENT segment[1];
};

struct ENVELOPESTATE
{
    AemsDef::ENVELOPESETTINGS settings;
};

/// Delay line: outputs its input delayed by delaytime (in timer periods, at most maxslots).
struct DELAYLINEINPUTS
{
    int inputvalue;
    int delaytime;
};

struct DELAYLINESETTINGS
{
    unsigned short inputoffset;
    unsigned short maxslots;
    unsigned short inputslot;
    unsigned short outputslot;
    int prevdelaytime;
    int delayline[1];
};

struct DELAYLINESTATE
{
    AemsDef::DELAYLINESETTINGS settings;
};

/// Multiplexer: outputs the input its control (1-based) selects.
struct MUXSETTINGS
{
    unsigned char numinputs;
    char pad[3];
};

struct MUXSTATE
{
    AemsDef::MUXSETTINGS settings;
    union
    {
        int control;
        int inputvalue[1];
    } u;
};

/// Demultiplexer: routes its value to the output its control (1-based) selects.
struct DEMUXINPUTS
{
    int control;
    int value;
};

struct DEMUXOUTPUTS
{
    int value[1];
};

struct DEMUXSETTINGS
{
    unsigned char numoutputs;
    char pad;
    short prevcontrol;
};

struct DEMUXSTATE
{
    AemsDef::DEMUXSETTINGS settings;
    AemsDef::DEMUXINPUTS inputs;
    AemsDef::DEMUXOUTPUTS outputs;
};

/// Arithmetic components: minimum, maximum, scaled product, sum (of numinputs inputs or of two), difference,
/// product, quotient, remainder, and the clamped sum, difference and product.
struct MINSETTINGS
{
    unsigned char numinputs;
    char pad[3];
};

struct MINSTATE
{
    AemsDef::MINSETTINGS settings;
    int input[1];
};

struct MIN2STATE
{
    int inputa;
    int inputb;
};

struct MAXSETTINGS
{
    unsigned char numinputs;
    char pad[3];
};

struct MAXSTATE
{
    AemsDef::MAXSETTINGS settings;
    int input[1];
};

struct MAX2STATE
{
    int inputa;
    int inputb;
};

struct SCALESETTINGS
{
    unsigned char numinputs;
    char pad[3];
    float scalereciprocal;
};

struct SCALESTATE
{
    AemsDef::SCALESETTINGS settings;
    int input[1];
};

struct SCALE2SETTINGS
{
    float scalereciprocal;
};

struct SCALE2STATE
{
    AemsDef::SCALE2SETTINGS settings;
    int inputa;
    int inputb;
};

struct ADDSETTINGS
{
    unsigned char numinputs;
    char pad[3];
};

struct ADDSTATE
{
    AemsDef::ADDSETTINGS settings;
    int input[1];
};

struct ADD2STATE
{
    int inputa;
    int inputb;
};

struct SUBTRACTSTATE
{
    int inputa;
    int inputb;
};

struct MULTIPLYSTATE
{
    int inputa;
    int inputb;
};

struct DIVIDESTATE
{
    int inputa;
    int inputb;
};

struct MODULOSTATE
{
    int inputa;
    int inputb;
};

struct ADDMAXSETTINGS
{
    unsigned char numinputs;
    char pad[3];
    int maxvalue;
};

struct ADDMAXSTATE
{
    AemsDef::ADDMAXSETTINGS settings;
    int input[1];
};

struct SUBTRACTMINSETTINGS
{
    int minvalue;
};

struct SUBTRACTMINSTATE
{
    AemsDef::SUBTRACTMINSETTINGS settings;
    int inputa;
    int inputb;
};

struct MULTIPLYMAXSETTINGS
{
    int maxvalue;
};

struct MULTIPLYMAXSTATE
{
    AemsDef::MULTIPLYMAXSETTINGS settings;
    int inputa;
    int inputb;
};

/// Ramp: moves towards its target value over its duration (scale in 1/4096 units per timer period).
struct RAMPSETTINGS
{
    float currentvalue;
    float delta;
    int prevtargetvalue;
    int prevduration;
};

struct RAMPSTATE
{
    AemsDef::RAMPSETTINGS settings;
    int duration;
    int scale;
    int targetvalue;
};

/// Oscillator: a sine, square, sawtooth or triangle wave of the given period and amplitude.
struct OSCILLATORSETTINGS
{
    unsigned char waveform;
    char pad[3];
    float percentofcycle;
};

struct OSCILLATORSTATE
{
    AemsDef::OSCILLATORSETTINGS settings;
    int period;
    int amplitude;
};

/// Samples a player chooses from. In 3.02.00 the entries are Snd10SampleEntry (12 bytes; SNDAEMSI_updateplayer
/// checks sampleNum for -1 and PlayerPlay reads priority, azimuths and streamFileOffset from them); 4.04.00
/// has a SAMPLEENTRY union here.
struct SAMPLEGROUP
{
    int numentries;
    AemsDef::Snd10SampleEntry entry[1];
};

/// Player: plays a sample of its group through the IAemsSamplePlayer the sample player factory creates.
/// numinputs PLAYERINPUTSTATE follow it, then PLAYEROUTPUTS (if updateoutputs) and PLAYERUSEROUTPUTS (if
/// numuseroutputs).
struct PLAYERSETTINGS
{
    AemsDef::ModuleBank *pModuleBank;
    AemsDef::SAMPLEGROUP *psamplegroup;
    void *pSamplePlayer;
    signed char prevplaycontrol[2];
    unsigned char numinputs;
    unsigned char updateoutputs;
    signed char sampletype;
    unsigned char numuseroutputs;
    char pad[2];
};

struct PLAYERSTATE
{
    AemsDef::PLAYERSETTINGS settings;
    int sampleselect;
    int playcontrol;
};

/// One player input: its IAemsSamplePlayer::InputSelector, the value last sent and the current value.
struct PLAYERINPUTSETTINGS
{
    unsigned char type;
    char pad[3];
    int prevvalue;
};

struct PLAYERINPUTSTATE
{
    AemsDef::PLAYERINPUTSETTINGS settings;
    int value;
};

/// Player outputs: time left and current time.
struct PLAYEROUTPUTS
{
    int timeleft;
    int timecurr;
};

/// Player user outputs (the sample player's PLAYER_OUTPUT_USER_FIRST..LAST).
struct PLAYERUSEROUTPUTS
{
    enum
    {
        MAX_NUMBER_OF_OUTPUTS = 8,
    };

    int user[8];
};

} // namespace AemsDef

#endif // AEMSDEF_H
