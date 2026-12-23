#include "hud_ui.hpp"
#include "hud_assets.hpp"

#include "lib.hpp"

#include <algorithm>
#include <cstdint>

namespace {

    struct Vec2 {
        float x;
        float y;
    };

    struct Rect {
        float x;
        float y;
        float w;
        float h;
    };

    struct Color {
        float r;
        float g;
        float b;
        float a;
    };

    // Verified RVAs for TWEWY: Final Remix (Build ID: 2A5408063198B646AFB74F47A3520622)
    constexpr ptrdiff_t RVA_BLOOM_ON_GUI                = 0x83E8B0;
    constexpr ptrdiff_t RVA_BATTLE_CAMERA_GET           = 0x526BF8;
    constexpr ptrdiff_t RVA_UICAMERA_GET_DRAW_SCREEN_RECT = 0x22D068;
    constexpr ptrdiff_t RVA_SCREEN_GET_WIDTH            = 0xD07720;
    constexpr ptrdiff_t RVA_SCREEN_GET_HEIGHT           = 0xD07770;
    constexpr ptrdiff_t RVA_IL2CPP_OBJECT_NEW           = 0xDCF218;
    constexpr ptrdiff_t RVA_TEXTURE2D_TYPEINFO          = 0x29B01F0;
    constexpr ptrdiff_t RVA_TEXTURE2D_CTOR              = 0xD56AD0;
    constexpr ptrdiff_t RVA_TEXTURE2D_GET_WHITE         = 0xD56BDC;
    constexpr ptrdiff_t RVA_TEXTURE2D_SET_PIXEL         = 0xD56CB8;
    constexpr ptrdiff_t RVA_TEXTURE2D_APPLY             = 0xD5707C;
    constexpr ptrdiff_t RVA_OBJECT_DONT_DESTROY_ON_LOAD = 0xCFD3E8;
    constexpr ptrdiff_t RVA_OBJECT_SET_HIDE_FLAGS       = 0xCFC554;
    constexpr ptrdiff_t RVA_GCHANDLE_ALLOC              = 0xD162E0;
    constexpr ptrdiff_t RVA_GUI_DRAW_TEXTURE            = 0xC275B0;

    constexpr uintptr_t OFF_UNITY_OBJ_CACHED_PTR     = 0x10;
    constexpr uintptr_t OFF_BATTLE_CAMERA_MGR        = 0x48;
    constexpr uintptr_t OFF_BATTLE_MGR_BADGE_LIST    = 0x110;
    constexpr uintptr_t OFF_BATTLE_MGR_PARTNER_BADGE = 0x118;
    constexpr uintptr_t OFF_BADGE_INDEX              = 0x38;
    constexpr uintptr_t OFF_BADGE_UI_CAMERA          = 0x50;
    constexpr uintptr_t OFF_BADGE_BASE_POS           = 0x78;
    constexpr uintptr_t OFF_ARRAYLIST_SIZE           = 0x10;
    constexpr uintptr_t OFF_ARRAYLIST_ITEMS          = 0x18;
    constexpr uintptr_t OFF_IL2CPP_ARRAY_LEN         = 0x18;
    constexpr uintptr_t OFF_IL2CPP_ARRAY_DATA        = 0x20;

    constexpr int32_t TEX_FORMAT_RGBA32             = 4;
    constexpr int32_t HIDE_FLAGS_HIDE_AND_DONT_SAVE = 61;
    constexpr int32_t GCHANDLE_TYPE_NORMAL          = 2;
    constexpr size_t  BTN_COUNT                     = 15;
    static_assert(static_cast<size_t>(hud_ui::BtnIcon::DpadLR) == BTN_COUNT);

    constexpr float kTexScale = 2.0f / 3.0f;

    hud_ui::HudConfig gCfg{};

    bool  gTexturesReady          = false;
    void* gBtnTex[BTN_COUNT]      = {};
    void* gPlusTex                = nullptr;
    void* gLblDodgeTex            = nullptr;
    void* gLblLockTex             = nullptr;
    void* gLblTargetTex           = nullptr;

    using GetBattleCameraFn   = void* (*)(void* dummyNull, const void* methodInfo);
    using GetDrawScreenRectFn = Rect (*)(void* uiCam, const void* methodInfo);
    using ScreenGetIntFn      = int32_t (*)(const void* methodInfo);
    using ObjectNewFn         = void* (*)(void* klass);
    using GetWhiteTexFn       = void* (*)(void* dummyNull, const void* methodInfo);
    using Tex2DCtorFn         = void (*)(void* self, int32_t w, int32_t h, int32_t format, bool mipmap, const void* methodInfo);
    using Tex2DSetPixelFn     = void (*)(void* dummyNull, void* self, int32_t x, int32_t y, const Color* color, const void* methodInfo);
    using Tex2DApplyFn        = void (*)(void* self, bool updateMipmaps, bool makeNoLongerReadable, const void* methodInfo);
    using DontDestroyFn       = void (*)(void* dummyNull, void* target, const void* methodInfo);
    using SetHideFlagsFn      = void (*)(void* self, int32_t hideFlags, const void* methodInfo);
    using GCHandleAllocFn     = int32_t (*)(void* dummyNull, void* obj, int32_t type, const void* methodInfo);
    using GuiDrawTextureFn    = void (*)(void* dummyNull, Rect pos, void* tex, int32_t scaleMode,
                                         bool alphaBlend, float imageAspect, Color color,
                                         float borderWidth, float cornerRadius, const void* methodInfo);

    template <typename T>
    inline T& Field(uintptr_t base, uintptr_t off) {
        return *reinterpret_cast<T*>(base + off);
    }

    template <typename T>
    inline T& Field(void* obj, uintptr_t off) {
        return Field<T>(reinterpret_cast<uintptr_t>(obj), off);
    }

    template <typename Fn>
    inline Fn TargetFn(ptrdiff_t rva) {
        return reinterpret_cast<Fn>(exl::util::modules::GetTargetOffset(rva));
    }

    void* CreateTextureFromSprite(const hud_assets::HudSprite& sp) {
        void* klass = *reinterpret_cast<void**>(exl::util::modules::GetTargetOffset(RVA_TEXTURE2D_TYPEINFO));
        if (klass == nullptr) {
            return nullptr;
        }
        void* tex = TargetFn<ObjectNewFn>(RVA_IL2CPP_OBJECT_NEW)(klass);
        if (tex == nullptr) {
            return nullptr;
        }
        TargetFn<Tex2DCtorFn>(RVA_TEXTURE2D_CTOR)(tex, sp.w, sp.h, TEX_FORMAT_RGBA32, false, nullptr);
        auto setPixel = TargetFn<Tex2DSetPixelFn>(RVA_TEXTURE2D_SET_PIXEL);
        // Texture2D.SetPixel uses bottom-up Y, while GUI.DrawTexture renders top-down.
        for (int32_t y = 0; y < sp.h; ++y) {
            const uint8_t* row = sp.idx + static_cast<size_t>(sp.h - 1 - y) * sp.w;
            for (int32_t x = 0; x < sp.w; ++x) {
                uint32_t p = sp.pal[row[x]];
                Color c{
                    static_cast<float>(p & 0xFFu) / 255.0f,
                    static_cast<float>((p >> 8) & 0xFFu) / 255.0f,
                    static_cast<float>((p >> 16) & 0xFFu) / 255.0f,
                    static_cast<float>((p >> 24) & 0xFFu) / 255.0f,
                };
                setPixel(nullptr, tex, x, y, &c, nullptr);
            }
        }
        TargetFn<Tex2DApplyFn>(RVA_TEXTURE2D_APPLY)(tex, false, true, nullptr);
        TargetFn<DontDestroyFn>(RVA_OBJECT_DONT_DESTROY_ON_LOAD)(nullptr, tex, nullptr);
        TargetFn<SetHideFlagsFn>(RVA_OBJECT_SET_HIDE_FLAGS)(tex, HIDE_FLAGS_HIDE_AND_DONT_SAVE, nullptr);
        TargetFn<GCHandleAllocFn>(RVA_GCHANDLE_ALLOC)(nullptr, tex, GCHANDLE_TYPE_NORMAL, nullptr);
        return tex;
    }

    inline bool IsTexAlive(void* tex) {
        return tex != nullptr && Field<uintptr_t>(tex, OFF_UNITY_OBJ_CACHED_PTR) != 0;
    }

    void EnsureTextures() {
        if (gTexturesReady) {
            return;
        }
        for (size_t i = 0; i < BTN_COUNT; ++i) {
            gBtnTex[i] = CreateTextureFromSprite(hud_assets::kButtonSprites[i]);
        }
        gPlusTex      = CreateTextureFromSprite(hud_assets::kPlus);
        gLblDodgeTex  = CreateTextureFromSprite(hud_assets::kLblDodge);
        gLblLockTex   = CreateTextureFromSprite(hud_assets::kLblLock);
        gLblTargetTex = CreateTextureFromSprite(hud_assets::kLblTarget);
        gTexturesReady = true;
    }

    inline bool GetBtnSprite(hud_ui::BtnIcon ic, void*& tex, const hud_assets::HudSprite*& sp) {
        size_t i = static_cast<size_t>(ic);
        if (i == 0 || i > BTN_COUNT) {
            return false;
        }
        tex = gBtnTex[i - 1];
        sp  = &hud_assets::kButtonSprites[i - 1];
        return IsTexAlive(tex);
    }

    inline void DrawTex(Rect rect, void* tex, Color color, float cornerRadius = 0.0f) {
        if (!IsTexAlive(tex)) {
            return;
        }
        TargetFn<GuiDrawTextureFn>(RVA_GUI_DRAW_TEXTURE)(
            nullptr, rect, tex, 0 /*StretchToFill*/, true, 0.0f, color, 0.0f, cornerRadius, nullptr
        );
    }

    void DrawBinding(float cx, float cy, hud_ui::Binding b, float alpha, float s) {
        void* btnTex = nullptr;
        const hud_assets::HudSprite* btnSp = nullptr;
        if (!GetBtnSprite(b.btn, btnTex, btnSp)) {
            return;
        }
        const Color col{1.0f, 1.0f, 1.0f, alpha};
        float bw = static_cast<float>(btnSp->w) * kTexScale * s;
        float bh = static_cast<float>(btnSp->h) * kTexScale * s;

        void* modTex = nullptr;
        const hud_assets::HudSprite* modSp = nullptr;
        if (!GetBtnSprite(b.mod, modTex, modSp)) {
            DrawTex(Rect{cx - bw * 0.5f, cy - bh * 0.5f, bw, bh}, btnTex, col);
            return;
        }
        float mw = static_cast<float>(modSp->w) * kTexScale * s;
        float mh = static_cast<float>(modSp->h) * kTexScale * s;
        float pw = static_cast<float>(hud_assets::kPlus.w) * kTexScale * s;
        float ph = static_cast<float>(hud_assets::kPlus.h) * kTexScale * s;
        float x = cx - (mw + pw + bw) * 0.5f;
        DrawTex(Rect{x, cy - mh * 0.5f, mw, mh}, modTex, col);
        x += mw;
        DrawTex(Rect{x, cy - ph * 0.5f, pw, ph}, gPlusTex, col);
        x += pw;
        DrawTex(Rect{x, cy - bh * 0.5f, bw, bh}, btnTex, col);
    }

    void DrawBadgeTag(void* badge, hud_ui::Binding b, float alpha, float screenW, float screenH, float s) {
        if (badge == nullptr) {
            return;
        }
        void* uiCam = Field<void*>(badge, OFF_BADGE_UI_CAMERA);
        if (uiCam == nullptr) {
            return;
        }
        Vec2 basePos = Field<Vec2>(badge, OFF_BADGE_BASE_POS);
        Rect uiRect = TargetFn<GetDrawScreenRectFn>(RVA_UICAMERA_GET_DRAW_SCREEN_RECT)(uiCam, nullptr);
        if (uiRect.w <= 1.0f || uiRect.h <= 1.0f) {
            return;
        }
        float sx = ((basePos.x - uiRect.x) / uiRect.w) * screenW;
        float sy = ((basePos.y - uiRect.y) / uiRect.h) * screenH;
        DrawBinding(sx, sy + 30.0f * s, b, alpha, s);
    }

    void DrawLegend(const hud_ui::HudBindings& b, float screenW, float screenH, float s) {
        void* whiteTex = TargetFn<GetWhiteTexFn>(RVA_TEXTURE2D_GET_WHITE)(nullptr, nullptr);
        if (whiteTex == nullptr) {
            return;
        }
        struct Entry {
            hud_ui::BtnIcon icon;
            void* lblTex;
            const hud_assets::HudSprite* lblSp;
        };
        const Entry entries[3] = {
            {b.dodge,       gLblDodgeTex,  &hud_assets::kLblDodge},
            {b.lock,        gLblLockTex,   &hud_assets::kLblLock},
            {b.targetCycle, gLblTargetTex, &hud_assets::kLblTarget},
        };
        const float ls     = 0.55f * s;
        const float padX   = 12.0f * s;
        const float gap    = 4.0f * s;
        const float sepPad = 9.0f * s;
        const float barH   = 32.0f * s;

        float totalW = padX * 2.0f;
        int32_t shown = 0;
        for (const auto& e : entries) {
            void* itex = nullptr;
            const hud_assets::HudSprite* isp = nullptr;
            if (!GetBtnSprite(e.icon, itex, isp)) {
                continue;
            }
            if (shown++ > 0) {
                totalW += sepPad * 2.0f + 1.0f * s;
            }
            totalW += static_cast<float>(isp->w) * ls + gap + static_cast<float>(e.lblSp->w) * ls;
        }
        if (shown == 0) {
            return;
        }

        float bx = screenW - totalW - 18.0f * s;
        float by = screenH - barH - 14.0f * s;
        float cy = by + barH * 0.5f;
        DrawTex(Rect{bx, by, totalW, barH}, whiteTex, Color{0.08f, 0.09f, 0.11f, 0.80f}, barH * 0.5f);

        float x = bx + padX;
        int32_t drawn = 0;
        const Color col{1.0f, 1.0f, 1.0f, 0.95f};
        for (const auto& e : entries) {
            void* itex = nullptr;
            const hud_assets::HudSprite* isp = nullptr;
            if (!GetBtnSprite(e.icon, itex, isp)) {
                continue;
            }
            if (drawn++ > 0) {
                x += sepPad;
                DrawTex(Rect{x, by + 7.0f * s, 1.0f * s, barH - 14.0f * s}, whiteTex, Color{1.0f, 1.0f, 1.0f, 0.25f});
                x += 1.0f * s + sepPad;
            }
            float iw = static_cast<float>(isp->w) * ls;
            float ih = static_cast<float>(isp->h) * ls;
            DrawTex(Rect{x, cy - ih * 0.5f, iw, ih}, itex, col);
            x += iw + gap;
            float lw = static_cast<float>(e.lblSp->w) * ls;
            float lh = static_cast<float>(e.lblSp->h) * ls;
            DrawTex(Rect{x, cy - lh * 0.5f, lw, lh}, e.lblTex, col);
            x += lw;
        }
    }

} // namespace

HOOK_DEFINE_TRAMPOLINE(BloomOnGuiHook) {
    static void Callback(void* self, const void* methodInfo) {
        Orig(self, methodInfo);
        if (gCfg.inActiveCombat == nullptr || gCfg.bindings == nullptr || !gCfg.inActiveCombat()) {
            return;
        }
        EnsureTextures();

        void* cam = TargetFn<GetBattleCameraFn>(RVA_BATTLE_CAMERA_GET)(nullptr, nullptr);
        if (cam == nullptr) {
            return;
        }
        void* mgr = Field<void*>(cam, OFF_BATTLE_CAMERA_MGR);
        if (mgr == nullptr) {
            return;
        }

        float screenW = static_cast<float>(TargetFn<ScreenGetIntFn>(RVA_SCREEN_GET_WIDTH)(nullptr));
        float screenH = static_cast<float>(TargetFn<ScreenGetIntFn>(RVA_SCREEN_GET_HEIGHT)(nullptr));
        if (screenW <= 1.0f || screenH <= 1.0f) {
            return;
        }
        float s = screenH / 720.0f;
        bool modHeld = (gCfg.isModHeld != nullptr && gCfg.isModHeld());
        const hud_ui::HudBindings& b = *gCfg.bindings;

        void* list = Field<void*>(mgr, OFF_BATTLE_MGR_BADGE_LIST);
        if (list != nullptr) {
            int32_t size = Field<int32_t>(list, OFF_ARRAYLIST_SIZE);
            uintptr_t items = Field<uintptr_t>(list, OFF_ARRAYLIST_ITEMS);
            if (size > 0 && items != 0) {
                uint32_t n = std::min<uint32_t>(static_cast<uint32_t>(size), Field<uint32_t>(items, OFF_IL2CPP_ARRAY_LEN));
                for (uint32_t i = 0; i < n; ++i) {
                    void* badge = Field<void*>(items, OFF_IL2CPP_ARRAY_DATA + static_cast<uintptr_t>(i) * sizeof(void*));
                    if (badge == nullptr) {
                        continue;
                    }
                    int32_t idx = Field<int32_t>(badge, OFF_BADGE_INDEX);
                    if (idx < 0 || idx >= 6) {
                        continue;
                    }
                    const auto& bind = b.slots[idx];
                    float alpha = (bind.mod != hud_ui::BtnIcon::None)
                        ? (modHeld ? 1.00f : 0.48f)
                        : (modHeld ? 0.35f : 0.96f);
                    DrawBadgeTag(badge, bind, alpha, screenW, screenH, s);
                }
            }
        }

        if (void* partner = Field<void*>(mgr, OFF_BATTLE_MGR_PARTNER_BADGE)) {
            DrawBadgeTag(partner, b.partner, 0.96f, screenW, screenH, s);
        }

        DrawLegend(b, screenW, screenH, s);
    }
};

namespace hud_ui {

    void Install(const HudConfig& cfg) {
        gCfg = cfg;
        BloomOnGuiHook::InstallAtOffset(RVA_BLOOM_ON_GUI);
    }

} // namespace hud_ui
