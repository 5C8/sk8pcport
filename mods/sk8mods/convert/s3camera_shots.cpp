// mods/sk8mods/convert/s3camera_shots.cpp - see s3camera_shots.h (port of tools/data/graph_camera_shots.py).
#include "sk8mods/convert/s3camera_shots.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>

namespace s3camera_shots {

namespace {

std::string fmt(const char* f, ...) __attribute__((format(printf, 1, 2)));
std::string fmt(const char* f, ...) {
    va_list ap;
    va_start(ap, f);
    char buf[512];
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

std::string lower(std::string s) {   // str.lower() for ASCII names
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
    return s;
}

std::string replace_all(const std::string& s, const std::string& from, const std::string& to) {
    std::string r;
    size_t pos = 0;
    for (;;) {
        const size_t k = s.find(from, pos);
        if (k == std::string::npos) break;
        r.append(s, pos, k - pos);
        r += to;
        pos = k + from.size();
    }
    r.append(s, pos, std::string::npos);
    return r;
}

bool ends_with(const std::string& s, const char* t) {
    const size_t n = strlen(t);
    return s.size() >= n && s.compare(s.size() - n, n, t) == 0;
}

std::string hexstr(const std::vector<uint8_t>& b) {
    static const char* d = "0123456789abcdef";
    std::string s;
    for (uint8_t c : b) s += d[c >> 4], s += d[c & 15];
    return s;
}

float be_f32(const uint8_t* p) {
    const uint32_t u = uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3];
    float f;
    memcpy(&f, &u, 4);
    return f;
}

// Python repr(float): shortest round-trip text ("1.0", "0.1", "1e-05", "inf", "nan")
std::string py_repr(double x) {
    if (std::isnan(x)) return "nan";
    if (std::isinf(x)) return x < 0 ? "-inf" : "inf";
    char buf[64];
    int prec = 1;
    for (; prec <= 17; ++prec) {
        snprintf(buf, sizeof buf, "%.*e", prec - 1, x);
        if (strtod(buf, nullptr) == x) break;
    }
    // digits + exponent of the shortest form
    std::string m(buf);
    const size_t e = m.find('e');
    const int exp = atoi(m.c_str() + e + 1);
    std::string digits;
    const bool neg = m[0] == '-';
    for (size_t i = neg ? 1 : 0; i < e; ++i)
        if (m[i] != '.') digits += m[i];
    while (digits.size() > 1 && digits.back() == '0') digits.pop_back();
    std::string r = neg ? "-" : "";
    if (exp < -4 || exp >= 16) {
        r += digits.substr(0, 1);
        if (digits.size() > 1) r += "." + digits.substr(1);
        r += fmt("e%c%02d", exp < 0 ? '-' : '+', exp < 0 ? -exp : exp);
    } else if (exp < 0) {
        r += "0." + std::string(size_t(-exp - 1), '0') + digits;
    } else {
        const size_t ip = size_t(exp) + 1;
        if (digits.size() <= ip) r += digits + std::string(ip - digits.size(), '0') + ".0";
        else r += digits.substr(0, ip) + "." + digits.substr(ip);
    }
    return r;
}

std::string fmt4(double x) {   // graph_camera_shots._fmt
    if (x != x) return "nan";
    std::string s = fmt("%.4f", x);
    while (!s.empty() && s.back() == '0') s.pop_back();
    while (!s.empty() && s.back() == '.') s.pop_back();
    return s;
}

// str(value) as Python prints it
std::string py_str(const Value& v) {
    switch (v.kind) {
    case Value::kStr: return v.s;
    case Value::kBool: return v.b ? "True" : "False";
    case Value::kFloat: return py_repr(v.f);
    case Value::kInt: return std::to_string(v.i);
    default: return "None";
    }
}

double py_float(const std::string& s0) {   // float(str) for the texts that occur (strict: else ValueError)
    std::string s = s0;
    while (!s.empty() && isspace((unsigned char)s.front())) s.erase(s.begin());
    while (!s.empty() && isspace((unsigned char)s.back())) s.pop_back();
    const std::string l = lower(s);
    if (l == "nan" || l == "+nan" || l == "-nan") return l[0] == '-' ? -NAN : NAN;
    if (l == "inf" || l == "+inf" || l == "infinity" || l == "+infinity") return INFINITY;
    if (l == "-inf" || l == "-infinity") return -INFINITY;
    char* end = nullptr;
    const double d = strtod(s.c_str(), &end);
    bool ok = !s.empty() && end && *end == 0 && s.find_first_of("xXpP") == std::string::npos;
    if (!ok) throw sk8::Error("camera_shots: could not convert string to float: '" + s0 + "'");
    return d;
}

// ---- resolve_value -------------------------------------------------------------------------------------------------

std::string cstr_at(const std::vector<uint8_t>& b, uint64_t off) {
    std::string s;
    for (uint64_t i = off; i < b.size() && b[size_t(i)]; ++i) s += char(b[size_t(i)]);
    return s;
}

// vault._value_location + the pointer there (kind 3): true + target
bool value_pointer(const s3vault::Database& db, uint64_t cid, uint64_t kid, const s3vault::Field& f, const s3vault::Vault** vo,
                   const s3vault::Pointer** po) {
    const s3vault::Vault* v = nullptr;
    int buf = 0;
    uint32_t slot = 0;
    bool loc = false;
    for (uint64_t cur = kid; cur;) {
        const s3vault::CollectionHeader h = db.collection_header(cid, cur);
        if (const s3vault::EntryRef* e = h.entry(f.key)) {
            v = h.v, buf = 0, slot = e->slot, loc = true;
            break;
        }
        cur = h.parent;
    }
    if (!loc && (f.flags & 0x2)) {
        const s3vault::CollectionHeader h = db.collection_header(cid, kid);
        int b;
        uint32_t to;
        if (h.v->ptr(h.off + 40, &b, &to)) v = h.v, buf = b, slot = to + f.offset, loc = true;
    }
    if (!loc) return false;
    const s3vault::Pointer* p = v->pointer(buf, slot);
    if (!p || p->kind != 3) return false;
    *vo = v, *po = p;
    return true;
}

Value decode(const std::string& type, const std::vector<uint8_t>& raw) {
    const std::string t = lower(type);
    Value v;
    if (ends_with(t, "float") && raw.size() >= 4) {
        v.kind = Value::kFloat, v.f = double(be_f32(raw.data()));
        return v;
    }
    if (ends_with(t, "bool") && !raw.empty()) {
        v.kind = Value::kBool, v.b = raw[0] != 0;
        return v;
    }
    if ((ends_with(t, "int32") || ends_with(t, "uint32") || ends_with(t, "::int")) && raw.size() >= 4) {
        const uint32_t u = uint32_t(raw[0]) << 24 | uint32_t(raw[1]) << 16 | uint32_t(raw[2]) << 8 | raw[3];
        v.kind = Value::kInt, v.i = t.find("uint") == std::string::npos ? int64_t(int32_t(u)) : int64_t(u);
        return v;
    }
    if ((ends_with(t, "int16") || ends_with(t, "uint16")) && raw.size() >= 2) {
        const uint16_t u = uint16_t(raw[0] << 8 | raw[1]);
        v.kind = Value::kInt, v.i = t.find("uint") == std::string::npos ? int64_t(int16_t(u)) : int64_t(u);
        return v;
    }
    if ((ends_with(t, "int8") || ends_with(t, "uint8")) && !raw.empty()) {
        v.kind = Value::kInt, v.i = raw[0];
        return v;
    }
    const int nvec = t.find("vector3") != std::string::npos ? 3 : t.find("vector4") != std::string::npos ? 4 : 0;
    if (nvec && raw.size() >= size_t(nvec) * 4) {   // list -> dump_class_rows ",".join(_fmt(x))
        v.kind = Value::kStr;
        for (int i = 0; i < nvec; ++i) v.s += (i ? "," : "") + fmt4(double(be_f32(raw.data() + 4 * i)));
        return v;
    }
    v.kind = Value::kStr, v.s = hexstr(raw);
    return v;
}

std::string graph_text(const std::string& type, const std::vector<uint8_t>& b) {
    std::vector<double> v;
    for (size_t i = 0; i + 4 <= b.size(); i += 4) v.push_back(double(be_f32(b.data() + i)));
    std::vector<double> h;
    if (type.find("Neg") != std::string::npos) {
        h.assign(v.begin(), v.begin() + std::min<size_t>(4, v.size()));
        v.erase(v.begin(), v.begin() + std::min<size_t>(4, v.size()));
    }
    const size_t n = v.size() / 2;
    std::string xs, ys;
    for (size_t i = 0; i < n; ++i) xs += (i ? "," : "") + fmt4(v[i]);
    for (size_t i = n; i < 2 * n; ++i) ys += (i > n ? "," : "") + fmt4(v[i]);
    std::string out = "x=[" + xs + "] y=[" + ys + "]";
    if (!h.empty()) {
        std::string r;
        for (size_t i = 0; i < h.size(); ++i) r += (i ? "," : "") + fmt4(h[i]);
        out = "range=[" + r + "] " + out;
    }
    return out;
}

// resolve_value + dump_class_rows's post-processing. false = no value (src None).
bool resolve(const s3vault::Database& db, uint64_t cid, uint64_t kid, const s3vault::Field& f, Value* out) {
    const s3vault::RawValue r = db.raw_value(cid, kid, f);
    if (!r.found) return false;
    const std::string& t = f.type;
    const s3vault::Vault* pv = nullptr;
    const s3vault::Pointer* pp = nullptr;
    const bool texty = ends_with(t, "Text") || ends_with(t, "tLocationID");
    if (texty || f.size == 4) {
        const bool has = value_pointer(db, cid, kid, f, &pv, &pp);
        if (texty || has) {
            out->kind = Value::kStr;
            out->s = has ? cstr_at(pv->buffer(pp->dep), pp->arg) : "";
            return true;
        }
    }
    if (!r.has_bytes) {   // decode(t, None) -> None
        out->kind = Value::kNone;
        return true;
    }
    const std::vector<uint8_t>& raw = r.bytes;
    if (t.find("RefSpec") != std::string::npos && raw.size() >= 8) {
        out->kind = Value::kStr;
        for (size_t i = 0; i + 8 <= raw.size(); i += 8) {
            uint64_t x = 0;
            for (int k = 0; k < 8; ++k) x = x << 8 | raw[i + size_t(k)];
            out->s += (i ? "," : "") + (x ? db.names()(x) : std::string("0"));
        }
        return true;
    }
    *out = decode(t, raw);
    if (t.find("GraphData") != std::string::npos && out->kind == Value::kStr) {
        const std::string& s = out->s.empty() ? std::string("x") : out->s;
        if (s.find_first_not_of("0123456789abcdef") == std::string::npos) out->s = graph_text(t, raw);
    }
    return true;
}

// ---- convert ---------------------------------------------------------------------------------------------------------

const Value* get(const Row& d, const char* k) {
    auto it = d.find(k);
    return it == d.end() ? nullptr : &it->second;
}
const Value& need(const Row& d, const char* k) {
    const Value* v = get(d, k);
    if (!v) throw sk8::Error(std::string("camera_shots row has no ") + k);
    return *v;
}

double _f(const Value& v) {
    switch (v.kind) {
    case Value::kFloat: return v.f;
    case Value::kInt: return double(v.i);
    case Value::kBool: return v.b ? 1.0 : 0.0;
    case Value::kStr: return py_float(v.s);
    default: throw sk8::Error("camera_shots: float(None)");
    }
}
int64_t _i(const Value& v) {
    const std::string s = py_str(v);
    if (s.size() == 8 && s.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos)
        return int64_t(strtoull(s.c_str(), nullptr, 16));
    const double d = v.kind == Value::kFloat ? v.f : py_float(s);
    if (!std::isfinite(d)) throw sk8::Error("camera_shots: int() of " + s);
    return int64_t(std::trunc(d));
}
bool _b(const Value* v) {
    if (!v) return false;   // str(None)
    if (v->kind == Value::kBool) return v->b;
    const std::string s = lower(py_str(*v));
    return s == "true" || s == "1";
}
std::string _ref(const Value* v) {
    const std::string s = v ? py_str(*v) : "";
    std::vector<std::string> p;
    size_t a = 0;
    for (;;) {
        const size_t b = s.find(',', a);
        p.push_back(s.substr(a, b == std::string::npos ? std::string::npos : b - a));
        if (b == std::string::npos) break;
        a = b + 1;
    }
    return p.size() >= 2 && p[1] != "0" && !p[1].empty() ? p[1] : "";
}

double radians(double x) { return x * (3.141592653589793 / 180.0); }   // math.radians: x * degToRad

using Out = Field;
Out oi(int64_t v) { Out o; o.kind = Out::kInt; o.i = v; return o; }
Out of(double v) { Out o; o.kind = Out::kFloat; o.f = v; return o; }
Out ob(bool v) { Out o; o.kind = Out::kBool; o.b = v; return o; }
Out os_(const std::string& v) { Out o; o.kind = Out::kStr; o.s = v; return o; }

const char* const kOrder[] = {
    "ShotType", "TransitionTime", "ArmLength", "LensLength", "DirectionSmoothing", "ElevationSmoothing",
    "PanSmoothing", "TiltSmoothing", "HeadWeight", "HipsWeight", "GrindWeight", "COMWeight", "BoardWeight",
    "TrajectoryWeight", "AnchorWeight", "Heading", "Elevation", "FixedDutch", "FramingX", "FramingY",
    "FollowSubjectInAir", "MirrorForStance", "SnapToReferencePoint", "UsePreviousShot", "ShotBlur",
    "TransitionBlur", "Opacity", "Collision", "Subjects", "Anchor", "CompassNorth", "BlendShot1", "BlendShot2",
    "BlendShot3", "BlendPoint1", "BlendPoint2", "BlendPoint3", "BlendPoint4", "BlendPoint5", "BlendValue",
    "BlendType", "BlendSmoothing", "WorldHeading"};

bool is_angle(const std::string& k) {
    return k == "Heading" || k == "Elevation" || k == "FixedDutch" || k == "FramingX" || k == "FramingY" || k == "WorldHeading";
}

} // namespace

void add_report_names(const std::string& rep, s3vault::Names& names) {
    // class_names_from_report: sorted(set(re.findall(r"^/([^/\n]+)\.class/", txt, re.M)))
    std::set<std::string> classes;
    std::vector<std::string> lines;
    size_t a = 0;
    for (;;) {
        const size_t b = rep.find('\n', a);
        lines.push_back(rep.substr(a, b == std::string::npos ? std::string::npos : b - a));
        if (b == std::string::npos) break;
        a = b + 1;
    }
    for (const std::string& l : lines) {
        if (l.empty() || l[0] != '/') continue;
        // [^/\n]+ then ".class/": the first '/' after the leading one must be preceded by ".class"
        const size_t s = l.find('/', 1);
        if (s != std::string::npos && s > 1 + 6 && l.compare(s - 6, 6, ".class") == 0) classes.insert(l.substr(1, s - 7));
    }
    for (const std::string& c : classes) names.add(s3vault::latin1_to_utf8(c));
    // re.findall(r"^/[^\n]+\.xml", rep, re.M): greedy up to the LAST ".xml" of the line
    for (const std::string& l : lines) {
        if (l.size() < 6 || l[0] != '/') continue;
        const size_t x = l.rfind(".xml");
        if (x == std::string::npos || x < 2) continue;
        std::string m = l.substr(0, x + 4);
        // .strip("/")
        size_t b = 0, e = m.size();
        while (b < e && m[b] == '/') ++b;
        while (e > b && m[e - 1] == '/') --e;
        m = replace_all(replace_all(m.substr(b, e - b), ".class", ""), ".xml", "");
        size_t p = 0;
        for (;;) {
            const size_t q = m.find('/', p);
            names.add(s3vault::latin1_to_utf8(m.substr(p, q == std::string::npos ? std::string::npos : q - p)));
            if (q == std::string::npos) break;
            p = q + 1;
        }
    }
}

Rows class_rows(const s3vault::Database& db, const std::string& cname) {
    Rows out;
    const uint64_t cid = s3vault::hash(cname);
    if (!db.has_class(cid)) throw sk8::Error("vault has no class " + cname);
    const std::vector<s3vault::Field> fields = db.fields(cid);
    for (uint64_t kid : db.class_collections(cid)) {
        Row& row = out[lower(db.names()(kid))];
        for (const s3vault::Field& f : fields) {
            Value v;
            if (resolve(db, cid, kid, f, &v)) row[f.name] = v;
        }
    }
    return out;
}

double as_float(const Value& v) { return _f(v); }
std::string as_str(const Value& v) { return py_str(v); }

Fields convert_fields(const std::string& name, const Row& d, std::vector<std::string>* lossy_out) {
    (void)name;
    std::vector<std::string>& lossy = *lossy_out;
    Fields o;
    o["ShotType"] = oi(_i(need(d, "ShotType")));
    o["TransitionTime"] = of(_f(need(d, "TransitionTime")));
    o["ArmLength"] = of(_f(need(d, "PositionDistance")));
    o["LensLength"] = of(_f(need(d, "FramingLensLength")));
    o["DirectionSmoothing"] = of(_f(need(d, "SmoothingDirection")));
    o["ElevationSmoothing"] = of(_f(need(d, "SmoothingElevation")));
    o["PanSmoothing"] = of(_f(need(d, "SmoothingYaw")));
    o["TiltSmoothing"] = of(_f(need(d, "SmoothingPitch")));
    for (const char* k : {"Head", "Hips", "Grind", "Board", "Trajectory", "Anchor"})
        o[std::string(k) + "Weight"] = of(_f(need(d, ("ReferenceWeight" + std::string(k)).c_str())));
    o["COMWeight"] = of(_f(need(d, "ReferenceWeightCOM")) + _f(need(d, "ReferenceWeightDampedCOM")));
    if (_f(need(d, "ReferenceWeightDampedCOM")) != 0)
        lossy.push_back(fmt("DampedCOM weight %.2f -> COMWeight (no damping in Skate 1)", _f(need(d, "ReferenceWeightDampedCOM"))));
    o["Heading"] = of(radians(_f(need(d, "PositionHeading"))));
    o["Elevation"] = of(radians(_f(need(d, "PositionElevation"))));
    o["FixedDutch"] = of(radians(_f(need(d, "FramingRoll"))));
    o["FramingX"] = of(radians(_f(need(d, "FramingYaw"))));
    o["FramingY"] = of(radians(_f(need(d, "FramingPitch"))));
    for (const char* k : {"FollowSubjectInAir", "MirrorForStance", "SnapToReferencePoint", "UsePreviousShot"})
        o[k] = ob(_b(&need(d, ("Option" + std::string(k)).c_str())));
    o["ShotBlur"] = of(_f(need(d, "FXBlurShot")));
    o["TransitionBlur"] = of(_f(need(d, "FXBlurTransition")));
    o["Opacity"] = of(_f(need(d, "FXSubjectOpacity")));
    o["Collision"] = oi(_i(need(d, "OptionCollisionType")));
    o["Subjects"] = oi(0);
    const std::pair<const char*, const char*> modes[] = {{"OptionAnchor", "Anchor"}, {"OptionCompassNorth", "CompassNorth"}};
    for (const auto& m : modes) {
        int64_t v = _i(need(d, m.first));
        const bool mod = (std::string(m.first) == "OptionCompassNorth" && v == 6) || (std::string(m.first) == "OptionAnchor" && v == 5);
        if (!mod && v > 2) {
            lossy.push_back(fmt("%s %lld is an sk83-only mode (Skate 1: 0..2) -> 0", m.first, (long long)v));
            v = 0;
        }
        o[m.second] = oi(v);
    }
    for (int k = 1; k <= 3; ++k) {
        o[fmt("BlendShot%d", k)] = os_(_ref(get(d, fmt("BlendShot%d", k).c_str())));
        const Value* bp = get(d, fmt("BlendPoint%d", k).c_str());
        o[fmt("BlendPoint%d", k)] = of(bp ? _f(*bp) : 0.0);
    }
    o["BlendPoint4"] = o["BlendPoint5"] = of(0.0);
    o["BlendValue"] = of(_f(need(d, "BlendValue")));
    o["BlendType"] = oi(_i(need(d, "BlendType")));
    o["BlendSmoothing"] = of(_f(need(d, "SmoothingBlendValue")));
    o["WorldHeading"] = of(radians(_f(need(d, "WorldHeading"))));
    if (_b(get(d, "OptionUseFreeCamStick")))
        lossy.push_back("OptionUseFreeCamStick (right stick moves the camera) has no Skate 1 equivalent");
    if (_b(get(d, "OptionUseDropPredictor"))) lossy.push_back("OptionUseDropPredictor has no Skate 1 equivalent");
    const Value* feet = get(d, "ReferenceWeightFeet");
    if (feet && _f(*feet) != 0) lossy.push_back(fmt("ReferenceWeightFeet %.2f dropped", _f(*feet)));
    const Value* bo = get(d, "ReferenceBoardOffset");
    if (bo && _f(*bo) != 0) lossy.push_back("ReferenceBoardOffset dropped");
    return o;
}

std::string lua_line(const std::string& name, const Fields& o) {
    std::string line = "    Shot{ name = \"" + name + "\"";
    for (const char* kc : kOrder) {
        const std::string k = kc;
        const Out& v = o.at(k);
        std::string s;
        if (v.kind == Out::kBool) s = v.b ? "true" : "false";
        else if (v.kind == Out::kInt) s = std::to_string(v.i);
        else if (v.kind == Out::kStr) {
            if (v.s.empty() && k.compare(0, 9, "BlendShot") == 0) continue;
            s = "\"" + v.s + "\"";
        } else s = is_angle(k) ? fmt("%.6f", v.f) : fmt("%.2f", v.f);
        line += ", " + k + " = " + s;
    }
    line += ", }";
    return line;
}

Shot convert_shot(const std::string& name, const Row& d) {
    std::vector<std::string> lossy;
    const Fields o = convert_fields(name, d, &lossy);
    const std::string line = lua_line(name, o);
    Shot sh;
    sh.name = name;
    sh.lossy = lossy;
    sh.lua = line;
    sh.written = true;
    sh.status = std::string("converted") + (lossy.empty() ? "" : " (lossy)");
    for (int k = 1; k <= 3; ++k) sh.blend.push_back(o.at(fmt("BlendShot%d", k)).s);
    return sh;
}

Result write_shots(const Rows& rows, const std::vector<std::string>& names, const std::string& group,
                   const std::vector<std::string>& comment) {
    Result res;
    std::vector<std::string> todo(names.begin(), names.end());
    size_t head = 0;
    auto rep_slot = [&](const std::string& n) -> Shot& {
        for (Shot& s : res.report)
            if (s.name == n) return s;
        res.report.emplace_back();
        res.report.back().name = n;
        return res.report.back();
    };
    std::vector<Shot> done_shots;
    while (head < todo.size()) {
        const std::string n = todo[head++];
        bool seen = false;
        for (const std::string& x : res.done)
            if (lower(x) == lower(n)) seen = true;
        if (seen) continue;
        auto it = rows.find(lower(n));
        if (it == rows.end()) {
            Shot& s = rep_slot(n);
            s = Shot();
            s.name = n;
            s.status = "no retail camera_shots row";
            continue;
        }
        Shot sh = convert_shot(n, it->second);
        res.done.push_back(n);
        for (const std::string& b : sh.blend)
            if (!b.empty()) todo.push_back(b);
        rep_slot(n) = sh;
        done_shots.push_back(sh);
    }
    std::vector<std::string> lines = comment;
    if (lines.empty())
        lines = {"-- OffBoard shots converted from Skate 3's camera_shots vault rows (lane F,",
                 "-- tools/data/graph_camera_shots.py). Angles degrees -> radians. Lossy fields:"};
    for (const Shot& s : done_shots)
        for (const std::string& l : s.lossy) lines.push_back("--   " + s.name + ": " + l);
    lines.push_back("Group( \"" + group + "\" )");
    for (const Shot& s : done_shots) lines.push_back(s.lua);
    lines.push_back("EndGroup()");
    for (size_t i = 0; i < lines.size(); ++i) res.group_text += (i ? "\n" : "") + lines[i];
    res.group_text += "\n";
    return res;
}

std::string crlf(const std::string& text) { return replace_all(replace_all(text, "\r\n", "\n"), "\n", "\r\n"); }

std::string definitions_lua(const std::string& base, const std::string& group_text) {
    std::string b = base;   // str.rstrip() (latin-1 text)
    auto sp = [](unsigned char c) { return c == ' ' || (c >= 0x09 && c <= 0x0d) || (c >= 0x1c && c <= 0x1f) || c == 0x85 || c == 0xa0; };
    while (!b.empty() && sp((unsigned char)b.back())) b.pop_back();
    return crlf(b + "\n\n" + group_text);
}

} // namespace s3camera_shots
