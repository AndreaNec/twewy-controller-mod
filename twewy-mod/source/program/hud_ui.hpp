#pragma once

#include <cstdint>

namespace hud_ui {

    enum class BtnIcon : uint8_t {
        None = 0,
        A,
        B,
        X,
        Y,
        L,
        R,
        ZL,
        ZR,
        L3,
        R3,
        DpadUp,
        DpadDown,
        DpadLeft,
        DpadRight,
        DpadLR,
    };

    struct Binding {
        BtnIcon mod = BtnIcon::None;
        BtnIcon btn = BtnIcon::None;
    };

    struct HudBindings {
        Binding slots[6];
        Binding partner;
        BtnIcon dodge;
        BtnIcon lock;
        BtnIcon targetCycle;
    };

    struct HudConfig {
        bool (*inActiveCombat)();
        bool (*isModHeld)();
        const HudBindings* bindings;
    };

    void Install(const HudConfig& cfg);

} // namespace hud_ui
