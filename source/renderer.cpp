#include "renderer.hpp"

#include <SDL2/SDL_image.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <type_traits>

namespace vimo {

static constexpr int BG_W = 320;
static constexpr int BG_H = 180;
static constexpr size_t MAX_BOX_CACHE = 96;
static constexpr size_t MAX_TEXT_CACHE = 480;
static constexpr float PI_F = 3.1415926535f;

static inline uint8_t clampU8(float v) {
    if (v <= 0.0f) return 0;
    if (v >= 255.0f) return 255;
    return static_cast<uint8_t>(v + 0.5f);
}

static inline float smoothstep(float e0, float e1, float x) {
    float t = std::clamp((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static inline Color lerpColor(Color a, Color b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return {
        clampU8(a.r + (b.r - a.r) * t),
        clampU8(a.g + (b.g - a.g) * t),
        clampU8(a.b + (b.b - a.b) * t),
        clampU8(a.a + (b.a - a.a) * t),
    };
}

static inline void blendOver(float& dr, float& dg, float& db, Color src, float alphaMul = 1.0f) {
    float a = (src.a / 255.0f) * alphaMul;
    dr = dr * (1.0f - a) + src.r * a;
    dg = dg * (1.0f - a) + src.g * a;
    db = db * (1.0f - a) + src.b * a;
}

static inline uint32_t packColor(Color c) {
    return (uint32_t(c.r) << 24) | (uint32_t(c.g) << 16) | (uint32_t(c.b) << 8) | uint32_t(c.a);
}

static inline uint64_t hashMix(uint64_t h, uint64_t v) {
    h ^= v + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
    return h;
}

static float sdRoundedBox(float px, float py, float bx, float by, float r) {
    float qx = std::fabs(px) - bx + r;
    float qy = std::fabs(py) - by + r;
    float ox = std::max(qx, 0.0f);
    float oy = std::max(qy, 0.0f);
    return std::sqrt(ox * ox + oy * oy) + std::min(std::max(qx, qy), 0.0f) - r;
}

static float sdCircle(float px, float py, float cx, float cy, float r) {
    float dx = px - cx;
    float dy = py - cy;
    return std::sqrt(dx * dx + dy * dy) - r;
}

static float sdSegment(float px, float py, float ax, float ay, float bx, float by, float r) {
    float pax = px - ax, pay = py - ay;
    float bax = bx - ax, bay = by - ay;
    float denom = bax * bax + bay * bay;
    float h = (denom > 1e-6f) ? std::clamp((pax * bax + pay * bay) / denom, 0.0f, 1.0f) : 0.0f;
    float dx = pax - bax * h;
    float dy = pay - bay * h;
    return std::sqrt(dx * dx + dy * dy) - r;
}

static void boxBlurPass(const std::vector<uint8_t>& src, std::vector<uint8_t>& tmp,
                        std::vector<uint8_t>& dst, int w, int h, int radius) {
    const float inv = 1.0f / static_cast<float>(radius * 2 + 1);
    // Horizontal
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            float sr = 0, sg = 0, sb = 0;
            for (int k = -radius; k <= radius; ++k) {
                int sx = std::clamp(x + k, 0, w - 1);
                size_t idx = static_cast<size_t>((y * w + sx) * 4);
                sr += src[idx + 0];
                sg += src[idx + 1];
                sb += src[idx + 2];
            }
            size_t di = static_cast<size_t>((y * w + x) * 4);
            tmp[di + 0] = clampU8(sr * inv);
            tmp[di + 1] = clampU8(sg * inv);
            tmp[di + 2] = clampU8(sb * inv);
            tmp[di + 3] = 255;
        }
    }
    // Vertical
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            float sr = 0, sg = 0, sb = 0;
            for (int k = -radius; k <= radius; ++k) {
                int sy = std::clamp(y + k, 0, h - 1);
                size_t idx = static_cast<size_t>((sy * w + x) * 4);
                sr += tmp[idx + 0];
                sg += tmp[idx + 1];
                sb += tmp[idx + 2];
            }
            size_t di = static_cast<size_t>((y * w + x) * 4);
            dst[di + 0] = clampU8(sr * inv);
            dst[di + 1] = clampU8(sg * inv);
            dst[di + 2] = clampU8(sb * inv);
            dst[di + 3] = 255;
        }
    }
}

bool AeroRenderer::init() {
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return false;
    }

    int imgFlags = IMG_INIT_PNG | IMG_INIT_JPG | IMG_INIT_WEBP;
    IMG_Init(imgFlags);

    window_ = SDL_CreateWindow(APP_NAME,
                               SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                               LOGICAL_W, LOGICAL_H,
                               SDL_WINDOW_SHOWN);
    if (!window_) {
        std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        return false;
    }

    renderer_ = SDL_CreateRenderer(window_, -1,
                                   SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer_) {
        renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!renderer_) return false;

    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
    SDL_RenderSetLogicalSize(renderer_, LOGICAL_W, LOGICAL_H);

    activePalette_ = makeAeroPalette(themeId_, accentColor_);
    fonts_.init();
    initBubbles();
    buildBubbleTexture();
    buildStarTextures();
    rebuildWallpaper();
    return true;
}

void AeroRenderer::shutdown() {
    clearCaches();
    if (bgTex_) SDL_DestroyTexture(bgTex_);
    if (bgBlurTex_) SDL_DestroyTexture(bgBlurTex_);
    if (bubbleTex_) SDL_DestroyTexture(bubbleTex_);
    if (starFilledTex_) SDL_DestroyTexture(starFilledTex_);
    if (starEmptyTex_) SDL_DestroyTexture(starEmptyTex_);
    for (auto& itex : iconCache_) {
        if (itex) {
            SDL_DestroyTexture(itex);
            itex = nullptr;
        }
    }
    bgTex_ = bgBlurTex_ = bubbleTex_ = starFilledTex_ = starEmptyTex_ = nullptr;

    fonts_.shutdown();
    if (renderer_) SDL_DestroyRenderer(renderer_);
    if (window_) SDL_DestroyWindow(window_);
    renderer_ = nullptr;
    window_ = nullptr;

    IMG_Quit();
    SDL_Quit();
}

void AeroRenderer::clearCaches() {
    for (auto& kv : boxCache_) {
        if (kv.second.tex) SDL_DestroyTexture(kv.second.tex);
    }
    boxCache_.clear();
    for (auto& kv : textCache_) {
        if (kv.second.tex) SDL_DestroyTexture(kv.second.tex);
    }
    textCache_.clear();
}

void AeroRenderer::setTheme(AeroThemeId theme) {
    if (theme == themeId_) return;
    themeId_ = theme;
    activePalette_ = makeAeroPalette(themeId_, accentColor_);
    rebuildWallpaper();
}

void AeroRenderer::setAccentColor(AccentColor accent) {
    if (accent == accentColor_) return;
    accentColor_ = accent;
    activePalette_ = makeAeroPalette(themeId_, accentColor_);
    if (themeSupportsAccent(themeId_)) {
        rebuildWallpaper();
    }
}

void AeroRenderer::setBackgroundStyle(BackgroundStyle style) {
    if (style == bgStyle_) return;
    bgStyle_ = style;
    rebuildWallpaper();
}

void AeroRenderer::reloadWallpaper() {
    rebuildWallpaper();
}

void AeroRenderer::initBubbles() {
    bubbles_.clear();
    uint32_t seed = 0xA370BEEFu;
    auto randF = [&]() -> float {
        seed = seed * 1664525u + 1013904223u;
        return static_cast<float>((seed >> 8) & 0xFFFF) / 65535.0f;
    };
    for (int i = 0; i < 18; ++i) {
        Bubble b;
        b.x = randF() * LOGICAL_W;
        b.y = randF() * LOGICAL_H;
        b.radius = 16.0f + randF() * 58.0f;
        b.speedY = 8.0f + randF() * 18.0f;
        b.phase = randF() * PI_F * 2.0f;
        b.drift = 10.0f + randF() * 24.0f;
        b.alpha = 0.22f + randF() * 0.34f;
        bubbles_.push_back(b);
    }
}

void AeroRenderer::buildBubbleTexture() {
    const int S = 128;
    std::vector<uint8_t> px(S * S * 4, 0);
    for (int y = 0; y < S; ++y) {
        float ny = (y + 0.5f) / S * 2.0f - 1.0f;
        for (int x = 0; x < S; ++x) {
            float nx = (x + 0.5f) / S * 2.0f - 1.0f;
            float r = std::sqrt(nx * nx + ny * ny);
            if (r > 1.0f) continue;

            float edgeAA = smoothstep(1.0f, 0.94f, r);
            // Soft translucent interior + bright iridescent glass rim
            float rim = std::pow(r, 3.2f) * 0.72f;
            float body = 0.08f * (1.0f - r * r);
            // Crisp upper-left glossy specular arc
            float hx = (nx + 0.38f) * 1.45f;
            float hy = (ny + 0.42f) * 1.85f;
            float spec1 = std::exp(-(hx * hx + hy * hy) * 5.2f) * 0.92f;
            float hx2 = (nx + 0.54f) * 2.6f;
            float hy2 = (ny + 0.20f) * 2.6f;
            float spec2 = std::exp(-(hx2 * hx2 + hy2 * hy2) * 8.0f) * 0.45f;
            // Lower-right soft bounce glow
            float bx = (nx - 0.42f) * 1.2f;
            float by = (ny - 0.45f) * 1.2f;
            float bounce = std::exp(-(bx * bx + by * by) * 3.8f) * 0.38f;

            float alpha = std::clamp((body + rim + spec1 + spec2 + bounce) * edgeAA, 0.0f, 1.0f);
            // Subtle iridescent tint shift on rim
            float cr = 225.0f + 30.0f * (spec1 + bounce * 0.6f);
            float cg = 248.0f + 7.0f * spec1;
            float cb = 255.0f;

            size_t i = static_cast<size_t>((y * S + x) * 4);
            px[i + 0] = clampU8(cr);
            px[i + 1] = clampU8(cg);
            px[i + 2] = clampU8(cb);
            px[i + 3] = clampU8(alpha * 255.0f);
        }
    }
    bubbleTex_ = createTextureFromRGBA(px.data(), S, S);
}

static SDL_Texture* makeStarTex(AeroRenderer& self, bool filled) {
    const int S = 48;
    std::vector<uint8_t> px(S * S * 4, 0);
    for (int y = 0; y < S; ++y) {
        float py = (y + 0.5f - S * 0.5f) / (S * 0.44f);
        for (int x = 0; x < S; ++x) {
            float pxv = (x + 0.5f - S * 0.5f) / (S * 0.44f);
            float ang = std::atan2(py, pxv) + PI_F * 0.5f;
            float rad = std::sqrt(pxv * pxv + py * py);
            float sector = PI_F * 2.0f / 5.0f;
            float a = std::fmod(ang + PI_F * 2.0f, sector) - sector * 0.5f;
            float rOuter = 1.0f;
            float rInner = 0.44f;
            float t = std::fabs(a) / (sector * 0.5f);
            float bound = rOuter * (1.0f - t) + rInner * t;
            float d = rad - bound;

            float alpha = 0.0f;
            if (filled) {
                alpha = smoothstep(0.08f, -0.05f, d);
            } else {
                alpha = smoothstep(0.14f, 0.04f, std::fabs(d + 0.04f));
            }
            if (alpha <= 0.001f) continue;

            float gloss = (filled && py < 0.05f) ? 0.35f : 0.0f;
            Color c = filled ? Color{255, clampU8(192 + gloss * 120), clampU8(28 + gloss * 160), 255}
                             : Color{255, 255, 255, 220};
            size_t i = static_cast<size_t>((y * S + x) * 4);
            px[i + 0] = c.r;
            px[i + 1] = c.g;
            px[i + 2] = c.b;
            px[i + 3] = clampU8(alpha * c.a);
        }
    }
    return self.createTextureFromRGBA(px.data(), S, S);
}

void AeroRenderer::buildStarTextures() {
    starFilledTex_ = makeStarTex(*this, true);
    starEmptyTex_  = makeStarTex(*this, false);
}

void AeroRenderer::rebuildWallpaper() {
    const AeroPalette& p = palette();
    std::vector<uint8_t> px(BG_W * BG_H * 4, 255);
    hasCustomBg_ = false;

    if (bgStyle_ == BackgroundStyle::Custom) {
        static const char* kCandidates[] = {
            "sdmc:/switch/VimosReader/wallpaper.jpg",
            "sdmc:/switch/VimosReader/wallpaper.jpeg",
            "sdmc:/switch/VimosReader/wallpaper.png",
            "sdmc:/switch/VimosReader/wallpaper.webp",
        };
        SDL_Surface* loaded = nullptr;
        for (const char* path : kCandidates) {
            loaded = IMG_Load(path);
            if (loaded) break;
        }
        if (loaded) {
            SDL_Surface* rgba = SDL_ConvertSurfaceFormat(loaded, SDL_PIXELFORMAT_RGBA32, 0);
            SDL_FreeSurface(loaded);
            if (rgba) {
                if (bgTex_) SDL_DestroyTexture(bgTex_);
                bgTex_ = SDL_CreateTextureFromSurface(renderer_, rgba);
                if (bgTex_) {
                    SDL_SetTextureBlendMode(bgTex_, SDL_BLENDMODE_NONE);
#if SDL_VERSION_ATLEAST(2, 0, 12)
                    SDL_SetTextureScaleMode(bgTex_, SDL_ScaleModeLinear);
#endif
                    bgTexW_ = rgba->w;
                    bgTexH_ = rgba->h;
                    hasCustomBg_ = true;

                    // Center-crop sample into BG_W x BG_H for frosted glass blur
                    float targetAspect = static_cast<float>(LOGICAL_W) / static_cast<float>(LOGICAL_H);
                    float srcAspect = static_cast<float>(rgba->w) / std::max(1.0f, static_cast<float>(rgba->h));
                    int sx0 = 0, sy0 = 0, sw = rgba->w, sh = rgba->h;
                    if (srcAspect > targetAspect) {
                        sw = static_cast<int>(rgba->h * targetAspect);
                        sx0 = (rgba->w - sw) / 2;
                    } else {
                        sh = static_cast<int>(rgba->w / targetAspect);
                        sy0 = (rgba->h - sh) / 2;
                    }
                    const uint8_t* sp = static_cast<const uint8_t*>(rgba->pixels);
                    for (int y = 0; y < BG_H; ++y) {
                        int sy = sy0 + (y * sh) / BG_H;
                        const uint8_t* row = sp + static_cast<size_t>(sy) * rgba->pitch;
                        for (int x = 0; x < BG_W; ++x) {
                            int sx = sx0 + (x * sw) / BG_W;
                            size_t di = static_cast<size_t>((y * BG_W + x) * 4);
                            px[di + 0] = row[sx * 4 + 0];
                            px[di + 1] = row[sx * 4 + 1];
                            px[di + 2] = row[sx * 4 + 2];
                            px[di + 3] = 255;
                        }
                    }
                }
                SDL_FreeSurface(rgba);
            }
        }
    }

    if (!hasCustomBg_) {
    for (int y = 0; y < BG_H; ++y) {
        float ny = static_cast<float>(y) / (BG_H - 1);
        for (int x = 0; x < BG_W; ++x) {
            float nx = static_cast<float>(x) / (BG_W - 1);

            float r = 0.0f, g = 0.0f, b = 0.0f;

            if (bgStyle_ == BackgroundStyle::Minimal) {
                Color top = lerpColor(p.bgTop, p.bgMid, 0.45f);
                Color bot = lerpColor(p.bgHorizon, p.bgMid, 0.35f);
                Color base = lerpColor(top, bot, ny);
                r = base.r; g = base.g; b = base.b;
                float gx = (nx - 0.50f) * 1.2f;
                float gy = (ny - 0.25f) * 1.5f;
                float glow = std::exp(-(gx * gx + gy * gy) * 2.2f) * 0.32f;
                blendOver(r, g, b, p.sunGlow, glow);
            } else if (bgStyle_ == BackgroundStyle::DarkGlass) {
                Color dTop = lerpColor(p.darkPanelTop, {4, 12, 24, 255}, 0.55f);
                Color dMid = lerpColor(p.bgTop, {6, 18, 34, 255}, 0.68f);
                Color dBot = lerpColor(p.darkPanelBottom, {2, 8, 16, 255}, 0.60f);
                Color base = (ny < 0.55f) ? lerpColor(dTop, dMid, ny / 0.55f)
                                          : lerpColor(dMid, dBot, (ny - 0.55f) / 0.45f);
                r = base.r; g = base.g; b = base.b;
                float sx = (nx - 0.25f) * 1.3f;
                float sy = (ny - 0.20f) * 1.5f;
                blendOver(r, g, b, p.accentTop, std::exp(-(sx * sx + sy * sy) * 3.0f) * 0.22f);
                float rx = (nx - 0.80f) * 1.2f;
                float ry = (ny - 0.78f) * 1.4f;
                blendOver(r, g, b, p.ribbonA, std::exp(-(rx * rx + ry * ry) * 2.8f) * 0.18f);
            } else if (bgStyle_ == BackgroundStyle::Aurora) {
                Color aTop = lerpColor(p.bgTop, {4, 18, 48, 255}, 0.45f);
                Color aMid = lerpColor(p.bgMid, p.bgTop, 0.35f);
                Color aBot = lerpColor(p.bgBottom, {6, 28, 52, 255}, 0.55f);
                Color base = (ny < 0.5f) ? lerpColor(aTop, aMid, ny * 2.0f)
                                         : lerpColor(aMid, aBot, (ny - 0.5f) * 2.0f);
                r = base.r; g = base.g; b = base.b;
                for (int k = 0; k < 3; ++k) {
                    float kf = static_cast<float>(k);
                    float wave = 0.28f + kf * 0.18f + 0.14f * std::sin(nx * (3.2f + kf * 1.1f) + kf * 1.4f);
                    float dist = std::fabs(ny - wave);
                    float curtain = std::exp(-std::pow(dist / (0.14f + kf * 0.03f), 2.0f));
                    float ripple = 0.65f + 0.35f * std::sin(nx * 18.0f + ny * 6.0f + kf * 2.0f);
                    Color col = (k == 0) ? p.ribbonA : (k == 1 ? p.ribbonB : p.ribbonC);
                    blendOver(r, g, b, col, curtain * ripple * 0.75f);
                }
            } else if (bgStyle_ == BackgroundStyle::Waves) {
                Color base = lerpColor(p.bgTop, p.bgHorizon, ny);
                r = base.r; g = base.g; b = base.b;
                for (int k = 0; k < 4; ++k) {
                    float kf = static_cast<float>(k);
                    float line = 0.38f + kf * 0.16f + 0.06f * std::sin(nx * PI_F * (1.8f + kf * 0.45f) + kf * 1.1f);
                    float fill = smoothstep(line - 0.02f, line + 0.10f, ny);
                    float rim = std::exp(-std::pow((ny - line) / 0.012f, 2.0f)) * 0.45f;
                    Color wc = lerpColor(p.bgMid, p.bgBottom, kf / 3.0f);
                    wc.a = 155;
                    blendOver(r, g, b, wc, fill);
                    blendOver(r, g, b, {255, 255, 255, 255}, rim);
                }
            } else if (p.isFlat) {
                r = p.bgTop.r; g = p.bgTop.g; b = p.bgTop.b;
            } else if (p.isLiquidGlass) {
                // Soft iridescent Apple Liquid Glass ambient mesh
                Color base = lerpColor(p.bgTop, p.bgBottom, ny);
                r = base.r; g = base.g; b = base.b;
                auto orb = [&](float ox, float oy, float rx, float ry, Color col, float str) {
                    float dx = (nx - ox) * rx;
                    float dy = (ny - oy) * ry;
                    blendOver(r, g, b, col, std::exp(-(dx * dx + dy * dy)) * str);
                };
                orb(0.18f, 0.22f, 2.0f, 2.4f, p.ribbonB, 0.85f);
                orb(0.82f, 0.26f, 2.1f, 2.4f, p.ribbonA, 0.82f);
                orb(0.52f, 0.56f, 1.9f, 2.2f, p.bgHorizon, 0.65f);
                orb(0.24f, 0.82f, 2.2f, 2.4f, p.horizonGlow, 0.78f);
                orb(0.76f, 0.80f, 2.2f, 2.5f, p.sunGlow, 0.65f);
            } else {
                // Classic Frutiger Aero: multi-stop vertical gradient + ribbons + hill
                Color base;
                if (ny < 0.42f) {
                    base = lerpColor(p.bgTop, p.bgMid, ny / 0.42f);
                } else if (ny < 0.72f) {
                    base = lerpColor(p.bgMid, p.bgHorizon, (ny - 0.42f) / 0.30f);
                } else {
                    base = lerpColor(p.bgHorizon, p.bgBottom, (ny - 0.72f) / 0.28f);
                }
                r = base.r; g = base.g; b = base.b;

                float sx = (nx - 0.72f) * 1.35f;
                float sy = (ny - 0.22f) * 1.85f;
                blendOver(r, g, b, p.sunGlow, std::exp(-(sx * sx + sy * sy) * 3.2f));

                float lx = (nx - 0.16f) * 1.25f;
                float ly = (ny - 0.34f) * 1.45f;
                blendOver(r, g, b, p.ribbonA, std::exp(-(lx * lx + ly * ly) * 2.8f) * 0.48f);

                float w1 = 0.36f + 0.14f * std::sin(nx * 4.2f + 0.4f) - 0.08f * nx;
                blendOver(r, g, b, p.ribbonA, std::exp(-std::pow((ny - w1) / 0.11f, 2.0f)));
                blendOver(r, g, b, p.ribbonC, std::exp(-std::pow((ny - w1) / 0.022f, 2.0f)) * 0.55f);

                float w2 = 0.56f + 0.12f * std::cos(nx * 3.6f - 0.8f) + 0.05f * std::sin(nx * 6.5f);
                blendOver(r, g, b, p.ribbonB, std::exp(-std::pow((ny - w2) / 0.12f, 2.0f)));
                blendOver(r, g, b, p.ribbonC, std::exp(-std::pow((ny - w2) / 0.018f, 2.0f)) * 0.50f);

                float hill = 0.78f - 0.10f * std::sin(nx * PI_F * 1.05f - 0.15f);
                blendOver(r, g, b, p.horizonGlow, smoothstep(hill - 0.04f, hill + 0.18f, ny) * 0.88f);
                blendOver(r, g, b, {255, 255, 255, 255}, std::exp(-std::pow((ny - hill) / 0.018f, 2.0f)) * 0.42f);

                float arcY = 0.18f + 0.24f * (nx - 0.35f) * (nx - 0.35f);
                if (ny < arcY) {
                    blendOver(r, g, b, {255, 255, 255, 255}, smoothstep(arcY, arcY - 0.25f, ny) * 0.12f);
                }
            }

            size_t idx = static_cast<size_t>((y * BG_W + x) * 4);
            px[idx + 0] = clampU8(r);
            px[idx + 1] = clampU8(g);
            px[idx + 2] = clampU8(b);
            px[idx + 3] = 255;
        }
    }

    if (bgTex_) SDL_DestroyTexture(bgTex_);
    bgTex_ = createTextureFromRGBA(px.data(), BG_W, BG_H);
    if (bgTex_) SDL_SetTextureBlendMode(bgTex_, SDL_BLENDMODE_NONE);
    bgTexW_ = BG_W;
    bgTexH_ = BG_H;
    }

    // 3-pass separable blur for crisp frosted glass panels
    std::vector<uint8_t> tmp(px.size());
    std::vector<uint8_t> blurA = px;
    std::vector<uint8_t> blurB(px.size());
    boxBlurPass(blurA, tmp, blurB, BG_W, BG_H, 5);
    boxBlurPass(blurB, tmp, blurA, BG_W, BG_H, 5);
    boxBlurPass(blurA, tmp, blurB, BG_W, BG_H, 4);

    if (bgBlurTex_) SDL_DestroyTexture(bgBlurTex_);
    bgBlurTex_ = createTextureFromRGBA(blurB.data(), BG_W, BG_H);
    if (bgBlurTex_) SDL_SetTextureBlendMode(bgBlurTex_, SDL_BLENDMODE_NONE);
}

void AeroRenderer::update(float dt, bool animateBubbles) {
    time_ += dt;
    if (!animateBubbles) return;
    for (auto& b : bubbles_) {
        b.y -= b.speedY * dt;
        if (b.y + b.radius < -20.0f) {
            b.y = LOGICAL_H + b.radius + 20.0f;
        }
    }
}

void AeroRenderer::beginFrame(Color clearColor) {
    ++frameCounter_;
    SDL_SetRenderDrawColor(renderer_, clearColor.r, clearColor.g, clearColor.b, clearColor.a);
    SDL_RenderClear(renderer_);
}

void AeroRenderer::endFrame() {
    SDL_RenderPresent(renderer_);
    if ((frameCounter_ & 127u) == 0) {
        pruneCaches();
    }
}

void AeroRenderer::pruneCaches() {
    auto prune = [&](auto& map, size_t maxSize) {
        if (map.size() <= maxSize) return;
        std::vector<std::pair<uint64_t, typename std::decay_t<decltype(map)>::key_type>> items;
        items.reserve(map.size());
        for (const auto& kv : map) {
            items.emplace_back(kv.second.lastUsed, kv.first);
        }
        std::sort(items.begin(), items.end(), [](const auto& a, const auto& b) {
            return a.first < b.first;
        });
        size_t toRemove = map.size() - (maxSize * 3 / 4);
        for (size_t i = 0; i < toRemove; ++i) {
            auto it = map.find(items[i].second);
            if (it != map.end()) {
                if (it->second.tex) SDL_DestroyTexture(it->second.tex);
                map.erase(it);
            }
        }
    };
    prune(boxCache_, MAX_BOX_CACHE);
    prune(textCache_, MAX_TEXT_CACHE);
}

SDL_Texture* AeroRenderer::createTextureFromRGBA(const uint8_t* rgba, int w, int h) {
    if (!rgba || w <= 0 || h <= 0) return nullptr;
    SDL_Surface* surf = SDL_CreateRGBSurfaceWithFormatFrom(
        const_cast<uint8_t*>(rgba), w, h, 32, w * 4, SDL_PIXELFORMAT_RGBA32);
    if (!surf) return nullptr;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer_, surf);
    SDL_FreeSurface(surf);
    if (tex) {
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
#if SDL_VERSION_ATLEAST(2, 0, 12)
        SDL_SetTextureScaleMode(tex, SDL_ScaleModeLinear);
#endif
    }
    return tex;
}

SDL_Texture* AeroRenderer::loadTextureFromFile(const std::string& path) {
    SDL_Surface* surf = IMG_Load(path.c_str());
    if (!surf) return nullptr;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer_, surf);
    SDL_FreeSurface(surf);
    if (tex) {
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
#if SDL_VERSION_ATLEAST(2, 0, 12)
        SDL_SetTextureScaleMode(tex, SDL_ScaleModeLinear);
#endif
    }
    return tex;
}

void AeroRenderer::drawAeroBackground(bool withBubbles) {
    if (bgTex_) {
        if (hasCustomBg_ && bgTexW_ > 0 && bgTexH_ > 0) {
            float targetAspect = static_cast<float>(LOGICAL_W) / static_cast<float>(LOGICAL_H);
            float srcAspect = static_cast<float>(bgTexW_) / static_cast<float>(bgTexH_);
            SDL_Rect src{ 0, 0, bgTexW_, bgTexH_ };
            if (srcAspect > targetAspect) {
                src.w = static_cast<int>(bgTexH_ * targetAspect);
                src.x = (bgTexW_ - src.w) / 2;
            } else {
                src.h = static_cast<int>(bgTexW_ / targetAspect);
                src.y = (bgTexH_ - src.h) / 2;
            }
            SDL_RenderCopy(renderer_, bgTex_, &src, nullptr);
        } else {
            SDL_RenderCopy(renderer_, bgTex_, nullptr, nullptr);
        }
    }
    if (withBubbles && bubbleTex_) {
        const Color tint = palette().bubbleTint;
        SDL_SetTextureColorMod(bubbleTex_, tint.r, tint.g, tint.b);
        for (const auto& b : bubbles_) {
            float bx = b.x + std::sin(time_ * 0.65f + b.phase) * b.drift;
            int d = static_cast<int>(b.radius * 2.0f);
            SDL_Rect dst{
                static_cast<int>(bx - b.radius),
                static_cast<int>(b.y - b.radius),
                d, d
            };
            SDL_SetTextureAlphaMod(bubbleTex_, clampU8(b.alpha * 255.0f));
            SDL_RenderCopy(renderer_, bubbleTex_, nullptr, &dst);
        }
        SDL_SetTextureAlphaMod(bubbleTex_, 255);
        SDL_SetTextureColorMod(bubbleTex_, 255, 255, 255);
    }
}

SDL_Texture* AeroRenderer::getGlossyBoxTex(int w, int h, int radius, Color top, Color bottom,
                                           Color border, uint8_t glossByte) {
    if (w <= 2 || h <= 2) return nullptr;
    radius = std::clamp(radius, 0, std::min(w, h) / 2);

    uint64_t key = 1469598103934665603ULL;
    key = hashMix(key, static_cast<uint64_t>(w));
    key = hashMix(key, static_cast<uint64_t>(h));
    key = hashMix(key, static_cast<uint64_t>(radius));
    key = hashMix(key, packColor(top));
    key = hashMix(key, packColor(bottom));
    key = hashMix(key, packColor(border));
    key = hashMix(key, glossByte);

    auto it = boxCache_.find(key);
    if (it != boxCache_.end()) {
        it->second.lastUsed = frameCounter_;
        return it->second.tex;
    }

    // Generate at half-res for very large panels to stay super fast and light on RAM
    int scale = (w > 420 || h > 420) ? 2 : 1;
    int tw = std::max(4, w / scale);
    int th = std::max(4, h / scale);
    float tr = static_cast<float>(radius) / scale;
    float bx = tw * 0.5f;
    float by = th * 0.5f;
    float gloss = glossByte / 255.0f;

    std::vector<uint8_t> px(static_cast<size_t>(tw) * th * 4, 0);
    for (int y = 0; y < th; ++y) {
        float ny = (y + 0.5f) / th;
        Color grad = lerpColor(top, bottom, ny);
        for (int x = 0; x < tw; ++x) {
            float nx = (x + 0.5f) / tw;
            float dist = sdRoundedBox(x + 0.5f - bx, y + 0.5f - by, bx - 0.5f, by - 0.5f, tr);
            float aa = smoothstep(0.9f, -0.6f, dist);
            if (aa <= 0.001f) continue;

            float cr = grad.r;
            float cg = grad.g;
            float cb = grad.b;
            float ca = grad.a / 255.0f;

            // Signature Frutiger Aero curved glossy upper-half reflection
            if (gloss > 0.01f) {
                float curve = 0.48f - 0.08f * std::sin(nx * PI_F);
                if (ny < curve) {
                    float t = 1.0f - (ny / curve);
                    float gAmt = (0.14f + 0.42f * t * t) * gloss;
                    float edge = smoothstep(curve, curve - 0.035f, ny);
                    float s = gAmt * edge;
                    cr = cr * (1.0f - s) + 255.0f * s;
                    cg = cg * (1.0f - s) + 255.0f * s;
                    cb = cb * (1.0f - s) + 255.0f * s;
                    ca = std::min(1.0f, ca + s * 0.30f);
                }
                // Subtle bottom bounce light
                if (ny > 0.80f) {
                    float bt = (ny - 0.80f) / 0.20f;
                    float s = bt * bt * 0.14f * gloss;
                    cr = cr * (1.0f - s) + 255.0f * s;
                    cg = cg * (1.0f - s) + 255.0f * s;
                    cb = cb * (1.0f - s) + 255.0f * s;
                }
                // Crisp bright inner rim highlight (only for glossy Aero/Liquid Glass styles)
                float innerRim = smoothstep(-2.4f, -1.2f, dist) * smoothstep(-0.3f, -1.1f, dist);
                if (innerRim > 0.01f) {
                    float rimA = innerRim * (ny < 0.5f ? 0.55f : 0.22f) * std::min(1.0f, gloss);
                    cr = cr * (1.0f - rimA) + 255.0f * rimA;
                    cg = cg * (1.0f - rimA) + 255.0f * rimA;
                    cb = cb * (1.0f - rimA) + 255.0f * rimA;
                    ca = std::min(1.0f, ca + rimA * 0.25f);
                }
            }

            // Outer border
            float borderMask = smoothstep(-1.6f, -0.5f, dist);
            if (borderMask > 0.01f && border.a > 0) {
                float ba = borderMask * (border.a / 255.0f);
                cr = cr * (1.0f - ba) + border.r * ba;
                cg = cg * (1.0f - ba) + border.g * ba;
                cb = cb * (1.0f - ba) + border.b * ba;
                ca = std::max(ca, ba);
            }

            size_t idx = static_cast<size_t>((y * tw + x) * 4);
            px[idx + 0] = clampU8(cr);
            px[idx + 1] = clampU8(cg);
            px[idx + 2] = clampU8(cb);
            px[idx + 3] = clampU8(ca * aa * 255.0f);
        }
    }

    SDL_Texture* tex = createTextureFromRGBA(px.data(), tw, th);
    boxCache_[key] = { tex, tw, th, frameCounter_ };
    return tex;
}

void AeroRenderer::drawGlossyBox(Rect r, int radius, Color top, Color bottom, Color border,
                                 float gloss, bool withShadow, int shadowOffset) {
    if (r.w <= 2 || r.h <= 2) return;
    if (withShadow) {
        Color sh = palette().shadow;
        SDL_Texture* shTex = getGlossyBoxTex(r.w + 8, r.h + 8, radius + 3, sh, sh, {0,0,0,0}, 0);
        if (shTex) {
            SDL_Rect sd{ r.x - 4, r.y + shadowOffset - 2, r.w + 8, r.h + 8 };
            SDL_RenderCopy(renderer_, shTex, nullptr, &sd);
        }
    }
    float scaledGloss = gloss * palette().glossScale;
    uint8_t gb = clampU8(std::clamp(scaledGloss, 0.0f, 1.0f) * 255.0f);
    SDL_Texture* tex = getGlossyBoxTex(r.w, r.h, radius, top, bottom, border, gb);
    if (tex) {
        SDL_Rect dst{ r.x, r.y, r.w, r.h };
        SDL_RenderCopy(renderer_, tex, nullptr, &dst);
    }
}

void AeroRenderer::drawGlassPanel(Rect r, int radius, bool dark, bool frosted, float gloss) {
    if (r.w <= 2 || r.h <= 2) return;
    const AeroPalette& p = palette();

    // Soft drop shadow
    Color sh = p.shadow;
    SDL_Texture* shTex = getGlossyBoxTex(r.w + 12, r.h + 12, radius + 4, sh, sh, {0,0,0,0}, 0);
    if (shTex) {
        SDL_Rect sd{ r.x - 6, r.y + 4, r.w + 12, r.h + 12 };
        SDL_RenderCopy(renderer_, shTex, nullptr, &sd);
    }

    // Subtle frosted blur backing inside inner rect (skip on solid flat themes)
    if (frosted && !p.isFlat && bgBlurTex_ && r.w > radius * 2 + 4 && r.h > radius * 2 + 4) {
        int inset = std::max(3, radius / 3);
        int fx = std::clamp(r.x + inset, 0, LOGICAL_W - 1);
        int fy = std::clamp(r.y + inset, 0, LOGICAL_H - 1);
        int fw = std::clamp(r.w - inset * 2, 1, LOGICAL_W - fx);
        int fh = std::clamp(r.h - inset * 2, 1, LOGICAL_H - fy);
        SDL_Rect src{
            fx * BG_W / LOGICAL_W,
            fy * BG_H / LOGICAL_H,
            std::max(1, fw * BG_W / LOGICAL_W),
            std::max(1, fh * BG_H / LOGICAL_H)
        };
        SDL_Rect dst{ fx, fy, fw, fh };
        SDL_SetTextureBlendMode(bgBlurTex_, SDL_BLENDMODE_BLEND);
        SDL_SetTextureAlphaMod(bgBlurTex_, (p.isLiquidGlass && !dark) ? 195 : 145);
        SDL_RenderCopy(renderer_, bgBlurTex_, &src, &dst);
        SDL_SetTextureAlphaMod(bgBlurTex_, 255);
    }

    drawGlossyBox(r, radius,
                  dark ? p.darkPanelTop : p.panelTop,
                  dark ? p.darkPanelBottom : p.panelBottom,
                  dark ? p.darkPanelBorder : p.panelBorder,
                  gloss, false);
}

void AeroRenderer::drawFocusGlow(Rect r, int radius, float intensity) {
    const AeroPalette& p = palette();
    float pulse = 0.78f + 0.22f * std::sin(time_ * 4.5f);
    Color g = p.accentGlow;
    g.a = clampU8(g.a * pulse * intensity);

    SDL_Texture* outer = getGlossyBoxTex(r.w + 18, r.h + 18, radius + 7, g, g, p.accentBorder, 0);
    if (outer) {
        SDL_Rect od{ r.x - 9, r.y - 9, r.w + 18, r.h + 18 };
        SDL_RenderCopy(renderer_, outer, nullptr, &od);
    }
    Color g2 = p.accentBorder;
    g2.a = clampU8(230.0f * intensity);
    SDL_Texture* ring = getGlossyBoxTex(r.w + 6, r.h + 6, radius + 2,
                                        {g.r, g.g, g.b, 40}, {g.r, g.g, g.b, 40}, g2, 0);
    if (ring) {
        SDL_Rect rd{ r.x - 3, r.y - 3, r.w + 6, r.h + 6 };
        SDL_RenderCopy(renderer_, ring, nullptr, &rd);
    }
}

void AeroRenderer::drawPillButton(Rect r, const std::string& label, bool focused, bool active,
                                  int fontSize, bool dark) {
    const AeroPalette& p = palette();
    int rad = r.h / 2;
    int cy = r.y + r.h / 2;
    if (focused) {
        drawFocusGlow(r, rad, 0.92f);
        drawGlossyBox(r, rad, p.accentTop, p.accentBottom, p.accentBorder, 1.0f, true, 3);
        drawTextCenteredY(label, r.x + r.w / 2, cy, fontSize,
                          p.textOnAccent, true, TextAlign::Center, true, {0, 42, 84, 180});
    } else if (active) {
        Color at = p.isFlat ? p.accentTop : lerpColor(p.accentTop, p.pillTop, 0.18f);
        Color ab = p.isFlat ? p.accentBottom : lerpColor(p.accentBottom, p.pillBottom, 0.18f);
        drawGlossyBox(r, rad, at, ab, p.accentBorder, 0.95f, true, 2);
        drawTextCenteredY(label, r.x + r.w / 2, cy, fontSize,
                          p.textOnAccent, true, TextAlign::Center, true, {0, 42, 84, 160});
    } else if (dark) {
        drawGlossyBox(r, rad, {30, 88, 138, 210}, {14, 52, 92, 220}, p.darkPanelBorder, 0.85f, false);
        drawTextCenteredY(label, r.x + r.w / 2, cy, fontSize,
                          p.textOnDark, false, TextAlign::Center, true, {0, 14, 30, 150});
    } else {
        drawGlossyBox(r, rad, p.pillTop, p.pillBottom, p.pillBorder, 0.90f, true, 2);
        drawTextCenteredY(label, r.x + r.w / 2, cy, fontSize,
                          p.textPrimary, false, TextAlign::Center, true, p.textShadowLight);
    }
}

void AeroRenderer::drawProgressBar(Rect r, float fraction) {
    const AeroPalette& p = palette();
    fraction = std::clamp(fraction, 0.0f, 1.0f);
    int rad = std::max(2, r.h / 2);
    drawGlossyBox(r, rad, p.progressTrack, p.progressTrack, {255, 255, 255, 160}, 0.25f, false);
    int fw = static_cast<int>(r.w * fraction);
    if (fw >= 4) {
        drawGlossyBox({r.x, r.y, fw, r.h}, rad, p.progressTop, p.progressBottom,
                      {235, 255, 240, 220}, 0.95f, false);
    }
}

void AeroRenderer::drawBadge(int x, int y, const std::string& text, Color bgColor, int fontSize) {
    int tw = measureTextWidth(text, fontSize, true);
    int bw = tw + 16;
    int bh = fontSize + 8;
    Color top = lerpColor(bgColor, {255, 255, 255, 255}, 0.25f);
    Color bot = lerpColor(bgColor, {0, 0, 0, 255}, 0.18f);
    drawGlossyBox({x, y, bw, bh}, bh / 2, top, bot, {255, 255, 255, 220}, 0.85f, true, 2);
    drawTextCenteredY(text, x + bw / 2, y + bh / 2, fontSize, {255, 255, 255, 255}, true,
                      TextAlign::Center, true, {0, 0, 0, 140});
}

void AeroRenderer::drawStar(int cx, int cy, int radius, bool filled) {
    SDL_Texture* t = filled ? starFilledTex_ : starEmptyTex_;
    if (!t) return;
    SDL_Rect dst{ cx - radius, cy - radius, radius * 2, radius * 2 };
    SDL_RenderCopy(renderer_, t, nullptr, &dst);
}

SDL_Texture* AeroRenderer::getIconTex(IconId id) {
    size_t idx = static_cast<size_t>(id);
    if (idx >= iconCache_.size()) return nullptr;
    if (iconCache_[idx]) return iconCache_[idx];

    const int S = 48;
    std::vector<uint8_t> px(S * S * 4, 0);

    for (int y = 0; y < S; ++y) {
        float py = (y + 0.5f) / S * 2.0f - 1.0f; // -1..1
        for (int x = 0; x < S; ++x) {
            float pxv = (x + 0.5f) / S * 2.0f - 1.0f; // -1..1
            float d = 10.0f;

            switch (id) {
                case IconId::Grid: {
                    float a = sdRoundedBox(pxv + 0.38f, py + 0.38f, 0.26f, 0.26f, 0.08f);
                    float b = sdRoundedBox(pxv - 0.38f, py + 0.38f, 0.26f, 0.26f, 0.08f);
                    float c = sdRoundedBox(pxv + 0.38f, py - 0.38f, 0.26f, 0.26f, 0.08f);
                    float e = sdRoundedBox(pxv - 0.38f, py - 0.38f, 0.26f, 0.26f, 0.08f);
                    d = std::min(std::min(a, b), std::min(c, e));
                    break;
                }
                case IconId::List: {
                    for (int i = -1; i <= 1; ++i) {
                        float yy = i * 0.44f;
                        d = std::min(d, sdCircle(pxv, py, -0.58f, yy, 0.11f));
                        d = std::min(d, sdSegment(pxv, py, -0.26f, yy, 0.66f, yy, 0.095f));
                    }
                    break;
                }
                case IconId::Clock: {
                    float ring = std::fabs(sdCircle(pxv, py, 0.0f, 0.0f, 0.68f)) - 0.10f;
                    float h1 = sdSegment(pxv, py, 0.0f, 0.0f, 0.0f, -0.40f, 0.09f);
                    float h2 = sdSegment(pxv, py, 0.0f, 0.0f, 0.34f, 0.18f, 0.085f);
                    d = std::min(ring, std::min(h1, h2));
                    break;
                }
                case IconId::Star: {
                    float ang = std::atan2(py, pxv) + PI_F * 0.5f;
                    float rad = std::sqrt(pxv * pxv + py * py);
                    float sector = PI_F * 2.0f / 5.0f;
                    float a = std::fmod(ang + PI_F * 2.0f, sector) - sector * 0.5f;
                    float t = std::fabs(a) / (sector * 0.5f);
                    d = rad - (0.78f * (1.0f - t) + 0.34f * t);
                    break;
                }
                case IconId::Comic: {
                    float frame = std::fabs(sdRoundedBox(pxv, py, 0.68f, 0.62f, 0.14f)) - 0.09f;
                    float vdiv = sdSegment(pxv, py, -0.08f, -0.58f, 0.08f, 0.58f, 0.075f);
                    float hdiv = sdSegment(pxv, py, 0.02f, -0.02f, 0.64f, 0.10f, 0.075f);
                    d = std::min(frame, std::min(vdiv, hdiv));
                    break;
                }
                case IconId::Book: {
                    float left = sdRoundedBox(pxv + 0.38f, py, 0.32f, 0.54f, 0.08f);
                    float right = sdRoundedBox(pxv - 0.38f, py, 0.32f, 0.54f, 0.08f);
                    float lIn = sdRoundedBox(pxv + 0.38f, py, 0.16f, 0.38f, 0.03f);
                    float rIn = sdRoundedBox(pxv - 0.38f, py, 0.16f, 0.38f, 0.03f);
                    float spine = sdSegment(pxv, py, 0.0f, -0.50f, 0.0f, 0.52f, 0.075f);
                    d = std::min(std::max(left, -lIn), std::max(right, -rIn));
                    d = std::min(d, spine);
                    break;
                }
                case IconId::Gear: {
                    float ang = std::atan2(py, pxv);
                    float rad = std::sqrt(pxv * pxv + py * py);
                    float teeth = 0.60f + 0.14f * std::max(-0.2f, std::cos(ang * 8.0f));
                    float outer = rad - teeth;
                    float inner = 0.28f - rad;
                    d = std::max(outer, inner);
                    break;
                }
                case IconId::Palette: {
                    float body = sdCircle(pxv, py, 0.0f, 0.0f, 0.72f);
                    float notch = sdCircle(pxv, py, 0.42f, 0.38f, 0.28f);
                    float d1 = sdCircle(pxv, py, -0.32f, -0.22f, 0.12f);
                    float d2 = sdCircle(pxv, py, 0.02f, -0.38f, 0.12f);
                    float d3 = sdCircle(pxv, py, 0.34f, -0.18f, 0.12f);
                    float d4 = sdCircle(pxv, py, -0.26f, 0.22f, 0.12f);
                    d = std::max(body, -notch);
                    d = std::max(d, -std::min(std::min(d1, d2), std::min(d3, d4)));
                    break;
                }
                case IconId::Image: {
                    float frame = std::fabs(sdRoundedBox(pxv, py, 0.68f, 0.56f, 0.12f)) - 0.085f;
                    float sun = sdCircle(pxv, py, -0.32f, -0.20f, 0.13f);
                    float m1 = sdSegment(pxv, py, -0.50f, 0.38f, -0.04f, -0.08f, 0.085f);
                    float m2 = sdSegment(pxv, py, -0.04f, -0.08f, 0.20f, 0.16f, 0.085f);
                    float m3 = sdSegment(pxv, py, 0.06f, 0.26f, 0.34f, -0.06f, 0.085f);
                    float m4 = sdSegment(pxv, py, 0.34f, -0.06f, 0.54f, 0.38f, 0.085f);
                    d = std::min(std::min(frame, sun), std::min(std::min(m1, m2), std::min(m3, m4)));
                    break;
                }
                case IconId::Refresh: {
                    float ang = std::atan2(py, pxv);
                    float rad = std::sqrt(pxv * pxv + py * py);
                    float arc = std::fabs(rad - 0.56f) - 0.105f;
                    if (ang > -0.45f && ang < 0.75f) arc = 1.0f;
                    float a1 = sdSegment(pxv, py, 0.52f, -0.22f, 0.22f, -0.26f, 0.095f);
                    float a2 = sdSegment(pxv, py, 0.52f, -0.22f, 0.54f, -0.56f, 0.095f);
                    d = std::min(arc, std::min(a1, a2));
                    break;
                }
                case IconId::Trash: {
                    float lid = sdSegment(pxv, py, -0.56f, -0.44f, 0.56f, -0.44f, 0.09f);
                    float hdl = sdSegment(pxv, py, -0.22f, -0.64f, 0.22f, -0.64f, 0.08f);
                    float body = std::fabs(sdRoundedBox(pxv, py - 0.16f, 0.42f, 0.48f, 0.10f)) - 0.085f;
                    float b1 = sdSegment(pxv, py, -0.14f, -0.12f, -0.14f, 0.40f, 0.07f);
                    float b2 = sdSegment(pxv, py, 0.14f, -0.12f, 0.14f, 0.40f, 0.07f);
                    d = std::min(std::min(lid, hdl), std::min(body, std::min(b1, b2)));
                    break;
                }
                case IconId::Sliders: {
                    float r1 = sdSegment(pxv, py, -0.64f, -0.44f, 0.64f, -0.44f, 0.08f);
                    float r2 = sdSegment(pxv, py, -0.64f, 0.0f, 0.64f, 0.0f, 0.08f);
                    float r3 = sdSegment(pxv, py, -0.64f, 0.44f, 0.64f, 0.44f, 0.08f);
                    float k1 = sdCircle(pxv, py, -0.24f, -0.44f, 0.18f);
                    float k2 = sdCircle(pxv, py, 0.28f, 0.0f, 0.18f);
                    float k3 = sdCircle(pxv, py, -0.06f, 0.44f, 0.18f);
                    d = std::min(std::min(r1, std::min(r2, r3)), std::min(k1, std::min(k2, k3)));
                    break;
                }
                case IconId::Info: {
                    float ring = std::fabs(sdCircle(pxv, py, 0.0f, 0.0f, 0.68f)) - 0.095f;
                    float dot = sdCircle(pxv, py, 0.0f, -0.32f, 0.105f);
                    float stem = sdSegment(pxv, py, 0.0f, -0.04f, 0.0f, 0.38f, 0.095f);
                    d = std::min(ring, std::min(dot, stem));
                    break;
                }
                case IconId::Bookmark: {
                    float box = sdRoundedBox(pxv, py + 0.02f, 0.44f, 0.68f, 0.12f);
                    float cut = py - (0.34f + std::fabs(pxv) * 0.85f);
                    d = std::max(box, cut);
                    break;
                }
                case IconId::Rotate: {
                    float ang = std::atan2(py, pxv);
                    float rad = std::sqrt(pxv * pxv + py * py);
                    float arc = std::fabs(rad - 0.56f) - 0.10f;
                    if (ang > -2.35f && ang < -0.95f) arc = 1.0f;
                    float a1 = sdSegment(pxv, py, -0.38f, -0.40f, -0.44f, -0.06f, 0.09f);
                    float a2 = sdSegment(pxv, py, -0.38f, -0.40f, -0.06f, -0.44f, 0.09f);
                    float inner = sdRoundedBox(pxv, py + 0.04f, 0.18f, 0.24f, 0.05f);
                    d = std::min(std::min(arc, inner), std::min(a1, a2));
                    break;
                }
                case IconId::ScrollVertical: {
                    float top = std::fabs(sdRoundedBox(pxv, py + 0.44f, 0.42f, 0.24f, 0.08f)) - 0.08f;
                    float bot = std::fabs(sdRoundedBox(pxv, py - 0.44f, 0.42f, 0.24f, 0.08f)) - 0.08f;
                    float line = sdSegment(pxv, py, 0.0f, -0.10f, 0.0f, 0.12f, 0.08f);
                    float al = sdSegment(pxv, py, 0.0f, 0.14f, -0.16f, -0.02f, 0.075f);
                    float ar = sdSegment(pxv, py, 0.0f, 0.14f, 0.16f, -0.02f, 0.075f);
                    d = std::min(std::min(top, bot), std::min(line, std::min(al, ar)));
                    break;
                }
                case IconId::DoublePage: {
                    float l = std::fabs(sdRoundedBox(pxv + 0.36f, py, 0.28f, 0.56f, 0.09f)) - 0.085f;
                    float r = std::fabs(sdRoundedBox(pxv - 0.36f, py, 0.28f, 0.56f, 0.09f)) - 0.085f;
                    d = std::min(l, r);
                    break;
                }
                case IconId::SinglePage: {
                    float p1 = std::fabs(sdRoundedBox(pxv, py, 0.46f, 0.62f, 0.10f)) - 0.09f;
                    float l1 = sdSegment(pxv, py, -0.22f, -0.22f, 0.22f, -0.22f, 0.07f);
                    float l2 = sdSegment(pxv, py, -0.22f, 0.04f, 0.22f, 0.04f, 0.07f);
                    float l3 = sdSegment(pxv, py, -0.22f, 0.30f, 0.08f, 0.30f, 0.07f);
                    d = std::min(p1, std::min(l1, std::min(l2, l3)));
                    break;
                }
                case IconId::Sort: {
                    float b1 = sdSegment(pxv, py, -0.60f, -0.40f, 0.60f, -0.40f, 0.095f);
                    float b2 = sdSegment(pxv, py, -0.60f, 0.0f, 0.26f, 0.0f, 0.095f);
                    float b3 = sdSegment(pxv, py, -0.60f, 0.40f, -0.06f, 0.40f, 0.095f);
                    d = std::min(b1, std::min(b2, b3));
                    break;
                }
                case IconId::Close: {
                    float s1 = sdSegment(pxv, py, -0.50f, -0.50f, 0.50f, 0.50f, 0.115f);
                    float s2 = sdSegment(pxv, py, 0.50f, -0.50f, -0.50f, 0.50f, 0.115f);
                    d = std::min(s1, s2);
                    break;
                }
                case IconId::Alert: {
                    float e1 = sdSegment(pxv, py, 0.0f, -0.62f, -0.62f, 0.54f, 0.095f);
                    float e2 = sdSegment(pxv, py, 0.0f, -0.62f, 0.62f, 0.54f, 0.095f);
                    float e3 = sdSegment(pxv, py, -0.62f, 0.54f, 0.62f, 0.54f, 0.095f);
                    float bar = sdSegment(pxv, py, 0.0f, -0.22f, 0.0f, 0.12f, 0.085f);
                    float dot = sdCircle(pxv, py, 0.0f, 0.34f, 0.09f);
                    d = std::min(std::min(e1, std::min(e2, e3)), std::min(bar, dot));
                    break;
                }
                case IconId::Bubble: {
                    float c1 = std::fabs(sdCircle(pxv, py, -0.14f, 0.12f, 0.46f)) - 0.09f;
                    float c2 = std::fabs(sdCircle(pxv, py, 0.42f, -0.36f, 0.24f)) - 0.075f;
                    float sp = sdCircle(pxv, py, -0.30f, -0.04f, 0.10f);
                    d = std::min(std::min(c1, c2), sp);
                    break;
                }
                default:
                    break;
            }

            float alpha = smoothstep(0.06f, -0.05f, d);
            if (alpha <= 0.001f) continue;
            size_t pi = static_cast<size_t>((y * S + x) * 4);
            px[pi + 0] = 255;
            px[pi + 1] = 255;
            px[pi + 2] = 255;
            px[pi + 3] = clampU8(alpha * 255.0f);
        }
    }

    SDL_Texture* tex = createTextureFromRGBA(px.data(), S, S);
    iconCache_[idx] = tex;
    return tex;
}

void AeroRenderer::drawIcon(IconId id, int cx, int cy, int size, Color color) {
    SDL_Texture* tex = getIconTex(id);
    if (!tex) return;
    SDL_SetTextureColorMod(tex, color.r, color.g, color.b);
    SDL_SetTextureAlphaMod(tex, color.a);
    SDL_Rect dst{ cx - size / 2, cy - size / 2, size, size };
    SDL_RenderCopy(renderer_, tex, nullptr, &dst);
    SDL_SetTextureColorMod(tex, 255, 255, 255);
    SDL_SetTextureAlphaMod(tex, 255);
}

int AeroRenderer::drawButtonGlyph(int leftX, int centerY, const char* label, bool dark) {
    if (!label || !label[0]) return 0;
    const AeroPalette& p = palette();
    bool useDark = dark || p.isDark;
    int len = static_cast<int>(std::strlen(label));
    int fs = (len <= 1) ? 13 : 11;
    int tw = measureTextWidth(label, fs, true);
    int h = 24;
    int w = (len <= 1) ? 24 : std::max(28, tw + 14);
    Rect r{ leftX, centerY - h / 2, w, h };

    Color top, bot, brd, tc;
    if (p.isFlat && !dark) {
        top = p.pillTop;
        bot = p.pillBottom;
        brd = p.pillBorder;
        tc = p.textPrimary;
    } else {
        top = useDark ? Color{56, 118, 172, 235} : Color{250, 254, 255, 245};
        bot = useDark ? Color{22, 64, 108, 240} : Color{186, 224, 246, 235};
        brd = useDark ? Color{155, 232, 255, 230} : p.accentBottom;
        tc = useDark ? Color{255, 255, 255, 255} : p.textPrimary;
    }

    drawGlossyBox(r, h / 2, top, bot, brd, 0.85f, false);
    drawTextCenteredY(label, r.x + r.w / 2, centerY, fs, tc, true, TextAlign::Center);
    return w;
}

void AeroRenderer::drawIconButton(Rect r, IconId icon, bool focused, bool active,
                                  bool dark, int iconSize) {
    const AeroPalette& p = palette();
    int rad = r.h / 2;
    Color ic = p.textPrimary;
    if (focused) {
        drawFocusGlow(r, rad, 0.92f);
        drawGlossyBox(r, rad, p.accentTop, p.accentBottom, p.accentBorder, 1.0f, true, 3);
        ic = p.textOnAccent;
    } else if (active) {
        Color at = p.isFlat ? p.accentTop : lerpColor(p.accentTop, p.pillTop, 0.18f);
        Color ab = p.isFlat ? p.accentBottom : lerpColor(p.accentBottom, p.pillBottom, 0.18f);
        drawGlossyBox(r, rad, at, ab, p.accentBorder, 0.95f, true, 2);
        ic = p.textOnAccent;
    } else if (dark) {
        drawGlossyBox(r, rad, {30, 88, 138, 210}, {14, 52, 92, 220}, p.darkPanelBorder, 0.85f, false);
        ic = p.textOnDark;
    } else {
        drawGlossyBox(r, rad, p.pillTop, p.pillBottom, p.pillBorder, 0.90f, true, 2);
        ic = p.textPrimary;
    }
    drawIcon(icon, r.x + r.w / 2, r.y + r.h / 2, iconSize, ic);
}

void AeroRenderer::drawIconPillButton(Rect r, IconId icon, const std::string& label, bool focused,
                                      bool active, int fontSize, bool dark, const char* keyHint) {
    const AeroPalette& p = palette();
    int rad = r.h / 2;
    Color tc = p.textPrimary;
    Color sc = p.textShadowLight;
    bool bold = (focused || active);

    if (focused) {
        drawFocusGlow(r, rad, 0.92f);
        drawGlossyBox(r, rad, p.accentTop, p.accentBottom, p.accentBorder, 1.0f, true, 3);
        tc = p.textOnAccent;
        sc = {0, 42, 84, 180};
    } else if (active) {
        Color at = p.isFlat ? p.accentTop : lerpColor(p.accentTop, p.pillTop, 0.18f);
        Color ab = p.isFlat ? p.accentBottom : lerpColor(p.accentBottom, p.pillBottom, 0.18f);
        drawGlossyBox(r, rad, at, ab, p.accentBorder, 0.95f, true, 2);
        tc = p.textOnAccent;
        sc = {0, 42, 84, 160};
    } else if (dark) {
        drawGlossyBox(r, rad, {30, 88, 138, 210}, {14, 52, 92, 220}, p.darkPanelBorder, 0.85f, false);
        tc = p.textOnDark;
        sc = {0, 14, 30, 150};
    } else {
        drawGlossyBox(r, rad, p.pillTop, p.pillBottom, p.pillBorder, 0.90f, true, 2);
        tc = p.textPrimary;
        sc = p.textShadowLight;
    }

    int iconSz = std::clamp(fontSize + 1, 14, 22);
    int gap = label.empty() ? 0 : 7;
    int tw = label.empty() ? 0 : measureTextWidth(label, fontSize, bold);
    int hintW = 0;
    int hintGap = 0;
    if (keyHint && keyHint[0]) {
        int hlen = static_cast<int>(std::strlen(keyHint));
        hintW = (hlen <= 1) ? 24 : std::max(28, measureTextWidth(keyHint, 11, true) + 14);
        hintGap = 8;
    }
    int totalW = iconSz + gap + tw + hintGap + hintW;
    int startX = r.x + (r.w - totalW) / 2;
    int cy = r.y + r.h / 2;

    drawIcon(icon, startX + iconSz / 2, cy, iconSz, tc);
    int curX = startX + iconSz + gap;
    if (!label.empty()) {
        drawTextCenteredY(label, curX, cy, fontSize, tc, bold,
                          TextAlign::Left, true, sc);
        curX += tw;
    }
    if (hintW > 0) {
        drawButtonGlyph(curX + hintGap, cy, keyHint, dark || focused || active);
    }
}

void AeroRenderer::drawColorSwatch(int cx, int cy, int radius, Color top, Color bottom) {
    Rect r{ cx - radius, cy - radius, radius * 2, radius * 2 };
    drawGlossyBox(r, radius, top, bottom, {255, 255, 255, 240}, 0.95f, false);
}

void AeroRenderer::drawRectFilled(Rect r, Color c) {
    SDL_SetRenderDrawColor(renderer_, c.r, c.g, c.b, c.a);
    SDL_Rect sr{ r.x, r.y, r.w, r.h };
    SDL_RenderFillRect(renderer_, &sr);
}

void AeroRenderer::drawRectOutline(Rect r, Color c, int thickness) {
    SDL_SetRenderDrawColor(renderer_, c.r, c.g, c.b, c.a);
    for (int i = 0; i < thickness; ++i) {
        SDL_Rect sr{ r.x + i, r.y + i, r.w - i * 2, r.h - i * 2 };
        SDL_RenderDrawRect(renderer_, &sr);
    }
}

void AeroRenderer::drawDivider(int x, int y, int w, bool dark) {
    bool useDark = dark || palette().isDark;
    Color c = useDark ? Color{150, 230, 255, 65} : palette().divider;
    drawRectFilled({x, y, w, 1}, c);
    drawRectFilled({x, y + 1, w, 1}, {255, 255, 255, useDark ? uint8_t(24) : uint8_t(120)});
}

AeroRenderer::CachedTex* AeroRenderer::getTextTex(const std::string& text, int size, Color color, bool bold) {
    if (text.empty()) return nullptr;
    char prefix[32];
    std::snprintf(prefix, sizeof(prefix), "%d:%d:%08X:", size, bold ? 1 : 0, packColor(color));
    std::string key = std::string(prefix) + text;

    auto it = textCache_.find(key);
    if (it != textCache_.end()) {
        it->second.lastUsed = frameCounter_;
        return &it->second;
    }

    TTF_Font* font = fonts_.get(size, bold);
    if (!font) return nullptr;

    SDL_Color sc{ color.r, color.g, color.b, 255 };
    SDL_Surface* surf = TTF_RenderUTF8_Blended(font, text.c_str(), sc);
    if (!surf) return nullptr;

    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer_, surf);
    int w = surf->w;
    int h = surf->h;
    SDL_FreeSurface(surf);
    if (!tex) return nullptr;

    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    SDL_SetTextureAlphaMod(tex, color.a);
    auto res = textCache_.emplace(std::move(key), CachedTex{tex, w, h, frameCounter_});
    return &res.first->second;
}

void AeroRenderer::drawText(const std::string& text, int x, int y, int size, Color color,
                            bool bold, TextAlign align, bool shadow, Color shadowColor) {
    if (text.empty()) return;
    CachedTex* ct = getTextTex(text, size, color, bold);
    if (!ct || !ct->tex) return;

    int dx = x;
    if (align == TextAlign::Center) dx = x - ct->w / 2;
    else if (align == TextAlign::Right) dx = x - ct->w;

    if (shadow && shadowColor.a > 0) {
        CachedTex* st = getTextTex(text, size, shadowColor, bold);
        if (st && st->tex) {
            SDL_Rect sd{ dx, y + 1, st->w, st->h };
            SDL_RenderCopy(renderer_, st->tex, nullptr, &sd);
        }
    }
    SDL_Rect dst{ dx, y, ct->w, ct->h };
    SDL_RenderCopy(renderer_, ct->tex, nullptr, &dst);
}

void AeroRenderer::drawTextCenteredY(const std::string& text, int x, int centerY, int size, Color color,
                                     bool bold, TextAlign align, bool shadow, Color shadowColor) {
    if (text.empty()) return;
    CachedTex* ct = getTextTex(text, size, color, bold);
    if (!ct || !ct->tex) return;
    int dy = centerY - ct->h / 2;
    drawText(text, x, dy, size, color, bold, align, shadow, shadowColor);
}

int AeroRenderer::measureTextHeight(int size, bool bold) {
    TTF_Font* font = fonts_.get(size, bold);
    if (!font) return size;
    return TTF_FontHeight(font);
}

int AeroRenderer::measureTextWidth(const std::string& text, int size, bool bold) {
    if (text.empty()) return 0;
    TTF_Font* font = fonts_.get(size, bold);
    if (!font) return static_cast<int>(text.size()) * (size / 2);
    int w = 0, h = 0;
    TTF_SizeUTF8(font, text.c_str(), &w, &h);
    return w;
}

std::string AeroRenderer::truncateText(const std::string& text, int maxWidth, int size, bool bold) {
    if (maxWidth <= 20) return "";
    if (measureTextWidth(text, size, bold) <= maxWidth) return text;
    std::string cur = text;
    while (!cur.empty()) {
        // Step back one full UTF-8 codepoint
        do {
            cur.pop_back();
        } while (!cur.empty() && (static_cast<unsigned char>(cur.back()) & 0xC0) == 0x80);
        std::string candidate = cur + "...";
        if (measureTextWidth(candidate, size, bold) <= maxWidth) {
            return candidate;
        }
    }
    return "...";
}

void AeroRenderer::drawTextWrapped(const std::string& text, Rect bounds, int size, Color color,
                                   bool bold, int lineSpacing, TextAlign align) {
    int y = bounds.y;
    int lineH = size + lineSpacing;
    size_t pos = 0;

    while (pos < text.size() && y + size <= bounds.y + bounds.h) {
        size_t nl = text.find('\n', pos);
        std::string para = (nl == std::string::npos) ? text.substr(pos) : text.substr(pos, nl - pos);
        pos = (nl == std::string::npos) ? text.size() : nl + 1;

        std::string line;
        size_t i = 0;
        while (i < para.size()) {
            while (i < para.size() && para[i] == ' ') ++i;
            size_t ws = para.find(' ', i);
            std::string word = (ws == std::string::npos) ? para.substr(i) : para.substr(i, ws - i);
            i = (ws == std::string::npos) ? para.size() : ws + 1;

            std::string test = line.empty() ? word : (line + " " + word);
            if (!line.empty() && measureTextWidth(test, size, bold) > bounds.w) {
                int ax = (align == TextAlign::Center) ? bounds.x + bounds.w / 2
                       : (align == TextAlign::Right) ? bounds.x + bounds.w : bounds.x;
                drawText(line, ax, y, size, color, bold, align);
                y += lineH;
                line = word;
                if (y + size > bounds.y + bounds.h) return;
            } else {
                line = std::move(test);
            }
        }
        if (!line.empty() && y + size <= bounds.y + bounds.h) {
            int ax = (align == TextAlign::Center) ? bounds.x + bounds.w / 2
                   : (align == TextAlign::Right) ? bounds.x + bounds.w : bounds.x;
            drawText(line, ax, y, size, color, bold, align);
            y += lineH;
        } else if (para.empty()) {
            y += lineH / 2;
        }
    }
}

void AeroRenderer::drawSystemStatus(int rightX, int centerY, const SystemInfo& sys, bool darkBg) {
    const AeroPalette& p = palette();
    Color tc = darkBg ? p.textOnDark : p.textPrimary;
    Color sc = darkBg ? Color{0, 14, 28, 160} : p.textShadowLight;

    // Battery icon
    int bw = 38, bh = 18;
    int bx = rightX - bw;
    int by = centerY - bh / 2;
    drawRectOutline({bx, by, bw - 4, bh}, tc, 2);
    drawRectFilled({bx + bw - 4, by + 5, 4, bh - 10}, tc);
    int innerW = static_cast<int>((bw - 10) * std::clamp(sys.batteryPercent, 0, 100) / 100.0f);
    Color fill = sys.charging ? Color{64, 224, 255, 255}
               : (sys.batteryPercent <= 20 ? Color{238, 68, 68, 255} : Color{46, 208, 96, 255});
    if (innerW > 0) {
        drawRectFilled({bx + 3, by + 3, innerW, bh - 6}, fill);
    }

    char pctBuf[16];
    std::snprintf(pctBuf, sizeof(pctBuf), "%d%%%s", sys.batteryPercent, sys.charging ? "+" : "");
    drawTextCenteredY(pctBuf, bx - 8, centerY, 16, tc, true, TextAlign::Right, true, sc);

    // Clock
    drawTextCenteredY(sys.clockText, bx - 68, centerY, 18, tc, true, TextAlign::Right, true, sc);
}

void AeroRenderer::drawBookPlaceholder(Rect r, const BookEntry& book) {
    Color base = getFormatBadgeColor(book.format);
    Color top = lerpColor(base, {255, 255, 255, 255}, 0.22f);
    Color bot = lerpColor(base, {6, 24, 48, 255}, 0.35f);
    drawGlossyBox(r, 12, top, bot, {255, 255, 255, 225}, 0.92f, false);

    // Subtle book spine highlight on left
    drawRectFilled({r.x + 12, r.y + 8, 3, r.h - 16}, {255, 255, 255, 95});
    drawRectFilled({r.x + 15, r.y + 8, 2, r.h - 16}, {0, 0, 0, 55});

    // Format tag + title
    drawText(formatLabel(book.format), r.x + r.w / 2 + 4, r.y + 26, 20,
             {255, 255, 255, 225}, true, TextAlign::Center, true, {0, 0, 0, 120});
    drawDivider(r.x + 28, r.y + 56, r.w - 48, true);

    drawTextWrapped(book.title, {r.x + 24, r.y + 72, r.w - 38, r.h - 90},
                    16, {255, 255, 255, 245}, true, 5, TextAlign::Center);
}

void AeroRenderer::setClip(const Rect* r) {
    if (!r) {
        SDL_RenderSetClipRect(renderer_, nullptr);
    } else {
        SDL_Rect sr{ r->x, r->y, r->w, r->h };
        SDL_RenderSetClipRect(renderer_, &sr);
    }
}

} // namespace vimo
