// port/online/hub/settings.h - online-config.json, the online play settings in the settings folder (beside input.ini):
// "nickname", the player's online name, and "server", the server to sign in to (docs/online/README.md).
#ifndef SK8ONLINE_SETTINGS_H
#define SK8ONLINE_SETTINGS_H

#include <string>

namespace Sk8Online {

// The most characters of an online name (sk1net::protocol::NICKNAME_CHARACTERS).
const unsigned int kNameCharacters = 16;

// online-config.json's keys.
extern const char *const kSettingNickname;
extern const char *const kSettingServer;

// The key's text in online-config.json, empty without one. The file is read once, and made (with both keys, empty) when
// it is missing.
std::string OnlineSetting(const char *key);

// Sets the key's text, in this run and in online-config.json, which keeps its other members. False when the file cannot
// be written.
bool SetOnlineSetting(const char *key, const std::string &value);

// A name the server takes at sign-in: 1 to kNameCharacters letters, digits, spaces, -, _ and ', at least one of them a
// letter or a digit, no space at either end (sk1net::protocol::valid_nickname).
bool ValidName(const std::string &name);

// What was typed, without the spaces at its ends.
std::string TrimName(const char *text);

// The name the player signs in with: online-config.json's, empty while the player has not chosen one the server takes
// (the sign-in asks for it, game/name.cpp).
std::string OnlineName();

} // namespace Sk8Online

#endif // SK8ONLINE_SETTINGS_H
