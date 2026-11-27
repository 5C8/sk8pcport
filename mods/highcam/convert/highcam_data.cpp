// mods/highcam/convert/highcam_data.cpp - the High Cam mod's data step (sk8convert --skate3 <copy>, mod_data.h).
//
// C++ port of mods/highcam/tools/build_highcam_data.py (the reference: same bytes from the same retail Skate 3
// db.big). Writes the overlay
//   data/script/camera/highcam_definitions.lua    Skate 3's high-camera shots (camera_shots rows) as Skate 1 Lua shots
//   data/script/camera/highcam_droppredictor.txt  Skate 3's drop predictor (camera_droppredictor "default") and the
//                                                 shots that use it, read by mods/highcam/src/droppredictor.cpp
//   highcam.index                                 the two game paths
// Inputs: retail big/db.big (camera_shots, camera_droppredictor, data/db/skaterschema_summaryreport.txt) and the
// vault name table mods/highcam/tools/highcam_names.txt (identifiers only), embedded by highcam.cmake. The shot field
// mapping is the shared mods/sk8mods/convert/s3camera_shots (graph_camera_shots.py); nothing of the OffBoard mod is
// used, so either mod builds without the other.
#include "sk8mods/convert/mod_data.h"
#include "sk8mods/convert/s3camera_shots.h"
#include "sk8mods/convert/s3vault.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace {

// tools/highcam_names.txt
const char* const kNamesTxt =
#include "highcam_names.inc"
    ;

const char* const kShots[] = {"bl_high_chase", "bl_high_air", "high_manual", "high_grind_left", "high_grind_right", "high_grind"};
const char* const kLua = "data/script/camera/highcam_definitions.lua";
const char* const kDrop = "data/script/camera/highcam_droppredictor.txt";
const double kS1YOffset = 0.5;   // Skate 1 rig_config YOffset (Rig::CorrectElevation); see build_highcam_data.py

const char* const kDropScalars[] = {"MaxElevationOffset", "MinTestDistance", "TotalTestTime", "MaxLookAheadDistance",
                                    "MinDropDistance", "MaxDropDistance", "TrackerSpeedClamp",
                                    "TrackerAccelerationClamp", "TrackerSmoothing", "MinActorVelocity"};
const char* const kDropCurves[] = {"ElevationDropCurve", "SmoothingTimeCurve", "ReturningSmoothingTimeCurve"};

using s3camera_shots::Field;
using s3camera_shots::Fields;
using s3camera_shots::Row;
using s3camera_shots::Rows;
using s3camera_shots::Value;

std::string fmt(const char* f, ...) __attribute__((format(printf, 1, 2)));
std::string fmt(const char* f, ...) {
    va_list ap;
    va_start(ap, f);
    char buf[1024];
    const int n = vsnprintf(buf, sizeof buf, f, ap);
    va_end(ap);
    if (n >= 0 && n < int(sizeof buf)) return std::string(buf, size_t(n));
    std::string s(size_t(n) + 1, '\0');
    va_start(ap, f);
    vsnprintf(&s[0], s.size(), f, ap);
    va_end(ap);
    s.resize(size_t(n));
    return s;
}

std::string lower(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
    return s;
}

double degrees(double x) { return x * (180.0 / 3.141592653589793); }   // math.degrees: x * radToDeg

const Field& at(const Fields& o, const std::string& k) {
    auto it = o.find(k);
    if (it == o.end()) throw sk8::Error("High Cam: converted shot has no " + k);
    return it->second;
}

// Python float(text) for the numbers of a graph text ("0.0847")
double text_float(const std::string& s) {
    char* end = nullptr;
    const double d = strtod(s.c_str(), &end);
    if (s.empty() || !end || *end) throw sk8::Error("High Cam: could not convert string to float: '" + s + "'");
    return d;
}

struct Rep {
    Fields o;
    std::vector<std::string> lossy;
};

// compensate(): the Skate 1 values that reproduce Skate 3's arm of one converted leaf shot (in place)
void compensate(Fields& o, const Row& row, std::vector<std::string>& lossy) {
    if (at(o, "ShotType").i != 0) return;
    if (at(o, "Anchor").i == 0) {
        const double L = at(o, "ArmLength").f, e = at(o, "Elevation").f;
        o["Elevation"].f = e + std::asin(kS1YOffset * std::cos(e) / L);
        lossy.push_back("rig compensation: " + fmt("elevation %.1f -> %.1f deg (undoes CorrectElevation)", degrees(e),
                                                   degrees(o["Elevation"].f)));
    }
    // float(row.get("ReferenceBoardOffset", 0) or 0)
    double bo = 0;
    auto it = row.find("ReferenceBoardOffset");
    if (it != row.end()) {
        const Value& v = it->second;
        const bool falsy = v.kind == Value::kNone || (v.kind == Value::kStr && v.s.empty()) ||
                           (v.kind == Value::kFloat && v.f == 0) || (v.kind == Value::kInt && v.i == 0) ||
                           (v.kind == Value::kBool && !v.b);
        if (!falsy) bo = s3camera_shots::as_float(v);
    }
    if (bo != 0 && (at(o, "BoardWeight").f > 0 || at(o, "GrindWeight").f > 0))
        lossy.push_back("rig compensation: " + fmt("ReferenceBoardOffset %.1f applied by the hook (HC7)", bo));
}

const char* const kKeys[] = {"ArmLength", "Elevation", "FramingX", "FramingY"};

struct Builder {
    const Rows& rows;
    std::vector<std::string> done;
    std::map<std::string, Rep> reps;
    std::map<std::string, std::map<std::string, double>> rep_cache;

    explicit Builder(const Rows& r) : rows(r) {}

    Rep& rep_of(const std::string& n) {
        auto it = reps.find(n);
        if (it == reps.end()) throw sk8::Error("High Cam: blend shot " + n + " was not converted under that name");
        return it->second;
    }

    // rep(n, depth): a blended parent's values from its leaves (the leaf nearest blend point 0, or the mean of a
    // symmetric pair)
    std::map<std::string, double> rep(const std::string& n, int depth) {
        auto c = rep_cache.find(n);
        if (c != rep_cache.end()) return c->second;
        const Fields& oo = rep_of(n).o;
        std::map<std::string, double> r;
        if (at(oo, "ShotType").i != 1 || depth > 4) {
            for (const char* k : kKeys) r[k] = at(oo, k).f;
            r["Heading"] = at(oo, "Heading").f;
        } else {
            std::vector<std::pair<std::string, double>> kids;
            for (int k = 1; k <= 3; ++k)
                if (!at(oo, fmt("BlendShot%d", k)).s.empty())
                    kids.push_back({at(oo, fmt("BlendShot%d", k)).s, at(oo, fmt("BlendPoint%d", k)).f});
            if (kids.empty()) throw sk8::Error("High Cam: blended shot " + n + " has no blend shots");
            double best = std::fabs(kids[0].second);
            for (const auto& kp : kids) best = std::min(best, std::fabs(kp.second));
            std::vector<std::map<std::string, double>> near;
            for (const auto& kp : kids)
                if (std::fabs(std::fabs(kp.second) - best) < 1e-6) near.push_back(rep(kp.first, depth + 1));
            for (const char* k : kKeys) {
                double s = 0.0;   // sum() starts at int 0: 0 + x
                for (const auto& x : near) s += x.at(k);
                r[k] = s / double(near.size());
            }
            double hs = 0.0, hc = 0.0;   // the heading: the mean direction
            for (const auto& x : near) hs += std::sin(x.at("Heading")), hc += std::cos(x.at("Heading"));
            r["Heading"] = std::atan2(hs, hc);
        }
        rep_cache[n] = r;
        return r;
    }

    // write_drop_data's uses(): a blend shot uses the predictor when all its leaves do
    bool uses(const std::string& n, int depth) {
        const Fields& o = rep_of(n).o;
        std::vector<std::string> kids;
        for (int k = 1; k <= 3; ++k)
            if (!at(o, fmt("BlendShot%d", k)).s.empty()) kids.push_back(at(o, fmt("BlendShot%d", k)).s);
        if (at(o, "ShotType").i == 1 && !kids.empty() && depth < 4) {
            for (const std::string& c : kids)
                if (!uses(c, depth + 1)) return false;
            return true;
        }
        auto r = rows.find(lower(n));
        if (r == rows.end()) return false;
        auto f = r->second.find("OptionUseDropPredictor");
        return f != r->second.end() && s3camera_shots::as_str(f->second) == "True";
    }
};

std::string num9(double x) { return fmt("%.9g", x); }

bool run_highcam(const sk8mods_conv::ModDataContext& ctx, std::string* why) {
    const sk8mods_conv::Skate3Copy& s3c = *ctx.skate3;

    // build_highcam_data.load_db: names = tools/highcam_names.txt, then the schema report's; retail db.big
    s3vault::Names names;
    {
        std::string t = kNamesTxt;
        size_t a = 0;
        for (;;) {
            const size_t b = t.find('\n', a);
            std::string l = t.substr(a, b == std::string::npos ? std::string::npos : b - a);
            while (!l.empty() && (l.back() == ' ' || l.back() == '\t' || l.back() == '\r')) l.pop_back();
            size_t s = 0;
            while (s < l.size() && (l[s] == ' ' || l[s] == '\t')) ++s;
            l = l.substr(s);
            if (!l.empty() && l[0] != '#') names.add(l);
            if (b == std::string::npos) break;
            a = b + 1;
        }
        const std::vector<uint8_t> rep = s3c.read_member("big/db.big", "data/db/skaterschema_summaryreport.txt");
        s3camera_shots::add_report_names(std::string(rep.begin(), rep.end()), names);
    }
    const s3vault::Database db = s3vault::load_skate3_db(s3c, names);
    const Rows rows = s3camera_shots::class_rows(db, "camera_shots");

    // the shots and the blend shots they reference (FIFO, case-insensitive dedup)
    Builder B(rows);
    std::vector<std::string> todo(std::begin(kShots), std::end(kShots));
    for (size_t head = 0; head < todo.size();) {
        const std::string n = todo[head++];
        bool seen = false;
        for (const std::string& x : B.done)
            if (lower(x) == lower(n)) seen = true;
        if (seen) continue;
        auto it = rows.find(lower(n));
        if (it == rows.end()) {
            *why = "no retail camera_shots row: " + n;
            return false;
        }
        Rep r;
        r.o = s3camera_shots::convert_fields(n, it->second, &r.lossy);
        compensate(r.o, it->second, r.lossy);
        B.done.push_back(n);
        for (int k = 1; k <= 3; ++k) {
            const std::string& b = at(r.o, fmt("BlendShot%d", k)).s;
            if (!b.empty()) todo.push_back(b);
        }
        B.reps[n] = r;
    }
    for (const std::string& n : B.done) {
        Rep& rp = B.reps[n];
        if (at(rp.o, "ShotType").i != 1) continue;
        const std::map<std::string, double> r = B.rep(n, 0);
        for (const char* k : kKeys) rp.o[k].f = r.at(k);
        rp.o["Heading"].f = r.at("Heading");
        rp.lossy.push_back(fmt("parent values from its leaves: arm %.2f elev %.1f framingY %.1f deg", r.at("ArmLength"),
                               degrees(r.at("Elevation")), degrees(r.at("FramingY"))));
    }

    // highcam_definitions.lua
    std::vector<std::string> lines = {"-- High Cam: Skate 3's high-camera shots, converted from its camera_shots vault rows",
                                      "-- (mods/highcam/tools/build_highcam_data.py). Angles degrees -> radians. Lossy fields:"};
    for (const std::string& n : B.done)
        for (const std::string& l : B.reps[n].lossy) lines.push_back("--   " + n + ": " + l);
    for (const char* l : {"", "dofile(\"script/camera/system/functions.lua\")", "", "Version( 06112700 )", ""}) lines.push_back(l);
    lines.push_back("Group( \"HighCam\" )");
    for (const std::string& n : B.done) lines.push_back(s3camera_shots::lua_line(n, B.reps[n].o));
    lines.push_back("EndGroup()");
    std::string lua;
    for (const std::string& l : lines) lua += l + "\r\n";   // "\n".join + "\n", written with newline="\r\n"

    // highcam_droppredictor.txt
    const s3camera_shots::Rows drop_rows = s3camera_shots::class_rows(db, "camera_droppredictor");
    auto pd = drop_rows.find("default");
    if (pd == drop_rows.end()) {
        *why = "no retail camera_droppredictor row \"default\"";
        return false;
    }
    const Row& p = pd->second;
    auto pget = [&](const char* k) -> const Value& {
        auto it = p.find(k);
        if (it == p.end()) throw sk8::Error(std::string("camera_droppredictor \"default\" has no ") + k);
        return it->second;
    };
    std::string drop =
        "# highcam_droppredictor.txt -- High Cam's drop predictor, built from a Skate 3 copy (sk8convert --skate3:\n"
        "# mods/highcam/convert; mods/highcam/tools/build_highcam_data.py): Skate 3's camera_droppredictor vault row\n"
        "# \"default\" and the converted shots whose camera_shots row has OptionUseDropPredictor.\n"
        "# Read by mods/highcam/src/droppredictor.cpp (LoadDropData).\n";
    for (const char* k : kDropScalars) drop += std::string(k) + " " + num9(s3camera_shots::as_float(pget(k))) + "\n";
    for (const char* k : kDropCurves) {
        const Value& v = pget(k);
        // re.match(r"x=\[([^\]]*)\] y=\[([^\]]*)\]", v)
        const std::string s = v.kind == Value::kStr ? v.s : std::string();
        const size_t x0 = 3, x1 = s.find(']', x0);
        if (s.compare(0, 3, "x=[") != 0 || x1 == std::string::npos || s.compare(x1, 5, "] y=[") != 0 ||
            s.find(']', x1 + 5) == std::string::npos)
            throw sk8::Error(std::string("camera_droppredictor \"default\": ") + k + " is not a graph");
        const size_t y0 = x1 + 5, y1 = s.find(']', y0);
        const std::string groups[2] = {s.substr(x0, x1 - x0), s.substr(y0, y1 - y0)};
        for (int g = 0; g < 2; ++g) {
            drop += std::string(k) + (g ? ".y" : ".x");
            size_t a = 0;
            for (;;) {
                const size_t b = groups[g].find(',', a);
                drop += " " + num9(text_float(groups[g].substr(a, b == std::string::npos ? std::string::npos : b - a)));
                if (b == std::string::npos) break;
                a = b + 1;
            }
            drop += "\n";
        }
    }
    std::vector<std::string> use;
    for (const std::string& n : B.done)
        if (B.uses(n, 0)) use.push_back(n);
    for (const std::string& n : use) drop += "shot " + n + "\n";

    sk8mods_conv::write_out(ctx.out, kLua, lua);
    sk8mods_conv::write_out(ctx.out, kDrop, drop);
    sk8mods_conv::write_index(ctx.out, "highcam", {kLua, kDrop});
    std::string ul;
    for (const std::string& n : use) ul += (ul.empty() ? "" : ", ") + n;
    ctx.log(fmt("High Cam: %zu shots, drop predictor on %zu of them (%s)", B.done.size(), use.size(), ul.c_str()));
    return true;
}

} // namespace

SK8MODS_DATA_STEP(g_highcam_step, "highcam", "High Cam (Skate 3 camera)", "skate3", run_highcam);
