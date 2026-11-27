// File classification for the tree driver: what each file kind is and what the converter does
// with it. Evidence: docs/survey_assets.md section 5 (readers and endian handling per format).
#include "sk8conv/tree.h"

#include "sk8conv/fileconv.h"
#include "sk8conv/io.h"

#include <cstring>

namespace sk8 {

const char* item_kind_name(ItemKind k) {
    switch (k) {
    case ItemKind::Arena: return "arena";
    case ItemKind::Big: return "big";
    case ItemKind::Stream: return "stream";
    case ItemKind::Toc: return "toc";
    case ItemKind::Copy: return "copy";
    case ItemKind::Pending: return "pending";
    case ItemKind::Drop: return "drop";
    case ItemKind::Companion: return "companion";
    case ItemKind::Convert: return "convert";
    }
    return "?";
}

namespace {

bool looks_like_text(const uint8_t* p, size_t n) {
    size_t i = 0;
    if (n >= 3 && p[0] == 0xEF && p[1] == 0xBB && p[2] == 0xBF) i = 3;   // UTF-8 BOM
    for (; i < n; ++i) {
        const uint8_t c = p[i];
        if (c == 0) return false;
        if (c < 0x20 && c != '\t' && c != '\r' && c != '\n' && c != 0x1A && c != 0x0C) return false;
    }
    return true;
}

} // namespace

Classification classify(const std::string& rel, const uint8_t* head, size_t len) {
    const std::string ext = ext_of(rel);
    const std::string base = lower(rel.substr(rel.find_last_of("/\\") == std::string::npos ? 0 : rel.find_last_of("/\\") + 1));
    auto is = [&](std::initializer_list<const char*> l) {
        for (const char* e : l)
            if (ext == e) return true;
        return false;
    };
    // containers and tables
    if (ext == ".big") return {ItemKind::Big, "BIGF/BIG4 archive: rewritten with converted members"};
    if (ext == ".bh") return {ItemKind::Companion, ".bh index: regenerated with its .big (entries little-endian)"};
    if (ext == ".xsf" || ext == ".psf") return {ItemKind::Stream, "SFIL stream: records re-written, payloads converted"};
    if (is({".xsm", ".xst", ".xss", ".xmm", ".psm", ".pst", ".pss", ".pmm"}))
        return {ItemKind::Companion, "stream table: rewritten with its stream"};
    if (ext == ".rx2" || ext == ".psg" || ext == ".rps3") {     // PS3: .psg, Apt textures .rps3 (docs/ps3_source.md)
        if (is_arena(head, len)) return {ItemKind::Arena, "RW4 arena -> RW4w32"};
        return {ItemKind::Pending, "arena name without the RW4 magic"};
    }
    // PS3 disc: the save-data icons of the PS3 system menu (fe/memcard/ICON0.PNG, PIC1.PNG, ICON1.PAM); the game
    // code (Xbox) never reads them
    if ((ext == ".png" || ext == ".pam") && lower(rel).find("memcard/") != std::string::npos)
        return {ItemKind::Drop, "PS3 save-data icon (system menu), not read by the game"};
    if (ext == ".toc") {
        if (len >= 4 && memcmp(head, "ATOC", 4) == 0) return {ItemKind::Toc, "ATOC asset table: little-endian, PC descriptors"};
        return {ItemKind::Pending, ".toc without the ATOC magic"};
    }
    // Retail disc only (render.big): seven "_graffiti" effects that the 2007-10-11 build the PC code matches no
    // longer has. No world / character data references them (all of it is identical in both builds), the PC
    // shader tree has no program for them, and lightmap_graffiti.fxml declares Effect Name="lightmap", so the
    // preload of every data\render\*.fxml (materialeffects.cpp:329) would redefine the real "lightmap" effect.
    // docs/first_run_import.md "Retail disc".
    if (is({".fxml", ".o"})) {
        static const char* const kRetailGraffiti[] = {"detailnormallightmap", "detailspeclightmap", "environmentmap",
                                                      "environmentsimplemap", "environmenttransmap", "lightmap", "specnormalmap"};
        std::string lr = lower(rel);
        for (char& c : lr)
            if (c == '\\') c = '/';
        for (const char* g : kRetailGraffiti)
            for (const char* suffix : {"_graffiti.fxml", "_graffiti.psh.o"})
                if (base == std::string(g) + suffix && lr.find("render/") != std::string::npos)
                    return {ItemKind::Drop, "retail-only _graffiti effect: not in the build the PC code matches, no PC shader"};
    }
    // registered non-arena formats (fileconv.h)
    if (const FileFormat* f = find_file_format(rel, head, len)) return {ItemKind::Convert, f->reason, f};
    // endian-neutral content (survey section 5: "none")
    if (is({".lua", ".xml", ".fxml", ".lef", ".pat", ".shk", ".cfg", ".txt", ".pl"})) {
        if (looks_like_text(head, len)) return {ItemKind::Copy, "text (Lua / XML / config): byte-oriented"};
        return {ItemKind::Pending, "text-named file with binary content"};
    }
    if (ext == ".loc") {
        if (len >= 4 && memcmp(head, "LOCH", 4) == 0)
            return {ItemKind::Pending, "Localizer LOCH chunk file (Localizer.cpp:261-318 swaps on load: direction unconfirmed)"};
        if (looks_like_text(head, len)) return {ItemKind::Copy, "XML location table (text)"};
        return {ItemKind::Pending, "unknown .loc content"};
    }
    if (ext == ".r2b")
        return {ItemKind::Copy, "ROPA2 file is little-endian on disc; the game swaps on load (ropa/Effect.cpp:884-930): "
                                "the PC build must make that swap a no-op"};
    if (ext == ".rgb") return {ItemKind::Copy, "colour cube: byte triples"};
    if (ext == ".jpg") return {ItemKind::Copy, "JPEG byte stream"};
    // not assets
    if (ext == ".updb") return {ItemKind::Drop, "shader debug database (XML), not loaded by the game"};
    if (is({".dll", ".pdb", ".map"})) return {ItemKind::Drop, "Xbox job code / symbols, not assets"};
    if (ext == ".xbx") return {ItemKind::Drop, "Xbox memory-card icon"};
    // formats not handled yet
    if (ext == ".vlt" || (ext == ".bin" && base == "skater.bin"))
        return {ItemKind::Pending, "attribsys vault (schema-driven layout)"};
    if (ext == ".bin" && base.compare(0, 9, "language_") == 0) return {ItemKind::Pending, "Localizer language chunk file"};
    if (ext == ".bin" && base == "ice.bin") return {ItemKind::Pending, "ICE data (ICEData.cpp:310 has a swap routine)"};
    if (ext == ".bin" && len >= 4 && memcmp(head, "subt", 4) == 0) return {ItemKind::Pending, "subtitle table (reader not opened)"};
    if (ext == ".bin") return {ItemKind::Pending, "binary .bin (reader not identified)"};
    if (is({".apt", ".const"})) return {ItemKind::Pending, "Apt movie / constants (pointer-laden image)"};
    if (ext == ".geo") return {ItemKind::Pending, "Apt shape geometry (reader not opened)"};
    if (ext == ".abin") return {ItemKind::Pending, "animation database (DataHeaderSt list, compressed curves)"};
    if (ext == ".gfn") return {ItemKind::Pending, "font (FntG, reader not opened)"};
    if (ext == ".sp") return {ItemKind::Pending, "progression data (big-endian, reader not opened)"};
    if (ext == ".o") return {ItemKind::Pending, "Xenos shader microcode: replaced by PC shaders (render lane)"};
    // audio and video stay as shipped (docs/DECISIONS.md: EA-XMA decoded at run time, VP6 as it is); the PC code
    // reads their big-endian words itself (docs/audio_video_plan.md)
    if (is({".abk", ".bnk", ".sns", ".grain", ".csi", ".hla", ".mxb", ".ems", ".mus", ".mpf"}))
        return {ItemKind::Copy, "audio bank / stream / map: as shipped (EA-XMA decoded at run time)"};
    if (is({".dat", ".snr", ".sth", ".evt"}))        // only inside the audio archives in Skate 1
        return {ItemKind::Copy, "audio sample data / headers / events: as shipped"};
    if (is({".recipe", ".parts", ".strings"}))
        return {ItemKind::Pending, "serialized CAC recipe data (binary, big-endian; serializedrecipeloader.cpp)"};
    if (ext == ".vp6") return {ItemKind::Copy, "VP6 movie: as shipped (VP6 video + EA-XA audio, decoded at run time)"};
    return {ItemKind::Pending, "unknown file kind"};
}

} // namespace sk8
