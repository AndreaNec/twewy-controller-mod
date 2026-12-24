#include "lib.hpp"
#include "hud_ui.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace {

    struct Vec2 {
        float x;
        float y;
    };

    struct Vec3 {
        float x;
        float y;
        float z;
    };

    // NpadStyle bitflags (nn.hid.NpadStyle)
    constexpr uint32_t NPAD_STYLE_FULL_KEY   = 1u << 0; // 0x01 (Pro Controller)
    constexpr uint32_t NPAD_STYLE_HANDHELD   = 1u << 1; // 0x02 (Handheld Joy-Cons)
    constexpr uint32_t NPAD_STYLE_JOY_DUAL   = 1u << 2; // 0x04 (Dual Joy-Con grip)
    constexpr uint32_t NPAD_STYLE_JOY_LEFT   = 1u << 3; // 0x08 (Single Left Joy-Con)
    constexpr uint32_t NPAD_STYLE_JOY_RIGHT  = 1u << 4; // 0x10 (Single Right Joy-Con)
    constexpr uint32_t NPAD_STYLE_INVALID    = 1u << 5; // 0x20
    constexpr uint32_t NPAD_STYLE_ALL        =
        NPAD_STYLE_FULL_KEY | NPAD_STYLE_HANDHELD | NPAD_STYLE_JOY_DUAL |
        NPAD_STYLE_JOY_LEFT | NPAD_STYLE_JOY_RIGHT; // 0x1F

    // NpadId constants (nn.hid.NpadId)
    constexpr int32_t NPAD_ID_NO1      = 0;
    constexpr int32_t NPAD_ID_HANDHELD = 0x20;

    // NpadButton bitflags (nn.hid.NpadButton, 64-bit)
    constexpr uint64_t NPAD_BTN_A          = 1ull << 0;  // 1
    constexpr uint64_t NPAD_BTN_B          = 1ull << 1;  // 2
    constexpr uint64_t NPAD_BTN_X          = 1ull << 2;  // 4
    constexpr uint64_t NPAD_BTN_Y          = 1ull << 3;  // 8
    constexpr uint64_t NPAD_BTN_STICK_L    = 1ull << 4;  // 16
    constexpr uint64_t NPAD_BTN_STICK_R    = 1ull << 5;  // 32
    constexpr uint64_t NPAD_BTN_L          = 1ull << 6;  // 64
    constexpr uint64_t NPAD_BTN_R          = 1ull << 7;  // 128
    constexpr uint64_t NPAD_BTN_ZL         = 1ull << 8;  // 256
    constexpr uint64_t NPAD_BTN_ZR         = 1ull << 9;  // 512
    constexpr uint64_t NPAD_BTN_DPAD_LEFT  = 1ull << 12; // 4096
    constexpr uint64_t NPAD_BTN_DPAD_UP    = 1ull << 13; // 8192
    constexpr uint64_t NPAD_BTN_DPAD_RIGHT = 1ull << 14; // 16384
    constexpr uint64_t NPAD_BTN_DPAD_DOWN  = 1ull << 15; // 32768

    constexpr hud_ui::BtnIcon BtnIconFromMask(uint64_t mask) {
        switch (mask) {
            case NPAD_BTN_A:          return hud_ui::BtnIcon::A;
            case NPAD_BTN_B:          return hud_ui::BtnIcon::B;
            case NPAD_BTN_X:          return hud_ui::BtnIcon::X;
            case NPAD_BTN_Y:          return hud_ui::BtnIcon::Y;
            case NPAD_BTN_L:          return hud_ui::BtnIcon::L;
            case NPAD_BTN_R:          return hud_ui::BtnIcon::R;
            case NPAD_BTN_ZL:         return hud_ui::BtnIcon::ZL;
            case NPAD_BTN_ZR:         return hud_ui::BtnIcon::ZR;
            case NPAD_BTN_STICK_L:    return hud_ui::BtnIcon::L3;
            case NPAD_BTN_STICK_R:    return hud_ui::BtnIcon::R3;
            case NPAD_BTN_DPAD_UP:    return hud_ui::BtnIcon::DpadUp;
            case NPAD_BTN_DPAD_DOWN:  return hud_ui::BtnIcon::DpadDown;
            case NPAD_BTN_DPAD_LEFT:  return hud_ui::BtnIcon::DpadLeft;
            case NPAD_BTN_DPAD_RIGHT: return hud_ui::BtnIcon::DpadRight;
            default:                  return hud_ui::BtnIcon::None;
        }
    }

    // Verified RVAs for TWEWY: Final Remix (Build ID: 2A5408063198B646AFB74F47A3520622)
    constexpr ptrdiff_t RVA_NPAD_CONTROLLER_CTOR                   = 0x85A4C0;
    constexpr ptrdiff_t RVA_NPAD_CONTROLLER_IS_HANDHELD_CONNECT    = 0x85A8F0;
    constexpr ptrdiff_t RVA_NPAD_CONTROLLER_SET_SUPPORTED_STYLE_SET = 0x85AD10;
    constexpr ptrdiff_t RVA_NPAD_CONTROLLER_IS_CONTAINS_PLAYER     = 0x85B4C4;
    constexpr ptrdiff_t RVA_NPAD_CONTROLLER_GET_ANALOG_STICK_POS   = 0x85C27C;
    constexpr ptrdiff_t RVA_NPAD_CONTROLLER_SET_USE_CONTROLLER     = 0x85C7C8;
    constexpr ptrdiff_t RVA_NPAD_CONTROLLER_GET_UNIT_PAD           = 0x85CDB4;
    constexpr ptrdiff_t RVA_NPAD_BUTTON_DICT_ADD                   = 0x859D04;
    constexpr ptrdiff_t RVA_NPAD_UNIT_GET_BUTTON                   = 0x85BA38;
    constexpr ptrdiff_t RVA_NPAD_UNIT_GET_BUTTON_DOWN              = 0x85BD20;
    constexpr ptrdiff_t RVA_NPAD_UNIT_GET_BUTTON_UP                = 0x85C008;
    constexpr ptrdiff_t RVA_NPAD_UNIT_GET_SIX_AXIS_COUNT           = 0x85DE80;

    constexpr ptrdiff_t RVA_APP_INPUT_UPDATE_CONTROLL_DEVICE       = 0x7BCA9C;
    constexpr ptrdiff_t RVA_APP_INPUT_SET_DEFAULT_BUTTON_DICT      = 0x7BE4A4;
    constexpr ptrdiff_t RVA_APP_INPUT_SET_CONTROLL_STYLE           = 0x7BE6D8;
    constexpr ptrdiff_t RVA_APP_INPUT_UPDATE_SYS_PTR_DRAW          = 0x7BEA20;
    constexpr ptrdiff_t RVA_APP_INPUT_UPDATE_PTR_DRAW              = 0x7BEB3C;
    constexpr ptrdiff_t RVA_APP_INPUT_GET_IS_HANDHELD_MODE         = 0x7B81D8;

    constexpr ptrdiff_t RVA_UI_STRAP_SETTING_EXIT                  = 0x2ED180;

    constexpr ptrdiff_t RVA_SWITCH_POINTER_RESET_INTERNAL          = 0x5F2974;
    constexpr ptrdiff_t RVA_SWITCH_POINTER_UPDATE_SENSOR           = 0x5F3E78;

    constexpr ptrdiff_t RVA_BATTLE_PLAYER_GET                      = 0x23BE10;
    constexpr ptrdiff_t RVA_BATTLE_PLAYER_GET_IS_BOOT_MOVE         = 0x26FE58;
    constexpr ptrdiff_t RVA_BATTLE_PLAYER_FUNC_MOVE_INIT           = 0x270388;
    constexpr ptrdiff_t RVA_BATTLE_PLAYER_FUNC_MOVE                = 0x270590;
    constexpr ptrdiff_t RVA_BATTLE_CAMERA_GET                      = 0x526BF8;
    constexpr ptrdiff_t RVA_BATTLE_MANAGER_START_PARTNER_BATTLE    = 0x25AA84;
    constexpr ptrdiff_t RVA_BATTLE_PLAY_SE                         = 0x3B58A0;
    constexpr ptrdiff_t RVA_SPECIAL_BADGE_UI_CHECK_TOUCH           = 0x678D68;
    constexpr ptrdiff_t RVA_BATTLE_BADGE_IS_BOOT                   = 0x5352F4;
    constexpr ptrdiff_t RVA_BATTLE_BADGE_IS_CHECK_TOUCH            = 0x535968;
    constexpr ptrdiff_t RVA_PSYCHIC_IS_CHECK_CATCH_OBJ             = 0x58BDC8;

    constexpr ptrdiff_t RVA_UNITY_TIME_GET_DELTA_TIME              = 0xD571BC;

    // Field offsets
    constexpr uintptr_t OFF_NPAD_CONTROLLER_SUPPORTED_STYLES = 0x18;
    constexpr uintptr_t OFF_NPAD_UNIT_STYLE                  = 0x14;
    constexpr uintptr_t OFF_NPAD_UNIT_STATE_BUTTONS          = 0x28;
    constexpr uintptr_t OFF_NPAD_UNIT_BUTTON_DICT            = 0x50;

    constexpr uintptr_t OFF_APP_INPUT_CONTROLL_STYLE         = 0x28;
    constexpr uintptr_t OFF_APP_INPUT_INPUT_MODE             = 0x2C;
    constexpr uintptr_t OFF_APP_INPUT_PAD_CONTROLLER         = 0x38;
    constexpr uintptr_t OFF_APP_INPUT_CONTROLL_TYPE_ARR      = 0x48;
    constexpr uintptr_t OFF_APP_INPUT_TOUCH_COUNT            = 0x78;

    constexpr uintptr_t OFF_SWITCH_PTR_WARNING_TIMER         = 0x70;
    constexpr uintptr_t OFF_SWITCH_PTR_PLAYER_ID             = 0x78;
    constexpr uintptr_t OFF_SWITCH_PTR_CURSOR_ARR            = 0xD8;

    constexpr uintptr_t OFF_BATTLE_PLAYER_CONTROLL_MODE      = 0x11C;
    constexpr uintptr_t OFF_BATTLE_PLAYER_DRAG_MOVE_POS_X    = 0x150;
    constexpr uintptr_t OFF_BATTLE_PLAYER_DRAG_MOVE_POS_Y    = 0x154;
    constexpr uintptr_t OFF_BATTLE_PLAYER_IS_BIND            = 0x1FD;
    constexpr uintptr_t OFF_BATTLE_PLAYER_IS_DISABLE         = 0x204;

    constexpr uintptr_t OFF_SPECIAL_BADGE_IS_TOUCH           = 0x48;
    constexpr uintptr_t OFF_SPECIAL_BADGE_BATTLE_MGR         = 0x50;
    constexpr uintptr_t OFF_SPECIAL_BADGE_STATE              = 0xA8;

    constexpr uintptr_t OFF_BATTLE_CAMERA_MGR                = 0x48;
    constexpr uintptr_t OFF_BATTLE_CAMERA_DRAW_RECT          = 0x74;
    constexpr uintptr_t OFF_BATTLE_MGR_IS_FINISH_SCENE    = 0x31;
    constexpr uintptr_t OFF_BATTLE_MGR_IS_PAUSE           = 0x32;
    constexpr uintptr_t OFF_BATTLE_MGR_FLAG               = 0x68;
    constexpr uintptr_t OFF_BATTLE_MGR_BADGE_LIST         = 0x110;
    constexpr uintptr_t OFF_BATTLE_MGR_PARTNER_BADGE      = 0x118;
    constexpr uintptr_t OFF_BATTLE_MGR_ENEMY_LIST         = 0x130;
    constexpr uintptr_t OFF_BATTLE_MGR_OBSTACLE_LIST      = 0x138;
    constexpr uintptr_t OFF_BATTLE_MGR_BOSS_LIST          = 0x140;
    constexpr uintptr_t OFF_BATTLE_MGR_IS_POST_PROCESSING = 0x1B1;
    constexpr uintptr_t OFF_BADGE_PARAM                      = 0x28;
    constexpr uintptr_t OFF_BADGE_INDEX                      = 0x38;
    constexpr uintptr_t OFF_BADGE_SLOT                       = 0x44;
    constexpr uintptr_t OFF_BADGEDATA_PSYCHICS_ID            = 0x24;
    constexpr uintptr_t OFF_BADGEDATA_TRIGGER                = 0x38;
    constexpr uintptr_t OFF_ARRAYLIST_SIZE                   = 0x10;
    constexpr uintptr_t OFF_ARRAYLIST_ITEMS                  = 0x18;
    constexpr uintptr_t OFF_BATTLE_OBJ_HEIGHT                = 0x60;
    constexpr uintptr_t OFF_BATTLE_OBJ_HP                    = 0x88;
    constexpr uintptr_t OFF_BATTLE_OBJ_POS_X                 = 0xD4;
    constexpr uintptr_t OFF_BATTLE_OBJ_POS_Y                 = 0xD8;
    constexpr uintptr_t OFF_BATTLE_OBJ_Z_OFFSET              = 0xDC;

    constexpr uintptr_t OFF_IL2CPP_ARRAY_LEN                 = 0x18;
    constexpr uintptr_t OFF_IL2CPP_ARRAY_DATA                = 0x20;

    // SamplingInput enums
    constexpr int32_t INPUT_MODE_FIELD  = 0;
    constexpr int32_t INPUT_MODE_BATTLE = 1;
    constexpr int32_t CONTROLL_TYPE_SENSOR = 1;
    constexpr int32_t CONTROLL_STYLE_BUTTON = 2;
    constexpr int32_t SE_FUSION_START = 0x2E3;

    // Verified Il2CppString* slot addresses from il2cpp_dump/stringliteral.json
    constexpr ptrdiff_t RVA_STRLIT_FIRE1         = 0x29CCA98; // "Fire1"
    constexpr ptrdiff_t RVA_STRLIT_POINTER_RESET = 0x29CCAB8; // "PointerReset"
    constexpr ptrdiff_t RVA_STRLIT_R             = 0x29CCB28; // "R"
    constexpr ptrdiff_t RVA_STRLIT_ZR            = 0x29CCB30; // "ZR"

    // Virtual cursor tuning
    constexpr float STICK_DEADZONE   = 0.15f;
    constexpr float CURSOR_SPEED     = 900.0f;
    constexpr float CURSOR_HALF_W    = 640.0f;
    constexpr float CURSOR_HALF_H    = 360.0f;
    // shortcut: lookahead thresholds tuned for native Move/Slide; adjust distance after playtesting
    constexpr float BATTLE_STICK_LOOKAHEAD = 80.0f;
    constexpr float BATTLE_DASH_LOOKAHEAD  = 280.0f;

    // Cached runtime pointers
    void* gPadController   = nullptr;
    void* gAppInput        = nullptr;
    bool  gBindingsApplied = false;
    uint64_t gPrevBattleBtns = 0;
    bool  gPrevFusionChord = false;
    bool  gLockOn          = false;
    void* gLockedEnemy     = nullptr;
    bool  gPrevLockBtn     = false;
    bool  gLockCycleLatch  = false;
    uint64_t gPrevLockDpad = 0;

    // Phase C1: per-pin gesture synthesis. A slot button resolves the equipped
    // BattleBadge, replays its native gesture through SwitchPointer/Fire1 and
    // filters BattleBadge$$IsBoot so only that badge can boot.
    constexpr bool kDebugLog = false;
    enum class Gesture : uint8_t { None, Tap, Repeat, Slash, NekuSlash, SlashUp, SlashDown, SlashSide, Drag, Rub, Hold, Circle, BadgeTouch };
    struct SlotMacro {
        Gesture g = Gesture::None;
        int32_t frame = 0;
        void* badge = nullptr;
        void* targetObj = nullptr;
        Vec2 target{};
        Vec2 origin{};
        Vec2 anchor{};
        uint64_t sustainBtn = 0;
        bool nekuOrigin = false;
        bool hasOrigin = false;
        bool targetIsObstacle = false;
        bool finishing = false;
        int32_t touchPhase = -1; // -1 inactive, 0 held, 1 down, 2 up, 3 released
        int32_t grace = 0;
    };
    SlotMacro gSlot;
    int32_t  gBufSlot   = -2; // -2 empty, -1 partner, 0..5 pin slot
    uint64_t gBufBtn    = 0;
    int32_t  gBufFrames = 0;
    void* gLoggedBadgeList = nullptr;
    bool gInStrapSettingExit = false;

    // Function pointer typedefs
    using AddDictFn            = void (*)(void* dict, void* keyword, uint64_t button, const void* methodInfo);
    using IsContainsPlayerFn   = bool (*)(void* pad, int32_t playerId, const void* methodInfo);
    using IsHandheldConnectFn  = bool (*)(void* pad, const void* methodInfo);
    using SetUseControllerFn   = void (*)(void* pad, int32_t padId, const void* methodInfo);
    using GetUnitPadFn         = void* (*)(void* pad, int32_t padId, const void* methodInfo);
    using GetAnalogStickPosFn  = Vec2 (*)(void* pad, int32_t playerId, int32_t stickIndex, const void* methodInfo);
    using SetControllStyleFn   = void (*)(void* appInput, int32_t style, const void* methodInfo);
    using UpdateSysPtrDrawFn   = void (*)(void* appInput, const void* methodInfo);
    using UpdatePtrDrawFn      = void (*)(void* appInput, const void* methodInfo);
    using GetDeltaTimeFn       = float (*)(const void* methodInfo);
    using GetBattleCameraFn    = void* (*)(void* dummyNull, const void* methodInfo);
    using GetBattlePlayerFn    = void* (*)(void* dummyNull, const void* methodInfo);
    using StartPartnerBattleFn = bool (*)(void* battleMgr, int32_t badgeLevel, const void* methodInfo);
    using BattlePlaySEFn       = void* (*)(void* dummyNull, int32_t seLabel, const void* methodInfo);
    using IsCheckCatchObjFn    = bool (*)(void* dummyNull, void* obj, int32_t priority, const void* methodInfo);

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

    inline void* LoadStringLiteral(ptrdiff_t rva) {
        return *reinterpret_cast<void**>(exl::util::modules::GetTargetOffset(rva));
    }

    inline Vec3* GetCursorSlot(void* switchPtr, uint32_t sensorIndex) {
        uintptr_t cursorArr = Field<uintptr_t>(switchPtr, OFF_SWITCH_PTR_CURSOR_ARR);
        if (cursorArr == 0 || sensorIndex >= Field<uint32_t>(cursorArr, OFF_IL2CPP_ARRAY_LEN)) {
            return nullptr;
        }
        return reinterpret_cast<Vec3*>(
            cursorArr + OFF_IL2CPP_ARRAY_DATA + static_cast<uintptr_t>(sensorIndex) * sizeof(Vec3)
        );
    }

    inline bool ApplyDefaultBindingsToDict(void* dict) {
        void* fire1 = LoadStringLiteral(RVA_STRLIT_FIRE1);
        void* reset = LoadStringLiteral(RVA_STRLIT_POINTER_RESET);
        if (dict == nullptr || fire1 == nullptr || reset == nullptr) {
            return false;
        }
        auto addDict = TargetFn<AddDictFn>(RVA_NPAD_BUTTON_DICT_ADD);
        addDict(dict, fire1, NPAD_BTN_ZR,      nullptr);
        addDict(dict, fire1, NPAD_BTN_R,       nullptr);
        addDict(dict, fire1, NPAD_BTN_A,       nullptr);
        addDict(dict, reset, NPAD_BTN_STICK_R, nullptr);
        return true;
    }

    // IL2CPP initializes StringLiteral_5524 ("Fire1") and StringLiteral_5528
    // ("PointerReset") lazily on first SwitchPointer$$Update tick. Re-apply
    // bindings once those slots are populated.
    inline void EnsureBindingsApplied() {
        if (gBindingsApplied || gPadController == nullptr ||
            LoadStringLiteral(RVA_STRLIT_FIRE1) == nullptr ||
            LoadStringLiteral(RVA_STRLIT_POINTER_RESET) == nullptr) {
            return;
        }
        auto getUnitPad = TargetFn<GetUnitPadFn>(RVA_NPAD_CONTROLLER_GET_UNIT_PAD);
        bool appliedAny = false;
        for (int32_t id : {NPAD_ID_NO1, NPAD_ID_HANDHELD}) {
            void* unit = getUnitPad(gPadController, id, nullptr);
            if (unit != nullptr &&
                ApplyDefaultBindingsToDict(Field<void*>(unit, OFF_NPAD_UNIT_BUTTON_DICT))) {
                appliedAny = true;
            }
        }
        if (appliedAny) {
            gBindingsApplied = true;
        }
    }

    inline Vec2 ReadNormalizedStick(void* pad, int32_t playerId, int32_t stickIndex) {
        Vec2 raw = TargetFn<GetAnalogStickPosFn>(RVA_NPAD_CONTROLLER_GET_ANALOG_STICK_POS)(
            pad, playerId, stickIndex, nullptr
        );
        float nx = std::clamp(raw.x / 32767.0f, -1.0f, 1.0f);
        float ny = std::clamp(raw.y / 32767.0f, -1.0f, 1.0f);
        if (std::fabs(nx) < STICK_DEADZONE) nx = 0.0f;
        if (std::fabs(ny) < STICK_DEADZONE) ny = 0.0f;
        return {nx, ny};
    }

    inline uint64_t ReadHeldButtons(uint64_t mask) {
        if (gPadController == nullptr) {
            return 0;
        }
        uint64_t held = 0;
        auto getUnitPad = TargetFn<GetUnitPadFn>(RVA_NPAD_CONTROLLER_GET_UNIT_PAD);
        for (int32_t id : {NPAD_ID_NO1, NPAD_ID_HANDHELD}) {
            void* unit = getUnitPad(gPadController, id, nullptr);
            if (unit != nullptr) {
                held |= Field<uint64_t>(unit, OFF_NPAD_UNIT_STATE_BUTTONS) & mask;
            }
        }
        return held;
    }

    inline bool IsButtonHeld(uint64_t buttonMask) {
        return ReadHeldButtons(buttonMask) != 0;
    }

    inline bool InBattle() {
        return gAppInput != nullptr &&
               Field<int32_t>(gAppInput, OFF_APP_INPUT_INPUT_MODE) == INPUT_MODE_BATTLE;
    }

    inline bool IsDashHeld() {
        return IsButtonHeld(NPAD_BTN_B | NPAD_BTN_ZL) ||
               (IsButtonHeld(NPAD_BTN_L) && !IsButtonHeld(NPAD_BTN_R));
    }

    inline bool ProjectBattleObjUV(void* cam, void* obj, float& u, float& v) {
        if (cam == nullptr || obj == nullptr) {
            return false;
        }
        float rx = Field<float>(cam, OFF_BATTLE_CAMERA_DRAW_RECT + 0x00);
        float ry = Field<float>(cam, OFF_BATTLE_CAMERA_DRAW_RECT + 0x04);
        float rw = Field<float>(cam, OFF_BATTLE_CAMERA_DRAW_RECT + 0x08);
        float rh = Field<float>(cam, OFF_BATTLE_CAMERA_DRAW_RECT + 0x0C);
        if (rw <= 1.0f || rh <= 1.0f) {
            return false;
        }
        float ex = Field<float>(obj, OFF_BATTLE_OBJ_POS_X);
        float ey = Field<float>(obj, OFF_BATTLE_OBJ_POS_Y)
                 - Field<float>(obj, OFF_BATTLE_OBJ_HEIGHT) * 0.5f
                 - Field<float>(obj, OFF_BATTLE_OBJ_Z_OFFSET);
        u = (ex - rx) / rw;
        v = (ey - ry) / rh;
        return true;
    }

    inline bool IsOnScreen(void* cam, void* obj) {
        float u = 0.0f, v = 0.0f;
        return ProjectBattleObjUV(cam, obj, u, v) &&
               u >= 0.02f && u <= 0.98f && v >= 0.02f && v <= 0.98f;
    }

    inline bool ProjectBattleObjToCursor(void* cam, void* obj, Vec2& out) {
        float u = 0.0f, v = 0.0f;
        if (!ProjectBattleObjUV(cam, obj, u, v)) {
            return false;
        }
        out.x = std::clamp((u - 0.5f) * (2.0f * CURSOR_HALF_W), -CURSOR_HALF_W, CURSOR_HALF_W);
        out.y = std::clamp((0.5f - v) * (2.0f * CURSOR_HALF_H), -CURSOR_HALF_H, CURSOR_HALF_H);
        return true;
    }

    template <typename F>
    inline void ForEachArrayList(void* list, F fn) {
        if (list == nullptr) {
            return;
        }
        int32_t size = Field<int32_t>(list, OFF_ARRAYLIST_SIZE);
        uintptr_t items = Field<uintptr_t>(list, OFF_ARRAYLIST_ITEMS);
        if (size <= 0 || items == 0) {
            return;
        }
        uint32_t n = std::min<uint32_t>(static_cast<uint32_t>(size), Field<uint32_t>(items, OFF_IL2CPP_ARRAY_LEN));
        for (uint32_t i = 0; i < n; ++i) {
            fn(static_cast<int32_t>(i),
               Field<void*>(items, OFF_IL2CPP_ARRAY_DATA + static_cast<uintptr_t>(i) * sizeof(void*)));
        }
    }

    inline void* GetBattleMgr() {
        void* cam = TargetFn<GetBattleCameraFn>(RVA_BATTLE_CAMERA_GET)(nullptr, nullptr);
        return cam != nullptr ? Field<void*>(cam, OFF_BATTLE_CAMERA_MGR) : nullptr;
    }

    inline bool InActiveCombat() {
        if (!InBattle()) {
            return false;
        }
        void* mgr = GetBattleMgr();
        if (mgr == nullptr) {
            return false;
        }
        return (Field<uint32_t>(mgr, OFF_BATTLE_MGR_FLAG) & 6u) == 0 &&
               Field<uint8_t>(mgr, OFF_BATTLE_MGR_IS_PAUSE) == 0 &&
               Field<uint8_t>(mgr, OFF_BATTLE_MGR_IS_FINISH_SCENE) == 0 &&
               Field<uint8_t>(mgr, OFF_BATTLE_MGR_IS_POST_PROCESSING) == 0;
    }

    template <typename F>
    inline void ForEachCombatant(void* mgr, F fn) {
        ForEachArrayList(Field<void*>(mgr, OFF_BATTLE_MGR_ENEMY_LIST), fn);
        ForEachArrayList(Field<void*>(mgr, OFF_BATTLE_MGR_BOSS_LIST), fn);
    }

    inline bool UpdateEnemyLockOn(Vec3* cursor, Vec2 rstick) {
        if (!InBattle()) {
            gLockOn = false;
            gLockedEnemy = nullptr;
            gPrevLockBtn = false;
            gLockCycleLatch = false;
            gPrevLockDpad = 0;
            return false;
        }
        if (!InActiveCombat()) {
            return false;
        }

        bool lockHeld = IsButtonHeld(NPAD_BTN_STICK_R);
        if (lockHeld && !gPrevLockBtn) {
            gLockOn = !gLockOn;
            if (!gLockOn) {
                gLockedEnemy = nullptr;
            }
        }
        gPrevLockBtn = lockHeld;

        if (!gLockOn) {
            return false;
        }

        // shortcut: projects locked enemy via CameraDrawRect and reuses the pointer cursor as the reticle
        void* cam = TargetFn<GetBattleCameraFn>(RVA_BATTLE_CAMERA_GET)(nullptr, nullptr);
        if (cam == nullptr) {
            return false;
        }
        void* mgr = Field<void*>(cam, OFF_BATTLE_CAMERA_MGR);
        if (mgr == nullptr) {
            return false;
        }

        void* alive[32];
        int32_t aliveCount = 0;
        ForEachCombatant(mgr, [&](int32_t, void* enemy) {
            if (aliveCount < 32 && enemy != nullptr &&
                Field<int32_t>(enemy, OFF_BATTLE_OBJ_HP) > 0 &&
                IsOnScreen(cam, enemy) &&
                std::find(alive, alive + aliveCount, enemy) == alive + aliveCount) {
                alive[aliveCount++] = enemy;
            }
        });
        if (aliveCount == 0) {
            gLockedEnemy = nullptr;
            return false;
        }

        int32_t idx = 0;
        for (int32_t i = 0; i < aliveCount; ++i) {
            if (alive[i] == gLockedEnemy) {
                idx = i;
                break;
            }
        }

        uint64_t dpadCur = ReadHeldButtons(NPAD_BTN_DPAD_LEFT | NPAD_BTN_DPAD_RIGHT);
        uint64_t dpadPressed = dpadCur & ~gPrevLockDpad;
        gPrevLockDpad = dpadCur;
        if ((dpadPressed & NPAD_BTN_DPAD_RIGHT) != 0) {
            idx = (idx + 1) % aliveCount;
        } else if ((dpadPressed & NPAD_BTN_DPAD_LEFT) != 0) {
            idx = (idx + aliveCount - 1) % aliveCount;
        } else if (std::fabs(rstick.x) > 0.6f) {
            if (!gLockCycleLatch) {
                idx = (idx + (rstick.x > 0.0f ? 1 : aliveCount - 1)) % aliveCount;
                gLockCycleLatch = true;
            }
        } else if (std::fabs(rstick.x) < 0.25f) {
            gLockCycleLatch = false;
        }

        gLockedEnemy = alive[idx];
        Vec2 proj{};
        if (!ProjectBattleObjToCursor(cam, gLockedEnemy, proj)) {
            return false;
        }
        cursor->x = proj.x;
        cursor->y = proj.y;
        return true;
    }

    constexpr uint64_t kFaceSlotButtons[3] = {
        NPAD_BTN_A, NPAD_BTN_X, NPAD_BTN_Y
    };
    constexpr uint64_t kSlotMask =
        NPAD_BTN_A | NPAD_BTN_X | NPAD_BTN_Y | NPAD_BTN_DPAD_UP;

    // shortcut: gesture inferred from BadgeParam.ePsychicsType suffix (T/S/R/K/D/P/Z); verify in playtest
    constexpr Gesture GestureForPsychicsId(int32_t id) {
        switch (id) {
            case 0: case 22: case 42: case 49:
                return Gesture::Circle;
            case 1: case 3: case 5: case 10: case 36: case 46: case 53: case 71: case 72: case 74: case 76:
                return Gesture::Slash;
            case 8: case 43: case 77:
                return Gesture::SlashUp;
            case 44: case 75:
                return Gesture::SlashDown;
            case 39:
                return Gesture::SlashSide;
            case 2: case 4: case 6: case 11: case 13: case 31: case 34: case 35: case 38:
            case 45: case 48: case 50: case 57: case 64: case 65: case 66: case 67: case 68: case 79:
                return Gesture::Tap;
            case 9: case 14: case 18: case 25: case 40:
                return Gesture::Repeat;
            case 15: case 17: case 26: case 27: case 41: case 54: case 70:
                return Gesture::Rub;
            case 19: case 28: case 29: case 30: case 37: case 47: case 51: case 69:
                return Gesture::Drag;
            case 7: case 12: case 16: case 20: case 21: case 23: case 24: case 32: case 33:
            case 52: case 58: case 59: case 73: case 78:
                return Gesture::Hold;
            case 55: case 56: case 60: case 62: case 63:
                return Gesture::BadgeTouch;
            case 61:
                return Gesture::None;
            default:
                return Gesture::Tap;
        }
    }

    static_assert(GestureForPsychicsId(0) == Gesture::Circle);
    static_assert(GestureForPsychicsId(39) == Gesture::SlashSide);
    static_assert(GestureForPsychicsId(43) == Gesture::SlashUp);
    static_assert(GestureForPsychicsId(61) == Gesture::None);
    static_assert(GestureForPsychicsId(9999) == Gesture::Tap);

    inline Gesture ResolveGesture(int32_t id, int32_t trigger, bool& nekuOrigin) {
        nekuOrigin = false;
        switch (trigger) {
            case 1: return Gesture::BadgeTouch;
            case 2: return (id == 39) ? Gesture::SlashSide : Gesture::NekuSlash;
            case 3: nekuOrigin = true; return Gesture::Hold;
            case 4: nekuOrigin = true; return Gesture::Drag;
            default: break;
        }
        return GestureForPsychicsId(id);
    }

    inline int32_t BadgePsychicsId(void* badge) {
        void* p = Field<void*>(badge, OFF_BADGE_PARAM);
        return p != nullptr ? Field<int32_t>(p, OFF_BADGEDATA_PSYCHICS_ID) : -1;
    }

    inline int32_t BadgeTrigger(void* badge) {
        void* p = Field<void*>(badge, OFF_BADGE_PARAM);
        return p != nullptr ? Field<int32_t>(p, OFF_BADGEDATA_TRIGGER) : -1;
    }

    inline void LogBadgeList(void* mgr) {
        void* list = Field<void*>(mgr, OFF_BATTLE_MGR_BADGE_LIST);
        if (list == gLoggedBadgeList) {
            return;
        }
        gLoggedBadgeList = list;
        if (!kDebugLog || list == nullptr) {
            return;
        }
        ForEachArrayList(list, [](int32_t i, void* b) {
            if (b == nullptr) {
                return;
            }
            Logging.Log("[slot] list[%d] BadgeIndex=%d Slot=%d PsychicsID=%d Trigger=%d",
                        i, Field<int32_t>(b, OFF_BADGE_INDEX), Field<int32_t>(b, OFF_BADGE_SLOT),
                        BadgePsychicsId(b), BadgeTrigger(b));
        });
        if (void* p = Field<void*>(mgr, OFF_BATTLE_MGR_PARTNER_BADGE)) {
            Logging.Log("[slot] partner BadgeIndex=%d Slot=%d PsychicsID=%d Trigger=%d",
                        Field<int32_t>(p, OFF_BADGE_INDEX), Field<int32_t>(p, OFF_BADGE_SLOT),
                        BadgePsychicsId(p), BadgeTrigger(p));
        }
    }

    inline void* FindSlotBadge(void* mgr, int32_t slot) {
        if (slot < 0) {
            return Field<void*>(mgr, OFF_BATTLE_MGR_PARTNER_BADGE);
        }
        void* found = nullptr;
        ForEachArrayList(Field<void*>(mgr, OFF_BATTLE_MGR_BADGE_LIST), [&](int32_t, void* b) {
            if (found == nullptr && b != nullptr && Field<int32_t>(b, OFF_BADGE_INDEX) == slot) {
                found = b;
            }
        });
        return found;
    }

    inline bool EnemyListed(void* mgr, void* obj) {
        bool ok = false;
        ForEachCombatant(mgr, [&](int32_t, void* e) {
            if (e == obj) {
                ok = true;
            }
        });
        return ok && Field<int32_t>(obj, OFF_BATTLE_OBJ_HP) > 0;
    }

    inline bool ObstacleListed(void* mgr, void* obj) {
        bool ok = false;
        ForEachArrayList(Field<void*>(mgr, OFF_BATTLE_MGR_OBSTACLE_LIST), [&](int32_t, void* o) {
            if (o == obj) {
                ok = true;
            }
        });
        return ok;
    }

    template <typename Visit, typename Pred>
    inline void* PickNearestToPlayer(Visit visit, Pred pred) {
        void* player = TargetFn<GetBattlePlayerFn>(RVA_BATTLE_PLAYER_GET)(nullptr, nullptr);
        if (player == nullptr) {
            return nullptr;
        }
        float px = Field<float>(player, OFF_BATTLE_OBJ_POS_X);
        float py = Field<float>(player, OFF_BATTLE_OBJ_POS_Y);
        void* best = nullptr;
        float bestD = 1e30f;
        visit([&](int32_t, void* o) {
            if (o == nullptr || !pred(o)) {
                return;
            }
            float dx = Field<float>(o, OFF_BATTLE_OBJ_POS_X) - px;
            float dy = Field<float>(o, OFF_BATTLE_OBJ_POS_Y) - py;
            float d = dx * dx + dy * dy;
            if (d < bestD) {
                bestD = d;
                best = o;
            }
        });
        return best;
    }

    inline void* PickNearestObstacle(void* mgr) {
        void* cam = TargetFn<GetBattleCameraFn>(RVA_BATTLE_CAMERA_GET)(nullptr, nullptr);
        auto isCatchable = TargetFn<IsCheckCatchObjFn>(RVA_PSYCHIC_IS_CHECK_CATCH_OBJ);
        return PickNearestToPlayer(
            [&](auto fn) { ForEachArrayList(Field<void*>(mgr, OFF_BATTLE_MGR_OBSTACLE_LIST), fn); },
            [&](void* o) { return IsOnScreen(cam, o) && isCatchable(nullptr, o, 6, nullptr); }
        );
    }

    inline void* PickTargetObj(void* mgr) {
        void* cam = TargetFn<GetBattleCameraFn>(RVA_BATTLE_CAMERA_GET)(nullptr, nullptr);
        if (gLockOn && gLockedEnemy != nullptr && EnemyListed(mgr, gLockedEnemy) && IsOnScreen(cam, gLockedEnemy)) {
            return gLockedEnemy;
        }
        return PickNearestToPlayer(
            [&](auto fn) { ForEachCombatant(mgr, fn); },
            [&](void* e) { return Field<int32_t>(e, OFF_BATTLE_OBJ_HP) > 0 && IsOnScreen(cam, e); }
        );
    }

    inline void SetCur(Vec3* cursor, float x, float y) {
        cursor->x = std::clamp(x, -CURSOR_HALF_W, CURSOR_HALF_W);
        cursor->y = std::clamp(y, -CURSOR_HALF_H, CURSOR_HALF_H);
    }

    inline bool StartSlotMacro(Vec3* cursor, void* mgr, int32_t slot, uint64_t btn) {
        void* badge = FindSlotBadge(mgr, slot);
        if (badge == nullptr) {
            return false;
        }
        int32_t id = BadgePsychicsId(badge);
        int32_t trig = BadgeTrigger(badge);
        bool nekuOrigin = false;
        Gesture g = ResolveGesture(id, trig, nekuOrigin);
        if (g == Gesture::None) {
            return false;
        }
        SlotMacro m{};
        m.g = g;
        m.badge = badge;
        m.nekuOrigin = nekuOrigin;
        m.sustainBtn = btn;
        m.anchor = {cursor->x, cursor->y};
        bool isTeleport = (id == 34 || id == 35);
        bool isHandShot = (id == 4 || id == 6 || id == 7 || id == 58 || id == 59 || id == 73);
        void* tkObs = nullptr;
        if (id == 45 || id == 46) {
            void* obs = PickNearestObstacle(mgr);
            if (obs != nullptr) {
                m.targetObj = obs;
                m.targetIsObstacle = true;
            } else {
                m.targetObj = PickTargetObj(mgr);
            }
        } else if (id == 47) {
            tkObs = PickNearestObstacle(mgr);
            m.targetObj = PickTargetObj(mgr);
        } else if (!isTeleport || gLockOn) {
            m.targetObj = PickTargetObj(mgr);
        }
        m.target = m.anchor;
        void* cam = TargetFn<GetBattleCameraFn>(RVA_BATTLE_CAMERA_GET)(nullptr, nullptr);
        if (tkObs != nullptr && ProjectBattleObjToCursor(cam, tkObs, m.origin)) {
            m.hasOrigin = true;
        }
        if (m.targetObj != nullptr) {
            ProjectBattleObjToCursor(cam, m.targetObj, m.target);
        }
        if ((isTeleport || isHandShot) && m.targetObj != nullptr) {
            void* player = TargetFn<GetBattlePlayerFn>(RVA_BATTLE_PLAYER_GET)(nullptr, nullptr);
            Vec2 neku{};
            if (ProjectBattleObjToCursor(cam, player, neku)) {
                float dx = m.target.x - neku.x;
                float dy = m.target.y - neku.y;
                float dist = std::sqrt(dx * dx + dy * dy);
                if (dist > 1.0f) {
                    // Teleport needs empty space (pull 110px back); hand shots need to clear +/-72px spawn offset.
                    float newDist = isTeleport ? std::max(dist - 110.0f, 0.0f) : std::max(dist, 260.0f);
                    m.target.x = std::clamp(neku.x + (dx / dist) * newDist, -CURSOR_HALF_W, CURSOR_HALF_W);
                    m.target.y = std::clamp(neku.y + (dy / dist) * newDist, -CURSOR_HALF_H, CURSOR_HALF_H);
                }
            }
        }
        if (kDebugLog) {
            Logging.Log("[slot] press slot=%d id=%d trig=%d gesture=%d enemy=%d",
                        slot, id, trig, static_cast<int>(g), m.targetObj != nullptr ? 1 : 0);
        }
        gSlot = m;
        return true;
    }

    inline bool StepSlotMacro(Vec3* cursor, void* mgr) {
        SlotMacro& m = gSlot;
        if (m.finishing) {
            m.touchPhase = 3;
            SetCur(cursor, m.anchor.x, m.anchor.y);
            if (--m.grace <= 0) {
                m = SlotMacro{};
                return false;
            }
            return true;
        }

        void* cam = TargetFn<GetBattleCameraFn>(RVA_BATTLE_CAMERA_GET)(nullptr, nullptr);
        void* player = TargetFn<GetBattlePlayerFn>(RVA_BATTLE_PLAYER_GET)(nullptr, nullptr);
        if ((m.g == Gesture::Drag || m.g == Gesture::Rub) && m.targetObj != nullptr &&
            (m.targetIsObstacle ? ObstacleListed(mgr, m.targetObj) : EnemyListed(mgr, m.targetObj))) {
            ProjectBattleObjToCursor(cam, m.targetObj, m.target);
        }
        Vec2 neku{m.anchor};
        if (!ProjectBattleObjToCursor(cam, player, neku)) {
            neku = {m.target.x - 100.0f, m.target.y};
        }
        float dx = m.target.x - neku.x;
        float dy = m.target.y - neku.y;
        float dist = std::sqrt(dx * dx + dy * dy);
        float ux = (dist > 1.0f) ? (dx / dist) : 1.0f;
        float uy = (dist > 1.0f) ? (dy / dist) : 0.0f;

        const int32_t f = m.frame;
        const bool held = IsButtonHeld(m.sustainBtn);
        const bool capped = f >= 600;
        constexpr float kTwoPi = 6.2831853f;
        bool done = false;
        float px = m.anchor.x;
        float py = m.anchor.y;
        int32_t phase = 0;

        switch (m.g) {
            case Gesture::Tap:
            case Gesture::BadgeTouch:
                px = m.target.x; py = m.target.y;
                if (f == 0) phase = 1; else if (f < 3) phase = 0; else { phase = 2; done = true; }
                break;
            case Gesture::Repeat: {
                px = m.target.x; py = m.target.y;
                int32_t c = f % 4;
                if (c == 0 && f >= 20 && (!held || capped)) {
                    phase = 3; // already released; finish on this frame
                    done = true;
                } else {
                    phase = (c == 0) ? 1 : (c == 1) ? 0 : (c == 2) ? 2 : 3;
                }
                break;
            }
            case Gesture::Slash:
            case Gesture::NekuSlash:
            case Gesture::SlashUp:
            case Gesture::SlashDown:
            case Gesture::SlashSide: {
                float sx, sy, ex, ey;
                if (m.g == Gesture::Slash) {
                    sx = m.target.x - ux * 180.0f; sy = m.target.y - uy * 180.0f;
                    ex = m.target.x + ux * 180.0f; ey = m.target.y + uy * 180.0f;
                } else if (m.g == Gesture::SlashUp) {
                    sx = m.target.x; sy = m.target.y - 180.0f;
                    ex = m.target.x; ey = m.target.y + 180.0f;
                } else if (m.g == Gesture::SlashDown) {
                    sx = m.target.x; sy = m.target.y + 180.0f;
                    ex = m.target.x; ey = m.target.y - 180.0f;
                } else if (m.g == Gesture::SlashSide) {
                    float dirX = (m.target.x >= neku.x) ? 1.0f : -1.0f;
                    sx = neku.x; sy = neku.y;
                    ex = neku.x + dirX * 260.0f; ey = neku.y;
                } else {
                    float len = std::max(dist + 140.0f, 260.0f);
                    sx = neku.x; sy = neku.y;
                    ex = neku.x + ux * len; ey = neku.y + uy * len;
                }
                if (f == 0) { phase = 1; px = sx; py = sy; }
                else if (f < 4) { phase = 0; float t = static_cast<float>(f) / 3.0f; px = sx + (ex - sx) * t; py = sy + (ey - sy) * t; }
                else { phase = 2; px = ex; py = ey; done = true; }
                break;
            }
            case Gesture::Rub: {
                float off = ((f & 1) == 0) ? -65.0f : 65.0f;
                px = m.target.x + off; py = m.target.y;
                if (f == 0) phase = 1;
                else if (f < 36 || (held && !capped)) phase = 0;
                else { phase = 2; done = true; }
                break;
            }
            case Gesture::Hold:
                px = m.nekuOrigin ? neku.x : m.target.x;
                py = m.nekuOrigin ? neku.y : m.target.y;
                if (f == 0) phase = 1;
                else if (f < 45 || (held && !capped)) phase = 0;
                else { phase = 2; done = true; }
                break;
            case Gesture::Drag: {
                if (m.hasOrigin) {
                    // Hold DRAG on the obstacle first so PsychokinesisD sees curObj == trigObj == obstacle.
                    if (f == 0) {
                        phase = 1; px = m.origin.x; py = m.origin.y;
                    } else if (f <= 10) {
                        phase = 0; px = m.origin.x + (((f & 1) == 0) ? -14.0f : 14.0f); py = m.origin.y;
                    } else if (f <= 22) {
                        float t = static_cast<float>(f - 10) / 12.0f;
                        phase = 0;
                        px = m.origin.x + (m.target.x - m.origin.x) * t;
                        py = m.origin.y + (m.target.y - m.origin.y) * t;
                    } else if (held && !capped) {
                        phase = 0; px = m.target.x; py = m.target.y;
                    } else {
                        phase = 2; px = m.target.x; py = m.target.y; done = true;
                    }
                    break;
                }
                float sx = m.nekuOrigin ? neku.x : m.target.x - ux * 80.0f;
                float sy = m.nekuOrigin ? neku.y : m.target.y - uy * 80.0f;
                if (f <= 8) {
                    float t = static_cast<float>(f) / 8.0f;
                    px = sx + (m.target.x - sx) * t; py = sy + (m.target.y - sy) * t;
                } else {
                    float a = kTwoPi * static_cast<float>(f - 8) / 30.0f;
                    px = m.target.x + 30.0f * std::cos(a); py = m.target.y + 30.0f * std::sin(a);
                }
                if (f == 0) phase = 1;
                else if (f < 20 || (held && !capped)) phase = 0;
                else { phase = 2; done = true; }
                break;
            }
            case Gesture::Circle: {
                float a = kTwoPi * static_cast<float>(f) / 24.0f;
                px = m.target.x + 70.0f * std::cos(a); py = m.target.y + 70.0f * std::sin(a);
                if (f == 0) phase = 1;
                else if (f < 29) phase = 0;
                else { phase = 2; done = true; }
                break;
            }
            default:
                done = true;
                phase = 2;
                break;
        }

        m.touchPhase = phase;
        SetCur(cursor, px, py);
        ++m.frame;
        if (done) {
            m.finishing = true;
            m.grace = (m.g == Gesture::Slash || m.g == Gesture::NekuSlash ||
                       m.g == Gesture::SlashUp || m.g == Gesture::SlashDown ||
                       m.g == Gesture::SlashSide) ? 3 : 8;
        }
        return true;
    }

    inline bool UpdateSlotDispatch(Vec3* cursor) {
        if (!InActiveCombat()) {
            gSlot = SlotMacro{};
            gPrevBattleBtns = 0;
            gBufSlot = -2;
            gBufBtn = 0;
            gBufFrames = 0;
            return false;
        }
        void* mgr = GetBattleMgr();
        if (mgr == nullptr) {
            return false;
        }
        LogBadgeList(mgr);

        uint64_t cur = ReadHeldButtons(kSlotMask);
        uint64_t pressed = cur & ~gPrevBattleBtns;
        gPrevBattleBtns = cur;

        int32_t reqSlot = -2;
        uint64_t reqBtn = 0;
        int32_t offset = IsButtonHeld(NPAD_BTN_R) ? 3 : 0;
        for (int32_t i = 0; i < 3; ++i) {
            if ((pressed & kFaceSlotButtons[i]) != 0) {
                reqSlot = i + offset;
                reqBtn = kFaceSlotButtons[i];
                break;
            }
        }
        if (reqSlot == -2 && (pressed & NPAD_BTN_DPAD_UP) != 0) {
            reqSlot = -1;
            reqBtn = NPAD_BTN_DPAD_UP;
        }

        if (gSlot.touchPhase >= 0) {
            if (reqSlot != -2) {
                gBufSlot = reqSlot;
                gBufBtn = reqBtn;
                gBufFrames = 15;
            } else if (gBufFrames > 0 && --gBufFrames == 0) {
                gBufSlot = -2;
            }
            return StepSlotMacro(cursor, mgr);
        }

        if (reqSlot == -2 && gBufSlot != -2) {
            reqSlot = gBufSlot;
            reqBtn = gBufBtn;
        }
        gBufSlot = -2;
        gBufFrames = 0;
        if (reqSlot == -2 || !StartSlotMacro(cursor, mgr, reqSlot, reqBtn)) {
            return false;
        }
        return StepSlotMacro(cursor, mgr);
    }

    inline void SetBattleStickTarget(uintptr_t playerBase, Vec2 stick) {
        float px = Field<float>(playerBase, OFF_BATTLE_OBJ_POS_X);
        float py = Field<float>(playerBase, OFF_BATTLE_OBJ_POS_Y);
        float dx = stick.x;
        float dy = -stick.y;
        float lookahead = BATTLE_STICK_LOOKAHEAD;
        if (IsDashHeld()) {
            float len = std::sqrt(dx * dx + dy * dy);
            dx /= len;
            dy /= len;
            lookahead = BATTLE_DASH_LOOKAHEAD;
        }
        Field<float>(playerBase, OFF_BATTLE_PLAYER_DRAG_MOVE_POS_X) = px + dx * lookahead;
        Field<float>(playerBase, OFF_BATTLE_PLAYER_DRAG_MOVE_POS_Y) = py + dy * lookahead;
    }

    inline bool InterceptFire1(void* keyword, int32_t matchPhase, bool& out) {
        if (keyword == nullptr) {
            return false;
        }
        if (keyword == LoadStringLiteral(RVA_STRLIT_FIRE1)) {
            if (gSlot.touchPhase >= 0) {
                out = (gSlot.touchPhase == matchPhase);
                return true;
            }
            if (InActiveCombat()) {
                out = false;
                return true;
            }
            return false;
        }
        if (InActiveCombat() &&
            (keyword == LoadStringLiteral(RVA_STRLIT_R) ||
             keyword == LoadStringLiteral(RVA_STRLIT_ZR))) {
            out = false;
            return true;
        }
        return false;
    }

} // namespace

// Force mSupportedStyles = 0x1F after NPadController constructor sets 0x1A.
HOOK_DEFINE_TRAMPOLINE(NPadControllerCtorHook) {
    static void Callback(void* self, const void* methodInfo) {
        Orig(self, methodInfo);
        if (self != nullptr) {
            gPadController = self;
            Field<uint32_t>(self, OFF_NPAD_CONTROLLER_SUPPORTED_STYLES) = NPAD_STYLE_ALL;
        }
    }
};

// Always keep FullKey | Handheld | JoyDual | JoyLeft | JoyRight enabled.
HOOK_DEFINE_TRAMPOLINE(NPadControllerSetSupportedStyleSetHook) {
    static void Callback(void* self, uint32_t style, const void* methodInfo) {
        Orig(self, style | NPAD_STYLE_ALL, methodInfo);
    }
};

// Report at least 1 SixAxis sensor for any valid controller style so
// SwitchPointer$$Update spawns the cursor and polls "Fire1" even without gyro.
HOOK_DEFINE_TRAMPOLINE(NPadUnitGetSixAxisCountHook) {
    static int32_t Callback(void* self, const void* methodInfo) {
        int32_t count = Orig(self, methodInfo);
        if (count == 0 && self != nullptr) {
            auto style = Field<uint32_t>(self, OFF_NPAD_UNIT_STYLE);
            if (style != 0 && style != NPAD_STYLE_INVALID) {
                return 1;
            }
        }
        return count;
    }
};

// Bind virtual touch & reset buttons for FullKey / JoyDual / Handheld styles
// (SetDefaultButtonDict originally only maps "A" -> NpadButton.A).
HOOK_DEFINE_TRAMPOLINE(SetDefaultButtonDictHook) {
    static void Callback(void* self, void* dict, const void* methodInfo) {
        Orig(self, dict, methodInfo);
        if (!ApplyDefaultBindingsToDict(dict)) {
            gBindingsApplied = false;
        }
    }
};

// Ensure Player 0 always has a bound controller and keep virtual pointer mode
// active when no physical touchscreen touch is held.
HOOK_DEFINE_TRAMPOLINE(UpdateControllDeviceHook) {
    static void Callback(void* self, const void* methodInfo) {
        if (self == nullptr) {
            Orig(self, methodInfo);
            return;
        }

        gAppInput = self;
        const auto base = reinterpret_cast<uintptr_t>(self);

        void* pad = Field<void*>(base, OFF_APP_INPUT_PAD_CONTROLLER);
        if (pad != nullptr) {
            gPadController = pad;
            if (!TargetFn<IsContainsPlayerFn>(RVA_NPAD_CONTROLLER_IS_CONTAINS_PLAYER)(pad, 0, nullptr)) {
                int32_t padId = TargetFn<IsHandheldConnectFn>(RVA_NPAD_CONTROLLER_IS_HANDHELD_CONNECT)(pad, nullptr)
                    ? NPAD_ID_HANDHELD
                    : NPAD_ID_NO1;
                TargetFn<SetUseControllerFn>(RVA_NPAD_CONTROLLER_SET_USE_CONTROLLER)(pad, padId, nullptr);
            }
        }

        uintptr_t controllTypeArr = Field<uintptr_t>(base, OFF_APP_INPUT_CONTROLL_TYPE_ARR);
        if (controllTypeArr != 0 && Field<uint32_t>(controllTypeArr, OFF_IL2CPP_ARRAY_LEN) >= 1) {
            Field<int32_t>(controllTypeArr, OFF_IL2CPP_ARRAY_DATA) = CONTROLL_TYPE_SENSOR;
        }

        Orig(self, methodInfo);

        if (Field<int32_t>(base, OFF_APP_INPUT_TOUCH_COUNT) <= 0 &&
            Field<int32_t>(base, OFF_APP_INPUT_CONTROLL_STYLE) != CONTROLL_STYLE_BUTTON) {
            TargetFn<SetControllStyleFn>(RVA_APP_INPUT_SET_CONTROLL_STYLE)(self, CONTROLL_STYLE_BUTTON, nullptr);
            TargetFn<UpdateSysPtrDrawFn>(RVA_APP_INPUT_UPDATE_SYS_PTR_DRAW)(self, nullptr);
            TargetFn<UpdatePtrDrawFn>(RVA_APP_INPUT_UPDATE_PTR_DRAW)(self, nullptr);
        }
    }
};

// Replace gyro-driven cursor update with analog stick cursor control.
// Right Stick always moves the cursor; outside Field/Battle (Home screen,
// Menus, Events, BadgeGame), Left Stick also moves the cursor if Right Stick is idle.
HOOK_DEFINE_REPLACE(SwitchPointerUpdateSensorHook) {
    static void Callback(void* self, void* controller, uint32_t sensorIndex, void* directionState, const void* methodInfo) {
        (void)controller;
        (void)directionState;
        (void)methodInfo;

        if (self == nullptr || gPadController == nullptr) {
            return;
        }

        EnsureBindingsApplied();

        Field<float>(self, OFF_SWITCH_PTR_WARNING_TIMER) = 0.0f;
        Vec3* cursor = GetCursorSlot(self, sensorIndex);
        if (cursor == nullptr) {
            return;
        }

        if (UpdateSlotDispatch(cursor)) {
            return;
        }

        int32_t playerId = Field<int32_t>(self, OFF_SWITCH_PTR_PLAYER_ID);
        Vec2 move = ReadNormalizedStick(gPadController, playerId, 1);
        if (UpdateEnemyLockOn(cursor, move)) {
            return;
        }
        if (move.x == 0.0f && move.y == 0.0f) {
            bool allowLeftStick = true;
            if (gAppInput != nullptr) {
                int32_t inputMode = Field<int32_t>(gAppInput, OFF_APP_INPUT_INPUT_MODE);
                allowLeftStick = (inputMode != INPUT_MODE_FIELD && !InActiveCombat());
            }
            if (allowLeftStick) {
                move = ReadNormalizedStick(gPadController, playerId, 0);
            }
        }

        if (move.x == 0.0f && move.y == 0.0f) {
            return;
        }

        float dt = std::clamp(TargetFn<GetDeltaTimeFn>(RVA_UNITY_TIME_GET_DELTA_TIME)(nullptr), 0.001f, 0.05f);
        cursor->x = std::clamp(cursor->x + move.x * CURSOR_SPEED * dt, -CURSOR_HALF_W, CURSOR_HALF_W);
        cursor->y = std::clamp(cursor->y + move.y * CURSOR_SPEED * dt, -CURSOR_HALF_H, CURSOR_HALF_H);
    }
};

// Recenter mCursor[sensorIndex] cleanly when "PointerReset" (R3) is triggered outside combat.
HOOK_DEFINE_TRAMPOLINE(SwitchPointerResetInternalHook) {
    static void Callback(void* self, uint32_t sensorIndex, bool cursorReset, const void* methodInfo) {
        if (InActiveCombat() && IsButtonHeld(NPAD_BTN_STICK_R)) {
            return;
        }
        Orig(self, sensorIndex, cursorReset, methodInfo);
        if (!cursorReset || self == nullptr) {
            return;
        }
        if (Vec3* cursor = GetCursorSlot(self, sensorIndex)) {
            cursor->x = 0.0f;
            cursor->y = 0.0f;
        }
    }
};

// Allow Left Stick / WASD to initiate battle movement from Idle.
// Skip native touch-drag movement while a slot macro is active or no physical touch is held.
HOOK_DEFINE_TRAMPOLINE(BattlePlayerGetIsBootMoveHook) {
    static bool Callback(void* self, const void* methodInfo) {
        if (gSlot.touchPhase < 0 &&
            gAppInput != nullptr &&
            Field<int32_t>(gAppInput, OFF_APP_INPUT_TOUCH_COUNT) > 0 &&
            Orig(self, methodInfo)) {
            return true;
        }
        if (self == nullptr || gPadController == nullptr ||
            Field<uint8_t>(self, OFF_BATTLE_PLAYER_IS_BIND) != 0 ||
            Field<uint8_t>(self, OFF_BATTLE_PLAYER_IS_DISABLE) != 0) {
            return false;
        }
        Vec2 stick = ReadNormalizedStick(gPadController, 0, 0);
        return (stick.x != 0.0f || stick.y != 0.0f);
    }
};

// Seed DragMovePos from Left Stick / WASD when entering Move state.
HOOK_DEFINE_TRAMPOLINE(BattlePlayerFuncMoveInitHook) {
    static void Callback(void* self, const void* methodInfo) {
        Orig(self, methodInfo);
        if (self == nullptr || gPadController == nullptr) {
            return;
        }
        Vec2 stick = ReadNormalizedStick(gPadController, 0, 0);
        if (stick.x != 0.0f || stick.y != 0.0f) {
            SetBattleStickTarget(reinterpret_cast<uintptr_t>(self), stick);
        }
    }
};

// Drive Neku continuously with Left Stick / WASD while keeping pins usable.
HOOK_DEFINE_TRAMPOLINE(BattlePlayerFuncMoveHook) {
    static void Callback(void* self, const void* methodInfo) {
        if (self == nullptr || gPadController == nullptr) {
            Orig(self, methodInfo);
            return;
        }
        const auto base = reinterpret_cast<uintptr_t>(self);
        Vec2 stick = ReadNormalizedStick(gPadController, 0, 0);
        if (stick.x != 0.0f || stick.y != 0.0f) {
            SetBattleStickTarget(base, stick);
            int32_t& mode = Field<int32_t>(base, OFF_BATTLE_PLAYER_CONTROLL_MODE);
            int32_t prevMode = mode;
            mode = 1; // EControllMode.Move
            Orig(self, methodInfo);
            mode = prevMode;
        } else {
            Orig(self, methodInfo);
        }
    }
};

// Inject synthetic "Fire1" button state while a battle gesture macro runs.
HOOK_DEFINE_TRAMPOLINE(NPadUnitGetButtonHook) {
    static bool Callback(void* self, void* keyword, const void* methodInfo) {
        bool out = false;
        return InterceptFire1(keyword, 0, out) ? out : Orig(self, keyword, methodInfo);
    }
};

HOOK_DEFINE_TRAMPOLINE(NPadUnitGetButtonDownHook) {
    static bool Callback(void* self, void* keyword, const void* methodInfo) {
        bool out = false;
        return InterceptFire1(keyword, 1, out) ? out : Orig(self, keyword, methodInfo);
    }
};

HOOK_DEFINE_TRAMPOLINE(NPadUnitGetButtonUpHook) {
    static bool Callback(void* self, void* keyword, const void* methodInfo) {
        bool out = false;
        return InterceptFire1(keyword, 2, out) ? out : Orig(self, keyword, methodInfo);
    }
};

// Trigger Fusion natively when L + R chord is pressed.
HOOK_DEFINE_TRAMPOLINE(SpecialBadgeUICheckTouchHook) {
    static void Callback(void* self, const void* methodInfo) {
        Orig(self, methodInfo);
        if (self == nullptr || Field<uint8_t>(self, OFF_SPECIAL_BADGE_IS_TOUCH) != 0) {
            return;
        }
        bool chord = IsButtonHeld(NPAD_BTN_L) && IsButtonHeld(NPAD_BTN_R);
        bool trigger = chord && !gPrevFusionChord;
        gPrevFusionChord = chord;
        if (!trigger) {
            return;
        }
        void* mgr = Field<void*>(self, OFF_SPECIAL_BADGE_BATTLE_MGR);
        int32_t lv = Field<int32_t>(self, OFF_SPECIAL_BADGE_STATE);
        if (mgr != nullptr &&
            TargetFn<StartPartnerBattleFn>(RVA_BATTLE_MANAGER_START_PARTNER_BATTLE)(mgr, lv, nullptr)) {
            TargetFn<BattlePlaySEFn>(RVA_BATTLE_PLAY_SE)(nullptr, SE_FUSION_START, nullptr);
            Field<uint8_t>(self, OFF_SPECIAL_BADGE_IS_TOUCH) = 1;
        }
    }
};

// Only the badge selected by a slot button may boot while its gesture macro runs.
HOOK_DEFINE_TRAMPOLINE(BattleBadgeIsBootHook) {
    static bool Callback(void* self, const void* methodInfo) {
        if (gSlot.touchPhase >= 0 && gSlot.badge != nullptr && self != gSlot.badge) {
            return false;
        }
        bool r = Orig(self, methodInfo);
        if (kDebugLog && r && self != nullptr && self == gSlot.badge) {
            Logging.Log("[slot] boot ok id=%d", BadgePsychicsId(self));
        }
        return r;
    }
};

// BadgeTouch pins (heals, etc.) are triggered by tapping the badge icon.
HOOK_DEFINE_TRAMPOLINE(BattleBadgeIsCheckTouchHook) {
    static bool Callback(void* self, const void* methodInfo) {
        if (self != nullptr && gSlot.touchPhase >= 0 && self == gSlot.badge && gSlot.g == Gesture::BadgeTouch) {
            return true;
        }
        return Orig(self, methodInfo);
    }
};

// Skip startup gyro & pointer calibration scenes (UI_GyroSensorCheck -> UI_PointerReset)
// by taking UIStrapSettingLayout$$Exit's native Handheld branch straight to UI_Title.
HOOK_DEFINE_TRAMPOLINE(UIStrapSettingExitHook) {
    static void Callback(void* self, const void* methodInfo) {
        gInStrapSettingExit = true;
        Orig(self, methodInfo);
        gInStrapSettingExit = false;
    }
};

HOOK_DEFINE_TRAMPOLINE(AppInputGetIsHandheldModeHook) {
    static bool Callback(void* dummyNull, const void* methodInfo) {
        if (gInStrapSettingExit) {
            return true;
        }
        return Orig(dummyNull, methodInfo);
    }
};

extern "C" void exl_main(void* x0, void* x1) {
    (void)x0;
    (void)x1;

    exl::hook::Initialize();

    NPadControllerCtorHook::InstallAtOffset(RVA_NPAD_CONTROLLER_CTOR);
    NPadControllerSetSupportedStyleSetHook::InstallAtOffset(RVA_NPAD_CONTROLLER_SET_SUPPORTED_STYLE_SET);
    NPadUnitGetSixAxisCountHook::InstallAtOffset(RVA_NPAD_UNIT_GET_SIX_AXIS_COUNT);
    NPadUnitGetButtonHook::InstallAtOffset(RVA_NPAD_UNIT_GET_BUTTON);
    NPadUnitGetButtonDownHook::InstallAtOffset(RVA_NPAD_UNIT_GET_BUTTON_DOWN);
    NPadUnitGetButtonUpHook::InstallAtOffset(RVA_NPAD_UNIT_GET_BUTTON_UP);
    SetDefaultButtonDictHook::InstallAtOffset(RVA_APP_INPUT_SET_DEFAULT_BUTTON_DICT);
    UpdateControllDeviceHook::InstallAtOffset(RVA_APP_INPUT_UPDATE_CONTROLL_DEVICE);
    SwitchPointerUpdateSensorHook::InstallAtOffset(RVA_SWITCH_POINTER_UPDATE_SENSOR);
    SwitchPointerResetInternalHook::InstallAtOffset(RVA_SWITCH_POINTER_RESET_INTERNAL);
    BattlePlayerGetIsBootMoveHook::InstallAtOffset(RVA_BATTLE_PLAYER_GET_IS_BOOT_MOVE);
    BattlePlayerFuncMoveInitHook::InstallAtOffset(RVA_BATTLE_PLAYER_FUNC_MOVE_INIT);
    BattlePlayerFuncMoveHook::InstallAtOffset(RVA_BATTLE_PLAYER_FUNC_MOVE);
    SpecialBadgeUICheckTouchHook::InstallAtOffset(RVA_SPECIAL_BADGE_UI_CHECK_TOUCH);
    BattleBadgeIsBootHook::InstallAtOffset(RVA_BATTLE_BADGE_IS_BOOT);
    BattleBadgeIsCheckTouchHook::InstallAtOffset(RVA_BATTLE_BADGE_IS_CHECK_TOUCH);
    UIStrapSettingExitHook::InstallAtOffset(RVA_UI_STRAP_SETTING_EXIT);
    AppInputGetIsHandheldModeHook::InstallAtOffset(RVA_APP_INPUT_GET_IS_HANDHELD_MODE);

    static const hud_ui::HudBindings gHudBindings = {
        {
            {hud_ui::BtnIcon::None,           BtnIconFromMask(kFaceSlotButtons[0])},
            {hud_ui::BtnIcon::None,           BtnIconFromMask(kFaceSlotButtons[1])},
            {hud_ui::BtnIcon::None,           BtnIconFromMask(kFaceSlotButtons[2])},
            {BtnIconFromMask(NPAD_BTN_R),     BtnIconFromMask(kFaceSlotButtons[0])},
            {BtnIconFromMask(NPAD_BTN_R),     BtnIconFromMask(kFaceSlotButtons[1])},
            {BtnIconFromMask(NPAD_BTN_R),     BtnIconFromMask(kFaceSlotButtons[2])},
        },
        {hud_ui::BtnIcon::None, BtnIconFromMask(NPAD_BTN_DPAD_UP)},
        BtnIconFromMask(NPAD_BTN_B),
        BtnIconFromMask(NPAD_BTN_STICK_R),
        hud_ui::BtnIcon::DpadLR,
    };
    hud_ui::Install({
        []() { return InActiveCombat(); },
        []() { return IsButtonHeld(NPAD_BTN_R); },
        &gHudBindings,
    });
}

extern "C" NORETURN void exl_exception_entry() {
    EXL_ABORT("Default exception handler called!");
}
