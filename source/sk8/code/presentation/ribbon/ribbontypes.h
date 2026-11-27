// (c) Electronic Arts. All Rights Reserved.
/// \file ribbontypes.h
/// The visual director's world markers drawn with ribbon entities: arrows, signup markers, boxes and gates.
#ifndef PRESENTATION_RIBBON_RIBBONTYPES_H
#define PRESENTATION_RIBBON_RIBBONTYPES_H
#if defined _MSC_VER
    #pragma once
#endif
#include "generated/attribsys/classes/render_visualtreatments.h"
#include "presentation/visualdirector/vddata.h"
namespace Sk8 {
class RibbonPresEntity;
/// Graffiti arrow pointing at a world position (one ribbon entity, render data from a visual treatment).
class cRibbonArrow
{
protected:
    Attrib::Gen::render_visualtreatments mRenderData;
    Util::PooledString mTechniqueHash;
    float mScaleFactor;
    RibbonPresEntity *mGraffiti;
    bool mEnable;

public:
    cRibbonArrow(const unsigned __int64 &datakey);
    virtual ~cRibbonArrow();
    void SetEnable(bool enable);
    bool IsEnable() { return mEnable; }
    void Update(rw::math::vpu::Vector3 point, float dRealT);
    void AddInstance(pegasus::tInstance *pInstance);
    void Purge();

protected:
    virtual void SetRenderData(RibbonPresEntity *pEntity);
};

/// Challenge signup marker: an arrow whose render data depends on the signup type.
class cRibbonSignup : public cRibbonArrow
{
    VisualDirector::eVD_Signup_Type mSignupType;

public:
    cRibbonSignup(const unsigned __int64 &datakey);

    virtual ~cRibbonSignup();

    /// Selects the marker's look (SetRenderData picks the technique from it).
    void SetSignupType(VisualDirector::eVD_Signup_Type signuptype)
    {
        mSignupType = signuptype;
    }

private:
    virtual void SetRenderData(RibbonPresEntity *pEntity);
};

/// Ribbon box around a visual director box: a graffiti box entity plus up to four post entities.
class cRibbonBox
{
public:
    enum ePostCount
    {
        kPostCount = 4,
    };
    cRibbonBox(const unsigned __int64 &datakey);
    virtual ~cRibbonBox();
    void Purge();
    void SetEnable(bool enable);
    bool IsEnable() { return mEnable; }
    void AddBox(pegasus::tInstance *pInstance);
    void RmvBox();
    void AddPost(pegasus::tInstance *pInstance);
    void RmvPost();
    virtual void Update(const VisualDirector::VD_BoxInfo *boxdata, float dRealT);

protected:
    virtual void SetRenderData(RibbonPresEntity *pEntity);
    rw::math::vpu::Vector3 GetScaleFactor(const rw::math::vpu::Vector3 &boxSize);
    rw::math::vpu::Matrix44 CalculateTransformMatrix(const VisualDirector::VD_BoxInfo *boxdata);

    Attrib::Gen::render_visualtreatments mRenderData;
    rw::math::vpu::Vector3 mBoxSize;
    Util::PooledString mTechniqueHash;
    float mScaleFactor;
    RibbonPresEntity *mGraffiti;
    RibbonPresEntity *mPosts[4];
    unsigned char mPostCount;
    bool mEnable;
};

/// Plain four-post ribbon box.
class cRibbon4PostBox : public cRibbonBox
{
public:
    cRibbon4PostBox(const unsigned __int64 &datakey);

    virtual ~cRibbon4PostBox();
};

/// Race checkpoint gate: a ribbon box drawn as the next gate or the finish.
class cRibbonRaceGate : public cRibbonBox
{
protected:
    unsigned int mIsNextGate : 1;
    unsigned int mIsFinish : 1;

public:
    cRibbonRaceGate(const unsigned __int64 &datakey);

    virtual ~cRibbonRaceGate();

    void Update(const VisualDirector::VD_RaceGate *gatedata, float dRealT);

protected:
    virtual void SetRenderData(RibbonPresEntity *pEntity);
};

/// Spot challenge gate: a ribbon box drawn as the next gate or the finish.
class cRibbonSpotGate : public cRibbonBox
{
protected:
    unsigned int mIsNextGate : 1;
    unsigned int mIsFinish : 1;

public:
    cRibbonSpotGate(const unsigned __int64 &datakey);

    virtual ~cRibbonSpotGate();

    void Update(const VisualDirector::VD_Gate *gatedata, float dRealT);

protected:
    virtual void SetRenderData(RibbonPresEntity *pEntity);
};

} // namespace Sk8

#endif // PRESENTATION_RIBBON_RIBBONTYPES_H
