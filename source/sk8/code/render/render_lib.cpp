// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The render library's bulk-build unit (render_lib.obj): data definitions the PDB gives no source
/// line, and the list of the compiler-generated functions it attributes to the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module render_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in render_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/render/lighting/irradiance.cpp"
#include "sk8/code/render/lighting/lightman.cpp"
#include "sk8/code/render/modelinstance.cpp"
#include "sk8/code/render/renderhelper.cpp"
#include "sk8/code/render/renderconversions.cpp"
#include "sk8/code/render/half/half.cpp"
#include "sk8/code/render/meshDebug.cpp"
#include "sk8/code/render/rpostfx/rwgpfxrendertarget.cpp"
#include "sk8/code/render/rpostfx/rwgpfxhelper.cpp"
#include "sk8/code/render/rpostfx/rwgpfxrendertargetdebugger.cpp"
#include "sk8/code/render/rpostfx/visualfx_animator.cpp"   // no code in the final build
#include "sk8/code/render/PostProcessor.cpp"
#include "sk8/code/render/shadowmap_csm.cpp"
#include "sk8/code/render/renderview.cpp"
#include "sk8/code/render/renderman.cpp"
#include "sk8/code/render/screenshot.cpp"
#include "sk8/code/render/jpgwrite.cpp"
#include "sk8/code/render/jpgread.cpp"
#include "sk8/code/render/debugdraw.cpp"
#include "sk8/code/render/debugobjects.cpp"
#include "sk8/code/render/scenegraph.cpp"
#include "sk8/code/render/texturepackmanager.cpp"
#include "sk8/code/render/viewman.cpp"
#include "sk8/code/render/simpledraw.cpp"
#include "sk8/code/render/font/font.cpp"
#include "sk8/code/render/font/fontmanager.cpp"
#include "sk8/code/render/frustum.cpp"
#include "sk8/code/render/gpuprofile.cpp"   // no code in the final build
#include "sk8/code/render/graphicsman.cpp"
#include "sk8/code/render/xbox2graphicsman.cpp"
#include "sk8/code/render/pc_resize.cpp"   // PC port: live render size changes
#include "sk8/code/render/recutil/factory.cpp"
#include "sk8/code/render/materials/gameeffects.cpp"
#include "sk8/code/render/materials/scopeman.cpp"
#include "sk8/code/render/materials/textureman.cpp"
#include "sk8/code/render/materials/gameshadermanager.cpp"
#include "sk8/code/render/materials/materialeffects.cpp"
#include "sk8/code/render/worldshadowman.cpp"
#include "sk8/code/render/framestats.cpp"
#include "sk8/code/render/skinning/skinning.cpp"
#include "sk8/code/render/imageoperateman.cpp"
#include "sk8/code/render/imageoperatefilters.cpp"
#include "sk8/code/render/colourcubeman.cpp"

// The definitions the PDB gives this unit without a source line are in their sources:
// States::CSrcZero_CDestOne_ASrcZero_ADestOne_AlphaTested_NoBloom to
// sk8/code/render/materials/gameeffects.cpp.

#include <xtl.h>
// g_XGTextureFormatBitsPerPixel (bits per pixel of each GPUTEXTUREFORMAT, 0x821FD210) is the XDK's:
// xgraphics.h defines it (extern "C", __declspec(selectany)) and the linker kept this unit's copy.
#include <xgraphics.h>

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82EDDEF8: cAttribMaterialKey::~cAttribMaterialKey (compiler-generated)
// 0x82EDDF10: cMaterialKey::operator=(const cMaterialKey &) (compiler-generated)
// 0x82EDE030: GlobalScope::~GlobalScope (compiler-generated)
// 0x82EE7338: Sk8::VisualDirector::VDReader_Transform::VDReader_Transform(const Sk8::VisualDirector::VDReader_Transform &) (compiler-generated)
// 0x82EE74D0: Sk8::Render::LightingParams::LightingParams (compiler-generated)
// 0x82EE8338: JPEG::tJPEGWriteBuffer::tJPEGWriteBuffer (compiler-generated)
// 0x82EE86E0: Sk8::Render::Debug::DebugRenderObject::~DebugRenderObject (compiler-generated)
// 0x82EE88B8: cParticleAssetsLoaded::~cParticleAssetsLoaded (compiler-generated)
// 0x82EE90D8: Sk8::Render::Frustum::operator=(const Sk8::Render::Frustum &) (compiler-generated)
// 0x82EEA510: cAttribMaterialKey::operator=(const cAttribMaterialKey &) (compiler-generated)
// 0x82EEA530: Sk8::Render::tTechniqueData::~tTechniqueData (compiler-generated)
// 0x82EED588: ScopeMan::~ScopeMan (compiler-generated)
// 0x82EF27D0: StateMan::~StateMan (compiler-generated)
// 0x82EF8320: Sk8::VisualDirector::VDReader_Signup::VDReader_Signup(const Sk8::VisualDirector::VDReader_Signup &) (compiler-generated)
// 0x82EF8D38: Sk8::Render::SimpleDraw::DrawParameters::operator=(const Sk8::Render::SimpleDraw::DrawParameters &) (compiler-generated)
// 0x82EF8EA8: Sk8::Render::SimpleDraw::LineListIndexed::operator=(const Sk8::Render::SimpleDraw::LineListIndexed &) (compiler-generated)
// 0x82EFAAC8: Sk8::Render::SimpleDraw::Draw_TriListIndexedN::~Draw_TriListIndexedN (compiler-generated)
// 0x82EFB138: Sk8::Render::SimpleDraw::Draw_TriListIndexedNC::~Draw_TriListIndexedNC (compiler-generated)
// 0x82EFBAF0: Sk8::Render::ViewCamera::operator=(const Sk8::Render::ViewCamera &) (compiler-generated)
// 0x82F02FE8: Sk8::Render::MeshContext::MeshContext(const Sk8::Render::MeshContext &) (compiler-generated)
// 0x82F035C8: Sk8::Render::MeshContext::operator=(const Sk8::Render::MeshContext &) (compiler-generated)
// 0x82F08B38: Sk8::Render::PostFxParamList::~PostFxParamList (compiler-generated)
// 0x82F0A218: Sk8::VisualDirector::VDReaderData::VDReaderData(const Sk8::VisualDirector::VDReaderData &) (compiler-generated)
// 0x82F0CD88: Sk8::Render::SimpleDraw::TriListIndexedN::operator=(const Sk8::Render::SimpleDraw::TriListIndexedN &) (compiler-generated)
// 0x82F0CDC8: Sk8::Render::Debug::WireHemisphere::operator=(const Sk8::Render::Debug::WireHemisphere &) (compiler-generated)
// 0x82F0F7A0: EffectParser::~EffectParser (compiler-generated)
// 0x82F14B10: xcore::xvector<Sk8::Render::MeshContext,37,0>::xvector (compiler-generated)
// 0x82F1D528: Sk8::Render::Debug::FlatHemisphere::operator=(const Sk8::Render::Debug::FlatHemisphere &) (compiler-generated)
// 0x82F1F268: xcore::xstring<37,0>::~xstring (compiler-generated)
// 0x82F1F2A0: eastl::pair<Util::PooledString,cEffectList::tEffectPair>::~pair (compiler-generated)
// 0x82F24510: eastl::hash_node<eastl::pair<Util::PooledString const ,cEffectList::tEffectPair>,0>::~hash_node (compiler-generated)
// 0x82F24CD0: eastl::list<Sk8::Render::IRenderObject *,xcore::eastl_alloc<18> >::~list (compiler-generated)
// 0x82F28AB8: eastl::hash_map<Sk8::PresentationEntity *,Sk8::PresentationEntity *,eastl::hash<Sk8::PresentationEntity *>,eastl::equal_to<Sk8::PresentationEntity *>,xcore::eastl_allocator<37,0>,0>::~hash_map (compiler-generated)
// 0x82F29260: Sk8::Render::SceneGraph::~SceneGraph (compiler-generated)
// 0x82F35260: xcore::xhash_map<Sk8::PresentationEntity *,Sk8::PresentationEntity *,37,0,eastl::hash<Sk8::PresentationEntity *>,eastl::equal_to<Sk8::PresentationEntity *>,0>::xhash_map (compiler-generated)
// 0x82F36100: eastl::fixed_hash_map<unsigned int,cEffectHandle *,1024,256,0,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,0,eastl::allocator>::~fixed_hash_map (compiler-generated)
