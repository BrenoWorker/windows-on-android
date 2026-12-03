#pragma once
#include <cmath>
#include <cstdint>

#include "../core/Gfx.h"

namespace wd {
namespace term {

inline bool inAtlas(uint32_t cp) {
    if (cp >= 32 && cp < 256) return cp != 127 && (cp < 0x80 || cp >= 0xA0);
    switch (cp) {
        case 0x2013: case 0x2014: case 0x2018: case 0x2019: case 0x201A: case 0x201B: case 0x201C: case 0x201D:
        case 0x201E: case 0x201F: case 0x2022: case 0x2026: case 0x2039: case 0x203A: case 0x20AC: case 0x2190:
        case 0x2191: case 0x2192: case 0x2193: case 0x2212: case 0x221A: case 0x2261: case 0x25B2: case 0x25BC:
            return true;
        default: return false;
    }
}

struct Box {
    uint8_t up, right, down, left;
    bool round;
};

inline bool boxFor(uint32_t cp, Box& b) {
    b = {0, 0, 0, 0, false};
    switch (cp) {
        case 0x2500: case 0x2504: case 0x2508: case 0x254C: b = {0, 1, 0, 1, false}; return true;
        case 0x2501: case 0x2505: case 0x2509: case 0x254D: b = {0, 2, 0, 2, false}; return true;
        case 0x2502: case 0x2506: case 0x250A: case 0x254E: b = {1, 0, 1, 0, false}; return true;
        case 0x2503: case 0x2507: case 0x250B: case 0x254F: b = {2, 0, 2, 0, false}; return true;
        case 0x250C: b = {0, 1, 1, 0, false}; return true;
        case 0x250F: b = {0, 2, 2, 0, false}; return true;
        case 0x2510: b = {0, 0, 1, 1, false}; return true;
        case 0x2513: b = {0, 0, 2, 2, false}; return true;
        case 0x2514: b = {1, 1, 0, 0, false}; return true;
        case 0x2517: b = {2, 2, 0, 0, false}; return true;
        case 0x2518: b = {1, 0, 0, 1, false}; return true;
        case 0x251B: b = {2, 0, 0, 2, false}; return true;
        case 0x251C: b = {1, 1, 1, 0, false}; return true;
        case 0x2523: b = {2, 2, 2, 0, false}; return true;
        case 0x2524: b = {1, 0, 1, 1, false}; return true;
        case 0x252B: b = {2, 0, 2, 2, false}; return true;
        case 0x252C: b = {0, 1, 1, 1, false}; return true;
        case 0x2533: b = {0, 2, 2, 2, false}; return true;
        case 0x2534: b = {1, 1, 0, 1, false}; return true;
        case 0x253B: b = {2, 2, 0, 2, false}; return true;
        case 0x253C: b = {1, 1, 1, 1, false}; return true;
        case 0x254B: b = {2, 2, 2, 2, false}; return true;
        case 0x2550: b = {0, 3, 0, 3, false}; return true;
        case 0x2551: b = {3, 0, 3, 0, false}; return true;
        case 0x2554: b = {0, 3, 3, 0, false}; return true;
        case 0x2557: b = {0, 0, 3, 3, false}; return true;
        case 0x255A: b = {3, 3, 0, 0, false}; return true;
        case 0x255D: b = {3, 0, 0, 3, false}; return true;
        case 0x2560: b = {3, 3, 3, 0, false}; return true;
        case 0x2563: b = {3, 0, 3, 3, false}; return true;
        case 0x2566: b = {0, 3, 3, 3, false}; return true;
        case 0x2569: b = {3, 3, 0, 3, false}; return true;
        case 0x256C: b = {3, 3, 3, 3, false}; return true;
        case 0x256D: b = {0, 1, 1, 0, true}; return true;
        case 0x256E: b = {0, 0, 1, 1, true}; return true;
        case 0x256F: b = {1, 0, 0, 1, true}; return true;
        case 0x2570: b = {1, 1, 0, 0, true}; return true;
        case 0x2574: b = {0, 0, 0, 1, false}; return true;
        case 0x2575: b = {1, 0, 0, 0, false}; return true;
        case 0x2576: b = {0, 1, 0, 0, false}; return true;
        case 0x2577: b = {0, 0, 1, 0, false}; return true;
        case 0x2578: b = {0, 0, 0, 2, false}; return true;
        case 0x2579: b = {2, 0, 0, 0, false}; return true;
        case 0x257A: b = {0, 2, 0, 0, false}; return true;
        case 0x257B: b = {0, 0, 2, 0, false}; return true;
        case 0x23BF: b = {1, 1, 0, 0, false}; return true;
        default: return false;
    }
}

inline void drawBox(Gfx& g, const Box& b, float x, float y, float w, float h, Color c) {
    float t = std::max(1.0f, w * 0.11f);
    float cx = std::floor(x + w * 0.5f) + 0.5f, cy = std::floor(y + h * 0.5f) + 0.5f;
    auto thick = [&](uint8_t k) { return k == 2 ? t * 2 : t; };
    if (b.round) {
        float r = std::min(w, h) * 0.5f;
        float ox = b.right ? cx + r : cx - r;
        float oy = b.down ? cy + r : cy - r;
        float start = std::atan2((b.down ? cy + r : cy - r) - oy, cx - ox);
        float end = std::atan2(cy - oy, (b.right ? cx + r : cx - r) - ox);
        float d = end - start;
        while (d > 3.14159265f) d -= 6.2831853f;
        while (d < -3.14159265f) d += 6.2831853f;
        int steps = 8;
        float px = ox + std::cos(start) * r;
        float py = oy + std::sin(start) * r;
        for (int i = 1; i <= steps; i++) {
            float a = start + d * i / steps;
            float nx = ox + std::cos(a) * r, ny = oy + std::sin(a) * r;
            g.line(px, py, nx, ny, t, c);
            px = nx;
            py = ny;
        }
        if (b.down) g.line(cx, cy + r, cx, y + h + 0.5f, t, c);
        if (b.up) g.line(cx, y - 0.5f, cx, cy - r, t, c);
        if (b.right && cx + r < x + w) g.line(cx + r, cy, x + w + 0.5f, cy, t, c);
        if (b.left && cx - r > x) g.line(x - 0.5f, cy, cx - r, cy, t, c);
        return;
    }
    auto seg = [&](uint8_t k, float x0, float y0, float x1, float y1, bool vertical) {
        if (!k) return;
        if (k == 3) {
            float o = t * 1.2f;
            if (vertical) {
                g.line(x0 - o, y0, x1 - o, y1, t, c);
                g.line(x0 + o, y0, x1 + o, y1, t, c);
            } else {
                g.line(x0, y0 - o, x1, y1 - o, t, c);
                g.line(x0, y0 + o, x1, y1 + o, t, c);
            }
            return;
        }
        g.line(x0, y0, x1, y1, thick(k), c);
    };
    float hx = std::max(thick(b.up), thick(b.down)) * 0.5f;
    float hy = std::max(thick(b.left), thick(b.right)) * 0.5f;
    seg(b.up, cx, y - 0.5f, cx, cy + hy, true);
    seg(b.down, cx, cy - hy, cx, y + h + 0.5f, true);
    seg(b.left, x - 0.5f, cy, cx + hx, cy, false);
    seg(b.right, cx - hx, cy, x + w + 0.5f, cy, false);
}

inline void fillTriangle(Gfx& g, float ax, float ay, float bx, float by, float cx, float cy, Color c) {
    float minY = std::min(ay, std::min(by, cy)), maxY = std::max(ay, std::max(by, cy));
    int slices = std::max(4, (int)(maxY - minY));
    float step = (maxY - minY) / slices;
    for (int i = 0; i < slices; i++) {
        float yy = minY + (i + 0.5f) * step;
        float xs[3];
        int n = 0;
        float px[3] = {ax, bx, cx}, py[3] = {ay, by, cy};
        for (int e = 0; e < 3; e++) {
            float x0 = px[e], y0 = py[e], x1 = px[(e + 1) % 3], y1 = py[(e + 1) % 3];
            if ((yy < y0) == (yy < y1)) continue;
            if (n < 3) xs[n++] = x0 + (yy - y0) * (x1 - x0) / (y1 - y0);
        }
        if (n < 2) continue;
        float l = std::min(xs[0], xs[1]), r = std::max(xs[0], xs[1]);
        g.rect({l, minY + i * step, r - l, step + 0.6f}, c);
    }
}

inline bool isStar(uint32_t cp) {
    return (cp >= 0x2720 && cp <= 0x274B && cp != 0x2728 && cp != 0x2744 && cp != 0x2746) || cp == 0x2605 ||
           cp == 0x2606 || cp == 0x22C6 || cp == 0x2217 || cp == 0x066D || cp == 0x2731 || cp == 0x2742;
}

inline bool drawSpecial(Gfx& g, uint32_t cp, float x, float y, float w, float h, Color c) {
    Box b;
    if (boxFor(cp, b)) {
        drawBox(g, b, x, y, w, h, c);
        return true;
    }
    float cx = x + w * 0.5f, cy = y + h * 0.5f;
    float t = std::max(1.0f, w * 0.12f);
    if (cp >= 0x2580 && cp <= 0x259F) {
        switch (cp) {
            case 0x2580: g.rect({x, y, w, h * 0.5f}, c); break;
            case 0x2588: g.rect({x, y, w, h}, c); break;
            case 0x258C: g.rect({x, y, w * 0.5f, h}, c); break;
            case 0x2590: g.rect({x + w * 0.5f, y, w * 0.5f, h}, c); break;
            case 0x2591: g.rect({x, y, w, h}, alpha(c, 0.25f * c.a)); break;
            case 0x2592: g.rect({x, y, w, h}, alpha(c, 0.5f * c.a)); break;
            case 0x2593: g.rect({x, y, w, h}, alpha(c, 0.75f * c.a)); break;
            case 0x2594: g.rect({x, y, w, h * 0.125f}, c); break;
            case 0x2595: g.rect({x + w * 0.875f, y, w * 0.125f, h}, c); break;
            default:
                if (cp >= 0x2581 && cp <= 0x2587) {
                    float f = (cp - 0x2580) / 8.0f;
                    g.rect({x, y + h * (1 - f), w, h * f}, c);
                } else if (cp >= 0x2589 && cp <= 0x258F) {
                    float f = (0x2590 - cp) / 8.0f;
                    g.rect({x, y, w * f, h}, c);
                } else {
                    bool q[4] = {false, false, false, false};
                    switch (cp) {
                        case 0x2596: q[2] = true; break;
                        case 0x2597: q[3] = true; break;
                        case 0x2598: q[0] = true; break;
                        case 0x2599: q[0] = q[2] = q[3] = true; break;
                        case 0x259A: q[0] = q[3] = true; break;
                        case 0x259B: q[0] = q[1] = q[2] = true; break;
                        case 0x259C: q[0] = q[1] = q[3] = true; break;
                        case 0x259D: q[1] = true; break;
                        case 0x259E: q[1] = q[2] = true; break;
                        case 0x259F: q[1] = q[2] = q[3] = true; break;
                        default: break;
                    }
                    for (int i = 0; i < 4; i++)
                        if (q[i]) g.rect({x + (i % 2) * w * 0.5f, y + (i / 2) * h * 0.5f, w * 0.5f, h * 0.5f}, c);
                }
                break;
        }
        return true;
    }
    if (cp >= 0x2800 && cp <= 0x28FF) {
        int bits = (int)(cp - 0x2800);
        const int dx[8] = {0, 0, 0, 1, 1, 1, 0, 1};
        const int dy[8] = {0, 1, 2, 0, 1, 2, 3, 3};
        float r = std::max(0.8f, w * 0.11f);
        for (int i = 0; i < 8; i++)
            if (bits & (1 << i)) g.circle(x + w * (0.3f + dx[i] * 0.4f), y + h * (0.16f + dy[i] * 0.22f), r, c);
        return true;
    }
    if (isStar(cp) || cp == 0x2728) {
        float r = std::min(w, h) * 0.36f;
        int arms = (cp == 0x2722 || cp == 0x2723 || cp == 0x2724 || cp == 0x2725 || cp == 0x271B || cp == 0x271C) ? 2 : 3;
        if (cp == 0x2736 || cp == 0x2737 || cp == 0x2738 || cp == 0x2739 || cp == 0x273A || cp == 0x2605 || cp == 0x2606) arms = 3;
        if (cp == 0x273B || cp == 0x273C || cp == 0x273D || cp == 0x2731 || cp == 0x2732) arms = 4;
        for (int i = 0; i < arms; i++) {
            float a = 3.14159265f * i / arms + (arms == 2 ? 0.f : 1.5707963f);
            g.line(cx - std::cos(a) * r, cy - std::sin(a) * r, cx + std::cos(a) * r, cy + std::sin(a) * r, t * 1.2f, c);
        }
        return true;
    }
    switch (cp) {
        case 0x23FA:
        case 0x25CF:
        case 0x2B24:
        case 0x26AB:
        case 0x2B58:
            g.circle(cx, cy, std::min(w, h) * (cp == 0x23FA || cp == 0x2B24 ? 0.34f : 0.3f), c);
            return true;
        case 0x2219:
        case 0x00B7:
        case 0x22C5:
        case 0x2027:
            g.circle(cx, cy, std::max(1.0f, w * 0.1f), c);
            return true;
        case 0x25CB:
        case 0x25EF:
        case 0x25E6:
        case 0x26AA:
            g.ring(cx, cy, std::min(w, h) * (cp == 0x25E6 ? 0.18f : 0.3f), t, c);
            return true;
        case 0x25C9:
        case 0x25CE:
        case 0x29BF:
            g.ring(cx, cy, std::min(w, h) * 0.32f, t, c);
            g.circle(cx, cy, std::min(w, h) * 0.14f, c);
            return true;
        case 0x25D0:
        case 0x25D1:
        case 0x25D2:
        case 0x25D3:
            g.ring(cx, cy, std::min(w, h) * 0.3f, t, c);
            g.rect({cp == 0x25D1 ? cx : cx - w * 0.3f, cy - w * 0.3f, w * 0.3f, w * 0.6f}, c, 1);
            return true;
        case 0x25A0:
        case 0x25AA:
        case 0x25FC:
        case 0x25FE:
        case 0x23F9: {
            float s = std::min(w, h) * (cp == 0x25AA ? 0.36f : 0.6f);
            g.rect({cx - s / 2, cy - s / 2, s, s}, c, 1);
            return true;
        }
        case 0x25A1:
        case 0x25AB:
        case 0x25FB:
        case 0x25A2:
        case 0x2610: {
            float s = std::min(w, h) * (cp == 0x25AB ? 0.36f : 0.6f);
            g.stroke({cx - s / 2, cy - s / 2, s, s}, c, cp == 0x25A2 ? 2.f : 0.f, t);
            return true;
        }
        case 0x2611:
        case 0x2612: {
            float s = std::min(w, h) * 0.6f;
            g.stroke({cx - s / 2, cy - s / 2, s, s}, c, 0.f, t);
            if (cp == 0x2611) {
                g.line(cx - s * 0.3f, cy, cx - s * 0.05f, cy + s * 0.25f, t, c);
                g.line(cx - s * 0.05f, cy + s * 0.25f, cx + s * 0.32f, cy - s * 0.28f, t, c);
            } else {
                g.line(cx - s * 0.28f, cy - s * 0.28f, cx + s * 0.28f, cy + s * 0.28f, t, c);
                g.line(cx + s * 0.28f, cy - s * 0.28f, cx - s * 0.28f, cy + s * 0.28f, t, c);
            }
            return true;
        }
        case 0x2713:
        case 0x2714:
        case 0x2705:
        case 0x1F5F8: {
            float s = std::min(w, h * 0.8f);
            float tt = cp == 0x2713 ? t : t * 1.6f;
            g.line(cx - s * 0.38f, cy + s * 0.02f, cx - s * 0.1f, cy + s * 0.3f, tt, c);
            g.line(cx - s * 0.1f, cy + s * 0.3f, cx + s * 0.42f, cy - s * 0.36f, tt, c);
            return true;
        }
        case 0x2717:
        case 0x2718:
        case 0x2715:
        case 0x2716:
        case 0x274C:
        case 0x2A2F: {
            float s = std::min(w, h) * 0.34f;
            float tt = (cp == 0x2718 || cp == 0x2716 || cp == 0x274C) ? t * 1.6f : t;
            g.line(cx - s, cy - s, cx + s, cy + s, tt, c);
            g.line(cx + s, cy - s, cx - s, cy + s, tt, c);
            return true;
        }
        case 0x276F:
        case 0x203A:
        case 0x279C:
        case 0x27A4:
        case 0x2794:
        case 0x276D:
        case 0x232A: {
            float s = std::min(w, h) * 0.3f;
            float tt = cp == 0x203A ? t : t * 1.5f;
            g.line(cx - s * 0.6f, cy - s, cx + s * 0.6f, cy, tt, c);
            g.line(cx + s * 0.6f, cy, cx - s * 0.6f, cy + s, tt, c);
            return true;
        }
        case 0x276E:
        case 0x2039:
        case 0x276C:
        case 0x2329: {
            float s = std::min(w, h) * 0.3f;
            g.line(cx + s * 0.6f, cy - s, cx - s * 0.6f, cy, t * 1.5f, c);
            g.line(cx - s * 0.6f, cy, cx + s * 0.6f, cy + s, t * 1.5f, c);
            return true;
        }
        case 0x25B6:
        case 0x25B8:
        case 0x25BA:
        case 0x23F5:
        case 0x27A1: {
            float s = std::min(w, h) * (cp == 0x25B8 ? 0.26f : 0.36f);
            fillTriangle(g, cx - s * 0.8f, cy - s, cx + s * 0.9f, cy, cx - s * 0.8f, cy + s, c);
            return true;
        }
        case 0x25C0:
        case 0x25C2:
        case 0x25C4:
        case 0x23F4: {
            float s = std::min(w, h) * (cp == 0x25C2 ? 0.26f : 0.36f);
            fillTriangle(g, cx + s * 0.8f, cy - s, cx - s * 0.9f, cy, cx + s * 0.8f, cy + s, c);
            return true;
        }
        case 0x25B2:
        case 0x25B4:
        case 0x23F6: {
            float s = std::min(w, h) * 0.36f;
            fillTriangle(g, cx - s, cy + s * 0.8f, cx, cy - s * 0.9f, cx + s, cy + s * 0.8f, c);
            return true;
        }
        case 0x25BC:
        case 0x25BE:
        case 0x23F7: {
            float s = std::min(w, h) * 0.36f;
            fillTriangle(g, cx - s, cy - s * 0.8f, cx, cy + s * 0.9f, cx + s, cy - s * 0.8f, c);
            return true;
        }
        case 0x25B7:
        case 0x25B9:
        case 0x25BB: {
            float s = std::min(w, h) * 0.32f;
            g.line(cx - s * 0.8f, cy - s, cx + s * 0.9f, cy, t, c);
            g.line(cx + s * 0.9f, cy, cx - s * 0.8f, cy + s, t, c);
            g.line(cx - s * 0.8f, cy + s, cx - s * 0.8f, cy - s, t, c);
            return true;
        }
        case 0x25B3:
        case 0x25B5:
        case 0x26A0: {
            float s = std::min(w, h) * 0.4f;
            g.line(cx - s, cy + s * 0.8f, cx, cy - s, t, c);
            g.line(cx, cy - s, cx + s, cy + s * 0.8f, t, c);
            g.line(cx + s, cy + s * 0.8f, cx - s, cy + s * 0.8f, t, c);
            if (cp == 0x26A0) {
                g.line(cx, cy - s * 0.35f, cx, cy + s * 0.25f, t, c);
                g.circle(cx, cy + s * 0.55f, t * 0.7f, c);
            }
            return true;
        }
        case 0x23F8: {
            float s = std::min(w, h) * 0.3f;
            g.rect({cx - s, cy - s, s * 0.6f, s * 2}, c);
            g.rect({cx + s * 0.4f, cy - s, s * 0.6f, s * 2}, c);
            return true;
        }
        case 0x21B5:
        case 0x23CE: {
            float s = std::min(w, h) * 0.32f;
            g.line(cx + s, cy - s, cx + s, cy + s * 0.3f, t, c);
            g.line(cx + s, cy + s * 0.3f, cx - s, cy + s * 0.3f, t, c);
            g.line(cx - s, cy + s * 0.3f, cx - s * 0.4f, cy - s * 0.2f, t, c);
            g.line(cx - s, cy + s * 0.3f, cx - s * 0.4f, cy + s * 0.8f, t, c);
            return true;
        }
        case 0x21AF: {
            float s = std::min(w, h) * 0.38f;
            g.line(cx + s * 0.2f, cy - s, cx - s * 0.4f, cy + s * 0.1f, t, c);
            g.line(cx - s * 0.4f, cy + s * 0.1f, cx + s * 0.4f, cy - s * 0.1f, t, c);
            g.line(cx + s * 0.4f, cy - s * 0.1f, cx - s * 0.2f, cy + s, t, c);
            return true;
        }
        case 0x29C9:
        case 0x2750: {
            float s = std::min(w, h) * 0.24f;
            g.stroke({cx - s * 1.3f, cy - s * 1.3f, s * 1.8f, s * 1.8f}, c, 0.f, t);
            g.stroke({cx - s * 0.5f, cy - s * 0.5f, s * 1.8f, s * 1.8f}, c, 0.f, t);
            return true;
        }
        case 0x21E7:
        case 0x21E5:
        case 0x21E4:
        case 0x2191:
        case 0x2193:
        case 0x2190:
        case 0x2192:
            if (cp >= 0x2190 && cp <= 0x2193) return false;
            {
                float s = std::min(w, h) * 0.34f;
                if (cp == 0x21E7) {
                    g.line(cx, cy - s, cx - s, cy, t, c);
                    g.line(cx, cy - s, cx + s, cy, t, c);
                    g.line(cx, cy - s, cx, cy + s, t, c);
                } else {
                    float d = cp == 0x21E5 ? 1.f : -1.f;
                    g.line(cx - s * d, cy, cx + s * d, cy, t, c);
                    g.line(cx + s * d, cy, cx + s * 0.4f * d, cy - s * 0.5f, t, c);
                    g.line(cx + s * d, cy, cx + s * 0.4f * d, cy + s * 0.5f, t, c);
                    g.line(cx + s * 1.1f * d, cy - s, cx + s * 1.1f * d, cy + s, t, c);
                }
            }
            return true;
        case 0x2195:
        case 0x2194: {
            float s = std::min(w, h) * 0.34f;
            if (cp == 0x2195) {
                g.line(cx, cy - s, cx, cy + s, t, c);
                g.line(cx, cy - s, cx - s * 0.5f, cy - s * 0.4f, t, c);
                g.line(cx, cy - s, cx + s * 0.5f, cy - s * 0.4f, t, c);
                g.line(cx, cy + s, cx - s * 0.5f, cy + s * 0.4f, t, c);
                g.line(cx, cy + s, cx + s * 0.5f, cy + s * 0.4f, t, c);
            } else {
                g.line(cx - s, cy, cx + s, cy, t, c);
                g.line(cx - s, cy, cx - s * 0.4f, cy - s * 0.5f, t, c);
                g.line(cx - s, cy, cx - s * 0.4f, cy + s * 0.5f, t, c);
                g.line(cx + s, cy, cx + s * 0.4f, cy - s * 0.5f, t, c);
                g.line(cx + s, cy, cx + s * 0.4f, cy + s * 0.5f, t, c);
            }
            return true;
        }
        default: break;
    }
    return false;
}

inline uint32_t asciiFallback(uint32_t cp) {
    switch (cp) {
        case 0x2010: case 0x2011: case 0x2012: case 0x2015: case 0x2043: return '-';
        case 0x2044: case 0x2215: return '/';
        case 0x2216: return '\\';
        case 0x2223: case 0x2758: case 0x2759: case 0x275A: return '|';
        case 0x2264: return '<';
        case 0x2265: return '>';
        case 0x2260: return '#';
        case 0x2248: return '~';
        case 0x221E: return '8';
        case 0x2032: return '\'';
        case 0x2033: return '"';
        case 0x00A0: case 0x2002: case 0x2003: case 0x2009: case 0x200A: case 0x202F: case 0x3000: return ' ';
        default: return 0;
    }
}

}
}
