// Video mode (graphics lane): the XDK's XGetVideoMode for the PC build.
//
// The Xbox reports the dashboard's output mode; the renderer and XBox2GraphicsMan size the back
// buffer from it. On PC that size is the render size of the video settings (sk8pc::GetRenderSize:
// the window's size, a render scale, a forced aspect or an explicit size; docs/video_settings.md).
// Widescreen = an aspect of 1.5 or more (16:10 and wider; 4:3 and 5:4 get the game's 4:3 layout).
// Progressive, high definition, 60 Hz. The window size is independent (the final pass scales).
#include <xtl.h>
#include <string.h>

#include "sk8pc/window.h"

VOID WINAPI XGetVideoMode(PXVIDEO_MODE pVideoMode)
{
    if (pVideoMode == NULL)
        return;
    unsigned width = 1280, height = 720;
    sk8pc::GetRenderSize(&width, &height);
    memset(pVideoMode, 0, sizeof(*pVideoMode));
    pVideoMode->dwDisplayWidth = width;
    pVideoMode->dwDisplayHeight = height;
    pVideoMode->fIsInterlaced = FALSE;
    pVideoMode->fIsWideScreen = width * 2 >= height * 3 ? TRUE : FALSE;
    pVideoMode->fIsHiDef = TRUE;
    pVideoMode->RefreshRate = 60.0f;
    pVideoMode->VideoStandard = XC_VIDEO_STANDARD_NTSC_M;
}
