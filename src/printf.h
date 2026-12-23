// printf("<oklch(0.8 0.1 200)>hello {} from <bold>{}</>!", name, place): a
// constant template, separate from its values. It is split at compile time into
// print("\x1b[38;2;...mhello ", name, " from \x1b[1m", place, "\x1b[0m!").
//
//   printf(template, ...)        is print(...)
//   strf(template, ...)          is str(...)
//   formatf(out, template, ...)  is format(out, ...), as is out.formatf(...)
//   appendf(out, template, ...)  is formatf by another name
//
//   {}                      a hole, which takes the next value
//   {fixed(2) right(8)}     the value through functions:
//                           style::right(style::fixed(x, 2), 8)
//   <bold red on #222>      a style: attributes, a colour, `on` a background
//   </>                     back to the default style
//   <accent>                a style of your own: let style::accent = "bold #fb0";
//   {{  <<                  a literal { and <
//
// A bare name in a template is in the namespace `style`, and nowhere else: no
// other declaration, whether a global, a local or another function of the name,
// changes what a template means. Any file may add to the namespace. A name with
// a `::` is looked up as written, `::f` being a global.
//
// A named style stands for its text, so it may use others, or go after `on`.
// Within its own text a name has its built-in meaning, if any, so
// `let style::red = "bold red";` works and a cycle ends in an unknown style.
//
// A `<` not followed by a letter, `#` or `/` is itself ("a < b").
//
// CheckNamedCall and CheckUfcsCall call ExpandTemplate where they would
// otherwise report an unknown function, so a program's own function of one of
// these names is never touched. The functions in a hole take the value, then
// literals: numbers and characters.
#pragma once

namespace goose {

struct Srgb { double r, g, b; };   // Gamma-encoded sRGB, in gamut within 0..1.

inline Srgb OklabToSrgb(double L, double a, double b) {
    auto cube = [](double x) { return x * x * x; };
    auto l = cube(L + 0.3963377774 * a + 0.2158037573 * b);
    auto m = cube(L - 0.1055613458 * a - 0.0638541728 * b);
    auto s = cube(L - 0.0894841775 * a - 1.2914855480 * b);
    auto gamma = [](double x) { return x <= 0.0031308 ? 12.92 * x : 1.055 * pow(x, 1 / 2.4) - 0.055; };
    return { gamma( 4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s),
             gamma(-1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s),
             gamma(-0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s) };
}

// A colour sRGB cannot show keeps its lightness and hue and gives up chroma.
inline Srgb OklabInGamut(double L, double a, double b) {
    auto fits = [](Srgb c) {
        auto ok = [](double x) { return x >= -0.0005 && x <= 1.0005; };
        return ok(c.r) && ok(c.g) && ok(c.b);
    };
    auto c = OklabToSrgb(L, a, b);
    if (fits(c)) return c;
    double lo = 0, hi = 1;
    for (int i = 0; i < 30; i++) {
        auto mid = (lo + hi) / 2;
        (fits(OklabToSrgb(L, a * mid, b * mid)) ? lo : hi) = mid;
    }
    return OklabToSrgb(L, a * lo, b * lo);
}

// The SGR parameters of one colour word, or empty where it is none.
inline string StyleColor(string_view w, bool bg) {
    static const string_view names[] = { "black", "red", "green", "yellow", "blue", "magenta", "cyan", "white" };
    for (int i = 0; i < 8; i++) if (w == names[i]) return cat((bg ? 40 : 30) + i);
    if (w == "gray") return cat(bg ? 100 : 90);
    Srgb c;
    if (w[0] == '#') {
        auto hex = w.substr(1);
        if (hex.size() != 3 && hex.size() != 6) return {};
        int v[6];
        for (size_t i = 0; i < hex.size(); i++) {
            if (!isxdigit((uint8_t)hex[i])) return {};
            v[i] = hex[i] <= '9' ? hex[i] - '0' : (hex[i] | 0x20) - 'a' + 10;
        }
        auto at = [&](int i) { return (hex.size() == 3 ? v[i] * 17 : v[i * 2] * 16 + v[i * 2 + 1]) / 255.0; };
        c = { at(0), at(1), at(2) };
    } else {
        auto open = w.find('(');
        if (open == string_view::npos || w.back() != ')') return {};
        auto space = w.substr(0, open);
        auto args = string(w.substr(open + 1, w.size() - open - 2));
        if (args.find_first_not_of("0123456789.-, ") != string::npos) return {};
        double x[3];
        auto p = args.c_str();
        for (auto &v : x) {
            while (*p == ' ' || *p == ',') p++;
            char *e;
            v = strtod(p, &e);
            if (e == p) return {};
            p = e;
        }
        while (*p == ' ') p++;
        if (*p) return {};
        auto in = [](double v, double hi) { return v >= 0 && v <= hi; };
        auto turn = [](double deg) { return deg * 3.14159265358979323846 / 180; };
        if (space == "rgb" && in(x[0], 255) && in(x[1], 255) && in(x[2], 255)) {
            c = { x[0] / 255, x[1] / 255, x[2] / 255 };
        } else if (space == "hsl" && in(x[1], 1) && in(x[2], 1)) {
            auto f = [&](double n) {
                auto k = fmod(fmod(n + x[0] / 30, 12) + 12, 12);
                return x[2] - x[1] * min(x[2], 1 - x[2]) * max(-1.0, min({ k - 3, 9 - k, 1.0 }));
            };
            c = { f(0), f(8), f(4) };
        } else if (space == "oklab" && in(x[0], 1)) {
            c = OklabInGamut(x[0], x[1], x[2]);
        } else if (space == "oklch" && in(x[0], 1) && x[1] >= 0) {
            c = OklabInGamut(x[0], x[1] * cos(turn(x[2])), x[1] * sin(turn(x[2])));
        } else {
            return {};
        }
    }
    auto byte = [](double v) { return (int)lround(min(max(v, 0.0), 1.0) * 255); };
    return cat(bg ? 48 : 38, ";2;", byte(c.r), ";", byte(c.g), ";", byte(c.b));
}

// The full name of a name in a template, and the namespace to look it up from.
inline pair<string_view, string_view> TemplateName(TypeCheck &tc, string_view w, string_view ns) {
    if (w.find("::") != string_view::npos) return { w, ns };
    return { tc.ast.Intern(cat("style::", w)), {} };
}

// Adds the words of a style, the text between < and >, to `out`, with those
// that name a style constant replaced by the words of its text. `path` holds
// the constants being replaced, for errors and to end a cycle.
inline void StyleWords(TypeCheck &tc, string_view s, string_view ns, Line line, vector<string_view> &path,
                       vector<pair<string_view, string>> &out) {
    for (size_t i = 0; i < s.size();) {
        if (s[i] == ' ') { i++; continue; }
        auto start = i;
        for (auto paren = false; i < s.size() && (paren || s[i] != ' '); i++)
            paren = s[i] == '(' || (paren && s[i] != ')');
        auto w = s.substr(start, i - start);
        auto isname = all_of(w.begin(), w.end(), [](char c) { return isalnum((uint8_t)c) || c == '_' || c == ':'; });
        auto [full, from] = TemplateName(tc, w, ns);
        if (isname && w != "on" && find(path.begin(), path.end(), full) == path.end()) {
            Node *id = tc.ast.New<Ident>(line, full, from);
            if (auto lit = tc.ConstStrLit(id)) {
                path.push_back(full);
                StyleWords(tc, lit->val, tc.ast.LookupGlobal(full, from)->ns, line, path, out);
                path.pop_back();
                continue;
            }
        }
        out.push_back({ w, path.empty() ? string() : cat(" in the style ", path.back()) });
    }
}

// The escape sequence of a style. `tmpl` is the template it is in.
inline string StyleEscape(TypeCheck &tc, string_view s, string_view ns, Node *tmpl) {
    if (s == "/") return "\x1b[0m";
    static const pair<string_view, int> attrs[] = {
        { "bold", 1 }, { "dim", 2 }, { "italic", 3 }, { "underline", 4 }, { "reverse", 7 }, { "strike", 9 },
    };
    vector<string_view> path;
    vector<pair<string_view, string>> words;
    StyleWords(tc, s, ns, tmpl->line, path, words);
    string sgr;
    auto bg = false;
    for (auto &[w, where] : words) {
        if (w == "on" && !bg) { bg = true; continue; }
        string part;
        if (!bg) for (auto &[name, code] : attrs) if (w == name) part = cat(code);
        if (part.empty()) part = StyleColor(w, bg);
        if (part.empty())
            tc.Error(tmpl, cat("unknown ", bg ? "background" : "style", " \"", w, "\"", where,
                               " (a style of your own is let style::name = \"...\"; a literal < is <<)"));
        bg = false;
        if (!sgr.empty()) sgr += ";";
        sgr += part;
    }
    if (bg || sgr.empty()) tc.Error(tmpl, cat("incomplete style \"", s, "\" in template"));
    return cat("\x1b[", sgr, "m");
}

// The value `v` through the functions a hole names, in order.
inline Node *ApplyHole(TypeCheck &tc, string_view h, string_view ns, Node *tmpl, Node *v) {
    size_t i = 0;
    auto at = [&](char c) { return i < h.size() && h[i] == c; };
    auto spaces = [&]() { while (at(' ')) i++; };
    auto bad = [&]() { tc.Error(tmpl, cat("bad hole \"{", h, "}\" in template: expected functions of the value, "
                                          "as in {fixed(2) right(8)} (a literal { is {{)")); };
    for (spaces(); i < h.size(); spaces()) {
        auto start = i;
        while (i < h.size() && (isalnum((uint8_t)h[i]) || h[i] == '_' || h[i] == ':')) i++;
        auto name = h.substr(start, i - start);
        if (name.empty() || isdigit((uint8_t)name[0])) bad();
        auto [full, from] = TemplateName(tc, name, ns);
        if (tc.ast.LookupFunctions(full, from).empty())
            tc.Error(tmpl, cat("unknown function ", full, " in the hole {", h, "}"));
        auto c = tc.ast.New<Call>(v->line, tc.ast.New<Ident>(v->line, full, from));
        c->args.push_back(v);
        if (at('(')) {
            i++;
            for (spaces(); !at(')'); spaces()) {
                if (c->args.size() > 1) { if (!at(',')) bad(); i++; spaces(); }
                if (i + 2 < h.size() && h[i] == '\'' && h[i + 2] == '\'') {
                    c->args.push_back(tc.ast.New<IntLit>(tmpl->line, (int64_t)(uint8_t)h[i + 1]));
                    i += 3;
                    continue;
                }
                auto num = string(h.substr(i, h.find_first_not_of("0123456789.-", i) - i));
                char *e;
                auto isint = num.find('.') == string::npos;
                auto iv = strtoll(num.c_str(), &e, 10);
                auto fv = isint ? 0.0 : strtod(num.c_str(), &e);
                if (num.empty() || *e) bad();
                c->args.push_back(isint ? (Node *)tc.ast.New<IntLit>(tmpl->line, (int64_t)iv)
                                        : tc.ast.New<FltLit>(tmpl->line, fv));
                i += num.size();
            }
            i++;
        }
        v = c;
    }
    return v;
}

inline bool ExpandTemplate(TypeCheck &tc, Call *c) {
    // Each name, the builtin it becomes, and the arguments before the template.
    static const struct { string_view name, builtin; size_t at; } fns[] = {
        { "printf", "::print", 0 }, { "strf", "::str", 0 }, { "formatf", "::format", 1 },
        { "appendf", "::format", 1 },
    };
    auto id = Is<Ident>(c->callee);
    auto dot = Is<Dot>(c->callee);
    auto name = id ? id->name : dot->name;
    auto ns = id ? id->ns : dot->ns;
    auto fn = find_if(begin(fns), end(fns), [&](auto &e) { return e.name == name; });
    if (fn == end(fns) || (dot && !fn->at)) return false;
    // out.formatf(...) is formatf(out, ...).
    auto args = c->args;
    if (dot) args.insert(args.begin(), dot->obj);
    auto tmpl = args.size() > fn->at ? Is<StrLit>(args[fn->at]) : nullptr;
    if (!tmpl) tc.Error(c, cat(name, " takes a string literal as its template",
                               fn->at ? ", after the array it appends to" : ""));
    auto line = tmpl->line;
    string_view f = tmpl->val;
    vector<Node *> parts(args.begin(), args.begin() + fn->at);
    string text;
    auto flush = [&]() {
        if (!text.empty()) parts.push_back(tc.ast.New<StrLit>(line, text));
        text.clear();
    };
    size_t i = 0, given = args.size() - fn->at - 1, values = 0;
    while (i < f.size()) {
        auto start = i;
        auto ch = f[i++];
        auto next = i < f.size() ? f[i] : '\0';
        if ((ch == '{' || ch == '<') && next == ch) {
            text += ch;
            i++;
        } else if (ch == '<' && (isalpha((uint8_t)next) || next == '#' || next == '/')) {
            auto close = f.find('>', i);
            if (close == string_view::npos)
                tc.Error(tmpl, cat("style without a > in template: \"", f.substr(start), "\" (a literal < is <<)"));
            text += StyleEscape(tc, f.substr(i, close - i), ns, tmpl);
            i = close + 1;
        } else if (ch == '{') {
            auto close = i;
            while (close < f.size() && f[close] != '}') close += f[close] == '\'' && close + 2 < f.size() ? 3 : 1;
            if (close >= f.size())
                tc.Error(tmpl, cat("hole without a } in template: \"", f.substr(start), "\" (a literal { is {{)"));
            i = close + 1;
            if (++values > given) continue;
            flush();
            parts.push_back(ApplyHole(tc, f.substr(start + 1, close - start - 1), ns, tmpl, args[fn->at + values]));
        } else {
            text += ch;
        }
    }
    flush();
    if (values != given)
        tc.Error(tmpl, cat("template has ", values, " hole(s), but ", given, " value(s) follow it"));
    c->callee = tc.ast.New<Ident>(c->callee->line, fn->builtin, ns);
    c->args = std::move(parts);
    return true;
}

}  // namespace goose
