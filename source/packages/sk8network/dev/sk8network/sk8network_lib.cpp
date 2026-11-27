// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The sk8network library's bulk-build unit (sk8network_lib.obj): compiles the package's .cpp files as
/// one translation unit.

// The original is packages\sk8network\dev\sk8network\sk8network_lib.cpp (PDB). It sat next to the
// sources and included them by names relative to that directory: the binary's __FILE__ strings read
// ...\sk8network\NetAttributes.cpp and ...\sk8network\util/ByteStream.cpp (here they resolve through
// the packages\sk8network\dev\sk8network include root). The include order is the one the binary
// shows (function addresses, string literal order in .rdata; Rewrite\bulkunits.tsv).
#include "NetAttributes.cpp"
#include "NetChallenge.cpp"
#include "netversion.cpp"
#include "NetMemory.cpp"
#include "NetContent.cpp"
#include "NetMessages.cpp"
#include "Util/ByteStream.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x833B3018: Sk8::Net::Message::Message (compiler-generated)
// 0x833B30C0: Sk8::Net::Message_Broadcasted::~Message_Broadcasted (compiler-generated)
// 0x833B31B0: Sk8::Net::Message_GameLoadDone::~Message_GameLoadDone (compiler-generated)
// 0x833B3228: Sk8::Net::Message_GameRequest::~Message_GameRequest (compiler-generated)
// 0x833B3298: Sk8::Net::Message_GameAttributes::~Message_GameAttributes (compiler-generated)
// 0x833B3320: Sk8::Net::Message_GameResults::~Message_GameResults (compiler-generated)
// 0x833B3390: Sk8::Net::Message_GameComplete::~Message_GameComplete (compiler-generated)
// 0x833B3400: Sk8::Net::Message_GameAllPlayersComplete::~Message_GameAllPlayersComplete (compiler-generated)
// 0x833B3470: Sk8::Net::Message_GameTimersData::~Message_GameTimersData (compiler-generated)
// 0x833B34E0: Sk8::Net::Message_GameExitPostChallenge::~Message_GameExitPostChallenge (compiler-generated)
// 0x833B3550: Sk8::Net::Message_GameLoadRequest::~Message_GameLoadRequest (compiler-generated)
// 0x833B35C0: Sk8::Net::Message_GameResetAttributes::~Message_GameResetAttributes (compiler-generated)
// 0x833B3630: Sk8::Net::Message_GameRequestReset::~Message_GameRequestReset (compiler-generated)
// 0x833B36B0: Sk8::Net::Message_GameRequestChange::~Message_GameRequestChange (compiler-generated)
// 0x833B3738: Sk8::Net::Message_GameChange::~Message_GameChange (compiler-generated)
// 0x833B37B0: Sk8::Net::Message_GameRemovePlayer::~Message_GameRemovePlayer (compiler-generated)
// 0x833B3828: Sk8::Net::Message_GameRecipeRequest::~Message_GameRecipeRequest (compiler-generated)
// 0x833B38A8: Sk8::Net::Message_GameRecipeHead::~Message_GameRecipeHead (compiler-generated)
// 0x833B3928: Sk8::Net::Message_GameRecipeData::~Message_GameRecipeData (compiler-generated)
// 0x833B39A0: Sk8::Net::Message_GameQOSInfo::~Message_GameQOSInfo (compiler-generated)
// 0x833B3A20: Sk8::Net::Message_UploadMetaData::~Message_UploadMetaData (compiler-generated)
// 0x833B3A98: Sk8::Net::Message_UploadStart::~Message_UploadStart (compiler-generated)
// 0x833B3B10: Sk8::Net::Message_UploadBatch::~Message_UploadBatch (compiler-generated)
// 0x833B3B90: Sk8::Net::Message_UploadChunk::~Message_UploadChunk (compiler-generated)
// 0x833B3C08: Sk8::Net::Message_UploadResponse::~Message_UploadResponse (compiler-generated)
// 0x833B3C78: Sk8::Net::Message_AdidasKeyRequest::~Message_AdidasKeyRequest (compiler-generated)
// 0x833B3DF8: Sk8::Net::Message_GameFinalResults::~Message_GameFinalResults (compiler-generated)
// 0x833B4FD8: Sk8::Net::Message_Broadcast::~Message_Broadcast (compiler-generated)
// 0x833B5DB0: Sk8::Net::Message_GameReset::~Message_GameReset (compiler-generated)
// 0x833B6F40: Sk8::Net::Message_UploadComplete::~Message_UploadComplete (compiler-generated)
// 0x833B7048: Sk8::Net::Message_AdidasKeyResult::~Message_AdidasKeyResult (compiler-generated)
// 0x833B78A0: Sk8::Net::Message_GameSync::~Message_GameSync (compiler-generated)
// The unit's other compiler output: the scalar/vector deleting destructors of these message
// classes.
