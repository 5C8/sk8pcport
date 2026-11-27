// mods/offboard/convert/ob_pcfmt.h - Xbox (big-endian) -> PC conversion of the OffBoard data files, with Skate1PC's
// own format converters plus the mod's additions (pcfmt.cmake). Each call also runs the format's verifier.
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace offboard_conv {

// The animation database (.abin) -> PC. False + why when the converter or its verifier refuses it.
bool pc_abin(const std::string& name, const std::vector<uint8_t>& xbox, std::vector<uint8_t>* pc, std::string* why);
// A vault pair: `vlt` / `bin` are offboard.vlt / offboard.bin (Xbox); the result is the PC file of `which`
// ("vlt" or "bin"; the converter reads the other file of the pair as its sibling).
bool pc_vault(const std::vector<uint8_t>& vlt, const std::vector<uint8_t>& bin, const char* which, std::vector<uint8_t>* pc,
              std::string* why);

} // namespace offboard_conv
