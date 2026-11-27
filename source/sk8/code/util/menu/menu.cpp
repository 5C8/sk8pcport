// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMenu: a debug menu's item list, focus handling and drawing (boxes, scroll arrows).

#include "menu.h"

#include "menusys.h"
#include "receffects/stateman.h"
#include "render/debugobjects.h"
#include "render/postprocessor.h"
#include "render/simpledraw.h"
#include "xcore/impl/rect.h"

#include <stdlib.h>

// Scroll arrows: size, distance from the screen edge, and the arrow head's insets in its box.
static const float kArrowWidth = 22.0f;
static const float kArrowHeight = 15.0f;
static const float kArrowEdgeOffset = 32.0f;
static const float kArrowEdgeBorder = 6.0f;
static const float kArrowTopBorder = 3.0f;
static const float kArrowBotBorder = 4.0f;
static const float kArrowVertWidth = 3.0f;
// Gap kept free above and below a menu that is too tall for the screen (not const in the binary: .data).
static float kScreenGapY = 53.0f;
// The comparison sortItems hands to qsort through _itemcmp.
static int (*compareFn)(const cMenuItem *, const cMenuItem *);

/// Capacity of cMenu::Items (addItem asserts it).
enum { kMaxMenuItems = 90 };

typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;

// #line: the functions with asserts sit on their PDB lines (the asserts pass __LINE__).

// 0x830A0740
cMenu::cMenu()
    : NumItems(0),
      FocusItem(0),
      TopItem(0),
      MenuSys(NULL)
{
}

// 0x830A0770
cMenu::~cMenu()
{
}

/**
  \brief Moves the focus on when the focused item cannot have it.
*/
// 0x830A5F68
#line 24
void cMenu::checkFocus()
{
    XCORE_ASSERT(NumItems > 0 && FocusItem >= 0 && FocusItem < NumItems);
    if (!Items[FocusItem]->canHaveFocus())
        nextFocus();
}

/**
  \brief Moves the focus down to the next item that can have it, wrapping around.
*/
// 0x830A0788
#line 31
void cMenu::nextFocus()
{
    XCORE_ASSERT(NumItems > 0);
    const int oldFocus = FocusItem;

    do
    {
        FocusItem = (FocusItem + 1) % NumItems;
        if (FocusItem == oldFocus)
        {   // back at the start: only the old item can have the focus
            XCORE_ASSERT(Items[FocusItem]->canHaveFocus());
            return;
        }
    } while (!Items[FocusItem]->canHaveFocus());

    Items[oldFocus]->loseFocus();
    Items[FocusItem]->gainFocus(MIGF_FromAbove);
}

/**
  \brief Moves the focus up to the previous item that can have it, wrapping around.
*/
// 0x830A08F8
#line 50
void cMenu::prevFocus()
{
    XCORE_ASSERT(NumItems > 0);
    const int oldFocus = FocusItem;

    do
    {
        FocusItem = (NumItems + FocusItem - 1) % NumItems;
        if (FocusItem == oldFocus)
        {   // back at the start: only the old item can have the focus
            XCORE_ASSERT(Items[FocusItem]->canHaveFocus());
            return;
        }
    } while (!Items[FocusItem]->canHaveFocus());

    Items[oldFocus]->loseFocus();
    Items[FocusItem]->gainFocus(MIGF_FromBelow);
}

/**
  \brief Passes the pad input to the focused item and moves the focus when it asks for that.
  \param inputIndex  The pad input.
  \return            The item's result; MIR_Null when it moved the focus.
*/
// 0x830A6020
#line 69
tMIR cMenu::input(int inputIndex)
{
    XCORE_ASSERT(NumItems > 0);
    checkFocus();

    const tMIR mir = Items[FocusItem]->input(inputIndex);
    switch (mir)
    {
    case MIR_NextItem:
        nextFocus();
        return MIR_Null;
    case MIR_PrevItem:
        prevFocus();
        return MIR_Null;
    default:
        return mir;
    }
}

/**
  \brief Called when an item is selected; the base menu does nothing.
  \return MIR_Null.
*/
// 0x830A0A70
tMIR cMenu::onCommand(cMenuItem *item, int arg)
{
    return MIR_Null;
}

/// Called when an item's value changed; the base menu does nothing.
// 0x830A0A80
void cMenu::onChange(cMenuItem *item)
{
}

/**
  \brief Draws the active items, centred horizontally; a menu too tall for the screen scrolls so
         that the focused item is shown, with arrows above and below when items are hidden.
*/
// 0x830C37F8
#line 104
void cMenu::render()
{
    XCORE_ASSERT(NumItems > 0);

    float totalHeight = 0.0f;
    float maxWidth = 0.0f;
    AutoDepthState depthState(States::ZTestEnable_ZWriteEnable);
    AutoBlendState blendState(States::AlphaBlendDisabled_AlphaTestDisabled);
    xcore::tRect item[kMaxMenuItems];

    // Size every item (inactive ones take no room).
    for (int i = 0; i < NumItems; ++i)
    {
        if (Items[i]->isActive())
        {
            item[i] = Items[i]->preRender();
            totalHeight += item[i].H;
            if (item[i].W > maxWidth)
                maxWidth = item[i].W;
        }
        else
        {
            item[i].W = item[i].H = 0.0f;
        }
    }

    const float x = ((float)MenuSys->getDisplayWidth() - maxWidth) * 0.5f;
    float y;

    if (totalHeight > (float)(MenuSys->getDisplayHeight() + MenuSys->getMenuYOffset()) - kScreenGapY * 2.0f)
    {
        // Too tall: start at the top item, moved so that the items down to the focused one fit.
        if (FocusItem < TopItem)
            TopItem = FocusItem;

        float height = 0.0f;
        for (int i = TopItem; i <= FocusItem; ++i)
            height += item[i].H;

        while (TopItem < FocusItem && height > (float)MenuSys->getDisplayHeight() - kScreenGapY * 2.0f)
            height -= item[TopItem++].H;

        y = kScreenGapY;
    }
    else
    {
        // Everything fits: centre vertically.
        TopItem = 0;
        y = ((float)MenuSys->getDisplayHeight() - totalHeight) * 0.5f;
    }

    // Draw from the top item until one (other than the focused one) would cross the bottom gap.
    int i;
    for (i = TopItem; i < NumItems; ++i)
    {
        if (Items[i]->isActive())
        {
            if (i != FocusItem && y + item[i].H > (float)MenuSys->getDisplayHeight() - kScreenGapY)
                break;

            item[i].X = x;
            item[i].Y = (float)MenuSys->getMenuYOffset() + y;
            item[i].W = maxWidth;
            y += item[i].H;
            Items[i]->render(item[i]);
        }
    }

    if (TopItem != 0)
    {
        renderUpArrow(xcore::tRect(((float)MenuSys->getDisplayWidth() - kArrowWidth) * 0.5f,
                                   (float)MenuSys->getMenuYOffset() + kArrowEdgeOffset, kArrowWidth, kArrowHeight));
    }
    if (i != NumItems)
    {
        renderDownArrow(xcore::tRect(((float)MenuSys->getDisplayWidth() - kArrowWidth) * 0.5f,
                                     (float)(MenuSys->getMenuYOffset() + MenuSys->getDisplayHeight()) - kArrowHeight - kArrowEdgeOffset,
                                     kArrowWidth, kArrowHeight));
    }
}

// 0x830A0A88
void cMenu::preRender()
{
}

// 0x830A0A90
void cMenu::postRender()
{
}

/**
  \brief Draws a rectangle in one colour (a triangle strip at depth z).
  \param rect   The rectangle.
  \param uv     Unused.
  \param color  The colour.
  \param z      Depth of the vertices.
*/
// 0x830C06E8
static void drawRect(const xcore::tRect &rect, const xcore::tRect &uv, const xcore::tRGBA &color, float z)
{
    const rw::math::vpu::Vector4 verts[4] =
    {
        rw::math::vpu::Vector4(rect.X, rect.Y, z, 1.0f),
        rw::math::vpu::Vector4(rect.X + rect.W, rect.Y, z, 1.0f),
        rw::math::vpu::Vector4(rect.X, rect.Y + rect.H, z, 1.0f),
        rw::math::vpu::Vector4(rect.X + rect.W, rect.Y + rect.H, z, 1.0f),
    };
    Sk8::Render::SimpleDraw::TriStrip drawMe(4, verts, color);
    drawMe.Draw();
}

/**
  \brief Draws a box background in a colour (unless switched off by the two statics).
  \param rect   The box.
  \param color  Its colour.
*/
// 0x830C0820
void cMenu::drawBox(const xcore::tRect &rect, const xcore::tRGBA &color)
{
    static bool enable = true;
    static bool drawBackground = true;

    if (enable && drawBackground)
    {
        const xcore::tRect box(rect.X, rect.Y, rect.W, rect.H);
        drawRect(box, box, color, 0.0f);
    }
}

/**
  \brief Draws a box background in the selected or unselected item colour.
  \param rect        The box.
  \param isSelected  Whether to use the selected colour.
*/
// 0x830A0AA0
void cMenu::drawBox(const xcore::tRect &rect, bool isSelected)
{
    drawBox(rect, isSelected ? cMenuItem::kBoxSelectedColor : cMenuItem::kBoxUnselectedColor);
}

/**
  \brief Draws the "more items above" arrow: a box with an upward arrow head (two quads meeting at
         the top centre) in the selected text colour.
  \param rect  The arrow's box.
*/
// 0x830C08B8
void cMenu::renderUpArrow(const xcore::tRect &rect)
{
    drawBox(rect, cMenuItem::kBoxSelectedColor);

    const float left = rect.X + kArrowEdgeBorder;
    const float right = rect.X + rect.W - kArrowEdgeBorder;
    const float middle = rect.W * 0.5f + rect.X;
    const float base = rect.Y + rect.H - kArrowBotBorder;
    // The tip sits kArrowTopBorder below the box top; the binary folds the sum (one 6.0 add).
    const rw::math::vpu::Vector4 verts[6] =
    {
        rw::math::vpu::Vector4(left, base, 0.0f, 1.0f),
        rw::math::vpu::Vector4(left, base - kArrowVertWidth, 0.0f, 1.0f),
        rw::math::vpu::Vector4(middle, rect.Y + (kArrowTopBorder + kArrowVertWidth), 0.0f, 1.0f),
        rw::math::vpu::Vector4(middle, rect.Y + kArrowTopBorder, 0.0f, 1.0f),
        rw::math::vpu::Vector4(right, base, 0.0f, 1.0f),
        rw::math::vpu::Vector4(right, base - kArrowVertWidth, 0.0f, 1.0f),
    };
    Sk8::Render::SimpleDraw::TriStrip drawMe(6, verts, cMenuItem::kTextSelectedColor);
    drawMe.Draw();
}

/**
  \brief Draws the "more items below" arrow: a box with a downward arrow head (two quads meeting at
         the bottom centre) in the selected text colour.
  \param rect  The arrow's box.
*/
// 0x830C0AC8
void cMenu::renderDownArrow(const xcore::tRect &rect)
{
    drawBox(rect, cMenuItem::kBoxSelectedColor);

    const float left = rect.X + kArrowEdgeBorder;
    const float right = rect.X + rect.W - kArrowEdgeBorder;
    const float middle = rect.W * 0.5f + rect.X;
    const float tip = rect.Y + rect.H - kArrowBotBorder;
    const rw::math::vpu::Vector4 verts[6] =
    {
        rw::math::vpu::Vector4(left, rect.Y + kArrowTopBorder, 0.0f, 1.0f),
        rw::math::vpu::Vector4(left, rect.Y + (kArrowTopBorder + kArrowVertWidth), 0.0f, 1.0f),
        rw::math::vpu::Vector4(middle, tip - kArrowVertWidth, 0.0f, 1.0f),
        rw::math::vpu::Vector4(middle, tip, 0.0f, 1.0f),
        rw::math::vpu::Vector4(right, rect.Y + kArrowTopBorder, 0.0f, 1.0f),
        rw::math::vpu::Vector4(right, rect.Y + (kArrowTopBorder + kArrowVertWidth), 0.0f, 1.0f),
    };
    Sk8::Render::SimpleDraw::TriStrip drawMe(6, verts, cMenuItem::kTextSelectedColor);
    drawMe.Draw();
}

/**
  \brief Inserts an item; a shown menu keeps the focus on the same item.
  \param p    The item (its menu becomes this one).
  \param pos  Where to insert it; negative appends it.
*/
// 0x830A0AE0
#line 253
void cMenu::addItem(cMenuItem *p, int pos)
{
    p->Menu = this;

    if (pos < 0)
        pos = NumItems;
    XCORE_ASSERT(pos <= NumItems);

    for (int i = NumItems; i > pos; --i)
        Items[i] = Items[i - 1];
    Items[pos] = p;
    if (MenuSys != NULL && pos <= FocusItem && NumItems != 0)
        ++FocusItem;
    ++NumItems;
    XCORE_ASSERT(NumItems <= kMaxMenuItems);
}

/**
  \brief Removes the item at a position and keeps the focus valid.
  \param pos  The position.
*/
// 0x830A60F8
#line 270
void cMenu::remItem(int pos)
{
    XCORE_ASSERT(pos >= 0 && pos < NumItems);
    for (int i = pos; i < NumItems - 1; ++i)
        Items[i] = Items[i + 1];

    --NumItems;
    if (pos < FocusItem)
        --FocusItem;
    if (FocusItem >= NumItems)
        FocusItem = NumItems - 1;
    if (pos == FocusItem)
        checkFocus();
    if (FocusItem < 0)
        FocusItem = 0;
}

/**
  \brief Removes an item, if it is in the menu.
  \param p  The item.
*/
// 0x830A6238
void cMenu::remItem(cMenuItem *p)
{
    for (int i = 0; i < NumItems; ++i)
    {
        if (Items[i] == p)
        {
            remItem(i);
            return;
        }
    }
}

// 0x830A0C08
void cMenu::remAllItems()
{
    FocusItem = 0;
    NumItems = 0;
}

/// qsort comparison of two item pointers through compareFn.
// 0x830A0C20
static int _itemcmp(const void *v0, const void *v1)
{
    return compareFn(*(const cMenuItem *const *)v0, *(const cMenuItem *const *)v1);
}

/**
  \brief Sorts the items.
  \param compare  Item comparison (qsort style).
*/
// 0x830A6288
void cMenu::sortItems(int (*compare)(const cMenuItem *, const cMenuItem *))
{
    compareFn = compare;
    qsort(Items, NumItems, sizeof(Items[0]), _itemcmp);
    compareFn = NULL;
    checkFocus();
}

/**
  \brief Gives the focus to the item at a position.
  \param item  The position; negative counts from the end.
*/
// 0x830A6308
#line 321
void cMenu::setFocus(int item)
{
    if (item < 0)
        item += NumItems;
    XCORE_ASSERT(item >= 0 && item < NumItems);
    if (item != FocusItem)
    {
        Items[FocusItem]->loseFocus();
        FocusItem = item;
        Items[item]->gainFocus(MIGF_FromOutside);
        checkFocus();
    }
}

/**
  \brief Gives the focus to an item, if it is in the menu.
  \param p  The item.
*/
// 0x830A6400
void cMenu::setFocus(cMenuItem *p)
{
    for (int i = 0; i < NumItems; ++i)
    {
        if (Items[i] == p)
        {
            setFocus(i);
            return;
        }
    }
}

/// The focused position (after moving the focus off an item that cannot have it).
// 0x830A6450
int cMenu::getFocus()
{
    checkFocus();
    return FocusItem;
}

/// The focused item (after moving the focus off an item that cannot have it).
// 0x830A6490
cMenuItem *cMenu::getFocusItem()
{
    checkFocus();
    return Items[FocusItem];
}

/**
  \brief The menu becomes the active one of a menu system: the focused item (clamped) gains the focus.
  \param parent  The menu system.
*/
// 0x830A64E0
#line 358
void cMenu::onGainFocus(cMenuSys *parent)
{
    XCORE_ASSERT(NumItems > 0);

    MenuSys = parent;
    if (FocusItem >= NumItems)
        FocusItem = NumItems - 1;
    Items[FocusItem]->gainFocus(MIGF_FromOutside);
    checkFocus();
}

/// The menu stops being the active one: the focused item loses the focus.
// 0x830A0C40
#line 368
void cMenu::onLoseFocus()
{
    Items[FocusItem]->loseFocus();
    XCORE_ASSERT(MenuSys);
    MenuSys = NULL;
}
