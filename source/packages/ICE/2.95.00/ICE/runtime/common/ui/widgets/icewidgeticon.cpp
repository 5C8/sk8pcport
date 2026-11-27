// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE icon widget: a named, textured rectangle of the ICE editor's on-screen widgets.

#include "icewidgeticon.h"

#include "ICE/runtime/common/icecameramover.h"
#include "ICE/runtime/common/icecolor.h"
#include "ICE/runtime/common/interfaces/iicerender.h"

/**
  \brief An empty, solid-filled icon at the origin with no size.
*/
// 0x83945F30
ICEWidgetIcon::ICEWidgetIcon()
: mTexture(ICE::eSolid),
  mX(0.0f)
{
    mY = 0.0f;
    mWidth = 0.0f;
    mHeight = 0.0f;
    ICE::StrCpy(mName, "");
}

/**
  \brief Places the icon and sets its texture and name.
  \param x        Left edge on screen.
  \param y        Top edge on screen.
  \param width    Width on screen.
  \param height   Height on screen.
  \param texture  ICE::Texture to draw it with.
  \param name     Name shown on the icon (truncated to 7 characters).
*/
// 0x83945F78
void ICEWidgetIcon::Init(float x, float y, float width, float height, int texture, const char *name)
{
    mX = x;
    mTexture = texture;
    mY = y;
    mWidth = width;
    mHeight = height;
    strncpy(mName, name, 7u);
    mName[7] = 0;
}

/**
  \brief Changes the icon's texture and name.
  \param texture  ICE::Texture to draw it with.
  \param name     Name shown on the icon (truncated to 7 characters).
*/
// 0x83945FD0
void ICEWidgetIcon::SetTexture(int texture, const char *name)
{
    mTexture = texture;
    strncpy(mName, name, 7u);
    mName[7] = 0;
}

/**
  \brief Prints the icon's name, right aligned in its rectangle, with a shadow.
*/
// 0x83946018
void ICEWidgetIcon::Render()
{
    float x = mWidth + mX - TheICERenderer->ScrStrLen(mName);
    TheICERenderer->ScrShadowPrintf(
        (int)x,
        (int)(mHeight * 0.25f + mY),
        &White,
        &Black,
        mName);
}
