// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Juice debug lines and texts (added by the AddDebugLine/AddDebugText commands, drawn by the presentation
/// thread) and the lists of the rails, entities and geometry holes the Juice queries found.

#include "juicedata.h"

#include "render/font/font.h"
#include "render/font/fontmanager.h"
#include "render/graphicsman.h"
#include "render/renderman.h"
#include "render/simpledraw.h"

namespace Juice {
namespace Scripting {

const unsigned int JuiceDebugLines::MAXCOUNT = 30;
const unsigned int JuiceDebugTexts::MAXSTR = 128;
const unsigned int JuiceDebugTexts::MAXCOUNT = 30;
const unsigned int JuiceRails::MAXCOUNT = 30;
const unsigned int JuiceEntities::MAXCOUNT = 30;
const unsigned int JuiceGeometryHoles::MAXCOUNT = 1;

/// Draws the debug lines and texts when drawing is enabled.
// 0x82AB9328
void JuiceDebugDraw::Draw() const
{
    if (mEnableDraw)
    {
        mJuiceDebugLines.Draw();
        mJuiceDebugTexts.Draw();
    }
}

/**
  \brief Adds a debug line; after MAXCOUNT lines the first ones are overwritten.
  \param headPos  The line's head.
  \param tailPos  Its tail.
  \param fill     Its colour (JuiceUtility::GetColor).
*/
// 0x82A9DD98
void JuiceDebugLines::Add(rw::math::vpu::Vector3 headPos, rw::math::vpu::Vector3 tailPos, int fill)
{
    if (mCount > MAXCOUNT - 1)
        mCount = 0;
    mObject[mCount] = JuiceDebugLine(headPos, tailPos, fill);
    ++mCount;
}

/// Draws the lines in the game view.
// 0x82AB5280
void JuiceDebugLines::Draw() const
{
    Sk8::Render::GfxMan->SetCurrentCameraIndex(Sk8::Render::CAMERAIDX_GAMEVIEWPORT1);
    int count = Count();
    for (int i = 0; i < count; ++i)
    {
        Sk8::Render::SimpleDraw::Line line(rw::math::vpu::Vector4(mObject[i].mHeadPos, 1.0f), rw::math::vpu::Vector4(mObject[i].mTailPos, 1.0f),
                                           mObject[i].mFillColor);
        line.Draw();
    }
}

/**
  \brief Adds a debug text; after MAXCOUNT texts the first ones are overwritten.
  \param x, y  The screen position.
  \param text  The text (up to MAXSTR - 1 characters).
  \param fill  Its colour (JuiceUtility::GetColor).
*/
// 0x82A9DE70
void JuiceDebugTexts::Add(int x, int y, const char *text, int fill)
{
    if (mCount > MAXCOUNT - 1)
        mCount = 0;
    mObject[mCount] = JuiceDebugText(x, y, text, fill);
    ++mCount;
}

/// Draws the texts on the screen with the debug font (as shipped, each text is the format string).
// 0x82AB5398
void JuiceDebugTexts::Draw() const
{
    Sk8::Render::GfxMan->SetCurrentCameraIndex(Sk8::Render::CAMERAIDX_ORTHO_SCREENSPACE);
    int count = Count();
    Sk8::Render::cFont *font = Sk8::Render::GfxMan->fontMan->GetDebugFont();
    font->SetDrawShadow(true);
    for (int i = 0; i < count; ++i)
    {
        font->SetColor(mObject[i].mFillColor);
        font->Printf(static_cast<float>(mObject[i].mX), static_cast<float>(mObject[i].mY), mObject[i].mText);
    }
    font->SetDrawShadow(false);
}

/// Adds a rail (ignored when MAXCOUNT rails are stored).
// 0x82A9DFD0
void JuiceRails::Add(rw::math::vpu::Vector3 headPos, rw::math::vpu::Vector3 tailPos)
{
    if (mCount < MAXCOUNT)
    {
        mObject[mCount].Set(headPos, tailPos);
        ++mCount;
    }
}

/// A stored rail, or NULL for an index out of range.
// 0x82A91158
const JuiceRails::JuiceRail *JuiceRails::Get(unsigned int index) const
{
    if (index < mCount)
        return &mObject[index];
    return NULL;
}

/// Adds an entity (ignored when MAXCOUNT entities are stored).
// 0x82A9E058
void JuiceEntities::Add(rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 dir, int id, int type)
{
    if (mCount < MAXCOUNT)
    {
        mObject[mCount].Set(pos, dir, id, type);
        ++mCount;
    }
}

/// A stored entity, or NULL for an index out of range.
// 0x82A91188
const JuiceEntities::JuiceEntity *JuiceEntities::Get(unsigned int index) const
{
    if (index < mCount)
        return &mObject[index];
    return NULL;
}

/// Stores the hole (ignored when one is stored).
// 0x82A9E0F8
void JuiceGeometryHoles::Add(rw::math::vpu::Vector3 pos)
{
    if (mCount < MAXCOUNT)
    {
        mObject[mCount].Set(pos);
        ++mCount;
    }
}

/// The stored hole, or NULL for an index out of range.
// 0x82A911C0
const JuiceGeometryHoles::JuiceGeometryHole *JuiceGeometryHoles::Get(unsigned int index) const
{
    if (index < mCount)
        return &mObject[index];
    return NULL;
}

} // namespace Scripting
} // namespace Juice
