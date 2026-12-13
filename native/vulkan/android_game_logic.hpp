// Obsessive Heart: Sakura Academy — Android playable front-end logic.
//
// Pure C++ (no Android, no Vulkan): parses the real game core state
// (yd::Game::stateJson() + mapText()), builds one frame of colored
// triangles in a 1280x720 design space, and maps touch points back to
// core inputs (w/a/s/d/e/q/x/1-6). The Android/Vulkan shell in
// android_game.cpp only uploads the vertices and forwards touches, so
// this header can be host-tested against the core without a device.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include "game_font.h"

namespace ohgame {

// ------------------------------------------------------------------ types
struct Color {
    float r, g, b, a;
};
inline Color rgb(int r, int g, int b, float a = 1.0f) {
    return {r / 255.0f, g / 255.0f, b / 255.0f, a};
}
inline Color mix(Color c, Color d, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return {c.r + (d.r - c.r) * t, c.g + (d.g - c.g) * t,
            c.b + (d.b - c.b) * t, c.a + (d.a - c.a) * t};
}

struct Vertex {
    float x, y, r, g, b, a;
};

inline constexpr float kDesignW = 1280.0f;
inline constexpr float kDesignH = 720.0f;
// Academy map: 28x16 tiles.
inline constexpr float kTile = 33.0f;
inline constexpr float kMapX = 178.0f;
inline constexpr float kMapY = 108.0f;
inline constexpr int kMapCols = 28;
inline constexpr int kMapRows = 16;

struct Rect {
    float x, y, w, h;
    bool contains(float px, float py) const {
        return px >= x && px < x + w && py >= y && py < y + h;
    }
};

// Touch targets (design space). The side gutters hold the controls so
// they never cover the academy map.
inline Rect dpadRect(char dir) {
    const float cx = 96.0f, cy = 536.0f, s = 58.0f, gap = 6.0f;
    switch (dir) {
        case 'w': return {cx - s / 2, cy - s - gap, s, s};
        case 's': return {cx - s / 2, cy + gap, s, s};
        case 'a': return {cx - s - gap, cy - s / 2, s, s};
        default:  return {cx + gap, cy - s / 2, s, s};  // 'd'
    }
}
inline Rect interactRect() { return {1140.0f, 424.0f, 92.0f, 92.0f}; }  // E
inline Rect dashRect()     { return {1102.0f, 538.0f, 68.0f, 68.0f}; }  // Q
inline Rect banishRect()   { return {1210.0f, 538.0f, 68.0f, 68.0f}; }  // X
inline Rect inventoryRect(int slot) {  // slot 0..5
    return {992.0f + slot * 46.0f, 8.0f, 40.0f, 40.0f};
}
inline Rect dialogueChoiceRect(int i) {  // i 0..3
    return {214.0f, 448.0f + i * 66.0f, 852.0f, 60.0f};
}
inline Rect restartRect() { return {520.0f, 520.0f, 240.0f, 64.0f}; }

// ------------------------------------------------------------------ state
struct Choice {
    std::string text;
    std::string tone;
};
struct ItemState {
    int slot = 0;
    std::string name;
    char icon = '?';
    bool owned = false;
    bool used = false;
    bool consumable = false;
};
struct RivalState {
    std::string name;
    int value = 0;
    bool scared = false;
    bool eliminated = false;
    std::string method;
};
struct Entity {
    enum Kind { Yuna, Ren, Rival, Teacher } kind = Rival;
    int x = 0, y = 0;
    std::string name;
    int relationship = 0;
    bool scared = false;
    bool eliminated = false;
};

struct GameState {
    std::string status = "playing";  // playing|won|caught|obsession_overflow
    int tick = 0;
    int playerX = 0, playerY = 0;
    int hearts = 0, obsession = 0, suspicion = 0, sanity = 100;
    bool hidden = false;
    int missionDay = 1, missionProgress = 0, missionTarget = 1;
    int missionsCompleted = 0;
    std::string missionTitle, missionObjective, ending;
    int brutality = 0;
    std::string brutalityBand, tone, innerVoice, message;
    bool fearAura = false;
    bool dialogueActive = false;
    std::string dialogueSpeaker, dialogueLine;
    std::vector<Choice> choices;
    std::vector<ItemState> inventory;
    int renRelationship = 0, teacherRelationship = 0;
    std::vector<RivalState> rivals;
    std::vector<std::string> mapRows;
    std::vector<Entity> entities;  // filled by the shell from yd::Game
    bool playing() const { return status == "playing"; }
};

namespace detail {
// Minimal readers for the core's own JSON (flat, known shape). Not a
// general JSON parser: keys are searched from a starting offset so
// nested objects (mission/brutality/dialogue/...) stay unambiguous.
inline std::size_t keyPos(const std::string& j, const char* key,
                          std::size_t from = 0) {
    std::string pat = std::string("\"") + key + "\":";
    std::size_t p = j.find(pat, from);
    return p == std::string::npos ? p : p + pat.size();
}
inline int jsonInt(const std::string& j, const char* key, int fallback = 0,
                   std::size_t from = 0) {
    std::size_t p = keyPos(j, key, from);
    if (p == std::string::npos) return fallback;
    return std::atoi(j.c_str() + p);
}
inline bool jsonBool(const std::string& j, const char* key,
                     std::size_t from = 0) {
    std::size_t p = keyPos(j, key, from);
    return p != std::string::npos && j.compare(p, 4, "true") == 0;
}
inline std::string jsonString(const std::string& j, const char* key,
                              std::size_t from = 0) {
    std::size_t p = keyPos(j, key, from);
    if (p == std::string::npos || p >= j.size() || j[p] != '"') return {};
    std::string out;
    for (std::size_t i = p + 1; i < j.size(); ++i) {
        char c = j[i];
        if (c == '\\' && i + 1 < j.size()) {
            out += j[++i];
        } else if (c == '"') {
            break;
        } else {
            out += c;
        }
    }
    return out;
}
}  // namespace detail

inline GameState parseState(const std::string& json,
                            const std::string& mapText) {
    using namespace detail;
    GameState s;
    s.status = jsonString(json, "status");
    if (s.status.empty()) s.status = "playing";
    s.tick = jsonInt(json, "tick");
    std::size_t player = keyPos(json, "player");
    s.playerX = jsonInt(json, "x", 0, player);
    s.playerY = jsonInt(json, "y", 0, player);
    s.hearts = jsonInt(json, "hearts");
    s.obsession = jsonInt(json, "obsession");
    s.suspicion = jsonInt(json, "suspicion");
    s.sanity = jsonInt(json, "sanity", 100);
    s.hidden = jsonBool(json, "hidden");
    std::size_t mission = keyPos(json, "mission");
    s.missionDay = jsonInt(json, "day", 1, mission);
    s.missionTitle = jsonString(json, "title", mission);
    s.missionObjective = jsonString(json, "objective", mission);
    s.missionProgress = jsonInt(json, "progress", 0, mission);
    s.missionTarget = jsonInt(json, "target", 1, mission);
    s.missionsCompleted = jsonInt(json, "completed", 0, mission);
    s.ending = jsonString(json, "ending");
    std::size_t brut = keyPos(json, "brutality");
    s.brutality = jsonInt(json, "value", 0, brut);
    s.brutalityBand = jsonString(json, "band", brut);
    s.tone = jsonString(json, "tone", brut);
    s.fearAura = jsonBool(json, "fear_aura", brut);
    s.innerVoice = jsonString(json, "inner_voice");
    std::size_t dlg = keyPos(json, "dialogue");
    s.dialogueActive = jsonBool(json, "active", dlg);
    if (s.dialogueActive) {
        s.dialogueSpeaker = jsonString(json, "speaker", dlg);
        s.dialogueLine = jsonString(json, "line", dlg);
        std::size_t p = keyPos(json, "choices", dlg);
        while (p != std::string::npos) {
            std::size_t t = keyPos(json, "text", p);
            if (t == std::string::npos) break;
            // Stop at the end of the choices array.
            std::size_t close = json.find(']', p);
            if (close != std::string::npos && t > close) break;
            Choice c;
            c.text = jsonString(json, "text", p);
            c.tone = jsonString(json, "tone", p);
            s.choices.push_back(c);
            std::size_t objEnd = json.find('}', p);
            if (objEnd == std::string::npos) break;
            p = objEnd + 1;
        }
    }
    std::size_t inv = keyPos(json, "inventory");
    if (inv != std::string::npos) {
        std::size_t p = inv;
        for (int i = 0; i < 6; ++i) {
            std::size_t slotPos = keyPos(json, "slot", p);
            if (slotPos == std::string::npos) break;
            ItemState it;
            it.slot = jsonInt(json, "slot", i + 1, p);
            it.name = jsonString(json, "name", p);
            std::string icon = jsonString(json, "icon", p);
            it.icon = icon.empty() ? '?' : icon[0];
            it.consumable = jsonBool(json, "consumable", p);
            it.owned = jsonBool(json, "owned", p);
            it.used = jsonBool(json, "used", p);
            s.inventory.push_back(it);
            std::size_t objEnd = json.find('}', p);
            if (objEnd == std::string::npos) break;
            p = objEnd + 1;
        }
    }
    std::size_t rel = keyPos(json, "relationships");
    s.renRelationship = jsonInt(json, "ren", 0, rel);
    s.teacherRelationship = jsonInt(json, "teacher", 0, rel);
    std::size_t rivals = keyPos(json, "rivals", rel);
    if (rivals != std::string::npos) {
        std::size_t p = rivals;
        for (int i = 0; i < 8; ++i) {
            if (keyPos(json, "name", p) == std::string::npos) break;
            RivalState r;
            r.name = jsonString(json, "name", p);
            r.value = jsonInt(json, "value", 0, p);
            r.scared = jsonBool(json, "scared", p);
            r.eliminated = jsonBool(json, "eliminated", p);
            r.method = jsonString(json, "method", p);
            s.rivals.push_back(r);
            std::size_t objEnd = json.find('}', p);
            if (objEnd == std::string::npos) break;
            p = objEnd + 1;
            if (p < json.size() && json[p] == ']') break;
            std::size_t close = json.find(']', p);
            std::size_t next = keyPos(json, "name", p);
            if (next == std::string::npos ||
                (close != std::string::npos && next > close))
                break;
        }
    }
    s.message = jsonString(json, "message");
    std::size_t start = 0;
    while (start < mapText.size()) {
        std::size_t nl = mapText.find('\n', start);
        if (nl == std::string::npos) nl = mapText.size();
        if (nl > start) s.mapRows.push_back(mapText.substr(start, nl - start));
        start = nl + 1;
    }
    return s;
}

// ----------------------------------------------------------------- canvas
struct Canvas {
    std::vector<Vertex> v;
    void tri(float x1, float y1, float x2, float y2, float x3, float y3,
             Color c) {
        v.push_back({x1, y1, c.r, c.g, c.b, c.a});
        v.push_back({x2, y2, c.r, c.g, c.b, c.a});
        v.push_back({x3, y3, c.r, c.g, c.b, c.a});
    }
    void rect(float x, float y, float w, float h, Color c) {
        tri(x, y, x + w, y, x, y + h, c);
        tri(x + w, y, x + w, y + h, x, y + h, c);
    }
    void rect(Rect r, Color c) { rect(r.x, r.y, r.w, r.h, c); }
    void frame(Rect r, float t, Color c) {
        rect(r.x, r.y, r.w, t, c);
        rect(r.x, r.y + r.h - t, r.w, t, c);
        rect(r.x, r.y, t, r.h, c);
        rect(r.x + r.w - t, r.y, t, r.h, c);
    }
    void circle(float cx, float cy, float r, Color c, int seg = 20) {
        for (int i = 0; i < seg; ++i) {
            float a0 = 6.2831853f * i / seg, a1 = 6.2831853f * (i + 1) / seg;
            tri(cx, cy, cx + r * std::cos(a0), cy + r * std::sin(a0),
                cx + r * std::cos(a1), cy + r * std::sin(a1), c);
        }
    }
    void ellipse(float cx, float cy, float rx, float ry, Color c,
                 int seg = 20) {
        for (int i = 0; i < seg; ++i) {
            float a0 = 6.2831853f * i / seg, a1 = 6.2831853f * (i + 1) / seg;
            tri(cx, cy, cx + rx * std::cos(a0), cy + ry * std::sin(a0),
                cx + rx * std::cos(a1), cy + ry * std::sin(a1), c);
        }
    }
    void ring(float cx, float cy, float r, float t, Color c, int seg = 28) {
        for (int i = 0; i < seg; ++i) {
            float a0 = 6.2831853f * i / seg, a1 = 6.2831853f * (i + 1) / seg;
            float c0 = std::cos(a0), s0 = std::sin(a0);
            float c1 = std::cos(a1), s1 = std::sin(a1);
            tri(cx + r * c0, cy + r * s0, cx + (r + t) * c0, cy + (r + t) * s0,
                cx + r * c1, cy + r * s1, c);
            tri(cx + (r + t) * c0, cy + (r + t) * s0,
                cx + (r + t) * c1, cy + (r + t) * s1,
                cx + r * c1, cy + r * s1, c);
        }
    }
    // Parametric heart, s = half-width.
    void heart(float cx, float cy, float s, Color c) {
        const int seg = 24;
        float px[seg], py[seg];
        for (int i = 0; i < seg; ++i) {
            float t = 6.2831853f * i / seg;
            float hx = 16.0f * std::pow(std::sin(t), 3.0f);
            float hy = 13.0f * std::cos(t) - 5.0f * std::cos(2 * t) -
                       2.0f * std::cos(3 * t) - std::cos(4 * t);
            px[i] = cx + hx * s / 17.0f;
            py[i] = cy - hy * s / 17.0f;
        }
        for (int i = 1; i + 1 < seg; ++i)
            tri(px[0], py[0], px[i], py[i], px[i + 1], py[i + 1], c);
    }
    // Bitmap text. scale 1 = 9x14 px glyphs, 10 px advance.
    static float textWidth(const std::string& s, float scale) {
        return s.empty() ? 0.0f : (s.size() * 10.0f - 1.0f) * scale;
    }
    void text(float x, float y, float scale, Color c, const std::string& s) {
        float cx = x;
        for (char ch : s) {
            unsigned char u = static_cast<unsigned char>(ch);
            if (u >= 32 && u <= 126) {
                const uint16_t* glyph = kFont[u - 32];
                for (int row = 0; row < kFontH; ++row) {
                    uint16_t mask = glyph[row];
                    int col = 0;
                    while (col < kFontW) {
                        if (!(mask & (1u << (kFontW - 1 - col)))) {
                            ++col;
                            continue;
                        }
                        int run = col;
                        while (run < kFontW &&
                               (mask & (1u << (kFontW - 1 - run))))
                            ++run;
                        rect(cx + col * scale, y + row * scale,
                             (run - col) * scale, scale, c);
                        col = run;
                    }
                }
            }
            cx += 10.0f * scale;
        }
    }
    void textCentered(float cx, float y, float scale, Color c,
                      const std::string& s) {
        text(cx - textWidth(s, scale) / 2.0f, y, scale, c, s);
    }
};

inline std::vector<std::string> wrapText(const std::string& s, float width,
                                         float scale, std::size_t maxLines) {
    std::size_t maxChars =
        std::max<std::size_t>(4, static_cast<std::size_t>(width / (10.0f * scale)));
    std::vector<std::string> lines;
    std::string line, word;
    auto flushWord = [&]() {
        if (word.empty()) return;
        if (!line.empty() && line.size() + 1 + word.size() > maxChars) {
            lines.push_back(line);
            line.clear();
        }
        while (word.size() > maxChars) {
            if (!line.empty()) {
                lines.push_back(line);
                line.clear();
            }
            lines.push_back(word.substr(0, maxChars));
            word = word.substr(maxChars);
        }
        if (!line.empty()) line += ' ';
        line += word;
        word.clear();
    };
    for (char ch : s) {
        if (ch == ' ' || ch == '\n') {
            flushWord();
            if (ch == '\n' && !line.empty()) {
                lines.push_back(line);
                line.clear();
            }
        } else {
            word += ch;
        }
    }
    flushWord();
    if (!line.empty()) lines.push_back(line);
    if (lines.size() > maxLines && maxLines > 0) {
        lines.resize(maxLines);
        std::string& last = lines.back();
        if (last.size() > 3) last = last.substr(0, last.size() - 3) + "...";
    }
    return lines;
}

inline std::string upper(std::string s) {
    for (char& c : s)
        if (c >= 'a' && c <= 'z') c = char(c - 'a' + 'A');
    return s;
}
inline std::string signedInt(int v) {
    return (v >= 0 ? "+" : "") + std::to_string(v);
}

// ---------------------------------------------------------------- drawing
namespace detail {

inline Color toneColor(const std::string& tone) {
    if (tone == "sweet" || tone == "calm" || tone == "honest")
        return rgb(255, 150, 190);
    if (tone == "shy") return rgb(255, 190, 215);
    if (tone == "jealous" || tone == "obsessive") return rgb(255, 170, 60);
    if (tone == "psychopath") return rgb(255, 45, 80);
    return rgb(220, 200, 235);
}

inline void bar(Canvas& cv, float x, float y, const char* label, int value,
                Color fill, Color text) {
    cv.text(x, y, 0.95f, text, label);
    Rect bg{x + 36, y + 1, 104, 12};
    cv.rect(bg, rgb(38, 26, 52, 0.9f));
    float frac = std::clamp(value, 0, 100) / 100.0f;
    cv.rect(bg.x, bg.y, bg.w * frac, bg.h, fill);
    cv.frame(bg, 1.5f, rgb(190, 150, 190, 0.8f));
    cv.text(bg.x + bg.w + 6, y, 0.95f, text, std::to_string(value));
}

struct Chibi {
    Color hair, dress, eye;
    bool horns = false;
    bool longHair = true;
    bool glasses = false;
    bool bow = false;
    float alpha = 1.0f;
};

inline void chibi(Canvas& cv, float cx, float cy, float s, const Chibi& o) {
    auto A = [&](Color c) { c.a *= o.alpha; return c; };
    Color skin = A(rgb(255, 224, 205));
    cv.ellipse(cx, cy + 17 * s, 13 * s, 4 * s, rgb(30, 10, 35, 0.30f * o.alpha));
    if (o.horns) {
        cv.tri(cx - 12 * s, cy - 20 * s, cx - 4 * s, cy - 22 * s,
               cx - 14 * s, cy - 32 * s, A(rgb(150, 25, 70)));
        cv.tri(cx + 12 * s, cy - 20 * s, cx + 4 * s, cy - 22 * s,
               cx + 14 * s, cy - 32 * s, A(rgb(150, 25, 70)));
        // little demon tail
        cv.circle(cx + 16 * s, cy + 10 * s, 2.2f * s, A(rgb(70, 30, 90)));
        cv.circle(cx + 19 * s, cy + 5 * s, 2.2f * s, A(rgb(70, 30, 90)));
        cv.tri(cx + 19 * s, cy - 2 * s, cx + 24 * s, cy + 3 * s,
               cx + 16 * s, cy + 4 * s, A(rgb(255, 45, 100)));
    }
    // legs + dress
    cv.rect(cx - 7 * s, cy + 12 * s, 5 * s, 6 * s, skin);
    cv.rect(cx + 2 * s, cy + 12 * s, 5 * s, 6 * s, skin);
    cv.tri(cx - 14 * s, cy + 15 * s, cx + 14 * s, cy + 15 * s, cx,
           cy - 4 * s, A(o.dress));
    cv.rect(cx - 8 * s, cy - 6 * s, 16 * s, 8 * s, A(o.dress));
    cv.rect(cx - 8 * s, cy - 1 * s, 16 * s, 2.5f * s, A(rgb(255, 240, 245)));
    // head + hair
    if (o.longHair) {
        cv.rect(cx - 12 * s, cy - 18 * s, 6 * s, 24 * s, A(o.hair));
        cv.rect(cx + 6 * s, cy - 18 * s, 6 * s, 24 * s, A(o.hair));
    }
    cv.circle(cx, cy - 13 * s, 10.5f * s, skin);
    cv.ellipse(cx, cy - 18 * s, 11 * s, 8 * s, A(o.hair));
    cv.ellipse(cx, cy - 11 * s, 8.5f * s, 7.5f * s, skin);
    cv.ellipse(cx, cy - 17.5f * s, 10.5f * s, 5.5f * s, A(o.hair));
    if (o.bow) {
        cv.tri(cx + 4 * s, cy - 24 * s, cx + 13 * s, cy - 28 * s,
               cx + 12 * s, cy - 19 * s, A(rgb(255, 60, 130)));
        cv.tri(cx + 4 * s, cy - 24 * s, cx + 12 * s, cy - 19 * s,
               cx + 3 * s, cy - 18 * s, A(rgb(255, 60, 130)));
        cv.circle(cx + 5 * s, cy - 23 * s, 2.4f * s, A(rgb(255, 120, 170)));
    }
    // eyes + blush + mouth
    cv.ellipse(cx - 3.6f * s, cy - 11 * s, 1.5f * s, 2.3f * s, A(o.eye));
    cv.ellipse(cx + 3.6f * s, cy - 11 * s, 1.5f * s, 2.3f * s, A(o.eye));
    cv.circle(cx - 3.1f * s, cy - 12 * s, 0.6f * s, A(rgb(255, 255, 255)));
    cv.circle(cx + 4.1f * s, cy - 12 * s, 0.6f * s, A(rgb(255, 255, 255)));
    cv.ellipse(cx - 6.5f * s, cy - 7.5f * s, 2.2f * s, 1.2f * s,
               A(rgb(255, 155, 180, 0.8f)));
    cv.ellipse(cx + 6.5f * s, cy - 7.5f * s, 2.2f * s, 1.2f * s,
               A(rgb(255, 155, 180, 0.8f)));
    cv.rect(cx - 1.2f * s, cy - 6.2f * s, 2.4f * s, 1.1f * s,
            A(rgb(200, 80, 110)));
    if (o.glasses) {
        cv.frame({cx - 7.5f * s, cy - 14 * s, 6.5f * s, 5.5f * s}, 1.1f * s,
                 A(rgb(40, 35, 55)));
        cv.frame({cx + 1.0f * s, cy - 14 * s, 6.5f * s, 5.5f * s}, 1.1f * s,
                 A(rgb(40, 35, 55)));
    }
}

inline void nameLabel(Canvas& cv, float cx, float y, const std::string& name,
                      Color c) {
    float w = Canvas::textWidth(name, 0.66f) + 8;
    cv.rect(cx - w / 2, y - 2, w, 13, rgb(25, 12, 38, 0.62f));
    cv.textCentered(cx, y, 0.66f, c, name);
}

}  // namespace detail

// Build one frame in design coordinates. touch* = current finger
// position (design space) for button highlighting, touchDown=false if up.
inline std::vector<Vertex> buildFrame(const GameState& st, float time,
                                      float touchX, float touchY,
                                      bool touchDown) {
    using namespace detail;
    Canvas cv;
    cv.v.reserve(60000);
    const float dark = std::clamp(st.brutality / 100.0f, 0.0f, 1.0f);
    const Color abyss = rgb(16, 7, 26);
    auto shade = [&](Color c) { return mix(c, abyss, dark * 0.55f); };
    const Color ink = rgb(255, 238, 246);
    const Color dim = rgb(205, 180, 210);
    const Color pink = rgb(255, 70, 140);
    const Color panel = rgb(34, 18, 48, 0.92f);
    const Color panelEdge = mix(rgb(255, 130, 180), rgb(255, 40, 80), dark);

    // Background: plum bands + distant sakura silhouettes.
    for (int i = 0; i < 12; ++i) {
        Color band = mix(rgb(58, 32, 78), rgb(24, 12, 40), i / 11.0f);
        cv.rect(0, i * 60.0f, kDesignW, 60, shade(band));
    }
    for (int i = 0; i < 7; ++i) {
        float tx = 60.0f + i * 195.0f;
        cv.rect(tx - 4, 560, 8, 160, rgb(30, 16, 42, 0.55f));
        cv.circle(tx, 540, 52, rgb(120, 55, 95, 0.35f));
        cv.circle(tx - 38, 568, 36, rgb(120, 55, 95, 0.30f));
        cv.circle(tx + 38, 568, 36, rgb(120, 55, 95, 0.30f));
    }

    // ------------------------------------------------------------ map
    cv.rect(kMapX - 6, kMapY - 6, kMapCols * kTile + 12,
            kMapRows * kTile + 12, rgb(20, 10, 32, 0.95f));
    cv.frame({kMapX - 6, kMapY - 6, kMapCols * kTile + 12,
              kMapRows * kTile + 12},
             2.5f, panelEdge);
    auto tileAt = [&](int x, int y) -> char {
        if (y < 0 || y >= (int)st.mapRows.size()) return '#';
        if (x < 0 || x >= (int)st.mapRows[y].size()) return '#';
        return st.mapRows[y][x];
    };
    for (int y = 0; y < kMapRows; ++y) {
        for (int x = 0; x < kMapCols; ++x) {
            float px = kMapX + x * kTile, py = kMapY + y * kTile;
            char t = tileAt(x, y);
            Color floor = ((x + y) % 2 == 0) ? rgb(246, 231, 216)
                                              : rgb(243, 211, 220);
            if (t == 'S') floor = rgb(196, 226, 196);
            cv.rect(px, py, kTile, kTile, shade(floor));
            if (t == '#') {
                cv.rect(px, py, kTile, kTile, shade(rgb(74, 43, 77)));
                cv.rect(px, py, kTile, 6, shade(rgb(116, 70, 112)));
                cv.rect(px, py + kTile - 3, kTile, 3, shade(rgb(48, 27, 56)));
                if ((x * 7 + y * 13) % 9 == 0)
                    cv.circle(px + 9 + (x % 3) * 7, py + 16, 3,
                              shade(rgb(255, 170, 205)));
            } else if (t == 'D') {  // desk
                cv.rect(px + 3, py + 7, kTile - 6, kTile - 13,
                        shade(rgb(150, 102, 66)));
                cv.rect(px + 3, py + 7, kTile - 6, 5, shade(rgb(185, 135, 92)));
                cv.rect(px + 9, py + 13, 12, 9, shade(rgb(255, 250, 240)));
                cv.rect(px + 14, py + 13, 2, 9, shade(rgb(255, 120, 170)));
            } else if (t == 'L') {  // locker
                cv.rect(px + 4, py + 2, kTile - 8, kTile - 4,
                        shade(rgb(91, 122, 140)));
                cv.frame({px + 4, py + 2, kTile - 8, kTile - 4}, 2,
                         shade(rgb(58, 82, 98)));
                for (int i = 0; i < 3; ++i)
                    cv.rect(px + 9, py + 7 + i * 4, kTile - 18, 2,
                            shade(rgb(58, 82, 98)));
                cv.heart(px + kTile / 2, py + 24, 5, rgb(255, 110, 165));
            } else if (t == 'S') {  // sakura tree
                cv.rect(px + 14, py + 16, 5, 15, shade(rgb(110, 72, 58)));
                cv.circle(px + 16, py + 12, 13, shade(rgb(255, 168, 205)));
                cv.circle(px + 7, py + 17, 8, shade(rgb(255, 190, 220)));
                cv.circle(px + 25, py + 17, 8, shade(rgb(255, 150, 195)));
                cv.circle(px + 16, py + 8, 7, shade(rgb(255, 205, 230)));
            } else if (t == 'H') {  // heart fragment
                float pulse = 10.0f + 1.8f * std::sin(time * 4.0f + x + y);
                cv.circle(px + 16, py + 16, 13,
                          rgb(255, 90, 160, 0.22f + 0.10f * std::sin(time * 4 + x)));
                cv.heart(px + 16, py + 15, pulse, rgb(255, 45, 110));
                cv.circle(px + 12, py + 10, 2.5f, rgb(255, 200, 225));
            } else if (std::string("KPAGCM").find(t) != std::string::npos) {
                Color c = t == 'K' ? rgb(255, 200, 60)
                          : t == 'P' ? rgb(150, 90, 255)
                          : t == 'A' ? rgb(255, 240, 200)
                          : t == 'G' ? rgb(255, 90, 150)
                          : t == 'C' ? rgb(90, 200, 255)
                                     : rgb(190, 60, 220);
                float bob = 1.5f * std::sin(time * 3.0f + x * 1.7f);
                float cx = px + 16, cy = py + 16 + bob;
                cv.circle(cx, cy, 12, rgb(c.r, c.g, c.b, 0.25f));
                cv.tri(cx, cy - 12, cx + 11, cy, cx, cy + 12, shade(c));
                cv.tri(cx, cy - 12, cx, cy + 12, cx - 11, cy,
                       shade(mix(c, rgb(0, 0, 0), 0.25f)));
                cv.textCentered(cx, cy - 6, 0.9f, rgb(255, 255, 255),
                                std::string(1, t));
            }
        }
    }

    // -------------------------------------------------------- entities
    std::vector<Entity> ents = st.entities;
    if (ents.empty()) {  // fallback: read glyphs off the map text
        for (int y = 0; y < kMapRows; ++y)
            for (int x = 0; x < kMapCols; ++x) {
                char t = tileAt(x, y);
                if (t == 'Y' || t == 'y')
                    ents.push_back({Entity::Yuna, x, y, "YUNA", 0, false, false});
                else if (t == 'R')
                    ents.push_back({Entity::Ren, x, y, "REN", 0, false, false});
                else if (t == 'r')
                    ents.push_back({Entity::Rival, x, y, "RIVAL", 0, false, false});
                else if (t == 'T')
                    ents.push_back({Entity::Teacher, x, y, "KAEDE", 0, false, false});
            }
    }
    std::sort(ents.begin(), ents.end(), [](const Entity& a, const Entity& b) {
        return a.y != b.y ? a.y < b.y : (int)a.kind < (int)b.kind;
    });
    const Color rivalHair[3] = {rgb(170, 95, 45), rgb(70, 110, 200),
                                rgb(230, 170, 70)};
    const Color rivalDress[3] = {rgb(80, 140, 210), rgb(90, 190, 160),
                                 rgb(240, 150, 90)};
    int rivalIdx = 0;
    for (const Entity& e : ents) {
        if (e.kind == Entity::Rival && (e.scared || e.eliminated)) {
            ++rivalIdx;
            continue;
        }
        float cx = kMapX + e.x * kTile + kTile / 2;
        float cy = kMapY + e.y * kTile + kTile / 2 + 2;
        Chibi o{rgb(60, 40, 60), rgb(120, 90, 160), rgb(50, 45, 75)};
        std::string label = upper(e.name);
        if (e.kind == Entity::Yuna) {
            o.hair = rgb(28, 18, 38);
            o.dress = mix(rgb(190, 40, 100), rgb(90, 10, 45), dark);
            o.eye = st.brutality >= 40 ? rgb(230, 20, 70) : rgb(120, 40, 90);
            o.horns = true;
            o.bow = true;
            o.alpha = st.hidden ? 0.45f : 1.0f;
            if (st.fearAura) {
                float r = 25.0f + 4.0f * std::sin(time * 5.0f);
                cv.ring(cx, cy, r, 3.5f, rgb(255, 40, 90, 0.55f));
                cv.ring(cx, cy, r + 9, 2.0f, rgb(150, 30, 90, 0.35f));
            }
            cv.ring(cx, cy + 14, 15, 2.5f, rgb(255, 210, 90, 0.9f));
            if (st.hidden) label = "YUNA (HIDDEN)";
        } else if (e.kind == Entity::Ren) {
            o.hair = rgb(55, 48, 78);
            o.dress = rgb(52, 72, 135);
            o.longHair = false;
            cv.heart(cx + 15, cy - 26 + 2 * std::sin(time * 3.0f), 6, pink);
        } else if (e.kind == Entity::Teacher) {
            o.hair = rgb(38, 32, 42);
            o.dress = rgb(62, 58, 78);
            o.glasses = true;
        } else {
            int i = rivalIdx++ % 3;
            o.hair = rivalHair[i];
            o.dress = rivalDress[i];
        }
        chibi(cv, cx, cy, 1.0f, o);
        nameLabel(cv, cx, cy - 40, label,
                  e.kind == Entity::Yuna ? rgb(255, 190, 220) : ink);
    }

    // Falling sakura petals (darker/redder as brutality rises).
    for (int i = 0; i < 36; ++i) {
        float px = std::fmod(i * 173.0f + time * (14.0f + (i % 5) * 5.0f),
                             kDesignW + 40.0f) - 20.0f;
        float py = std::fmod(i * 97.0f + time * (22.0f + (i % 7) * 4.0f),
                             kDesignH + 30.0f) - 15.0f;
        Color petal = mix(rgb(255, 185, 220), rgb(200, 40, 80), dark);
        petal.a = 0.5f;
        cv.ellipse(px, py, 5, 3, petal, 10);
    }
    // Darkness vignette.
    if (dark > 0.05f) {
        float a = dark * 0.38f;
        cv.rect(0, 0, kDesignW, 46, rgb(8, 2, 14, a));
        cv.rect(0, kDesignH - 46, kDesignW, 46, rgb(8, 2, 14, a));
        cv.rect(0, 0, 46, kDesignH, rgb(8, 2, 14, a));
        cv.rect(kDesignW - 46, 0, 46, kDesignH, rgb(8, 2, 14, a));
        if (st.brutality >= 80)
            cv.rect(0, 0, kDesignW, kDesignH,
                    rgb(120, 0, 30, 0.05f + 0.03f * std::sin(time * 2.2f)));
    }

    // ------------------------------------------------------------ HUD top
    cv.rect(0, 0, kDesignW, 100, panel);
    cv.rect(0, 98, kDesignW, 2.5f, panelEdge);
    cv.text(14, 8, 1.45f, rgb(255, 170, 205), "OBSESSIVE HEART");
    for (int i = 0; i < 5; ++i) {
        float hx = 252.0f + i * 30.0f;
        if (i < st.hearts) cv.heart(hx, 17, 11, rgb(255, 45, 110));
        else cv.heart(hx, 17, 11, rgb(95, 70, 105, 0.8f));
    }
    std::string missionLine =
        "DAY " + std::to_string(st.missionDay) + "  MISSION " +
        std::to_string(std::min(8, st.missionsCompleted + 1)) + "/8: " +
        upper(st.missionTitle) + "  " +
        std::to_string(st.missionProgress) + "/" +
        std::to_string(st.missionTarget);
    for (const std::string& l : wrapText(missionLine, 566, 1.12f, 1))
        cv.text(414, 10, 1.12f, ink, l);
    // Inventory slots (tap to use; keys 1-6 in the core).
    for (int i = 0; i < 6; ++i) {
        Rect r = inventoryRect(i);
        const ItemState* it =
            i < (int)st.inventory.size() ? &st.inventory[i] : nullptr;
        bool pressed = touchDown && r.contains(touchX, touchY);
        cv.rect(r, pressed ? rgb(120, 50, 95, 0.95f)
                           : rgb(46, 30, 64, 0.92f));
        cv.frame(r, 2.0f,
                 it && it->owned && !it->used ? pink : rgb(130, 105, 150));
        if (it) {
            Color c = it->used ? rgb(120, 110, 130)
                      : it->owned ? ink
                                  : rgb(110, 95, 125);
            cv.textCentered(r.x + r.w / 2, r.y + 7, 1.55f, c,
                            std::string(1, it->icon));
            cv.text(r.x + 3, r.y + r.h - 11, 0.72f, dim,
                    std::to_string(it->slot));
            if (it->used) {
                cv.tri(r.x + 4, r.y + r.h - 5, r.x + r.w - 4, r.y + 5,
                       r.x + r.w - 7, r.y + 5, rgb(255, 80, 100, 0.9f));
                cv.tri(r.x + 4, r.y + r.h - 5, r.x + 7, r.y + r.h - 5,
                       r.x + r.w - 4, r.y + 5, rgb(255, 80, 100, 0.9f));
            }
        }
    }
    bar(cv, 14, 38, "OBS", st.obsession, rgb(255, 60, 130), dim);
    bar(cv, 202, 38, "SUS", st.suspicion, rgb(255, 190, 50), dim);
    bar(cv, 390, 38, "SAN", st.sanity, rgb(90, 210, 255), dim);
    bar(cv, 578, 38, "BRU", st.brutality,
        mix(rgb(255, 150, 190), rgb(255, 30, 70), dark), dim);
    cv.text(752, 38, 0.95f, toneColor(st.tone == "dark" ||
                                            st.tone == "psychopath"
                                        ? "psychopath"
                                        : "sweet"),
            upper(st.brutalityBand));
    cv.heart(862, 44, 8, pink);
    cv.text(876, 38, 0.95f, ink, "REN " + signedInt(st.renRelationship));
    std::string objective = "OBJECTIVE: " + st.missionObjective;
    for (const std::string& l : wrapText(objective, 950, 0.95f, 1))
        cv.text(14, 66, 0.95f, rgb(255, 215, 232), l);
    std::string rivalsLine;
    for (const RivalState& r : st.rivals) {
        if (!rivalsLine.empty()) rivalsLine += "  ";
        rivalsLine += upper(r.name) + " " +
                      (r.eliminated ? std::string("GONE")
                       : r.scared   ? std::string("SCARED")
                                    : signedInt(r.value));
    }
    cv.text(1280 - 14 - Canvas::textWidth(rivalsLine, 0.85f), 68, 0.85f, dim,
            rivalsLine);

    // ------------------------------------------------------ left gutter
    cv.rect(14, 108, 150, 300, panel);
    cv.frame({14, 108, 150, 300}, 2.0f, panelEdge);
    cv.textCentered(89, 116, 1.0f, rgb(255, 170, 205), "YUNA");
    {
        Chibi o{rgb(28, 18, 38), mix(rgb(190, 40, 100), rgb(90, 10, 45), dark),
                st.brutality >= 40 ? rgb(230, 20, 70) : rgb(120, 40, 90)};
        o.horns = true;
        o.bow = true;
        chibi(cv, 89, 196, 2.1f, o);
        if (st.fearAura)
            cv.ring(89, 196, 62 + 4 * std::sin(time * 5.0f), 3,
                    rgb(255, 40, 90, 0.5f));
    }
    {
        std::string bandLine = upper(st.brutalityBand) + " " +
                               std::to_string(st.brutality);
        float bandScale = std::min(
            1.12f, 138.0f / std::max(1.0f, (float)bandLine.size() * 10.0f));
        cv.textCentered(89, 252, bandScale,
                        toneColor(st.brutality >= 60 ? "psychopath" : "sweet"),
                        bandLine);
    }
    float vy = 276;
    for (const std::string& l : wrapText(st.innerVoice, 136, 0.8f, 8)) {
        cv.text(21, vy, 0.8f, rgb(220, 195, 230), l);
        vy += 13.5f;
    }

    // ----------------------------------------------------- right gutter
    cv.rect(1116, 108, 150, 300, panel);
    cv.frame({1116, 108, 150, 300}, 2.0f, panelEdge);
    cv.textCentered(1191, 116, 1.0f, rgb(255, 170, 205), "ACADEMY");
    float ry = 142;
    auto relRow = [&](const std::string& name, int value,
                      const std::string& note, Color c) {
        cv.text(1124, ry, 0.92f, c, upper(name));
        cv.text(1258 - Canvas::textWidth(signedInt(value), 0.92f), ry, 0.92f,
                ink, signedInt(value));
        Rect bg{1124, ry + 16, 134, 7};
        cv.rect(bg, rgb(38, 26, 52, 0.9f));
        float mid = bg.x + bg.w / 2;
        float w = std::clamp(value, -100, 100) / 100.0f * (bg.w / 2);
        cv.rect(std::min(mid, mid + w), bg.y, std::abs(w), bg.h,
                value >= 0 ? rgb(255, 110, 170) : rgb(150, 90, 220));
        cv.rect(mid - 1, bg.y - 1, 2, bg.h + 2, dim);
        ry += 27;
        if (!note.empty()) {
            cv.text(1124, ry, 0.78f, rgb(255, 150, 170), note);
            ry += 14;
        }
        ry += 5;
    };
    relRow("Ren", st.renRelationship, "", rgb(255, 190, 220));
    relRow("Kaede", st.teacherRelationship, "", dim);
    for (const RivalState& r : st.rivals) {
        std::string note = r.eliminated
                               ? "eliminated: " + r.method
                               : r.scared ? "scared off" : "";
        relRow(r.name, r.value, note, ink);
    }
    ry += 2;
    cv.text(1124, ry, 0.85f, rgb(255, 170, 205), "BACKPACK");
    ry += 16;
    bool anyItem = false;
    for (const ItemState& it : st.inventory) {
        if (!it.owned) continue;
        anyItem = true;
        std::string line = std::to_string(it.slot) + " " + it.name +
                           (it.used ? " (used)" : "");
        for (const std::string& l : wrapText(line, 136, 0.78f, 2)) {
            if (ry > 392) break;
            cv.text(1124, ry, 0.78f, it.used ? dim : ink, l);
            ry += 13;
        }
    }
    if (!anyItem)
        for (const std::string& l :
             wrapText("(empty - find K P A G C M in the academy)", 136, 0.78f, 3)) {
            cv.text(1124, ry, 0.78f, dim, l);
            ry += 13;
        }

    // --------------------------------------------------------- controls
    auto button = [&](Rect r, bool pressed) {
        cv.rect(r, pressed ? rgb(150, 55, 105, 0.95f)
                           : rgb(40, 24, 58, 0.88f));
        cv.frame(r, 2.5f, panelEdge);
    };
    cv.rect(67, 507, 58, 58, rgb(40, 24, 58, 0.88f));  // d-pad hub
    cv.frame({67, 507, 58, 58}, 2.5f, panelEdge);
    cv.heart(96, 535, 10, rgb(255, 110, 170, 0.85f));
    const char dirs[4] = {'w', 's', 'a', 'd'};
    for (char d : dirs) {
        Rect r = dpadRect(d);
        button(r, touchDown && r.contains(touchX, touchY));
        float cx = r.x + r.w / 2, cy = r.y + r.h / 2, a = 15;
        if (d == 'w') cv.tri(cx, cy - a, cx - a, cy + a, cx + a, cy + a, ink);
        if (d == 's') cv.tri(cx, cy + a, cx - a, cy - a, cx + a, cy - a, ink);
        if (d == 'a') cv.tri(cx - a, cy, cx + a, cy - a, cx + a, cy + a, ink);
        if (d == 'd') cv.tri(cx + a, cy, cx - a, cy - a, cx - a, cy + a, ink);
    }
    auto actionButton = [&](Rect r, const char* letter, const char* label) {
        float cx = r.x + r.w / 2, cy = r.y + r.h / 2;
        bool pressed = touchDown && r.contains(touchX, touchY);
        cv.circle(cx, cy, r.w / 2,
                  pressed ? rgb(170, 60, 115, 0.96f) : rgb(52, 28, 70, 0.92f));
        cv.ring(cx, cy, r.w / 2 - 2, 3, panelEdge);
        cv.textCentered(cx, cy - 22, 1.9f, ink, letter);
        cv.textCentered(cx, cy + 8, 0.72f, rgb(255, 200, 225), label);
    };
    actionButton(interactRect(), "E", "TALK");
    actionButton(dashRect(), "Q", "DASH");
    actionButton(banishRect(), "X", "BANISH");

    // ------------------------------------------------------ message bar
    cv.rect(14, 644, 1252, 70, panel);
    cv.frame({14, 644, 1252, 70}, 2.0f, panelEdge);
    float my = 652;
    for (const std::string& l : wrapText(st.message, 1224, 1.12f, 2)) {
        cv.text(28, my, 1.12f, ink, l);
        my += 19;
    }
    cv.text(28, 692, 0.78f, dim,
            "D-PAD / TAP A TILE / SWIPE: MOVE    E: TALK-INTERACT    "
            "Q: DEMON DASH    X: BANISH RIVAL    TAP SLOT 1-6: USE ITEM");

    // --------------------------------------------------------- dialogue
    if (st.dialogueActive && st.playing()) {
        cv.rect(0, 0, kDesignW, kDesignH, rgb(12, 5, 22, 0.45f));
        Rect panelR{190, 322, 900, 392};
        cv.rect(panelR, rgb(30, 16, 46, 0.97f));
        cv.frame(panelR, 3.0f, panelEdge);
        cv.heart(232, 352, 13, pink);
        cv.text(258, 340, 1.5f, rgb(255, 175, 210),
                upper(st.dialogueSpeaker));
        float ly = 372;
        for (const std::string& l :
             wrapText("\"" + st.dialogueLine + "\"", 852, 1.18f, 3)) {
            cv.text(214, ly, 1.18f, ink, l);
            ly += 20;
        }
        for (std::size_t i = 0; i < st.choices.size() && i < 4; ++i) {
            Rect r = dialogueChoiceRect((int)i);
            bool pressed = touchDown && r.contains(touchX, touchY);
            cv.rect(r, pressed ? rgb(130, 50, 100, 0.97f)
                               : rgb(48, 30, 68, 0.97f));
            cv.frame(r, 2.0f, toneColor(st.choices[i].tone));
            cv.text(r.x + 14, r.y + 18, 1.5f, ink,
                    std::to_string(i + 1));
            cv.text(r.x + 44, r.y + 22, 0.85f,
                    toneColor(st.choices[i].tone),
                    upper(st.choices[i].tone));
            float cy2 = r.y + 8;
            for (const std::string& l :
                 wrapText(st.choices[i].text, 690, 1.02f, 2)) {
                cv.text(r.x + 150, cy2, 1.02f, ink, l);
                cy2 += 17;
            }
        }
    }

    // --------------------------------------------------------- end screen
    if (!st.playing()) {
        cv.rect(0, 0, kDesignW, kDesignH, rgb(10, 4, 20, 0.74f));
        Rect panelR{340, 150, 600, 470};
        cv.rect(panelR, rgb(32, 17, 50, 0.98f));
        cv.frame(panelR, 3.0f, panelEdge);
        std::string title = st.status == "won"      ? "CONFESSION"
                            : st.status == "caught" ? "CAUGHT"
                                                    : "OBSESSION OVERFLOW";
        cv.heart(640, 205, 26, st.status == "won" ? pink : rgb(120, 90, 150));
        cv.textCentered(640, 242, 2.1f, rgb(255, 175, 210), title);
        float ey = 292;
        if (!st.ending.empty()) {
            cv.textCentered(640, ey, 1.1f, rgb(255, 210, 130),
                            "ENDING: " + upper(st.ending));
            ey += 26;
        }
        for (const std::string& l : wrapText(st.message, 540, 1.1f, 5)) {
            cv.textCentered(640, ey, 1.1f, ink, l);
            ey += 19;
        }
        ey += 8;
        std::string stats =
            "Hearts " + std::to_string(st.hearts) + "/5   Ren " +
            signedInt(st.renRelationship) + "   Brutality " +
            std::to_string(st.brutality) + " (" + st.brutalityBand +
            ")   Missions " + std::to_string(st.missionsCompleted) + "/8";
        for (const std::string& l : wrapText(stats, 540, 0.95f, 2)) {
            cv.textCentered(640, ey, 0.95f, dim, l);
            ey += 17;
        }
        Rect r = restartRect();
        bool pressed = touchDown && r.contains(touchX, touchY);
        cv.rect(r, pressed ? rgb(170, 60, 115, 0.98f)
                           : rgb(70, 36, 92, 0.98f));
        cv.frame(r, 3.0f, panelEdge);
        cv.textCentered(640, r.y + 20, 1.6f, ink, "PLAY AGAIN");
    }
    return cv.v;
}

// ------------------------------------------------------------------ touch
struct TouchResult {
    char input = 0;       // core input, 0 = none
    bool restart = false;
    bool isDpad = false;  // shell repeats these while held
};

inline TouchResult touchInput(const GameState& st, float x, float y) {
    TouchResult out;
    if (!st.playing()) {
        out.restart = restartRect().contains(x, y);
        return out;
    }
    if (st.dialogueActive) {
        for (std::size_t i = 0; i < st.choices.size() && i < 4; ++i)
            if (dialogueChoiceRect((int)i).contains(x, y)) {
                out.input = char('1' + i);
                return out;
            }
        return out;  // dialogue is modal: the world waits
    }
    for (int i = 0; i < 6; ++i)
        if (inventoryRect(i).contains(x, y)) {
            out.input = char('1' + i);
            return out;
        }
    const char dirs[4] = {'w', 's', 'a', 'd'};
    for (char d : dirs)
        if (dpadRect(d).contains(x, y)) {
            out.input = d;
            out.isDpad = true;
            return out;
        }
    if (interactRect().contains(x, y)) { out.input = 'e'; return out; }
    if (dashRect().contains(x, y)) { out.input = 'q'; return out; }
    if (banishRect().contains(x, y)) { out.input = 'x'; return out; }
    // Tap a tile: step one tile toward it (dominant axis).
    if (x >= kMapX && x < kMapX + kMapCols * kTile && y >= kMapY &&
        y < kMapY + kMapRows * kTile) {
        int tx = int((x - kMapX) / kTile), ty = int((y - kMapY) / kTile);
        int dx = tx - st.playerX, dy = ty - st.playerY;
        if (dx == 0 && dy == 0) {
            out.input = 'e';  // tapping Yuna herself interacts
        } else if (std::abs(dx) >= std::abs(dy)) {
            out.input = dx > 0 ? 'd' : 'a';
        } else {
            out.input = dy > 0 ? 's' : 'w';
        }
    }
    return out;
}

// Swipe anywhere (design-space delta): one step in the swipe direction.
inline char swipeInput(float dx, float dy) {
    if (std::max(std::abs(dx), std::abs(dy)) < 55.0f) return 0;
    if (std::abs(dx) >= std::abs(dy)) return dx > 0 ? 'd' : 'a';
    return dy > 0 ? 's' : 'w';
}

}  // namespace ohgame
