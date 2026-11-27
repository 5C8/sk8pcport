// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE widescreen marker widget: marks the edges of the 640x480 frame.

#ifndef ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETWIDESCRMARKER_H
#define ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETWIDESCRMARKER_H

#if defined _MSC_VER
    #pragma once
#endif

/// Widescreen marker of the ICE editor: two 2-pixel black bars just outside the left and right edges
/// of the 640x480 frame (x -2..0 and 640..642), marking where the frame ends on a wide screen.
class ICEWidgetWideScrMarker
{
public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    // 0x839460C8
    void Render();
};

#endif // ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETWIDESCRMARKER_H
