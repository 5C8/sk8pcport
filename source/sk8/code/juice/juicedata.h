// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The data of the Juice script commands: debug lines and texts the presentation thread draws, and the rails,
/// entities and geometry holes found for the rail, entity and hole queries.

#ifndef JUICE_JUICEDATA_H
#define JUICE_JUICEDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/stdc/string.h"
#include "rw/math/vpu/vector3.h"
#include "xcore/impl/colour.h"

namespace Juice {
namespace Scripting {

/// The colours of the debug lines and texts (the fill value of AddDebugLine/AddDebugText).
class JuiceUtility
{
public:
    /// The colour of a fill value: 0 red, 1 blue, 2 purple, 3 green, 4 orange, 6 white, 7 gray, others black.
    // 0x82A9DA10
    static const xcore::tRGBA GetColor(int index)
    {
        switch (index)
        {
        case 0:
            return xcore::tRGBA::kRed;
        case 1:
            return xcore::tRGBA::kBlue;
        case 2:
            return xcore::tRGBA::kPurple;
        case 3:
            return xcore::tRGBA::kGreen;
        case 4:
            return xcore::tRGBA::kOrange;
        case 6:
            return xcore::tRGBA::kWhite;
        case 7:
            return xcore::tRGBA::kGray;
        default:
            return xcore::tRGBA::kBlack;
        }
    }
};

/// Base of the fixed-size object lists: the number of objects in use.
class JuiceObjectContainer
{
protected:
    unsigned int mCount;

public:
    // 0x82A90A58
    void Clear()
    {
        mCount = 0;
    }

    // 0x82A90A68
    const int Count() const
    {
        return mCount;
    }
};

/// The debug lines (up to 30; the 31st starts over at the first).
class JuiceDebugLines : public JuiceObjectContainer
{
public:
    /// A line from head to tail in a colour.
    class JuiceDebugLine
    {
    public:
        rw::math::vpu::Vector3 mHeadPos;
        rw::math::vpu::Vector3 mTailPos;
        xcore::tRGBA mFillColor;

        // 0x82A9DB28
        JuiceDebugLine(rw::math::vpu::Vector3 headPos, rw::math::vpu::Vector3 tailPos, int fill)
        {
            mHeadPos = rw::math::vpu::Vector3(headPos.GetX(), headPos.GetY(), headPos.GetZ());
            mTailPos = rw::math::vpu::Vector3(tailPos.GetX(), tailPos.GetY(), tailPos.GetZ());
            mFillColor = JuiceUtility::GetColor(fill);
        }

        // 0x82BF3228
        JuiceDebugLine()
        {
            mHeadPos = rw::math::vpu::Vector3(-1.0f, -1.0f, -1.0f);
            mTailPos = rw::math::vpu::Vector3(-1.0f, -1.0f, -1.0f);
            mFillColor = xcore::tRGBA::kBlack;
        }
    };

private:
    static const unsigned int MAXCOUNT;
    JuiceDebugLines::JuiceDebugLine mObject[30];

public:
    void Add(rw::math::vpu::Vector3 headPos, rw::math::vpu::Vector3 tailPos, int fill);

    void Draw() const;
};

/// The debug texts (up to 30; the 31st starts over at the first).
class JuiceDebugTexts : public JuiceObjectContainer
{
public:
    /// A text at a screen position in a colour.
    class JuiceDebugText
    {
    public:
        int mX;
        int mY;
        char mText[128];
        xcore::tRGBA mFillColor;

        // 0x82A9DC00
        JuiceDebugText(int x, int y, const char *text, int fill)
        {
            mX = x;
            mY = y;
            mFillColor = JuiceUtility::GetColor(fill);
            rw::core::stdc::StringnCopy(mText, text, sizeof(mText));
        }

        // 0x82BF32D8
        JuiceDebugText()
        {
            mX = 0;
            mY = 0;
            mFillColor = xcore::tRGBA::kBlack;
            rw::core::stdc::MemFill8(mText, 0, sizeof(mText));
        }
    };

    static const unsigned int MAXSTR;
private:
    static const unsigned int MAXCOUNT;
    JuiceDebugTexts::JuiceDebugText mObject[30];

public:
    void Add(int x, int y, const char *text, int fill);

    void Draw() const;
};

/// The debug lines and texts, and whether they are drawn.
class JuiceDebugDraw
{
    bool mEnableDraw;
    JuiceDebugLines mJuiceDebugLines;
    JuiceDebugTexts mJuiceDebugTexts;

public:
    // 0x82BF8780
    JuiceDebugDraw()
        : mEnableDraw(false)
        , mJuiceDebugLines()
        , mJuiceDebugTexts()
    {
    }

    void Draw() const;

    bool GetEnableDebugDraw();

    // 0x82E482B0
    void SetEnableDebugDraw(bool enable)
    {
        mEnableDraw = enable;
    }

    // 0x82E482C0
    JuiceDebugLines *GetJuiceDebugLines()
    {
        return &mJuiceDebugLines;
    }

    // 0x82E482D0
    JuiceDebugTexts *GetJuiceDebugTexts()
    {
        return &mJuiceDebugTexts;
    }
};

/// The entities GetNumEntities found (up to 30).
class JuiceEntities : public JuiceObjectContainer
{
public:
    /// An entity's position, direction, id and type (eJuiceEntityType).
    class JuiceEntity
    {
    public:
        rw::math::vpu::Vector3 mPos;
        rw::math::vpu::Vector3 mDir;
        int mID;
        int mType;

        JuiceEntity(rw::math::vpu::Vector3, rw::math::vpu::Vector3, int, int);

        // 0x82BEA2A0
        JuiceEntity()
            : mPos(-1.0f, -1.0f, -1.0f)
        {
        }

        // 0x82A9DCE8
        void Set(rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 dir, int id, int type)
        {
            mPos = rw::math::vpu::Vector3(pos.GetX(), pos.GetY(), pos.GetZ());
            mID = id;
            mType = type;
            mDir = rw::math::vpu::Vector3(dir.GetX(), dir.GetY(), dir.GetZ());
        }
    };

private:
    static const unsigned int MAXCOUNT;
    JuiceEntities::JuiceEntity mObject[30];

public:
    void Add(rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 dir, int id, int type);

    const JuiceEntities::JuiceEntity *Get(unsigned int index) const;
};

/// The geometry hole GetNumHoles found (one).
class JuiceGeometryHoles : public JuiceObjectContainer
{
public:
    /// A hole's position.
    class JuiceGeometryHole
    {
    public:
        rw::math::vpu::Vector3 mPos;

        JuiceGeometryHole(rw::math::vpu::Vector3);

        // 0x82BEA2E0
        JuiceGeometryHole()
            : mPos(-1.0f, -1.0f, -1.0f)
        {
        }

        // 0x82A9DD38
        void Set(rw::math::vpu::Vector3 pos)
        {
            mPos = rw::math::vpu::Vector3(pos.GetX(), pos.GetY(), pos.GetZ());
        }
    };

private:
    static const unsigned int MAXCOUNT;
    JuiceGeometryHoles::JuiceGeometryHole mObject[1];

public:
    void Add(rw::math::vpu::Vector3 pos);

    const JuiceGeometryHoles::JuiceGeometryHole *Get(unsigned int index) const;
};

/// The rails GetNumRails found (up to 30).
class JuiceRails : public JuiceObjectContainer
{
public:
    /// A rail from head to tail.
    class JuiceRail
    {
    public:
        rw::math::vpu::Vector3 mHeadPos;
        rw::math::vpu::Vector3 mTailPos;

        JuiceRail(rw::math::vpu::Vector3, rw::math::vpu::Vector3);

        // 0x82BEA230
        JuiceRail()
            : mHeadPos(-1.0f, -1.0f, -1.0f)
            , mTailPos(-1.0f, -1.0f, -1.0f)
        {
        }

        // 0x82A9DCA0
        void Set(rw::math::vpu::Vector3 headPos, rw::math::vpu::Vector3 tailPos)
        {
            mHeadPos = rw::math::vpu::Vector3(headPos.GetX(), headPos.GetY(), headPos.GetZ());
            mTailPos = rw::math::vpu::Vector3(tailPos.GetX(), tailPos.GetY(), tailPos.GetZ());
        }
    };

private:
    static const unsigned int MAXCOUNT;
    JuiceRails::JuiceRail mObject[30];

public:
    void Add(rw::math::vpu::Vector3 headPos, rw::math::vpu::Vector3 tailPos);

    const JuiceRails::JuiceRail *Get(unsigned int index) const;
};

/// The rails, entities and geometry holes of the Juice queries.
class JuiceObjects
{
    JuiceRails mJuiceRails;
    JuiceEntities mJuiceEntities;
    JuiceGeometryHoles mJuiceGeometryHoles;

public:
    // 0x82BF3508
    JuiceObjects()
    {
    }

    // 0x82A90A78
    JuiceRails *GetJuiceRails()
    {
        return &mJuiceRails;
    }

    // 0x82A90A80
    JuiceEntities *GetJuiceEntities()
    {
        return &mJuiceEntities;
    }

    // 0x82A90A90
    JuiceGeometryHoles *GetJuiceGeometryHoles()
    {
        return &mJuiceGeometryHoles;
    }
};

/// Debug colours (only the first is named in the PDB; see JuiceUtility::GetColor).
enum eJuiceColor
{
    eJuiceColor_Red = 0,
};

/// Entity types of the entity query.
enum eJuiceEntityType
{
    eJuiceEntityType_Pedestrian = 0,
    eJuiceEntityType_Vehicle = 1,
    eJuiceEntityType_Prop = 2,
};

} // namespace Scripting
} // namespace Juice

#endif // JUICE_JUICEDATA_H
