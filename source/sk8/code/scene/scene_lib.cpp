// (c) Electronic Arts. All Rights Reserved.

/// \file
/// scene_lib: the NIS scene sources (loader, manager, character animation, bin directory, animation
/// saver, character manager, camera, chooser, characters, player, scene instances) compiled as one
/// translation unit.

// The original is sk8\code\scene\scene_lib.cpp (PDB), built with the game's precompiled header. The
// include order is the one the binary shows (Rewrite\bulkunits.tsv).
#include "sk8/code/scene/sys/sceneloader.cpp"
#include "sk8/code/scene/sys/scenemanager.cpp"
#include "sk8/code/scene/sys/scenecharacteranim.cpp"
#include "sk8/code/scene/sys/scenebindirectory.cpp"
#include "sk8/code/scene/sys/characteranimsaver.cpp"
#include "sk8/code/scene/sys/scenecharactermanager.cpp"
#include "sk8/code/scene/sys/scenecamera.cpp"
#include "sk8/code/scene/sys/scenechooser.cpp"
#include "sk8/code/scene/sys/scenecharacter.cpp"
#include "sk8/code/scene/sys/scenemanagerimpl.cpp"
#include "sk8/code/scene/sys/sceneplayer.cpp"
#include "sk8/code/scene/sys/scene.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82F54390: Sk8::Scene::CharacterAssetsLoaded::~CharacterAssetsLoaded (compiler-generated)
// 0x82F5F2C0: eastl::array<eastl::intrusive_ptr<Sk8::SkaterPresEntity>,8>::array (compiler-generated)
// 0x82F5F2F8: eastl::array<eastl::intrusive_ptr<Sk8::SkaterPresEntity>,8>::~array (compiler-generated)
// 0x82F62360: eastl::hash_map<unsigned int,Sk8::Scene::SceneBinProperties_t *,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,eastl::allocator,0>::~hash_map (compiler-generated)
// 0x82F67500: eastl::list<Sk8::Scene::SceneCharacterAnimLoader *,xcore::eastl_alloc<39> >::~list (compiler-generated)
// 0x82F675C8: eastl::hash_map<unsigned int,eastl::vector<Sk8::Scene::ILoader *,xcore::eastl_alloc<39> > *,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,xcore::eastl_alloc<39>,0>::~hash_map (compiler-generated)
// 0x82F6B208: eastl::hash_map<unsigned int,char const *,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,xcore::eastl_alloc<39>,0>::~hash_map (compiler-generated)
// The unit's other compiler output: the scalar/vector deleting destructors of its classes and the
// atexit destructors of the console variables its sources and headers define.
