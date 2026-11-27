// Apt movies: .apt (movie data), .const (constant file), .geo (the game's cast geometry).
//
// All three are direct memory images written by swfc / the game's geometry exporter: 32-bit
// file-relative offsets in place of pointers, every scalar in the host's byte order (big-endian
// Xenon). Nothing is swapped at load time:
//   .const  read by casts: AptLoader::CompleteLoad (packages/Apt/2.03.00/source/Apt/AptLoad.cpp:683),
//           AptCharacterAnimation::Resolve (AptAnimation.cpp:221), constants consumed in
//           AptActionInterpreter::_parseStream (AptActionInterpreter.cpp:261, Push items :545-630).
//   .apt    AptCharacterAnimation::Fixup (AptAnimation.cpp:99-330), AptMovie::resolve
//           (AptMovie.cpp:33-91), _parseStream (AptActionInterpreter.cpp:261-560) and the opcode
//           handlers, which read the inline operands in host order: aligned operand structs by cast
//           (_TONEXTALIGNED, :64), the unaligned PushWord / PushStringDictWord / PushFloat /
//           PushDWord operands byte by byte into a host-order union (:5183, :5337-5410) and the
//           TraceStart jump by an unaligned cast (:5064). So every multi-byte operand is host-endian.
//   .geo    Sk8::FE::AptAnimation::LoadGeometry (sk8/code/fe/apt/aptanimation.cpp:286) and
//           AptGeometryInfo / AptShape / AptRenderingUnitFactory (aptanimation.cpp:21-130,
//           aptrenderingunit.cpp:24-200), structs tAptCastGeometryInfo / tAptCastShape /
//           tAptCastRenderingElement (sk8/code/fe/fe_thumbnail.h:2101-2125); raw casts.
// The loaders in sk8/code/fe/apt/aptloadingintegration.cpp (:986-1030) only copy / decompress.
//
// Conversion: every field is swapped by its width (FlatSwap; every non-zero byte must be claimed).
// One field is not a plain swap: the 16-bit flag word of AptCharacter (m_shapeData /
// m_bitmapData / m_data, AptCharacter/AptCharacter.h:154-175) is a bit-field. The PPC compiler
// allocates bit-fields from the most significant bit, MSVC / clang-cl from the least significant,
// so the bits are re-packed (shape: m_bNotLoaded bit 15 -> 0, m_textID bits 0-14 -> 1-15; bitmap:
// m_bLoaded 15 -> 0, m_bBinded 14 -> 1; others: m_nDynamic 15 -> 0).
#include "fmt_util.h"

#include "sk8conv/io.h"

#include <cmath>
#include <set>

namespace sk8 {

namespace {

const uint32_t kUnresolvedParent = 0x09876543;     // APT_UNRESOLVED_PARENT_ANIM, AptAnimation.cpp:83

// Valid opcodes: entries of AptActionInterpreter::sGlobalTable that are not AptActionInvalid
// (AptActionInterpreter.cpp:1920-2125; _parseStream asserts the table entry, :401).
const uint8_t kValidOps[] = {0, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 23, 24, 28, 29, 32, 33, 34, 35, 36, 37, 38,
                             39, 40, 41, 42, 43, 44, 48, 49, 50, 51, 52, 53, 54, 55, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72,
                             73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 88, 89, 90, 91, 92, 93, 94, 96, 97, 98, 99, 100, 101,
                             102, 103, 105, 112, 113, 114, 115, 116, 117, 118, 119, 129, 131, 135, 136, 138, 139, 140, 142, 143, 148, 150,
                             153, 154, 155, 157, 158, 159, 161, 162, 163, 164, 165, 166, 167, 174, 175, 176, 177, 178, 179, 180, 181, 182,
                             183, 184};

bool finite_bits(uint32_t v) { return (v & 0x7F800000u) != 0x7F800000u; }

// ------------------------------------------------------------------ common walk helpers

struct Walk {
    FlatSwap& s;
    explicit Walk(FlatSwap& f) : s(f) {}
    [[noreturn]] void fail(const std::string& m) const { throw Error(m); }
    uint32_t w32(size_t o) {
        uint32_t v = s.u32(o);
        s.sw(o, 4);
        return v;
    }
    uint32_t f32(size_t o) {
        uint32_t v = w32(o);
        if (!finite_bits(v)) fail(strf("non-finite float at 0x%zX", o));
        return v;
    }
    void floats(size_t o, size_t n) {
        for (size_t i = 0; i < n; ++i) f32(o + 4 * i);
    }
    uint16_t w16(size_t o) {
        uint16_t v = s.u16(o);
        s.sw(o, 2);
        return v;
    }
    // offset into the file (0 = NULL allowed when `null_ok`)
    uint32_t ptr(size_t o, bool null_ok = true) {
        uint32_t v = w32(o);
        if (!v && !null_ok) fail(strf("NULL pointer at 0x%zX", o));
        if (v >= s.size()) fail(strf("pointer 0x%X at 0x%zX outside the file (0x%zX)", v, o, s.size()));
        return v;
    }
    // NUL-terminated string at `off`
    void str(uint32_t off) {
        if (!off) return;
        size_t e = off;
        while (e < s.size() && s.src()[e]) ++e;
        if (e >= s.size()) fail(strf("unterminated string at 0x%X", off));
        s.bytes(off, e - off + 1);
    }
    void str_ptr(size_t o) { str(ptr(o)); }
};

// ------------------------------------------------------------------ .const

// AptConstFile (_AptFile.h:38): char aMagic[20]; u32 pMainCharacter (offset into the .apt);
// int nConstants; AptConstantTable *aConstants (offset into the .const). AptConstantTable
// (_AptFile.h:19): {AptVirtualFunctionTable_Indices eType; union {char* (offset into the .const),
// float, int, register, bool, lookup}}.
struct ConstInfo {
    uint32_t main = 0, count = 0;
    std::vector<uint32_t> types;
};

void walk_const(FlatSwap& s, ConstInfo* info) {
    Walk w(s);
    static const char kMagic[] = "Apt constant file\x1a";
    if (s.size() < 32 || memcmp(s.src(), kMagic, 18) != 0) w.fail("no 'Apt constant file' magic");
    s.bytes(0, 20);
    const uint32_t main = w.w32(0x14), n = w.w32(0x18), tab = w.w32(0x1C);
    if (tab > s.size()) w.fail("constant table offset outside the file");
    if (n > (s.size() - tab) / 8) w.fail("constant count past the end");
    ConstInfo ci;
    ci.main = main;
    ci.count = n;
    for (uint32_t i = 0; i < n; ++i) {
        const size_t e = tab + 8 * size_t(i);
        const uint32_t t = w.w32(e);
        ci.types.push_back(t);
        switch (t) {
        case 1: w.str_ptr(e + 4); break;                 // AptVFT_StringValue
        case 6: w.f32(e + 4); break;                     // AptVFT_Float
        case 3: case 4: case 5: case 7: case 8:          // None, Register, Boolean, Integer, Lookup
            w.w32(e + 4);
            break;
        default: w.fail(strf("constant %u has type %u (_parseStream handles 1, 3-8)", i, t));
        }
    }
    if (info) *info = ci;
}

// ------------------------------------------------------------------ .apt

class AptWalk : public Walk {
public:
    AptWalk(FlatSwap& f, const ConstInfo& c) : Walk(f), ci_(c) {}

    void run() {
        static const char kTag[] = "Apt Data:1:7:4\x1a";
        if (s.size() < 16 || memcmp(s.src(), kTag, 9) != 0) fail("no 'Apt Data:' tag");
        // IsBuiltForDecoupling / CheckCorrectPtrSize (AptAnimation.cpp:33-60): ":1" and pointer size 4
        if (s.src()[8] != ':' || s.src()[9] != '1' || s.src()[12] != ':' || s.src()[13] != '4') fail("tag is not 'Apt Data:1:x:4'");
        size_t e = 0;
        while (e < s.size() && s.src()[e]) ++e;
        s.bytes(0, e + 1);
        const uint32_t m = ci_.main;
        if (!m || m >= s.size()) fail("main character offset (from .const) outside the .apt");
        if (s.u32(m) != 9) fail("main character is not an animation");
        animation(m);
        if (const_index_ > ci_.count) fail(strf("streams use %u constants, the .const has %u", const_index_, ci_.count));
    }

private:
    const ConstInfo& ci_;
    uint32_t const_index_ = 0;           // nCurrentConstantIndex (AptAnimation.cpp:226)
    uint32_t n_chars_ = 0;
    std::set<uint32_t> streams_;

    // AptCharacter header (AptCharacter.h:196): eType, pParentAnim, flag union (u16 m_nRef + u16
    // bit-field), m_pAnimFile (AptSharedPtr: one pointer, NULL in the file).
    void header(uint32_t c, uint32_t type) {
        w32(c);
        if (w32(c + 4) != kUnresolvedParent) fail(strf("character at 0x%X: pParentAnim is not 0x09876543", c));
        w16(c + 8);
        flags(c + 10, type);
        if (w32(c + 12) != 0) fail(strf("character at 0x%X: m_pAnimFile not NULL", c));
    }

    void flags(size_t o, uint32_t type) {
        const uint16_t v = s.u16(o);
        s.sw(o, 2);
        const bool from_big = s.from() == kBig;
        auto bit_be = [](uint16_t x, int i) { return (x >> (15 - i)) & 1u; };   // i-th declared bit
        auto bit_le = [](uint16_t x, int i) { return (x >> i) & 1u; };
        uint16_t outv = 0;
        if (type == 1) {        // shape: m_bNotLoaded : 1, m_textID : 15
            uint32_t nl, id;
            if (from_big) {
                nl = bit_be(v, 0);
                id = v & 0x7FFF;
                outv = uint16_t(nl | (id << 1));
            } else {
                nl = bit_le(v, 0);
                id = v >> 1;
                outv = uint16_t((nl << 15) | id);
            }
            if (id >= n_chars_) fail(strf("shape at 0x%zX: m_textID %u out of range", o - 10, id));
        } else {
            const int nbits = type == 7 ? 2 : 1;      // bitmap: m_bLoaded, m_bBinded; others: m_nDynamic
            for (int i = 0; i < nbits; ++i) {
                const uint32_t b = from_big ? bit_be(v, i) : bit_le(v, i);
                outv = uint16_t(outv | (from_big ? (b << i) : (b << (15 - i))));
            }
            const uint16_t used = from_big ? uint16_t(nbits == 2 ? 0xC000 : 0x8000) : uint16_t(nbits == 2 ? 0x0003 : 0x0001);
            if (v & ~used) fail(strf("character at 0x%zX: undeclared flag bits 0x%04X", o - 10, v));
        }
        s.from().other().w16(&s.out[o], outv);
    }

    // AptCharacterAnimation (AptCharacter.h:96): AptMovie (12), nCharacters, apCharacters, nWidth,
    // nHeight, nMillisecondsPerFrame, nImports, aImports, nExports, aExports, nCurrentConstantIndex.
    void animation(uint32_t c) {
        const uint32_t a = c + 16;
        const uint32_t nchar = s.u32(a + 12);
        if (nchar == 0 || nchar > 100000) fail("implausible character count");
        n_chars_ = nchar;
        header(c, 9);
        const uint32_t chars = ptr(a + 16, false);
        w32(a + 12);
        w32(a + 20);
        w32(a + 24);
        w32(a + 28);
        const uint32_t nimp = w32(a + 32), imps = ptr(a + 36), nexp = w32(a + 40), exps = ptr(a + 44);
        if (w32(a + 48) != 0) fail("nCurrentConstantIndex not 0 in the file");
        if (nexp > 10000 || nimp > 10000) fail("implausible import / export count");
        // exports (AptExport, _Apt.h:358): {char* szName; int nID}
        for (uint32_t i = 0; i < nexp; ++i) {
            str_ptr(exps + 8 * i);
            if (w32(exps + 8 * i + 4) >= nchar) fail("export id out of range");
        }
        // imports (AptImport, _Apt.h:349): {szFile, szName, nID, AptSharedPtr file (NULL)}
        std::set<uint32_t> imported;
        for (uint32_t i = 0; i < nimp; ++i) {
            const uint32_t e = imps + 16 * i;
            str_ptr(e);
            str_ptr(e + 4);
            const uint32_t id = w32(e + 8);
            if (id >= nchar) fail("import id out of range");
            imported.insert(id);
            if (w32(e + 12) != 0) fail("import file pointer not NULL");
        }
        // the character list, in Fixup's order (index order: the constants are consumed so)
        std::vector<uint32_t> list(nchar);
        for (uint32_t i = 0; i < nchar; ++i) list[i] = ptr(chars + 4 * i);
        if (list[0] != c) fail("apCharacters[0] is not the main character");
        for (uint32_t i = 0; i < nchar; ++i) {
            const uint32_t ch = list[i];
            if (!ch) continue;
            if (imported.count(i)) fail(strf("imported character %u has data", i));
            if (i == 0) {
                movie(a);
                continue;
            }
            character(ch, i);
        }
    }

    void character(uint32_t c, uint32_t index) {
        const uint32_t type = s.u32(c);
        const uint32_t d = c + 16;
        if (type == 9) fail("animation character at index != 0");
        header(c, type);
        switch (type) {
        case 1:    // shape (AptCharacter.h:33): AptRect, zID (== character index in the file, :183)
            floats(d, 4);
            if (w32(d + 16) != index) fail(strf("shape %u: zID is not its index", index));
            break;
        case 2:    // text (:46): AptRect, nFontID, eAlignment, nColour, fFontHeight, bReadOnly, bMultiLine, bWordWrap, szInitialText, szVariable
            floats(d, 4);
            w32(d + 16);
            if (w32(d + 20) > 4) fail("text alignment out of range");
            w32(d + 24);
            f32(d + 28);
            w32(d + 32);
            w32(d + 36);
            w32(d + 40);
            str_ptr(d + 44);
            str_ptr(d + 48);
            break;
        case 3: {  // font (:61): szName, nGlyphs, apGlyphs (character indices)
            str_ptr(d);
            const uint32_t n = w32(d + 4), g = ptr(d + 8);
            if (n > 65536) fail("implausible glyph count");
            for (uint32_t i = 0; i < n; ++i)
                if (w32(g + 4 * i) >= n_chars_) fail("font glyph index out of range");
            break;
        }
        case 5:    // sprite (:76): AptMovie
            movie(d);
            break;
        case 7:    // bitmap (:88): zID (== index, AptAnimation.cpp:274)
            if (w32(d) != index) fail(strf("bitmap %u: zID is not its index", index));
            break;
        case 8:    // morph (:40): start / end character (indices)
            if (w32(d) >= n_chars_ || w32(d + 4) >= n_chars_) fail("morph character index out of range");
            break;
        case 10: { // static text (:139): AptRect, AptMatrix, nFontRecords, aRecords
            floats(d, 10);
            const uint32_t n = w32(d + 40), r = ptr(d + 44);
            if (n > 65536) fail("implausible font record count");
            for (uint32_t i = 0; i < n; ++i) {
                // AptCharacterStaticTextRecords (_Apt.h:335, 56 bytes)
                const uint32_t e = r + 56 * i;
                w32(e);
                floats(e + 4, 11);
                const uint32_t ng = w32(e + 48), gl = ptr(e + 52);
                if (ng > 65536) fail("implausible glyph count");
                s.sw(gl, 2, size_t(ng) * 2);     // AptCharacterGlyphEntry {short nIndex, nAdvance}
            }
            break;
        }
        default:
            // button / sound assert in Fixup (compiled out), video / none: layout not described
            fail(strf("character %u has type %u (no layout described)", index, type));
        }
    }

    // AptMovie (AptMovie.h:28): nFrames, aFrames, phLabels (NULL in the file, AptMovie.cpp:31)
    void movie(uint32_t m) {
        const uint32_t n = w32(m), f = ptr(m + 4);
        if (w32(m + 8) != 0) fail("movie phLabels not NULL");
        if (n > 100000) fail("implausible frame count");
        for (uint32_t i = 0; i < n; ++i) {
            // AptFrame (_Apt.h:287): nControls, apControls
            const uint32_t fr = f + 8 * i;
            const uint32_t nc = w32(fr), ctl = ptr(fr + 4);
            if (nc > 100000) fail("implausible control count");
            for (uint32_t j = 0; j < nc; ++j) control(ptr(ctl + 4 * j, false));
        }
    }

    // AptControl (_Apt.h:270): eType + union (AptMovie::resolve, AptMovie.cpp:41-87)
    void control(uint32_t c) {
        const uint32_t t = w32(c);
        switch (t) {
        case 1:    // DoAction: aActionStream
            stream(ptr(c + 4, false));
            break;
        case 2:    // FrameLabel: szLabel; swfc writes two more words (seen: 7, then the frame
                   // index) that this version does not read (AptControlFrameLabel has szLabel only)
            str_ptr(c + 4);
            w32(c + 8);
            w32(c + 12);
            break;
        case 3: {  // PlaceObject2 (_Apt.h:236, 60 bytes)
            w32(c + 4);                       // eFlags
            w32(c + 8);                       // nDepth
            w32(c + 12);                      // nCharacterID
            floats(c + 16, 6);                // AptMatrix
            w32(c + 40);                      // ncxform.nScale (ARGB word, aptcxform.h:138)
            w32(c + 44);                      // ncxform.nBias
            f32(c + 48);                      // fRatio
            str_ptr(c + 52);                  // szName
            w32(c + 56);                      // nClipDepth
            const uint32_t pa = ptr(c + 60);  // pActions -> AptEventActionSet {n, aEventActions}
            if (pa) {
                const uint32_t n = w32(pa), ev = ptr(pa + 4);
                if (n > 1000) fail("implausible event action count");
                for (uint32_t k = 0; k < n; ++k) {
                    // AptEventActionBlock (_aptactions.h:522): nTriggers, nKeyCode, aActionStream
                    w32(ev + 12 * k);
                    w32(ev + 12 * k + 4);
                    stream(ptr(ev + 12 * k + 8, false));
                }
            }
            break;
        }
        case 4:    // RemoveObject2: nDepth
        case 5:    // BackgroundColour: nColour
            w32(c + 4);
            break;
        case 8:    // DoInitAction: nSpriteID, aActionStream
            w32(c + 4);
            stream(ptr(c + 8, false));
            break;
        default: fail(strf("frame control type %u (no layout described)", t));
        }
    }

    // _parseStream (AptActionInterpreter.cpp:261): opcode bytes, operands as the handlers read them.
    void stream(uint32_t start) {
        if (!streams_.insert(start).second) fail(strf("action stream at 0x%X referenced twice", start));
        static std::vector<bool> valid = [] {
            std::vector<bool> v(256, false);
            for (uint8_t o : kValidOps) v[o] = true;
            return v;
        }();
        std::set<uint32_t> starts;
        std::vector<std::pair<uint32_t, uint32_t>> targets;      // (target, source op)
        uint32_t p = start;
        auto align = [&] {
            const uint32_t q = (p + 3) & ~3u;
            if (q > p) s.pad(p, q - p);
            p = q;
        };
        auto delta_target = [&](uint32_t base, uint32_t d, uint32_t op) { targets.push_back({uint32_t(int64_t(base) + int32_t(d)), op}); };
        for (;;) {
            if (p >= s.size()) fail(strf("action stream at 0x%X runs past the end", start));
            const uint32_t op_at = p;
            const uint8_t op = s.u8(p);
            s.bytes(p, 1);
            starts.insert(p);
            ++p;
            if (!valid[op]) fail(strf("invalid opcode %u at 0x%X", op, op_at));
            if (op == 0) break;
            switch (op) {
            case 176: case 177: case 178: case 179: case 181: case 174: case 175: case 162:
                s.bytes(p, 1);     // byte operand (dictionary index / PushByte)
                p += 1;
                break;
            case 182: case 163:    // PushWord / PushStringDictWord: unaligned 16-bit, host order (:5183, :5370)
                w16(p);
                p += 2;
                break;
            case 161: case 164: case 165: case 166: case 167:    // PushString*: char*
                align();
                str_ptr(p);
                p += 4;
                break;
            case 150: case 136: {  // Push / DefineDictionary: AptConstantPool {nItems, apItems (constant indices)}
                align();
                const uint32_t n = w32(p), it = ptr(p + 4, n == 0);
                p += 8;
                if (n > 65536) fail("implausible push item count");
                for (uint32_t i = 0; i < n; ++i) {
                    const uint32_t k = w32(it + 4 * i);
                    if (k != const_index_) fail(strf("push constant %u, expected %u (AptActionInterpreter.cpp:559)", k, const_index_));
                    if (k >= ci_.count) fail("push constant index past the .const table");
                    ++const_index_;
                }
                break;
            }
            case 157: case 153: case 184:     // branches: nTargetDelta from the end of the operand
                align();
                {
                    const uint32_t d = w32(p);
                    p += 4;
                    delta_target(p, d, op_at);
                }
                break;
            case 131:              // GetUrl: szUrl, szWin
                align();
                str_ptr(p);
                str_ptr(p + 4);
                p += 8;
                break;
            case 129: case 159: case 135:     // GotoFrame nFrame, GotoFrame2 bPlay, StoreRegister nRegister
                align();
                w32(p);
                p += 4;
                break;
            case 139: case 140:    // SetTarget szTarget, GotoLabel szLabel
                align();
                str_ptr(p);
                p += 4;
                break;
            case 155: {            // DefineFunction (24 bytes): szName, nParams, aszParams, nCodeSize, constantPool
                align();
                str_ptr(p);
                const uint32_t n = w32(p + 4), ap = ptr(p + 8, n == 0), size = w32(p + 12);
                w32(p + 16);
                w32(p + 20);
                if (n > 256) fail("implausible parameter count");
                for (uint32_t i = 0; i < n; ++i) str_ptr(ap + 4 * i);
                p += 24;
                targets.push_back({p + size, op_at});
                break;
            }
            case 142: {            // DefineFunction2 (28 bytes): szName, nParams, s16 nRegisterCount, s16 nFlags, aszParams, nCodeSize, constantPool
                align();
                str_ptr(p);
                const uint32_t n = w32(p + 4);
                w16(p + 8);
                w16(p + 10);
                const uint32_t ap = ptr(p + 12, n == 0), size = w32(p + 16);
                w32(p + 20);
                w32(p + 24);
                if (n > 256) fail("implausible parameter count");
                for (uint32_t i = 0; i < n; ++i) {
                    w32(ap + 8 * i);           // AptRegisterParam::nRegister
                    str_ptr(ap + 8 * i + 4);   // szParamName
                }
                p += 28;
                targets.push_back({p + size, op_at});
                break;
            }
            case 148: {            // With: pEnd (relative to the end of the operand)
                align();
                const uint32_t d = w32(p);
                p += 4;
                delta_target(p, d, op_at);
                break;
            }
            case 143: {            // Try (20 bytes): 3 sizes, u8 flags, 2 pad, u8 register, szCaughtVarName
                align();
                const uint32_t a = w32(p), b = w32(p + 4), c = w32(p + 8);
                s.bytes(p + 12, 4);
                const uint8_t fl = s.u8(p + 12);
                if (fl & 4) w32(p + 16);
                else str_ptr(p + 16);
                p += 20;
                targets.push_back({p + a + b + c, op_at});
                break;
            }
            case 180: case 183:    // PushFloat / PushDWord: unaligned 32-bit, host order (:5337, :5391)
                if (op == 180) f32(p);
                else w32(p);
                p += 4;
                break;
            case 119: {            // TraceStart: unaligned u32 jump from the operand start (:5064)
                const uint32_t d = w32(p);
                delta_target(p, d, op_at);
                p += 4;
                break;
            }
            default: break;        // no operand (_parseStream default)
            }
        }
        for (const auto& t : targets)
            if (!starts.count(t.first))
                fail(strf("jump / block end of the opcode at 0x%X lands at 0x%X, not on an opcode of its stream", t.second, t.first));
    }
};

// ------------------------------------------------------------------ .geo

// tAptCastGeometryInfo {char Header[4] "Sk8"; int NumShapes; tAptCastShape* pShapes[NumShapes]}
// tAptCastShape {int ID; int NumElements; tAptCastRenderingElement* ppRenderingElements[]}
// tAptCastRenderingElement {eAptRenderType Type; float r, g, b, a; int AptTextureID;
//   AptMatrix TextureMatrix; int NumPrims; float pData[NumPrims * 3 vertices * 2]}
// (fe_thumbnail.h:2101-2125; vertex count NumPrims * 3: AptVectorUnit, aptrenderingunit.cpp:183;
// textured units assert NumPrims == 2 and read 6 x/y pairs, :17-33)
void walk_geo(FlatSwap& s) {
    Walk w(s);
    if (s.size() < 8 || memcmp(s.src(), "Sk8", 4) != 0) w.fail("no 'Sk8' header");
    s.bytes(0, 4);
    const uint32_t n = w.w32(4);
    if (n > (s.size() - 8) / 4) w.fail("shape count past the end");
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t sh = w.ptr(8 + 4 * i, false);
        w.w32(sh);
        const uint32_t ne = w.w32(sh + 4);
        if (ne > 100000) w.fail("implausible element count");
        for (uint32_t j = 0; j < ne; ++j) {
            const uint32_t e = w.ptr(sh + 8 + 4 * j, false);
            const uint32_t type = w.w32(e);
            // LINE (0): the factory makes no unit for it (aptrenderingunit.cpp:304), only Type is
            // read; its data is NumPrims x {x0, y0, x1, y1} (as written; checked by coverage)
            if (type > 3) w.fail(strf("rendering element type %u", type));
            w.floats(e + 4, 4);
            w.w32(e + 20);
            w.floats(e + 24, 6);
            const uint32_t np = w.w32(e + 48);
            if (type >= 2 && np != 2) w.fail("textured element without 2 triangles");
            if (np == 0 || np > 1000000) w.fail("implausible primitive count");
            w.floats(e + 52, size_t(np) * (type == 0 ? 4 : 6));
        }
    }
}

// ------------------------------------------------------------------ format glue

std::string sibling_name(const std::string& rel, const char* ext) { return replace_ext(rel, ext); }

FileConvResult convert_const(const FileConvInput& in) {
    try {
        return fmt_converted(flat_convert(*in.data, [](FlatSwap& s) { walk_const(s, nullptr); }, "apt .const"));
    } catch (const std::exception& e) {
        return fmt_pending(e.what());
    }
}
std::string verify_const(const FileConvInput& in, const FileConvResult& r) {
    return flat_roundtrip(*in.data, r.out, [](FlatSwap& s) { walk_const(s, nullptr); }, "apt .const");
}

bool load_const_info(const FileConvInput& in, ConstInfo* ci, std::string* why) {
    std::vector<uint8_t> c;
    if (!in.sibling || !in.sibling(sibling_name(in.rel, ".const"), &c)) {
        *why = "its .const (main character offset, constant table) is not available";
        return false;
    }
    FlatSwap s(c, kBig);
    walk_const(s, ci);
    return true;
}

FileConvResult convert_apt(const FileConvInput& in) {
    try {
        ConstInfo ci;
        std::string why;
        if (!load_const_info(in, &ci, &why)) return fmt_pending(why);
        return fmt_converted(flat_convert(*in.data, [&](FlatSwap& s) { AptWalk(s, ci).run(); }, "apt .apt"));
    } catch (const std::exception& e) {
        return fmt_pending(e.what());
    }
}
std::string verify_apt(const FileConvInput& in, const FileConvResult& r) {
    ConstInfo ci;
    std::string why;
    if (!load_const_info(in, &ci, &why)) return why;
    return flat_roundtrip(*in.data, r.out, [&](FlatSwap& s) { AptWalk(s, ci).run(); }, "apt .apt");
}

FileConvResult convert_geo(const FileConvInput& in) {
    try {
        return fmt_converted(flat_convert(*in.data, walk_geo, "apt .geo"));
    } catch (const std::exception& e) {
        return fmt_pending(e.what());
    }
}
std::string verify_geo(const FileConvInput& in, const FileConvResult& r) { return flat_roundtrip(*in.data, r.out, walk_geo, "apt .geo"); }

bool match_apt(const std::string&, const std::string&, const std::string& ext, const uint8_t* h, size_t n) {
    return ext == ".apt" && n >= 9 && memcmp(h, "Apt Data:", 9) == 0;
}
bool match_const(const std::string&, const std::string&, const std::string& ext, const uint8_t* h, size_t n) {
    return ext == ".const" && n >= 17 && memcmp(h, "Apt constant file", 17) == 0;
}
bool match_geo(const std::string&, const std::string&, const std::string& ext, const uint8_t* h, size_t n) {
    return ext == ".geo" && n >= 4 && memcmp(h, "Sk8", 4) == 0;
}

} // namespace

void register_fmt_apt() {
    FileFormat a{"apt", "Apt movie data (in-place image: characters, frames, ActionScript operands): swapped by field, flag bits re-packed",
                 "Apt/2.03.00 AptAnimation.cpp:99-330, AptMovie.cpp:33-91, AptActionInterpreter.cpp:261-560,5064-5410; apt-v1",
                 match_apt, convert_apt, verify_apt};
    FileFormat c{"apt-const", "Apt constant file: header + constant table swapped, strings kept",
                 "Apt/2.03.00 AptLoad.cpp:683, _AptFile.h:19-46, AptActionInterpreter.cpp:545-630; apt-const-v1", match_const,
                 convert_const, verify_const};
    FileFormat g{"apt-geo", "Apt cast geometry (Sk8 .geo): shapes / rendering elements swapped",
                 "sk8/code/fe/apt/aptanimation.cpp:21-130,286; aptrenderingunit.cpp:24-200; fe_thumbnail.h:2101; apt-geo-v1",
                 match_geo, convert_geo, verify_geo};
    register_file_format(a);
    register_file_format(c);
    register_file_format(g);
}

} // namespace sk8
