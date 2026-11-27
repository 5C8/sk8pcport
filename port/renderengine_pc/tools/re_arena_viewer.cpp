// re_arena_viewer: renders converted RW4w32 arenas with the renderengine PC target, without the game.
//
//   re_arena_viewer [--data data] [--frames N] [--screenshot out.png] [--vulkan] [--debug]
//                   [--arena file.rw4]... [--stream file.csf --records a,b,...] [--max-meshes N]
//                   [--shader-vs name --shader-ps name] [--yaw deg] [--pitch deg] [--dist scale]
//
// What it exercises, all with the game's own code (linked libraries, not copies):
//   * rw::core::arena: rwArenaOpen + the type registrations of ArenaSystem::RegisterArenaTypes
//     (sk8/code/util/arenasystem.cpp: collision, renderengine, MeshHelper, pegasus), the arena loaded as a
//     memory dump and fixed up with Arena::FixupStart / FixupNext as cProcessArenaAsset does;
//   * renderengine fixups (Texture -> raw mip upload, VertexBuffer / IndexBuffer / VertexDescriptor), Device
//     start / clear / draw / present, VertexProgramState input binding, register-file constants;
//   * pegasus tRModelData / tRMeshData / tRMaterial: the meshes and their material channels (textures by GUID:
//     createacharacter/texture/<guid>.rw4, or a record of the same stream);
//   * RWSH shaders from big/render.big (data\render\shaders\debug\<name>.?sh.o), constants set by name
//     through ProgramBuffer::GetVariableHandleByName.

#include "pegasus/pegasus.h"
#include "pegasus/rmaterialdata.h"
#include "pegasus/rmeshdata.h"
#include "pegasus/rmodeldata.h"
#include "pegasus/tableofcontents.h"
#include "renderengine/device.h"
#include "renderengine/indexbuffer.h"
#include "renderengine/meshhelper.h"
#include "renderengine/memorymanagement.h"
#include "renderengine/pixelbuffer.h"
#include "renderengine/programbuffer.h"
#include "renderengine/stateparams.h"
#include "renderengine/states.h"
#include "renderengine/texture2d.h"
#include "renderengine/vertexbuffer.h"
#include "renderengine/vertexdescriptor.h"
#include "renderengine/vertexiterator.h"
#include "rw/collision/clusteredmesh.h"
#include "rw/collision/trianglekdtreeprocedural.h"
#include "rw/collision/volume.h"
#include "rw/core/arena/arena.h"
#include "rw/core/arena/typereg.h"
#include "rw/core/resource/resourceallocator.h"
#include "coreallocator/icoreallocator_interface.h"
#include "xcore/impl/memory.h"
#include <malloc.h>
#include "rw/graphics/core/types.h"

#include "re_pc_core.h"
#include "sk8pc/crash.h"
#include "re_pc_shader_blob.h"
#include "re_viewer_data.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <map>
#include <string>
#include <vector>

// ---- what the game links from modules the viewer does not take -------------------------------------

// The game's default core allocator is scaffold's xallocator (scaffoldxallocator.cpp); the viewer uses the
// C heap.
namespace {
class ViewerCoreAllocator : public EA::Allocator::ICoreAllocator
{
public:
    void *Alloc(unsigned int size, const char *, unsigned int) { return _aligned_malloc(size ? size : 1, 16); }
    void *Alloc(unsigned int size, const char *, unsigned int, unsigned int align, unsigned int)
    {
        return _aligned_malloc(size ? size : 1, align < 16 ? 16 : align);
    }
    void Free(void *block, unsigned int) { _aligned_free(block); }
};
} // namespace

// xcore.lib is built as one object, so any xcore symbol brings all of it, with what it expects the application
// (scaffold: scaffoldxallocator.cpp, memcategories.h) to define. scaffold itself cannot be linked (it has the
// game's main). The viewer never reaches these paths (BigHandler, the file system, the category heaps); they
// satisfy the linker and behave as "no heaps, default category, C heap".
namespace xcore {
struct tHeapSetup;
struct tCategorySetup;
tHeapSetup *GetNextHeapSetup()
{
    return NULL;
}
tCategorySetup *GetNextCategorySetup()
{
    return NULL;
}
unsigned int GetMemCategoryIndex(const char *)
{
    return 0;
}
} // namespace xcore

// Freed by xcore's global operator delete[], which hands the block to the default allocator: allocate there too.
void *operator new[](size_t size, xcore::MemCategoryID, const char *, unsigned int, int alignment, int)
{
    return EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(static_cast<unsigned int>(size), "viewer", 0,
                                                                       alignment > 16 ? alignment : 16, 0);
}

void *operator new[](size_t size, const char *, int, unsigned int, const char *, int)
{
    return EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(static_cast<unsigned int>(size), "viewer", 0);
}

EA::Allocator::ICoreAllocator *EA::Allocator::ICoreAllocator::GetDefaultAllocator()
{
    static ViewerCoreAllocator allocator;
    return &allocator;
}

namespace {

using namespace renderengine;

// ---- small math (row-vector convention: p' = p * M) ------------------------------------------------

struct Mat
{
    float m[4][4];
};

Mat Identity()
{
    Mat r;
    memset(&r, 0, sizeof(r));
    r.m[0][0] = r.m[1][1] = r.m[2][2] = r.m[3][3] = 1.0f;
    return r;
}

Mat Mul(const Mat &a, const Mat &b)
{
    Mat r;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
        {
            float s = 0;
            for (int k = 0; k < 4; ++k)
                s += a.m[i][k] * b.m[k][j];
            r.m[i][j] = s;
        }
    return r;
}

void Cross(const float *a, const float *b, float *o)
{
    o[0] = a[1] * b[2] - a[2] * b[1];
    o[1] = a[2] * b[0] - a[0] * b[2];
    o[2] = a[0] * b[1] - a[1] * b[0];
}

void Normalize(float *v)
{
    const float l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (l > 0)
    {
        v[0] /= l;
        v[1] /= l;
        v[2] /= l;
    }
}

// Right-handed look-at (D3DX convention; RenderWare / Skate world space is right-handed).
Mat LookAtRH(const float *eye, const float *at, const float *up)
{
    float z[3] = {eye[0] - at[0], eye[1] - at[1], eye[2] - at[2]};
    Normalize(z);
    float x[3];
    Cross(up, z, x);
    Normalize(x);
    float y[3];
    Cross(z, x, y);
    Mat r = Identity();
    for (int i = 0; i < 3; ++i)
    {
        r.m[i][0] = x[i];
        r.m[i][1] = y[i];
        r.m[i][2] = z[i];
    }
    r.m[3][0] = -(x[0] * eye[0] + x[1] * eye[1] + x[2] * eye[2]);
    r.m[3][1] = -(y[0] * eye[0] + y[1] * eye[1] + y[2] * eye[2]);
    r.m[3][2] = -(z[0] * eye[0] + z[1] * eye[1] + z[2] * eye[2]);
    return r;
}

Mat PerspectiveRH(float fovy, float aspect, float zn, float zf)
{
    const float ys = 1.0f / tanf(fovy * 0.5f);
    Mat r;
    memset(&r, 0, sizeof(r));
    r.m[0][0] = ys / aspect;
    r.m[1][1] = ys;
    r.m[2][2] = zf / (zn - zf);
    r.m[2][3] = -1.0f;
    r.m[3][2] = zn * zf / (zn - zf);
    return r;
}

Mat Transpose(const Mat &a)
{
    Mat r;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            r.m[i][j] = a.m[j][i];
    return r;
}

// ---- options ---------------------------------------------------------------------------------------

struct Options
{
    std::string data = "data";
    std::vector<std::string> arenas;
    std::string stream;
    std::vector<uint32_t> records;
    int frames = 0;
    std::string screenshot;
    bool vulkan = false;
    bool debug = false;
    int maxMeshes = 100000;
    std::string vsOverride, psOverride;
    std::string font, text;
    int scanModels = 0;
    std::string streamIndex;
    bool vtxOffsetSet = false;
    float vtxOffset[4] = {0, 0, 0, 1};
    float yaw = 35.0f, pitch = 20.0f, dist = 1.0f;
    bool listOnly = false;
};

// ---- arenas ----------------------------------------------------------------------------------------

struct LoadedArena
{
    std::string name;
    std::vector<uint8_t> bytes;
    rw::Resource resource;
    rw::core::arena::Arena *arena = NULL;
};

std::vector<LoadedArena *> g_arenas;

// The arena as cProcessArenaAsset::InitializeFromMemoryDump takes it: the file's base resources (concatenated in
// the file) each in its own block, then the fixup walk (which runs every registered type's fixup callback).
rw::core::arena::Arena *LoadArena(const std::string &name, const std::vector<uint8_t> &bytes)
{
    if (bytes.size() < sizeof(rw::core::arena::Arena))
        return NULL;
    const rw::core::arena::Arena *header = reinterpret_cast<const rw::core::arena::Arena *>(bytes.data());
    if (memcmp(bytes.data(), "\x89RW4w32", 7) != 0)
    {
        printf("  %s: not an RW4w32 arena\n", name.c_str());
        return NULL;
    }

    rw::ResourceDescriptor desc = header->GetResourceDescriptor();
    size_t fileOffset[rw::BASERESOURCE_NUMBEROFBASERESOURCETYPES];
    size_t at = 0;
    for (unsigned int i = 0; i < rw::BASERESOURCE_NUMBEROFBASERESOURCETYPES; ++i)
    {
        fileOffset[i] = at;
        at += desc.GetBaseResourceDescriptor(i).GetSize();
        const unsigned int align = desc.GetBaseResourceDescriptor(i).GetAlignment();
        desc.GetBaseResourceDescriptor(i) =
            rw::BaseResourceDescriptor(desc.GetBaseResourceDescriptor(i).GetSize() + 64, align < 16 ? 16 : align);
    }
    if (at > bytes.size())
    {
        printf("  %s: resources (%u bytes) larger than the file (%u)\n", name.c_str(), unsigned(at), unsigned(bytes.size()));
        return NULL;
    }

    LoadedArena *la = new LoadedArena;
    la->name = name;
    la->resource = GetRenderEngineAllocator()->Allocate(desc, "viewer arena");
    for (unsigned int i = 0; i < rw::BASERESOURCE_NUMBEROFBASERESOURCETYPES; ++i)
    {
        const unsigned int size = header->GetResourceDescriptor().GetBaseResourceDescriptor(i).GetSize();
        if (size != 0)
            memcpy(la->resource.GetBaseResource(i), bytes.data() + fileOffset[i], size);
    }

    rw::core::arena::Arena *arena = static_cast<rw::core::arena::Arena *>(la->resource.GetMemoryResource());
    arena->SetArenaGroup(NULL);
    unsigned int isFixupOk = 1;
    rw::core::arena::ArenaIterator iterator;
    if (rw::core::arena::Arena::FixupStart(arena, &iterator, la->resource, &isFixupOk))
    {
        while (rw::core::arena::Arena::FixupNext(&iterator))
        {
        }
    }
    if (!isFixupOk)
        printf("  %s: fixup reported a failure\n", name.c_str());
    la->arena = arena;
    g_arenas.push_back(la);
    return arena;
}

template <typename F>
void ForEachObject(rw::core::arena::Arena *arena, F f)
{
    for (unsigned int i = 0; i < arena->numUsed; ++i)
    {
        const rw::core::arena::ArenaDictEntry &e = arena->dictStart[i];
        f(e.typeId, e.ptr);
    }
}

// ---- shaders ---------------------------------------------------------------------------------------

std::string g_renderBig;
std::map<std::string, ProgramBuffer *> g_programs;

ProgramBuffer *LoadProgram(const std::string &name, ProgramBuffer::Type type)
{
    const std::string key = name + (type == ProgramBuffer::TYPE_VERTEX ? ".vsh.o" : ".psh.o");
    std::map<std::string, ProgramBuffer *>::iterator it = g_programs.find(key);
    if (it != g_programs.end())
        return it->second;

    std::vector<uint8_t> bytes;
    ProgramBuffer *program = NULL;
    if (re_viewer::ReadBigMember(g_renderBig, "data\\render\\shaders\\debug\\" + key, &bytes))
    {
        ProgramBuffer::Parameters params;
        params.SetType(type);
        params.SetBuffer(bytes.data());
        params.SetSize(static_cast<unsigned int>(bytes.size()));
        rw::ResourceDescriptor rd = ProgramBuffer::GetResourceDescriptor(params);
        program = ProgramBuffer::Initialize(GetRenderEngineAllocator()->Allocate(rd, key.c_str()), params);
    }
    if (program != NULL && getenv("RE_VIEWER_CONSTANTS") != NULL)
    {
        printf("  %s:", key.c_str());
        for (unsigned int c = 0; c < program->GetNumStates(); ++c)
        {
            ProgramVariableHandle h;
            program->GetVariableHandleByName(program->GetStateNameByIndex(c), h);
            printf(" %s[%u%s%u]", program->GetStateNameByIndex(c), h.GetConstantIndex(),
                   h.GetDataType() == ProgramVariableHandle::DATATYPE_SAMPLER ? "s" : "+", h.GetNumConstants());
        }
        printf("\n");
    }
    if (program == NULL)
        printf("  shader %s not found in %s\n", key.c_str(), g_renderBig.c_str());
    g_programs[key] = program;
    return program;
}

const RePcShaderHeader *Container(const ProgramBuffer *program)
{
    return program != NULL ? static_cast<const RePcShaderHeader *>(program->Xbox2GetPhysicalPartAddress()) : NULL;
}

// Whether every VS input of the program is in the vertex descriptor (by usage and usage index).
int MissingInputs(const ProgramBuffer *vs, const VertexDescriptor *vd)
{
    const RePcShaderHeader *h = Container(vs);
    if (h == NULL)
        return 1000;
    const RePcShaderInput *inputs = reinterpret_cast<const RePcShaderInput *>(reinterpret_cast<const char *>(h) + h->inputsOffset);
    int missing = 0;
    for (unsigned int i = 0; i < h->numInputs; ++i)
    {
        bool found = false;
        for (unsigned int e = 0; e < vd->GetNumElements(); ++e)
            if (vd->GetElements()[e].usage == inputs[i].usage && vd->GetElements()[e].usageIndex == inputs[i].usageIndex)
                found = true;
        if (!found)
            ++missing;
    }
    return missing;
}

void SetConst(const ProgramBuffer *program, const char *name, const float *values, unsigned int count)
{
    ProgramVariableHandle h;
    if (program == NULL || !program->GetVariableHandleByName(name, h) || h.GetDataType() != ProgramVariableHandle::DATATYPE_FLOAT)
        return;
    if (count > h.GetNumConstants())
        count = h.GetNumConstants();
    re_pc::SetFloatConstants(program->GetType(), h.GetConstantIndex(), values, count);
}

void SetConst4(const ProgramBuffer *program, const char *name, float x, float y, float z, float w)
{
    const float v[4] = {x, y, z, w};
    SetConst(program, name, v, 1);
}

// ---- scene -----------------------------------------------------------------------------------------

struct DrawItem
{
    pegasus::tRMeshData *mesh;
    pegasus::tRMaterial *material;
    VertexProgramState *vps;
    ProgramBuffer *vs;
    ProgramBuffer *ps;
    std::vector<std::pair<std::string, Texture *> > textures;  // sampler name -> texture
    float vtxOffset[4];  // skinning shaders' position dequantisation (material_model.vtx_offset in the game)
    std::string psName;
};

std::vector<DrawItem> g_items;
std::map<uint64_t, Texture *> g_texturesByGuid;
std::map<uint64_t, uint32_t> g_streamRecordById;
Options g_opt;
float g_bbMin[3] = {1e30f, 1e30f, 1e30f}, g_bbMax[3] = {-1e30f, -1e30f, -1e30f};

// The arena's pegasus table of contents: its textures by GUID (how the game's asset system finds the textures
// a material channel names: globaltextures.rw4, the stream records).
// TOC entry types that name a texture: textures are listed under a type hash, not the rw type id
// (port/converter/src/types_pegasus_core.cpp, measured over all shipped TOCs).
bool IsTextureTocType(unsigned int type)
{
    return type == RWGOBJECTTYPE_TEXTURE || type == 0xAC462E4Au || type == 0x2D6D1D93u;
}

unsigned int IndexToc(rw::core::arena::Arena *arena)
{
    unsigned int n = 0;
    ForEachObject(arena, [&](unsigned int type, void *ptr) {
        if (type != pegasus::tTableOfContents::GetRwType())
            return;
        const pegasus::tTableOfContents *toc = static_cast<const pegasus::tTableOfContents *>(ptr);
        for (unsigned int i = 0; i < toc->m_uiItemsCount; ++i)
        {
            const pegasus::tTOCEntry &e = toc->m_pArray[i];
            if (IsTextureTocType(e.m_Type) && e.m_pObject != NULL)
            {
                Texture *&slot = g_texturesByGuid[e.m_uiGuid];
                if (slot == NULL)
                {
                    slot = static_cast<Texture *>(e.m_pObject);
                    ++n;
                }
            }
        }
    });
    return n;
}

Texture *FirstTexture(rw::core::arena::Arena *arena)
{
    Texture *found = NULL;
    ForEachObject(arena, [&](unsigned int type, void *ptr) {
        if (type == RWGOBJECTTYPE_TEXTURE && found == NULL)
            found = static_cast<Texture *>(ptr);
    });
    return found;
}

std::map<uint64_t, uint32_t> g_streamTextureRecord;  // texture GUID -> record of the stream holding it

// The records' unfixed TOCs: the table at its dictionary offset (from the arena start), the entry array at
// table + m_pArray, each entry {name, pad, u64 guid, type, object id}.
void BuildStreamTextureIndex(const std::string &csf, const std::string &cache)
{
    FILE *f = fopen(cache.c_str(), "rb");
    if (f != NULL)
    {
        uint64_t pair[2];
        while (fread(pair, sizeof(pair), 1, f) == 1)
            g_streamTextureRecord[pair[0]] = static_cast<uint32_t>(pair[1]);
        fclose(f);
        printf("%s: %u stream textures (cached index %s)\n", csf.c_str(), unsigned(g_streamTextureRecord.size()), cache.c_str());
        return;
    }
    const unsigned int tocType = pegasus::tTableOfContents::GetRwType();
    re_viewer::ForEachStreamRecord(csf, [&](uint32_t index, uint64_t, const std::vector<uint8_t> &b) {
        if (b.size() < sizeof(rw::core::arena::Arena) || memcmp(b.data(), "\x89RW4w32", 7) != 0)
            return true;
        const rw::core::arena::Arena *h = reinterpret_cast<const rw::core::arena::Arena *>(b.data());
        const size_t dict = reinterpret_cast<size_t>(h->dictStart);
        if (dict + size_t(h->numUsed) * sizeof(rw::core::arena::ArenaDictEntry) > b.size())
            return true;
        const rw::core::arena::ArenaDictEntry *e = reinterpret_cast<const rw::core::arena::ArenaDictEntry *>(b.data() + dict);
        for (unsigned int i = 0; i < h->numUsed; ++i)
        {
            if (e[i].typeId != tocType)
                continue;
            const size_t base = reinterpret_cast<size_t>(e[i].ptr);
            if (base + 0x14 > b.size())
                continue;
            uint32_t n, entries;
            memcpy(&n, &b[base], 4);
            memcpy(&entries, &b[base + 4], 4);
            for (uint32_t k = 0; k < n && base + entries + 24 * (k + 1) <= b.size(); ++k)
            {
                const uint8_t *te = &b[base + entries + 24 * k];
                uint64_t guid;
                uint32_t type;
                memcpy(&guid, te + 8, 8);
                memcpy(&type, te + 0x10, 4);
                if (IsTextureTocType(type) && g_streamTextureRecord.count(guid) == 0)
                    g_streamTextureRecord[guid] = index;
            }
        }
        return true;
    });
    f = fopen(cache.c_str(), "wb");
    if (f != NULL)
    {
        for (std::map<uint64_t, uint32_t>::const_iterator it = g_streamTextureRecord.begin(); it != g_streamTextureRecord.end(); ++it)
        {
            const uint64_t pair[2] = {it->first, it->second};
            fwrite(pair, sizeof(pair), 1, f);
        }
        fclose(f);
    }
    printf("%s: %u stream textures indexed (cache %s)\n", csf.c_str(), unsigned(g_streamTextureRecord.size()), cache.c_str());
}

Texture *TextureByGuid(uint64_t guid)
{
    std::map<uint64_t, Texture *>::iterator it = g_texturesByGuid.find(guid);
    if (it != g_texturesByGuid.end())
        return it->second;

    Texture *texture = NULL;
    std::vector<uint8_t> bytes;
    char name[64];
    sprintf(name, "0x%016llx.rw4", static_cast<unsigned long long>(guid));
    const std::string cac = g_opt.data + "\\content\\data\\content\\createacharacter\\texture\\" + name;
    const std::string livingWorld = g_opt.data + "\\content\\livingworld.big";
    if (re_viewer::ReadFile(cac, &bytes) ||
        re_viewer::ReadBigMember(livingWorld, std::string("data\\content\\vehicle\\texture\\") + name, &bytes) ||
        re_viewer::ReadBigMember(livingWorld, std::string("data\\content\\livingworld\\texture\\") + name, &bytes))
    {
        rw::core::arena::Arena *arena = LoadArena(name, bytes);
        if (arena != NULL)
            texture = FirstTexture(arena);
    }
    else if (!g_opt.stream.empty() && (g_streamTextureRecord.count(guid) != 0 || g_streamRecordById.count(guid) != 0))
    {
        const uint32_t record = g_streamTextureRecord.count(guid) != 0 ? g_streamTextureRecord[guid] : g_streamRecordById[guid];
        if (re_viewer::ReadStreamRecord(g_opt.stream, record, &bytes))
        {
            rw::core::arena::Arena *arena = LoadArena(name, bytes);
            if (arena != NULL)
            {
                IndexToc(arena);
                texture = g_texturesByGuid[guid] != NULL ? g_texturesByGuid[guid] : FirstTexture(arena);
            }
        }
    }
    g_texturesByGuid[guid] = texture;
    return texture;
}

const char *kCharacterVS[] = {"vtx_character", "vtx_character_2uv", "vtx_characterlod01", NULL};
const char *kWorldVS[] = {"vtx_tbn_uv_lm", "vtx_n_uv_lm_pos", "vtx_uv_lm_pos", "vtx_uv_lm", "vtx_pos_uv_lm", "vtx_decal_tbn",
                          "vtx_decal2_tbn", "vtx_decal", "vtx_decal2", "d3s1n2uv3", "modeltextured", NULL};

void AddModel(pegasus::tRModelData *model)
{
    for (int c = 0; c < 3; ++c)
    {
        const float *mn = reinterpret_cast<const float *>(&model->m_BBox.m_Min);
        const float *mx = reinterpret_cast<const float *>(&model->m_BBox.m_Max);
        if (mn[c] < g_bbMin[c])
            g_bbMin[c] = mn[c];
        if (mx[c] > g_bbMax[c])
            g_bbMax[c] = mx[c];
    }

    for (unsigned int m = 0; m < model->m_iNumMeshes && g_items.size() < unsigned(g_opt.maxMeshes); ++m)
    {
        DrawItem item;
        item.mesh = model->m_pMeshTable[m].m_pMesh;
        item.material = model->m_pMeshTable[m].m_pMaterial;
        if (item.mesh == NULL || item.mesh->m_pVertexDescriptor == NULL || item.mesh->m_pVertexBuffer == NULL)
            continue;
        const VertexDescriptor *vd = item.mesh->m_pVertexDescriptor;
        const bool skinned = vd->Xbox2GetElementNumber(VertexDescriptor::ELEMENTTYPE_INDICES) >= 0;

        // The vertex program: an override, or the first candidate whose inputs the descriptor has.
        item.vs = NULL;
        if (!g_opt.vsOverride.empty())
            item.vs = LoadProgram(g_opt.vsOverride, ProgramBuffer::TYPE_VERTEX);
        const char **candidates = skinned ? kCharacterVS : kWorldVS;
        int best = 1000;
        for (int i = 0; item.vs == NULL && candidates[i] != NULL; ++i)
        {
            ProgramBuffer *vs = LoadProgram(candidates[i], ProgramBuffer::TYPE_VERTEX);
            const int missing = vs != NULL ? MissingInputs(vs, vd) : 1000;
            if (missing == 0)
            {
                item.vs = vs;
                break;
            }
            if (missing < best)
                best = missing;
        }
        if (item.vs == NULL)
            item.vs = LoadProgram(candidates[0], ProgramBuffer::TYPE_VERTEX);
        item.ps = LoadProgram(!g_opt.psOverride.empty() ? g_opt.psOverride : (skinned ? "characterdiffuse" : "lightmap"),
                              ProgramBuffer::TYPE_PIXEL);
        if (item.vs == NULL || item.ps == NULL)
            continue;

        // Positions stored as SHORT4N are dequantised by the character shaders with vtx_offset (pos * w + xyz),
        // a material attribute in the game; the viewer fits it to the mesh bounds: the stored range of the
        // position element against the model's box.
        item.vtxOffset[0] = item.vtxOffset[1] = item.vtxOffset[2] = 0.0f;
        item.vtxOffset[3] = 1.0f;
        {
            const Rw4VertexElement *pos = NULL;
            for (unsigned int e = 0; e < vd->GetNumElements(); ++e)
                if (vd->GetElements()[e].usage == 0 && vd->GetElements()[e].usageIndex == 0)
                    pos = &vd->GetElements()[e];
            const uint8_t *vbData = reinterpret_cast<const Rw4VertexBuffer *>(item.mesh->m_pVertexBuffer)->data.Get();
            const unsigned int vbSize = reinterpret_cast<const Rw4VertexBuffer *>(item.mesh->m_pVertexBuffer)->bufferSize;
            if (pos != NULL && pos->type == RW4_DECLTYPE_SHORT4N && vbData != NULL && pos->vertexSize != 0)
            {
                float nMin[3] = {1e9f, 1e9f, 1e9f}, nMax[3] = {-1e9f, -1e9f, -1e9f};
                for (unsigned int v = 0; (v + 1) * pos->vertexSize <= vbSize; ++v)
                {
                    const int16_t *q = reinterpret_cast<const int16_t *>(vbData + v * pos->vertexSize + pos->offset);
                    for (int c = 0; c < 3; ++c)
                    {
                        const float n = q[c] < -32767 ? -1.0f : q[c] / 32767.0f;
                        nMin[c] = n < nMin[c] ? n : nMin[c];
                        nMax[c] = n > nMax[c] ? n : nMax[c];
                    }
                }
                const float *bmin = reinterpret_cast<const float *>(&model->m_BBox.m_Min);
                const float *bmax = reinterpret_cast<const float *>(&model->m_BBox.m_Max);
                float scale = 0.0f;
                for (int c = 0; c < 3; ++c)
                    if (nMax[c] - nMin[c] > 1e-4f)
                        scale = fmaxf(scale, (bmax[c] - bmin[c]) / (nMax[c] - nMin[c]));
                if (scale > 0.0f)
                {
                    item.vtxOffset[3] = scale;
                    for (int c = 0; c < 3; ++c)
                        item.vtxOffset[c] = 0.5f * (bmin[c] + bmax[c]) - 0.5f * (nMin[c] + nMax[c]) * scale;
                }
                if (g_opt.listOnly)
                    printf("      SHORT4N position range (%.3f %.3f %.3f)-(%.3f %.3f %.3f) -> vtx_offset (%.3f %.3f %.3f) x %.3f\n",
                           nMin[0], nMin[1], nMin[2], nMax[0], nMax[1], nMax[2], item.vtxOffset[0], item.vtxOffset[1],
                           item.vtxOffset[2], item.vtxOffset[3]);
            }
        }

        // One character's material_model.vtx_offset applies to all its parts: given, it replaces the fit.
        if (skinned && g_opt.vtxOffsetSet)
            memcpy(item.vtxOffset, g_opt.vtxOffset, sizeof(item.vtxOffset));

        VertexProgramState::Parameters vpsParams;
        vpsParams.vertexProgram = item.vs;
        vpsParams.vertexDescriptor = vd;
        vpsParams.discardVertexProgram = false;
        vpsParams.discardVertexDescriptor = false;
        rw::ResourceDescriptor rd = VertexProgramState::GetResourceDescriptor(vpsParams);
        item.vps = VertexProgramState::Initialize(GetRenderEngineAllocator()->Allocate(rd, "vps"), vpsParams);

        // Textures of the material channels, by the sampler name the channel feeds.
        if (item.material != NULL)
        {
            for (unsigned int c = 0; c < item.material->m_uiNumChannels; ++c)
            {
                const pegasus::tRMaterial::tChannel &ch = item.material->m_pChannels[c];
                const char *input = reinterpret_cast<const char *>(ch.m_ShaderInput.Pointer);
                Texture *t = static_cast<Texture *>(ch.m_pStream);
                if (t == NULL || (reinterpret_cast<uintptr_t>(t) < 0x10000))
                    t = TextureByGuid(ch.m_uiGuid);
                if (input != NULL && t != NULL)
                    item.textures.push_back(std::make_pair(std::string(input), t));
                if (g_opt.listOnly)
                    printf("      channel %u: %s guid 0x%016llx -> %s\n", c, input != NULL ? input : "?",
                           static_cast<unsigned long long>(ch.m_uiGuid), t != NULL ? "texture" : "none");
            }
        }

        // World: the lightmapped pixel program whose material samplers the channels all provide (the game takes
        // it from the material's effect; the viewer matches by sampler names).
        if (!skinned && g_opt.psOverride.empty())
        {
            static const char *kWorldPS[] = {"specnormalmap", "detailspeclightmap", "detailnormallightmap", "detaillightmap",
                                             "decallightmap", "lightmap", NULL};
            static const char *kMaterialSamplers[] = {"diffuse", "decal", "detail", "normal", "specular", "lightmap", NULL};
            for (int i = 0; kWorldPS[i] != NULL; ++i)
            {
                ProgramBuffer *ps = LoadProgram(kWorldPS[i], ProgramBuffer::TYPE_PIXEL);
                if (ps == NULL)
                    continue;
                bool ok = true;
                for (int k = 0; ok && kMaterialSamplers[k] != NULL; ++k)
                {
                    ProgramVariableHandle h;
                    if (!ps->GetVariableHandleByName(kMaterialSamplers[k], h))
                        continue;
                    bool have = false;
                    for (size_t t = 0; t < item.textures.size(); ++t)
                        have = have || item.textures[t].first == kMaterialSamplers[k];
                    ok = have;
                }
                if (ok)
                {
                    item.ps = ps;
                    item.psName = kWorldPS[i];
                    break;
                }
            }
        }

        if (g_opt.listOnly)
        {
            printf("    mesh %u: %u verts, indexed %u, bones %u, vs %s missing %d, ps %s, %u elements:", m, item.mesh->m_uiNumVerts,
                   item.mesh->m_bIsIndexed, item.mesh->m_uiNumBoneMats, item.vs != NULL ? "ok" : "-", MissingInputs(item.vs, vd),
                   item.psName.c_str(), vd->GetNumElements());
            if (item.mesh->m_bIsIndexed && item.mesh->m_DrawParams.m_pDrawIndexedParameters != NULL)
            {
                const DrawIndexedParameters *dp = item.mesh->m_DrawParams.m_pDrawIndexedParameters;
                printf("      draw: prim %d base %d start %u count %u; ib %u indices; vs id %u regs %u, ps id %u regs %u\n",
                       int(dp->primType), dp->baseVertexIndex, dp->startIndex, dp->indexCount,
                       item.mesh->m_pIndexBuffer != NULL ? item.mesh->m_pIndexBuffer->GetNumIndices() : 0,
                       item.vs->PCGetCachedPart()->shaderId, item.vs->PCGetCachedPart()->floatRegCount,
                       item.ps->PCGetCachedPart()->shaderId, item.ps->PCGetCachedPart()->floatRegCount);
            }
            for (unsigned int e = 0; e < vd->GetNumElements(); ++e)
                printf(" [u%u.%u s%u +%u t%u]", vd->GetElements()[e].usage, vd->GetElements()[e].usageIndex,
                       vd->GetElements()[e].stream, vd->GetElements()[e].offset, unsigned(vd->GetElements()[e].type));
            printf("\n");
        }
        g_items.push_back(item);
    }
}

void AddArenaModels(rw::core::arena::Arena *arena, const std::string &name)
{
    int models = 0;
    ForEachObject(arena, [&](unsigned int type, void *ptr) {
        if (type == pegasus::tRModelData::GetRwType())
        {
            ++models;
            AddModel(static_cast<pegasus::tRModelData *>(ptr));
        }
    });
    printf("  %s: %u objects, %d render models, %u draw items so far\n", name.c_str(), arena->numUsed, models,
           unsigned(g_items.size()));
}

// ---- states ----------------------------------------------------------------------------------------

BlendState *g_blend;
DepthStencilState *g_depth;
RasterizerState *g_raster;
SamplerState *g_sampler;

template <typename T>
T *MakeState(const typename T::Parameters &params)
{
    rw::ResourceDescriptor rd = T::GetResourceDescriptor(params);
    return T::Initialize(GetRenderEngineAllocator()->Allocate(rd, "state"), params);
}

Texture2D *g_white;
Texture2D *g_lightmapLut;

Texture2D *MakeTexture(unsigned int width, unsigned int height, void (*fill)(uint8_t *bgra, unsigned int x, unsigned int y))
{
    Texture2D::Parameters tp;
    tp.SetWidth(width);
    tp.SetHeight(height);
    tp.SetMipLevels(1);
    tp.SetFormat(PIXELFORMAT_LIN_A8R8G8B8);
    Texture2D *t = Texture2D::Initialize(GetRenderEngineAllocator()->Allocate(Texture2D::GetResourceDescriptor(tp), "viewer tex"), tp);
    Texture::Locked locked;
    if (t->Texture::Lock(Texture::LOCK_WRITE, 0, 0, locked))
    {
        for (unsigned int y = 0; y < height; ++y)
            for (unsigned int x = 0; x < width; ++x)
                fill(static_cast<uint8_t *>(locked.pixelData) + size_t(y) * locked.stride + 4 * x, x, y);
        t->Unlock(locked);
    }
    return t;
}

void MakeStates()
{
    g_white = MakeTexture(4, 4, [](uint8_t *p, unsigned int, unsigned int) { p[0] = p[1] = p[2] = p[3] = 255; });
    // Lightmap value -> colour: a slightly warm ramp, 0.08 at the dark end (the game's LUT lifts the floor too).
    g_lightmapLut = MakeTexture(256, 1, [](uint8_t *p, unsigned int x, unsigned int) {
        const float v = 0.08f + 0.92f * float(x) / 255.0f;
        p[0] = uint8_t(v * 235);  // B
        p[1] = uint8_t(v * 245);  // G
        p[2] = uint8_t(v * 255);  // R
        p[3] = 255;
    });
    BlendState::Parameters bp;
    g_blend = MakeState<BlendState>(bp);
    DepthStencilState::Parameters dp;
    g_depth = MakeState<DepthStencilState>(dp);
    RasterizerState::Parameters rp;
    rp.SetCullMode(RasterizerState::CULLMODE_NONE);
    g_raster = MakeState<RasterizerState>(rp);
    SamplerState::Parameters sp;
    sp.SetMinFilter(SamplerState::FILTERMODE_LINEAR);
    sp.SetMagFilter(SamplerState::FILTERMODE_LINEAR);
    sp.SetMipFilter(SamplerState::FILTERMODE_LINEAR);
    g_sampler = MakeState<SamplerState>(sp);
}

// ---- drawing ---------------------------------------------------------------------------------------

void DrawItems(const Mat &view, const Mat &proj, const float *eye)
{
    const Mat vp = Mul(view, proj);
    // The game uploads matrices transposed (registers = columns), as for mul(P, M) with the default packing.
    const Mat vpT = Transpose(vp);
    const Mat vT = Transpose(view);
    const Mat pT = Transpose(proj);
    const Mat worldT = Transpose(Identity());

    static float bones[183][4];
    for (int b = 0; b < 61; ++b)
    {
        memset(bones[3 * b], 0, 48);
        bones[3 * b + 0][0] = 1;
        bones[3 * b + 1][1] = 1;
        bones[3 * b + 2][2] = 1;
    }

    Device::SetState(g_blend);
    Device::SetState(g_depth);
    Device::SetState(g_raster);

    for (size_t i = 0; i < g_items.size(); ++i)
    {
        DrawItem &item = g_items[i];
        pegasus::tRMeshData *mesh = item.mesh;

        Device::SetState(item.vps);
        Device::SetPixelProgram(item.ps);

        SetConst(item.vs, "matVP", &vpT.m[0][0], 4);
        SetConst(item.vs, "matV", &vT.m[0][0], 4);
        SetConst(item.vs, "matP", &pT.m[0][0], 4);
        SetConst(item.vs, "matWorld", &worldT.m[0][0], 4);
        SetConst(item.vs, "boneArray", &bones[0][0], 183);
        SetConst4(item.vs, "vViewPos", eye[0], eye[1], eye[2], 1);
        SetConst4(item.vs, "zbias", 0, 0, 0, 0);
        // y != 0 also selects the UBYTE4 weight normalisation in GetSkinMatrix_4: keep it non-zero.
        SetConst4(item.vs, "vtx_offset", item.vtxOffset[0], item.vtxOffset[1] != 0.0f ? item.vtxOffset[1] : 1e-6f,
                  item.vtxOffset[2], item.vtxOffset[3]);
        for (int stage = 0; stage < 2; ++stage)
        {
            const ProgramBuffer *p = stage == 0 ? item.vs : item.ps;
            SetConst4(p, "vLightDir", 0.4f, 0.8f, 0.45f, 0);
            SetConst4(p, "ambient_color", 0.25f, 0.25f, 0.25f, 0);
            SetConst4(p, "exposure", 1.0f, 1.0f, 1.0f, 1.0f);
            SetConst4(p, "fog_near_taper_max", 1e6f, 0, 0, 1);
            SetConst4(p, "fog_colour", 0, 0, 0, 0);
            SetConst4(p, "spec_tint", 0.2f, 0.2f, 0.2f, 1);
            SetConst4(p, "spec_power", 16, 16, 16, 16);
            SetConst4(p, "do_irradiance", 0, 0, 0, 0);
            SetConst4(p, "sun_colour", 1.0f, 0.95f, 0.85f, 1);
            SetConst4(p, "light_colour", 1.0f, 0.95f, 0.85f, 1);
            // Character lighting rig (the game sets it from the presentation's light set): one warm key
            // light, a cool secondary, a little fill and rim, sun and shadow variants equal (no CSM bound).
            SetConst4(p, "light_channels", 1, 1, 0, 0);
            SetConst4(p, "diffuse_tint", 1, 1, 1, 1);
            SetConst4(p, "light_sun_intensities", 1, 1, 1, 1);
            SetConst4(p, "light_shadow_intensities", 1, 1, 1, 1);
            SetConst4(p, "shadow_color", 1, 1, 1, 1);
            SetConst4(p, "key_light_sun_color", 1.0f, 0.93f, 0.82f, 1);
            SetConst4(p, "key_light_shadow_color", 1.0f, 0.93f, 0.82f, 1);
            SetConst4(p, "key_light_direction", 0.38f, 0.78f, -0.5f, 0);
            SetConst4(p, "sec_light_sun_color", 0.3f, 0.36f, 0.45f, 1);
            SetConst4(p, "sec_light_shadow_color", 0.3f, 0.36f, 0.45f, 1);
            SetConst4(p, "sec_light_direction", -0.6f, 0.3f, 0.74f, 0);
            SetConst4(p, "fill_light_sun_color", 0.12f, 0.12f, 0.12f, 1);
            SetConst4(p, "fill_light_shadow_color", 0.12f, 0.12f, 0.12f, 1);
            SetConst4(p, "fill_light_direction", 0, -1, 0, 0);
            SetConst4(p, "rim_light_sun_color", 0.15f, 0.15f, 0.15f, 1);
            SetConst4(p, "rim_light_shadow_color", 0.15f, 0.15f, 0.15f, 1);
            SetConst4(p, "rim_light_direction", 0, 0, 1, 0);
            SetConst4(p, "rim_light_spread", 1, 1, 1, 1);
            SetConst4(p, "rimLightSpread", 1, 1, 1, 1);
            SetConst4(p, "rimLightTint", 1, 1, 1, 1);
            // World lightmap materials: lightmap red channel through the LUT, white palette, no shadow darkening.
            SetConst4(p, "monoLightmap_Dot", 1, 0, 0, 0);
            SetConst4(p, "diffuse_scale", 1, 1, 1, 1);
            SetConst4(p, "palette", 1, 1, 1, 1);
            SetConst4(p, "normal_map_brightness", 1, 1, 1, 1);
            SetConst4(p, "normal_map_multiplier", 1, 1, 1, 1);
            SetConst4(p, "spec_multiplier", 0.3f, 0.3f, 0.3f, 1);
        }

        // Textures by sampler name, and the default sampler state on every PS sampler.
        const RePcShaderHeader *psh = Container(item.ps);
        for (unsigned int s = 0; s < Device::MaxNumSamplerStates; ++s)
        {
            Device::SetState(g_sampler, s);
            Device::SetResource(g_white, s);
        }
        {
            ProgramVariableHandle h;
            if (item.ps->GetVariableHandleByName("lightmapLUTTexture", h) && h.GetDataType() == ProgramVariableHandle::DATATYPE_SAMPLER)
                Device::SetResource(g_lightmapLut, h.GetConstantIndex());
        }
        for (size_t t = 0; t < item.textures.size(); ++t)
        {
            ProgramVariableHandle h;
            if (item.ps->GetVariableHandleByName(item.textures[t].first.c_str(), h) &&
                h.GetDataType() == ProgramVariableHandle::DATATYPE_SAMPLER)
                Device::SetResource(item.textures[t].second, h.GetConstantIndex());
        }
        (void)psh;

        // Streams: the mesh helper's vertex buffers (stream i = vertex buffer i), else the mesh's buffer.
        const Rw4MeshHelper *helper = reinterpret_cast<const Rw4MeshHelper *>(mesh->m_pMeshHelper);
        if (helper != NULL && helper->numVertexBuffers > 0)
        {
            for (unsigned int s = 0; s < helper->numVertexBuffers && s < Device::MaxNumVertexBuffers; ++s)
            {
                VertexBuffer *vb = reinterpret_cast<VertexBuffer *>(helper->buffers[helper->numIndexBuffers + s].Get());
                if (vb != NULL)
                    Device::SetResource(vb, s, 0);
            }
        }
        else
        {
            Device::SetResource(mesh->m_pVertexBuffer, 0, 0);
        }

        if (mesh->m_bIsIndexed && mesh->m_pIndexBuffer != NULL && mesh->m_DrawParams.m_pDrawIndexedParameters != NULL)
        {
            Device::SetResource(mesh->m_pIndexBuffer, 0);
            Device::Draw(*mesh->m_DrawParams.m_pDrawIndexedParameters);
        }
        else if (!mesh->m_bIsIndexed && mesh->m_DrawParams.m_pDrawParameters != NULL)
        {
            Device::Draw(*mesh->m_DrawParams.m_pDrawParameters);
        }
    }
}

// ---- font ------------------------------------------------------------------------------------------
//
// The game's cFont (sk8/code/render/font/font.cpp) needs GraphicsMan's effect lists and material manager,
// so it is not linked here. This replays its renderengine calls step for step: LinkFont's glyph table,
// DownloadTexture_L8 / _ARGB8888 (Texture2D::Initialize + Lock(LOCK_WRITE) + the tile walk + Unlock),
// InitGraphics' FLOAT3 + FLOAT2 vertex descriptor and VertexProgramState, and DrawstringLocal's direct draw
// of PRIMITIVETYPE_QUADS through BeginDirectDraw / BeginBatch with VertexIterator5<Float1 x 5>. Shaders:
// font.vsh / font.psh / font_8.psh (the Font_default / Font_default8 effects).

// sk8/code/render/RenderView.h:410-477 (PC form as written by the converter, port/converter/src/fmt_font.cpp).
struct tCharTbl
{
    unsigned short index;
    unsigned char width;
    unsigned char height;
    unsigned short u;
    unsigned short v;
    signed char advance;
    signed char xoffset;
    signed char yoffset;
    unsigned char padto12bytes;
};
struct tFontHeader
{
    signed char id[4];
    int size;
    short version;
    short num;
    int flags;
    signed char xcenter;
    signed char ycenter;
    signed char ascent;
    signed char descent;
    int chartbl;
    int kerntbl;
    int shape;
};
struct tShape
{
    unsigned int type : 8;
    int next : 24;
    short width;
    short height;
    short centerx;
    short centery;
    int shapex : 12;
    unsigned int referenced : 1;
    unsigned int swizzled : 1;
    unsigned int transposed : 1;
    unsigned int reserved : 1;
    int shapey : 12;
    unsigned int mipmaps : 4;
};

const void *tShape_data(const tShape *shp)
{
    if (shp->referenced)
        return reinterpret_cast<const char *>(shp) + *reinterpret_cast<const unsigned int *>(shp + 1);
    return shp + 1;
}

struct ViewerFont
{
    struct Glyph
    {
        int code;
        float width, height, u, v, advance, xoffset, yoffset;
    };
    std::vector<Glyph> glyphs;
    Texture2D *texture = NULL;
    bool eightBit = false;
    float uvScaleX = 0, uvScaleY = 0;
    VertexDescriptor *vd = NULL;
    VertexProgramState *vps = NULL;
    ProgramBuffer *vs = NULL;
    ProgramBuffer *ps = NULL;
    BlendState *blend = NULL;
    DepthStencilState *depth = NULL;
};
ViewerFont g_font;

bool LoadViewerFont(const std::string &name)
{
    std::vector<uint8_t> data;
    const std::string bigPath = g_opt.data + "\\big\\miscboot.big";
    if (!re_viewer::ReadBigMember(bigPath, "data\\fonts\\" + name + ".gfn", &data) &&
        !re_viewer::ReadBigMember(bigPath, "fonts\\" + name + ".gfn", &data))
    {
        printf("font %s not found in %s\n", name.c_str(), bigPath.c_str());
        return false;
    }
    const tFontHeader *header = reinterpret_cast<const tFontHeader *>(data.data());
    if (data.size() < sizeof(tFontHeader) || memcmp(header->id, "FntG", 4) != 0 || header->version < 200)
    {
        printf("font %s: bad header\n", name.c_str());
        return false;
    }

    // LinkFont.
    const tCharTbl *charTbl = reinterpret_cast<const tCharTbl *>(data.data() + header->chartbl);
    for (int i = 0; i < header->num; ++i)
    {
        ViewerFont::Glyph g;
        g.code = charTbl[i].index;
        g.width = charTbl[i].width;
        g.height = charTbl[i].height;
        g.u = charTbl[i].u;
        g.v = charTbl[i].v;
        g.advance = charTbl[i].advance;
        g.xoffset = charTbl[i].xoffset;
        g.yoffset = charTbl[i].yoffset;
        g_font.glyphs.push_back(g);
    }

    // DownloadTexture: power-of-two height, L8 (type 25, stored as A8, values doubled) or 16-bit texels to
    // A8R8G8B8; source texels in tiles of 8x4 (L8) / 4x4 (16-bit), the texture linear.
    tShape *shape = reinterpret_cast<tShape *>(data.data() + header->shape);
    const int adjustedHeight = 1 << int(ceilf(logf(float(shape->height)) / logf(2.0f)));
    g_font.uvScaleX = 1.0f / float(shape->width);
    g_font.uvScaleY = 1.0f / float(adjustedHeight);
    g_font.eightBit = shape->type == 25;

    Texture2D::Parameters tp;
    tp.SetWidth(shape->width);
    tp.SetHeight(adjustedHeight);
    tp.SetMipLevels(1);
    tp.SetFormat(g_font.eightBit ? PIXELFORMAT_LIN_A8 : PIXELFORMAT_LIN_A8R8G8B8);
    g_font.texture = Texture2D::Initialize(GetRenderEngineAllocator()->Allocate(Texture2D::GetResourceDescriptor(tp), "font"), tp);

    const unsigned int tileW = g_font.eightBit ? 8 : 4, tileH = 4;
    const unsigned int bpp = g_font.eightBit ? 1 : 4;
    Texture::Locked locked;
    if (!g_font.texture->Texture::Lock(Texture::LOCK_WRITE, 0, 0, locked))
    {
        printf("font %s: Lock failed\n", name.c_str());
        return false;
    }
    uint8_t *dst = static_cast<uint8_t *>(locked.pixelData);
    for (unsigned int y = 0; y < locked.height; ++y)
        memset(dst + size_t(y) * locked.stride, 0, size_t(locked.width) * bpp);
    const unsigned int numXTiles = shape->width / tileW;
    const unsigned int numTexels = unsigned(shape->width) * unsigned(shape->height);
    const uint8_t *src8 = static_cast<const uint8_t *>(tShape_data(shape));
    const uint16_t *src16 = static_cast<const uint16_t *>(tShape_data(shape));
    for (unsigned int i = 0; i < numTexels; ++i)
    {
        const unsigned int tile = i / (tileW * tileH), inTile = i % (tileW * tileH);
        const unsigned int x = (tile % numXTiles) * tileW + inTile % tileW;
        const unsigned int y = (tile / numXTiles) * tileH + inTile / tileW;
        uint8_t *d = dst + size_t(y) * locked.stride + size_t(x) * bpp;
        if (g_font.eightBit)
        {
            d[0] = uint8_t(2 * src8[i]);
        }
        else
        {
            const uint16_t texel = src16[i];
            uint8_t a, r, gg, b;
            if (texel & 0x8000)
            {
                a = 0xFF;
                r = uint8_t((texel >> 7) & 0xF8);
                gg = uint8_t((texel >> 2) & 0xF8);
                b = uint8_t(texel << 3);
            }
            else
            {
                a = uint8_t((texel >> 8) & 0x70);
                r = uint8_t((texel >> 4) & 0xF0);
                gg = uint8_t(texel & 0xF0);
                b = uint8_t(texel << 4);
            }
            // A8R8G8B8 in memory on PC (little-endian D3DFMT_A8R8G8B8): B, G, R, A.
            d[0] = b;
            d[1] = gg;
            d[2] = r;
            d[3] = a;
        }
    }
    g_font.texture->Unlock(locked);

    // InitGraphics.
    VertexDescriptor::Parameters vdp;
    vdp.SetElementStream(0, 0);
    vdp.SetElementFormat(0, VERTEXFORMAT_FLOAT3);
    vdp.SetElementOffset(0, 0);
    vdp.SetElementType(0, VertexDescriptor::ELEMENTTYPE_XYZ);
    vdp.SetElementStream(1, 0);
    vdp.SetElementOffset(1, 12);
    vdp.SetElementFormat(1, VERTEXFORMAT_FLOAT2);
    vdp.SetElementType(1, VertexDescriptor::ELEMENTTYPE_TEX0);
    g_font.vd = VertexDescriptor::Initialize(GetRenderEngineAllocator()->Allocate(VertexDescriptor::GetResourceDescriptor(vdp), "fontvd"), vdp);
    g_font.vs = LoadProgram("font", ProgramBuffer::TYPE_VERTEX);
    g_font.ps = LoadProgram(g_font.eightBit ? "font_8" : "font", ProgramBuffer::TYPE_PIXEL);
    if (g_font.vs == NULL || g_font.ps == NULL)
        return false;
    VertexProgramState::Parameters vpsParams;
    vpsParams.vertexProgram = g_font.vs;
    vpsParams.vertexDescriptor = g_font.vd;
    vpsParams.discardVertexProgram = false;
    vpsParams.discardVertexDescriptor = false;
    g_font.vps = VertexProgramState::Initialize(
        GetRenderEngineAllocator()->Allocate(VertexProgramState::GetResourceDescriptor(vpsParams), "fontvps"), vpsParams);

    BlendState::Parameters bp;
    bp.SetBlendEnable(true);
    bp.SetSource(RenderTargetState::TARGETID_COLOR0, BlendState::INPUT_SRCALPHA);
    bp.SetDestination(RenderTargetState::TARGETID_COLOR0, BlendState::INPUT_INVSRCALPHA);
    g_font.blend = MakeState<BlendState>(bp);
    DepthStencilState::Parameters dp;
    dp.SetDepthEnable(false);
    dp.SetDepthWriteEnable(false);
    g_font.depth = MakeState<DepthStencilState>(dp);
    printf("font %s: %u glyphs, %dx%d %s texture\n", name.c_str(), unsigned(g_font.glyphs.size()), int(shape->width),
           adjustedHeight, g_font.eightBit ? "A8" : "A8R8G8B8");
    return true;
}

const ViewerFont::Glyph *FindGlyph(int c)
{
    for (size_t i = 0; i < g_font.glyphs.size(); ++i)
        if (g_font.glyphs[i].code == c)
            return &g_font.glyphs[i];
    return g_font.glyphs.empty() ? NULL : &g_font.glyphs[0];
}

// DrawstringLocal: one quad per character, screen pixels (matVP = the game's 2D ortho, y down).
void DrawText(float x, float y, float scale, const char *str, float r, float g, float b, float a)
{
    const unsigned int numChars = static_cast<unsigned int>(strlen(str));
    if (numChars == 0 || g_font.vps == NULL)
        return;
    PixelBuffer *back = Device::GetBackBuffer();
    Mat ortho = Identity();
    ortho.m[0][0] = 2.0f / float(back->GetWidth());
    ortho.m[1][1] = -2.0f / float(back->GetHeight());
    ortho.m[3][0] = -1.0f;
    ortho.m[3][1] = 1.0f;
    const Mat orthoT = Transpose(ortho);
    const Mat worldT = Transpose(Identity());

    Device::SetState(g_font.blend);
    Device::SetState(g_font.depth);
    Device::SetState(g_raster);
    Device::SetState(g_font.vps);
    Device::SetPixelProgram(g_font.ps);
    SetConst(g_font.vs, "matVP", &orthoT.m[0][0], 4);
    SetConst(g_font.vs, "matWorld", &worldT.m[0][0], 4);
    SetConst4(g_font.ps, "colour", r, g, b, a);
    ProgramVariableHandle h;
    if (g_font.ps->GetVariableHandleByName("textureSampler", h))
    {
        Device::SetState(g_sampler, h.GetConstantIndex());
        Device::SetResource(g_font.texture, h.GetConstantIndex());
    }

    Device::DirectDraw::Parameters directDrawParams;
    directDrawParams.SetPrimitiveType(PRIMITIVETYPE_QUADS);
    Device::DirectDraw::BatchIterator batch;
    Device::BeginDirectDraw(directDrawParams, batch);
    typedef VertexIterator5<VertexTypeFloat1, VertexTypeFloat1, VertexTypeFloat1, VertexTypeFloat1, VertexTypeFloat1> VertexIteratorXYZUV;
    VertexIteratorXYZUV it;
    if (batch.BeginBatch(4 * numChars, it))
    {
        for (const char *p = str; *p != 0; ++p)
        {
            const ViewerFont::Glyph *c = FindGlyph(static_cast<unsigned char>(*p));
            const float left = x + c->xoffset * scale;
            const float top = y + c->yoffset * scale;
            const float right = left + c->width * scale;
            const float bottom = top + c->height * scale;
            const float u0 = c->u * g_font.uvScaleX;
            const float v0 = c->v * g_font.uvScaleY;
            const float u1 = (c->width + c->u) * g_font.uvScaleX;
            const float v1 = (c->height + c->v) * g_font.uvScaleY;
            it.Write(left, top, 0.0f, u0, v0);
            it.Write(right, top, 0.0f, u1, v0);
            it.Write(right, bottom, 0.0f, u1, v1);
            it.Write(left, bottom, 0.0f, u0, v1);
            x += c->advance * scale;
        }
        batch.EndBatch(it);
    }
    Device::EndDirectDraw(batch);
}

// Shutdown as the game does it: every object made at run time released, then each arena released (its
// destruct callbacks unbind and destroy the GPU copies: cGameAssetManager::UpdateArenaRelease) and its
// memory freed. Leaves the device with no live resources for Device::Stop.
void FreeAll()
{
    for (size_t i = 0; i < g_items.size(); ++i)
        if (g_items[i].vps != NULL)
            g_items[i].vps->Release();
    g_items.clear();
    if (g_font.vps != NULL)
        g_font.vps->Release();
    if (g_font.vd != NULL)
        g_font.vd->Release();
    if (g_font.texture != NULL)
        g_font.texture->Release();
    if (g_font.blend != NULL)
        g_font.blend->Release();
    if (g_font.depth != NULL)
        g_font.depth->Release();
    g_font = ViewerFont();
    g_white->Release();
    g_lightmapLut->Release();
    g_blend->Release();
    g_depth->Release();
    g_raster->Release();
    g_sampler->Release();
    for (std::map<std::string, ProgramBuffer *>::iterator it = g_programs.begin(); it != g_programs.end(); ++it)
        if (it->second != NULL)
            it->second->Release();
    g_programs.clear();
    g_texturesByGuid.clear();
    for (size_t i = g_arenas.size(); i-- > 0;)
    {
        g_arenas[i]->arena->Release();
        GetRenderEngineAllocator()->Free(g_arenas[i]->resource);
        delete g_arenas[i];
    }
    g_arenas.clear();
}

bool Screenshot(const std::string &path)
{
    PixelBuffer *back = Device::GetBackBuffer();
    Texture2D::Parameters tp;
    tp.SetFlags(Texture::FLAG_RENDERABLE);
    tp.SetWidth(back->GetWidth());
    tp.SetHeight(back->GetHeight());
    tp.SetMipLevels(1);
    tp.SetFormat(PIXELFORMAT_A8R8G8B8);
    rw::Resource res = GetRenderEngineAllocator()->Allocate(Texture2D::GetResourceDescriptor(tp), "screenshot");
    Texture2D *tex = Texture2D::Initialize(res, tp);
    back->Xbox2ResolveTo(tex, 0, 0, 0, 0, 0, NULL, 1.0f, 0);
    Texture::Locked locked;
    bool ok = tex->Lock(Texture::LOCK_READ, 0, locked);
    if (ok)
    {
        std::vector<uint8_t> rgba(size_t(locked.width) * locked.height * 4);
        for (unsigned int y = 0; y < locked.height; ++y)
        {
            const uint8_t *src = static_cast<const uint8_t *>(locked.pixelData) + size_t(y) * locked.stride;
            uint8_t *dst = &rgba[size_t(y) * locked.width * 4];
            for (unsigned int x = 0; x < locked.width; ++x)
            {
                dst[4 * x + 0] = src[4 * x + 2];
                dst[4 * x + 1] = src[4 * x + 1];
                dst[4 * x + 2] = src[4 * x + 0];
                dst[4 * x + 3] = 255;
            }
        }
        tex->Unlock(locked);
        ok = re_viewer::WritePng(path, rgba.data(), locked.width, locked.height);
    }
    tex->Release();
    GetRenderEngineAllocator()->Free(res);
    printf("screenshot %s: %s\n", path.c_str(), ok ? "written" : "FAILED");
    return ok;
}

void ParseArgs(int argc, char **argv)
{
    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i];
        const bool more = i + 1 < argc;
        if (a == "--data" && more)
            g_opt.data = argv[++i];
        else if (a == "--arena" && more)
            g_opt.arenas.push_back(argv[++i]);
        else if (a == "--stream" && more)
            g_opt.stream = argv[++i];
        else if (a == "--records" && more)
        {
            const char *p = argv[++i];
            while (*p)
            {
                g_opt.records.push_back(static_cast<uint32_t>(strtoul(p, const_cast<char **>(&p), 0)));
                if (*p == ',')
                    ++p;
            }
        }
        else if (a == "--frames" && more)
            g_opt.frames = atoi(argv[++i]);
        else if (a == "--screenshot" && more)
            g_opt.screenshot = argv[++i];
        else if (a == "--vulkan")
            g_opt.vulkan = true;
        else if (a == "--debug")
            g_opt.debug = true;
        else if (a == "--max-meshes" && more)
            g_opt.maxMeshes = atoi(argv[++i]);
        else if (a == "--vs" && more)
            g_opt.vsOverride = argv[++i];
        else if (a == "--ps" && more)
            g_opt.psOverride = argv[++i];
        else if (a == "--yaw" && more)
            g_opt.yaw = static_cast<float>(atof(argv[++i]));
        else if (a == "--pitch" && more)
            g_opt.pitch = static_cast<float>(atof(argv[++i]));
        else if (a == "--dist" && more)
            g_opt.dist = static_cast<float>(atof(argv[++i]));
        else if (a == "--render-big" && more)
            g_renderBig = argv[++i];
        else if (a == "--font" && more)
            g_opt.font = argv[++i];
        else if (a == "--text" && more)
            g_opt.text = argv[++i];
        else if (a == "--scan-models" && more)
            g_opt.scanModels = atoi(argv[++i]);
        else if (a == "--vtx-offset" && more)
        {
            g_opt.vtxOffsetSet = sscanf(argv[++i], "%f,%f,%f,%f", &g_opt.vtxOffset[0], &g_opt.vtxOffset[1], &g_opt.vtxOffset[2],
                                        &g_opt.vtxOffset[3]) == 4;
        }
        else if (a == "--stream-index" && more)
            g_opt.streamIndex = argv[++i];
        else if (a == "--list")
            g_opt.listOnly = true;
    }
}

} // namespace

extern "C" void sk8_viewer_set_backend(bool vulkan, bool debug);

// rw asserts: print them and go on (the viewer is a diagnostic tool; a failed check is reported, not fatal).
bool ViewerAssert(const char *condition, const char *file, const char *function, unsigned int line, const char *format,
                  va_list args, unsigned int flags)
{
    printf("ASSERT %s (%s:%u %s)", condition, file, line, function != NULL ? function : "");
    if (format != NULL)
    {
        printf(": ");
        vprintf(format, args);
    }
    printf("\n");
    (void)flags;
    return false;
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (getenv("RE_VIEWER_TRACE") != NULL)
        printf("re_arena_viewer: main\n");
    sk8pc::CrashInstall(NULL);
    rw::core::debug::SetDebugPrintAssertFunction(ViewerAssert);
    ParseArgs(argc, argv);
    if (g_renderBig.empty())
        g_renderBig = g_opt.data + "\\big\\render.big";
    if (g_opt.vulkan)
        _putenv("SK8_RHI=vulkan");
    if (g_opt.debug)
        _putenv("SK8_RHI_DEBUG=1");

    // ArenaSystem::Init (sk8/code/util/arenasystem.cpp): the arena manager and the type registrations.
    static char arenaBuffer[16384];
    rw::core::arena::rwArenaOpen(arenaBuffer, sizeof(arenaBuffer), rw::core::arena::GetDefaultArenaMap());
    rw::collision::TriangleKDTreeProcedural::RegisterArenaReadCallbacks();
    rw::collision::ClusteredMesh::RegisterArenaReadCallbacks();
    rw::collision::Volume::RegisterArenaReadCallbacks();
    // Physics::World::World (sk8/code/physics/physicsworld.cpp) fills the volume function tables, which the
    // fixups of the world records' collision volumes need.
    rw::collision::Volume::InitializeVTable();
    renderengine::RegisterArenaReadCallbacks();
    renderengine::MeshHelper::RegisterArenaReadCallbacks();
    pegasus::RegisterArenaTypes();

    // The device (GraphicsMan's start order: Initialize, Start with the 720p parameters).
    Device::Initialize();
    Device::Parameters params(Device::Parameters::DISPLAYTYPE_HDTV_720P);
    if (!Device::Start(params))
    {
        printf("FAIL: Device::Start\n");
        return 1;
    }
    re_pc::AcquireThreadOwnership();
    MakeStates();

    // Content. The global texture arena first (GraphicsMan loads it at boot), indexed by its TOC.
    std::vector<uint8_t> bytes;
    {
        const std::string global = g_opt.data + "\\content\\textures\\globaltextures.rw4";
        if (re_viewer::ReadFile(global, &bytes))
        {
            rw::core::arena::Arena *arena = LoadArena("globaltextures", bytes);
            if (arena != NULL)
                printf("globaltextures: %u textures by GUID\n", IndexToc(arena));
        }
    }
    for (size_t i = 0; i < g_opt.arenas.size(); ++i)
    {
        const size_t big = g_opt.arenas[i].find(".big:");
        const bool read = big != std::string::npos
                              ? re_viewer::ReadBigMember(g_opt.arenas[i].substr(0, big + 4), g_opt.arenas[i].substr(big + 5), &bytes)
                              : re_viewer::ReadFile(g_opt.arenas[i], &bytes);
        if (!read)
        {
            printf("cannot read %s\n", g_opt.arenas[i].c_str());
            continue;
        }
        rw::core::arena::Arena *arena = LoadArena(g_opt.arenas[i], bytes);
        if (arena != NULL)
        {
            IndexToc(arena);
            AddArenaModels(arena, g_opt.arenas[i]);
        }
    }
    if (!g_opt.stream.empty())
    {
        std::vector<re_viewer::StreamRecord> records;
        re_viewer::ListStream(g_opt.stream, &records);
        for (size_t i = 0; i < records.size(); ++i)
            g_streamRecordById[records[i].id] = records[i].index;
        if (g_opt.scanModels == 0)
        {
            std::string cache = g_opt.streamIndex;
            if (cache.empty())
            {
                const char *tmp = getenv("TEMP");
                const size_t slash = g_opt.stream.find_last_of("\\/");
                cache = std::string(tmp != NULL ? tmp : ".") + "\\re_viewer_" +
                        g_opt.stream.substr(slash == std::string::npos ? 0 : slash + 1) + ".texidx";
            }
            BuildStreamTextureIndex(g_opt.stream, cache);
        }
        printf("%s: %u records\n", g_opt.stream.c_str(), unsigned(records.size()));
        if (g_opt.scanModels > 0)
        {
            // The records holding render models, from the unfixed dictionary (offsets from the arena start).
            int found = 0;
            const unsigned int modelType = pegasus::tRModelData::GetRwType();
            re_viewer::ForEachStreamRecord(g_opt.stream, [&](uint32_t index, uint64_t id, const std::vector<uint8_t> &b) {
                if (b.size() < sizeof(rw::core::arena::Arena) || memcmp(b.data(), "\x89RW4w32", 7) != 0)
                    return true;
                const rw::core::arena::Arena *h = reinterpret_cast<const rw::core::arena::Arena *>(b.data());
                const size_t dict = reinterpret_cast<size_t>(h->dictStart);
                if (dict + size_t(h->numUsed) * sizeof(rw::core::arena::ArenaDictEntry) > b.size())
                    return true;
                const rw::core::arena::ArenaDictEntry *e = reinterpret_cast<const rw::core::arena::ArenaDictEntry *>(b.data() + dict);
                int models = 0;
                for (unsigned int i = 0; i < h->numUsed; ++i)
                    if (e[i].typeId == modelType)
                        ++models;
                if (models > 0)
                {
                    printf("  record %u id 0x%016llx: %u objects, %d models, %u bytes\n", index,
                           static_cast<unsigned long long>(id), h->numUsed, models, unsigned(b.size()));
                    ++found;
                }
                return found < g_opt.scanModels;
            });
            return 0;
        }
        for (size_t i = 0; i < g_opt.records.size(); ++i)
        {
            if (!re_viewer::ReadStreamRecord(g_opt.stream, g_opt.records[i], &bytes))
                continue;
            char name[64];
            sprintf(name, "record %u", g_opt.records[i]);
            rw::core::arena::Arena *arena = LoadArena(name, bytes);
            if (arena != NULL)
            {
                IndexToc(arena);
                AddArenaModels(arena, name);
            }
        }
    }
    if (!g_opt.font.empty())
        LoadViewerFont(g_opt.font);
    printf("%u draw items, bounds (%.2f %.2f %.2f) - (%.2f %.2f %.2f)\n", unsigned(g_items.size()), g_bbMin[0], g_bbMin[1],
           g_bbMin[2], g_bbMax[0], g_bbMax[1], g_bbMax[2]);
    if (g_opt.listOnly)
        return 0;

    // Orbit camera around the bounds.
    float centre[3], radius = 0;
    for (int c = 0; c < 3; ++c)
    {
        if (g_bbMin[c] > g_bbMax[c])
        {
            g_bbMin[c] = -1;
            g_bbMax[c] = 1;
        }
        centre[c] = 0.5f * (g_bbMin[c] + g_bbMax[c]);
        radius += (g_bbMax[c] - g_bbMin[c]) * (g_bbMax[c] - g_bbMin[c]);
    }
    radius = 0.5f * sqrtf(radius);
    if (radius < 0.01f)
        radius = 1.0f;

    const int frames = g_opt.frames > 0 ? g_opt.frames : 600;
    PixelBuffer *back = Device::GetBackBuffer();
    for (int f = 0; f < frames; ++f)
    {
        const float yaw = (g_opt.yaw + (g_opt.frames > 0 ? 0.0f : f * 0.5f)) * 3.14159265f / 180.0f;
        const float pitch = g_opt.pitch * 3.14159265f / 180.0f;
        const float d = radius * 2.4f * g_opt.dist;
        const float eye[3] = {centre[0] + d * cosf(pitch) * sinf(yaw), centre[1] + d * sinf(pitch),
                              centre[2] - d * cosf(pitch) * cosf(yaw)};
        const float up[3] = {0, 1, 0};
        const Mat view = LookAtRH(eye, centre, up);
        const Mat proj = PerspectiveRH(0.8f, float(back->GetWidth()) / float(back->GetHeight()), radius * 0.05f, d + radius * 4);

        Device::FrameBegin();
        Device::SetState(Device::GetDefaultRenderTargetState());
        ViewportParameters viewport(*back, 0.0f, 1.0f);
        Device::SetViewport(viewport, RenderTargetState::TARGETID_COLOR0);
        ClearColorParameters cc;
        cc.SetColor(RGBA32(0.18f, 0.2f, 0.24f, 1.0f));
        ClearDepthStencilParameters cd;
        Device::Clear(cc, cd, RenderTargetState::TARGETID_COLOR0);

        DrawItems(view, proj, eye);
        if (g_font.vps != NULL)
        {
            const char *text = g_opt.text.empty() ? "SKATE. PC renderengine font test 0123456789" : g_opt.text.c_str();
            DrawText(42, 42, 1.0f, text, 0, 0, 0, 0.6f);
            DrawText(40, 40, 1.0f, text, 1.0f, 0.85f, 0.2f, 1.0f);
        }

        if (f == frames - 1 && !g_opt.screenshot.empty())
            Screenshot(g_opt.screenshot);
        Device::ShowPixelBuffer(back);
        Device::FrameEnd();
    }

    FreeAll();
    Device::Stop();
    Device::Release();
    return 0;
}
