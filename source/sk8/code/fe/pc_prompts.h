// PC port.
/// \file
/// Sk8::FE::PCPrompts: the button prompts follow the controller used last (docs/DECISIONS.md, 2026-11-20).
///
/// The front-end movies are the same on Xbox 360 and PS3 and carry both sets of button art: button_item's
/// SetButtonType attaches "Xbox_<button>" or "PS3_<button>" by _global.PlatformCurrent, which the game sets with
/// FrontEndManager::SetPlatform (the Xbox build's FE / kbPlatformUI debug variable); the loading, press-start, map,
/// party-play, leaderboard and tutorial screens pick their PS3 frames the same way when they open. The PS3 version's
/// texts that name buttons (LB -> L1, "the A button" -> "the cross button", ...) come from
/// port/sk8pc/res/prompts_ps_strings.txt, built into the executable (sk8pc/embedded.h; tools/prompts/make_ps_strings.py
/// builds it from the Xbox and PS3 string tables), and replace the string table's while the PlayStation style is on.
/// The same file holds Xbox rows ("xbox:" language prefix, tools/prompts/make_xbox_strings.py), installed while the
/// Xbox style is on, so the texts follow the pad whichever console's data was imported (PS3 data names PS3 buttons in its
/// own table; docs/DECISIONS.md 2026-11-21).
///
/// A style change (sk8pc::GetPromptStyle) applies at once to the movie's platform, to every button_item on screen
/// (they attach their art again, with the button labels of the new style) and to every text made from then on;
/// texts already on screen keep theirs until their screen makes them again.

#ifndef FE_PC_PROMPTS_H
#define FE_PC_PROMPTS_H

namespace Sk8 {
namespace FE {

class FrontEndManager;

/// Loads the PlayStation texts and installs them in the localizer (FrontEndManager::Initialize).
void PCPromptsInit();

/// The movie's platform id for the current style: 0 Xbox 360, 1 PS3.
int PCPromptsPlatformId();

/// Per front-end update (simulation thread): on a style change, the movie's platform, the texts and the buttons on
/// screen switch. Nothing before the screen templates are registered (RegisterScreenTemplates sets the platform).
void PCPromptsUpdate(FrontEndManager &fe);

} // namespace FE
} // namespace Sk8

#endif // FE_PC_PROMPTS_H
