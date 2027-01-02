// Focus Mode (merged) for MHGU Recomp - source reconstructed from focus_mode_merged6_ini.nro
//
// Behaviour (all decoded from the shipped binary, addresses in comments are offsets in that NRO):
//   * Two ways to turn the focus facing on:
//       - "timed"  : press a selected button (L or ZL) -> focus stays on for DurationMs
//       - "hold"   : use a selected button (ZL, ZR, L or R) in Hold or Toggle mode (+ crosshair)
//   * Hold mode behaviour:
//       - "Hold"   : focus is on while the button is held
//       - "Toggle" : press once to turn focus on, press again to turn it off
//   * While focus is on, the local player's facing (+0xFEC) is turned toward the camera yaw with a
//     limited turn rate, only when the player is in a hunt and not busy with another action.
//   * Mod Options (purplelib): separate On/Off + button selection rows for timed and hold focus.
//     Timed and hold cannot use the same button at the same time.
//   * Settings file savedata:/focus_mode_merged.ini (TimedEnabled, TimedButton, HoldEnabled,
//     HoldButton, HoldMode, CrosshairStyle, CrosshairSize, CrosshairColor, CrosshairOpacity, DurationMs), created on first start and rewritten whenever a setting changes.
//
// Not carried over (dead code in the binary): the custom R3 lock-on hook (0x3388 body), the
// "lock hint" icon drawing and the 0x3e6c ZL/R3 remap leftovers.
#include <stdbool.h>
#include <stdint.h>

#define EXPORT __attribute__((visibility("default")))
#define WEAK   __attribute__((weak))

// ---- Forge / ImGui imports
typedef struct { uint32_t w[6]; } Hook;
typedef struct { float x, y; } ImVec2;

Hook  forge_hook_create(void *target, void *detour, void **original);
void *forge_hook_getContext(void);
uint32_t forge_mem_getMainTextAddr(void);
void  forge_log(int level, const char *fmt, ...);

bool  forge_fs_openFile(const char *path, uint32_t mode, uint32_t *handle);
bool  forge_fs_getFileSize(uint32_t handle, int64_t *size);
bool  forge_fs_readFile(uint32_t handle, int64_t offset, void *buffer, uint32_t size);
void  forge_fs_closeFile(uint32_t handle);
bool  forge_fs_mountSaveData(void);
void  forge_fs_unmountSaveData(void);
const char *forge_fs_getSaveDataMountPoint(void);

// Horizon nn::fs save write imports. Weak: some Recomp builds do not export them; then the
// settings file simply cannot be written and the mod keeps working with its defaults.
extern WEAK uint32_t _ZN2nn2fs10DeleteFileEPKc(const char *path);
extern WEAK uint32_t _ZN2nn2fs10CreateFileEPKcx(const char *path, int64_t size);
extern WEAK uint32_t _ZN2nn2fs8OpenFileEPNS0_10FileHandleEPKci(uint32_t *out_handle, const char *path, int mode);
extern WEAK uint32_t _ZN2nn2fs9WriteFileENS0_10FileHandleExPKvjRKNS0_11WriteOptionE(uint32_t handle, int64_t offset, const void *buf, uint32_t size, const uint32_t *opt);
extern WEAK uint32_t _ZN2nn2fs9FlushFileENS0_10FileHandleE(uint32_t handle);
extern WEAK void     _ZN2nn2fs9CloseFileENS0_10FileHandleE(uint32_t handle);
extern WEAK uint32_t _ZN2nn2fs14CommitSaveDataEPKc(const char *mount);

void *igGetIO_Nil(void);
void *igGetForegroundDrawList_Nil(void);
void  ImDrawList_AddRectFilled(void *list, ImVec2 min, ImVec2 max, uint32_t colour, float rounding, int flags);
void  ImDrawList_AddCircle(void *list, ImVec2 centre, float radius, uint32_t colour, int segments, float thickness);
void  ImDrawList_AddCircleFilled(void *list, ImVec2 centre, float radius, uint32_t colour, int segments);
void  ImDrawList_AddTriangleFilled(void *list, ImVec2 a, ImVec2 b, ImVec2 c, uint32_t colour);

// ---- game memory access (addresses are 32-bit guest addresses)
#define P(a)    ((uintptr_t)(uint32_t)(a))
#define LD8(a)  (*(volatile uint8_t  *)P(a))
#define LD16(a) (*(volatile uint16_t *)P(a))
#define LD32(a) (*(volatile uint32_t *)P(a))
#define ST32(a, x) (*(volatile uint32_t *)P(a) = (uint32_t)(x))

// offsets from the main text base
#define OFF_SINGLETON   0x1885B58u   // non-zero when the "who is the local player" getter must be used
#define FN_GET_LOCAL    0x276278u    // returns the local player object
#define OFF_PADCTX      0x2126888u   // pointer to the controller context
#define HK_FRAME        0x3DE064u    // per-frame function (frame counter)
#define HK_UPDATE_A     0x23D80u     // hook 1: camera/player prepare, decides focus per frame
#define HK_UPDATE_B     0x2807A0u    // hook 2: applies the facing to the player
// gunner aim (MHGURecomp runtime/hle/mousecam.c: guest 0x4a1738 = main+0x2A1738; r0 = player, r1 = mode)
#define HK_AIM_TURN     0x2A1738u
#define PL_AIM_PITCH    0x14B8u     // float -100..100 (35 deg down .. 45 deg up), copy at +4
#define PL_AIM_LEAN     0x2714u     // mode 1: s16 angle, +-0x2000
#define PL_POS_Y        0x44u
#define MUZZLE_HEIGHT   140.0f      // estimated height of the weapon above the hunter's feet
// the hunt's pause menu handler (MHGURecomp runtime/hle/input_view.c: guest 0x86eeec = main+0x66EEEC). It runs on
// every update of a hunt EXCEPT while the Start menu (or a screen opened from it) is up.
#define HK_HUNT_MENU    0x66EEECu
#define HK_PADMAP       0x1FEC4u     // hook 3: pad bit mapping (kept as in the binary)
#define HK_LOCKON       0x657338u    // hook 4: pass-through in the binary (R3 lock-on removed), not installed here

// player object fields
#define PL_FACING       0x0FECu      // u16 facing (written as u32 by hook 2)
#define PL_AIM_YAW      0x14A0u      // u16
#define PL_INDEX        0x1054u      // u8
#define PL_LOCAL_FLAGS  0x13CCu      // bit0: belongs to the local player
#define PL_HP           (5056u + 22u)// s16, > 0 while alive
#define PL_SPEED        0x1Cu        // float, turn speed factor
#define PL_HUNT         (0x1000u + 0x3D6u) // s16 > 0 while in a hunt
#define PL_STATE_FLAG   (0x2000u + 1865u)  // u8 bit0
#define PL_PAD_BITS     (0x2000u + 1300u)  // u32 buttons seen by the player
#define PL_ACT_ST       0x2506u      // u16
#define PL_ACT_NO       0x250Au      // u16
#define PL_CAM_PLAYER   2140u        // camera object -> player
#define PL_CAM_YAW      2524u        // camera object -> yaw (u32)

#define PAD_Y   0x010u
#define PAD_L   0x100u
#define PAD_R   0x200u
#define PAD_ZL  0x400u
#define PAD_ZR  0x800u
#define TICKS_PER_MS    19200u       // 19.2 MHz counter

// monster target (offsets and method from hafidzmaulana/MHGURecomp-FocusCamera, MIT; see THIRD_PARTY_LICENSE)
#define OFF_FESTA_CAM   0x184D750u  // pointer to sFestaCamera
#define FN_TARGET_VALID 0x18E50u    // (sfc) -> 1 when the Target Cam monster is usable
#define FN_TARGET_ENEMY 0x18FFCu    // (sfc) -> that monster
#define FN_LOCK_POS     0xC83E4u    // (monster, vec4 out, player, 0, 0) -> lock-on point
#define PL_POS_X        0x40u       // float
#define PL_POS_Z        0x48u       // float

// ---- shared state ---------------------------------------------------------------------
static struct {
    uint32_t base;       // +0   main text base
    uint32_t orig_lock;  // +4
    uint32_t orig_pad;   // +8
    uint32_t p16;        // +16  last player aimed
    uint32_t v20;        // +20  its index
    uint32_t frame24;    // +24  frame counter at last turn
    uint32_t facing28;   // +28  facing we produced last
    uint32_t v32;        // +32
    uint32_t cur36;      // +36  player seen by hook 1
    uint32_t idx40;      // +40
    uint32_t frame44;    // +44  frame counter
    uint32_t cam48;      // +48  camera yaw + 0x8000
    uint32_t orig_b;     // +52
    uint32_t installed;  // +56
    uint32_t orig_a;     // +60
} G;

static struct {
    uint8_t  prev;       // timed button was down last time
    uint8_t  timed_on;   // timed focus running
    uint8_t  off_timed;  // 1 = timed focus disabled
    uint8_t  off_hold;   // 1 = hold focus disabled
    uint8_t  state;      // 0 none, 1 timed, 2 hold
    uint8_t  timed_btn;  // index into TIMED_BTNS
    uint8_t  hold_btn;   // index into HOLD_BTNS (default 0 = ZL)
    uint8_t  crosshair;  // 0 = plus, 1 = circle
    uint8_t  ch_size;    // index into SIZE_VALS
    uint8_t  hold_mode;  // 0 = hold, 1 = toggle
    uint8_t  hold_prev;  // hold button was down last time (toggle mode)
    uint8_t  hold_toggle_on; // toggle state for hold-mode toggle
    uint32_t t0;         // counter at press
    uint32_t ticks;      // duration in counter ticks
    uint32_t ms;         // duration in ms
    uint8_t  ch_color;   // index into COLOR_VALS
    uint8_t  ch_opacity; // index into OPACITY_VALS
    uint8_t  dir;        // 0 = face the camera direction, 1 = face the Target Cam monster
    uint8_t  ch_off;     // 1 = crosshair hidden
    uint8_t  part;       // 0 body, 1 head, 2 tail
    uint8_t  part_btn;   // index into PART_BTNS (default L3)
    uint8_t  rhold_off;              // gunner: no camera lock while R is held
    uint8_t  lock_always;            // gunner: keep pulling the aim to the part even against input
    uint8_t  dpad_off, ind_always;  // D-pad up/down adjust off; part indicator always visible
    uint8_t  vaim_off, vaim_adj, haim_adj;   // adjust index, 10 = 0 degrees    // gunner vertical aim off; adjust index (10 = 0 deg)
    uint8_t  note_x, note_y, note_size, part_x, part_y, part_size;
    uint8_t  note_off;   // 1 = no on-screen "AF" notice
} S = {   // named, so a new field can never shift the other defaults; fields not listed start at 0
    .ch_size = 2, .ticks = 1000u * TICKS_PER_MS, .ms = 1000, .ch_opacity = 7, .part_btn = 3,
    .vaim_adj = 10, .haim_adj = 10, .note_x = 50, .note_y = 3, .note_size = 18, .part_x = 50, .part_y = 12, .part_size = 18,
};

static const uint16_t TIMED_BTNS[] = { PAD_L, PAD_ZL };
static const char *const TIMED_BTN_NAMES[] = { "L", "ZL" };
#define TIMED_BTN_COUNT 2u

static const uint16_t HOLD_BTNS[] = { PAD_ZL, PAD_ZR, PAD_L, PAD_R };
static const char *const HOLD_BTN_NAMES[] = { "ZL", "ZR", "L", "R" };
#define HOLD_BTN_COUNT 4u

static const char *const HOLD_MODE_NAMES[] = { "Hold", "Toggle" };
#define HOLD_MODE_COUNT 2u

static const char *const CROSSHAIR_NAMES[] = { "Plus", "Circle" };
#define CROSSHAIR_COUNT 2u

static const uint8_t SIZE_VALS[] = { 50, 75, 100, 125, 150, 175, 200 };
static const char *const SIZE_NAMES[] = { "50%", "75%", "100%", "125%", "150%", "175%", "200%" };
#define SIZE_COUNT 7u

// ImGui colour order is 0xAABBGGRR; only BBGGRR is stored here
static const uint32_t COLOR_VALS[] = { 0xCBEEF5u, 0x3030FFu, 0x008CFFu, 0x00E6FFu, 0x40E640u, 0xFFE600u, 0xFF7828u, 0xF050B4u };
static const char *const COLOR_NAMES[] = { "Cream", "Red", "Orange", "Yellow", "Green", "Cyan", "Blue", "Purple" };
#define COLOR_COUNT 8u

static const uint8_t OPACITY_VALS[] = { 10, 25, 40, 50, 60, 75, 90, 100 };
static const char *const OPACITY_NAMES[] = { "10%", "25%", "40%", "50%", "60%", "75%", "90%", "100%" };
#define OPACITY_COUNT 8u

static const char *const DIR_NAMES[] = { "Camera", "Monster" };
#define DIR_COUNT 2u
static const char *const SHOW_NAMES[] = { "Off", "On" };
static const char *const PART_NAMES[] = { "Body", "Head", "Tail" };
#define PART_COUNT 3u
static const uint16_t PART_BTNS[] = { 0, 0x2u, 0x4u, 0 };   // off, L3, R3, D-pad (handled separately)
static const char *const PART_BTN_NAMES[] = { "Off", "L3", "R3", "L + Left/Right Dpad" };
static const char *const PART_BTN_KEYS[] = { "Off", "L3", "R3", "LeftRightDpad" };
#define PART_BTN_COUNT 4u
// D-pad bits of the pad word, as MHGURecomp runtime/hle/menuptr.c lists them
#define PAD_UP    0x10u
#define PAD_RIGHT 0x20u
#define PAD_DOWN  0x40u
#define PAD_LEFT  0x80u
static uint32_t dpad_prev;
static volatile uint32_t aim_at, aim_seen, adj_horiz;   // last time the local hunter was aiming
static volatile uint32_t adj_at, adj_shown, cfg_dirty, mon_at, mon_seen;
static const char *const IND_NAMES[] = { "Auto Hide", "Always" };
static uint8_t part_prev;
void ini_save(void);
// Moves that the lock must leave alone until their animation ends (FreeMoves in the .ini): weapon action numbers.
#define FREE_MAX 24u
static uint16_t free_moves[FREE_MAX];
static uint32_t free_count;
static bool free_move(uint32_t pl) {
    if ((LD16(pl + PL_ACT_ST) & 0x7FFFu) != 16u) return false;
    uint16_t no = LD16(pl + PL_ACT_NO);
    if (no == 0x0F8u) return true;       // built in: iai spirit slash (long sword), found from a play log
    for (uint32_t i = 0; i < free_count; i++) if (free_moves[i] == no) return true;
    return false;
}
static void free_parse(const char *v) {             // "01a, 01b, ..." (hex), to the end of the line
    free_count = 0;
    uint32_t n = 0, digits = 0;
    for (;;) {
        char c = *v++;
        int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (d >= 0) { n = n * 16u + (uint32_t)d; digits++; continue; }
        if (digits && free_count < FREE_MAX) free_moves[free_count++] = (uint16_t)n;
        n = 0; digits = 0;
        if (c == 0 || c == '\n' || c == '\r') return;
    }
}
static bool r_moving(uint32_t pl);                   // R held and left stick pushed: focus fully off
static uint32_t relock;                              // set while off, so the lock snaps back when you stop
static uint32_t aim_mode;                            // last mode seen by the aim hook (0 = bowgun, 3 = bow)
static bool r_snap(void);
// Shot without aim mode: the arrow leaves along the hunter's facing, so on R release set it straight at the
// target (no easing), whatever the hunter is doing, including walking. Includes the horizontal adjust.
static bool release_face(uint32_t pl);
#define PAD_X 0x1000u
#define PAD_A 0x2000u
#define PAD_B 0x4000u
static uint32_t face_part(uint32_t pl);
static uint32_t face_part_value(uint32_t pl);
static bool may_face(uint32_t pl);
static bool aim_camera_at_target(uint32_t pl);
static volatile uint32_t rlock_at, rlock_seen;      // last time the R-hold lock steered the camera
static bool rlock_active(void);
// Aiming by holding R (hunter still visible) may not go through the aim hook, so steer from the per-update hook.
static void r_hold_lock(uint32_t pl);
static volatile uint32_t aim_free;                  // the player moved the aim: lock released for this aim
static const char *const LOCK_NAMES[] = { "Free On Input", "Always" };
// Ranged weapons, learned while playing: each weapon class has its own hunter vtable, and only gunners reach the
// aim hook with their own weapon (mode 1 = cannon and mode 2 = ballista are left out, melee hunters use those).
static volatile uint32_t gunner_vt[4];              // light bowgun, heavy bowgun, bow (+1 spare)
static bool is_gunner(uint32_t pl) {
    uint32_t vt = LD32(pl);
    for (int i = 0; i < 4; i++) if (vt && gunner_vt[i] == vt) return true;
    return false;
}
static void learn_gunner(uint32_t pl) {
    if (is_gunner(pl)) return;
    for (int i = 0; i < 4; i++) if (!gunner_vt[i]) { gunner_vt[i] = LD32(pl); return; }
}
static uint32_t orig_menu;
static volatile uint32_t menu_run_at, menu_run_seen;
static uint32_t orig_aim;
static volatile float g_tp[3];                      // world point the hunter is facing in Monster mode
// X / Y: percent of the free screen space (0 = left / top edge, 100 = right / bottom edge)
static const char *const ADJ_NAMES[] = { "-10", "-9", "-8", "-7", "-6", "-5", "-4", "-3", "-2", "-1", "0", "+1", "+2", "+3", "+4", "+5", "+6", "+7", "+8", "+9", "+10" };
#define ADJ_COUNT 21u
static const char *const XY_NAMES[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "20", "21", "22", "23", "24", "25", "26", "27", "28", "29", "30", "31", "32", "33", "34", "35", "36", "37", "38", "39", "40", "41", "42", "43", "44", "45", "46", "47", "48", "49", "50", "51", "52", "53", "54", "55", "56", "57", "58", "59", "60", "61", "62", "63", "64", "65", "66", "67", "68", "69", "70", "71", "72", "73", "74", "75", "76", "77", "78", "79", "80", "81", "82", "83", "84", "85", "86", "87", "88", "89", "90", "91", "92", "93", "94", "95", "96", "97", "98", "99", "100" };
#define XY_COUNT 100u
static const char *const SCALE_NAMES[] = { "10%", "15%", "20%", "25%", "30%", "35%", "40%", "45%", "50%", "55%", "60%", "65%", "70%", "75%", "80%", "85%", "90%", "95%", "100%" };
static const char *const SCALE_KEYS[]  = { "10", "15", "20", "25", "30", "35", "40", "45", "50", "55", "60", "65", "70", "75", "80", "85", "90", "95", "100" };
static const float SCALE_VALS[] = { 0.10f, 0.15f, 0.20f, 0.25f, 0.30f, 0.35f, 0.40f, 0.45f, 0.50f, 0.55f, 0.60f, 0.65f, 0.70f, 0.75f, 0.80f, 0.85f, 0.90f, 0.95f, 1.00f };
#define SCALE_COUNT 19u
static volatile uint32_t preview_at, preview_on;    // show both for 2 s after moving / resizing
static volatile uint32_t g_mark_on, g_has_target;   // lock point on screen / a monster target is used
// marker data published by hook 1, projected again at render time so it follows the newest positions
static volatile uint32_t g_cam, g_mat, g_info;      // camera, joint matrix (0 = body), monster status block
static volatile float g_off[3];                     // body: lock point relative to the monster position
static volatile uint32_t g_hud_on, g_hud_at;        // focus active, and when it was last seen
static volatile uint32_t g_note_at;                 // when focus last turned on (fade-in)
static uint32_t n_mark, n_mat, n_info;              // collected during this update, published at its end
static uint32_t c_em, c_seen, c_calls;              // learned joints: monster, last use, scan timer
static uint8_t c_id[2] = { 0xFF, 0xFF };            // [0] head, [1] tail
static float c_lock[3];                             // the game's lock point, to find the body joint
static uint8_t c_body = 0xFF;
static float c_body_h;                              // torso height (above the ground) when it was chosen
static float c_score[2];                            // how clear the pose was when the joint was chosen
static int32_t turn_vel;                            // Monster mode turn speed (ease in / out)
static volatile uint32_t part_shown_at, part_shown;   // for the on-screen part marker

static uint32_t opacity_pct(void) { return OPACITY_VALS[S.ch_opacity < OPACITY_COUNT ? S.ch_opacity : 7]; }
// 100% keeps the original alpha
static uint32_t with_alpha(uint32_t bgr, uint32_t base_alpha) { return ((base_alpha * opacity_pct() / 100u) << 24) | bgr; }

static uint32_t timed_bit(void) { uint8_t i = S.timed_btn < TIMED_BTN_COUNT ? S.timed_btn : 0; return TIMED_BTNS[i]; }
static uint32_t hold_bit(void)  { uint8_t i = S.hold_btn  < HOLD_BTN_COUNT  ? S.hold_btn  : 0; return HOLD_BTNS[i]; }

typedef uint32_t (*Fn4)(uint32_t, uint32_t, uint32_t, uint32_t);
typedef uint32_t (*Fn1)(uint32_t);
static Fn1 orig_frame;

// ---- diagnostics (a few log lines only; remove when everything works) ------------------
static uint32_t n_a, n_b, n_pad, n_aim, n_summary;
#define DBG(...) forge_log(1, __VA_ARGS__)

// ---- helpers --------------------------------------------------------------------------
static uint32_t counter_low(void) {
#if defined(__arm__)
    uint32_t lo, hi;
    __asm__ volatile("mrrc p15, 0, %0, %1, c14" : "=r"(lo), "=r"(hi));
    return lo;
#else
    extern uint32_t host_counter(void);
    return host_counter();
#endif
}

// The getter takes the singleton as its argument (it is still in r0 when the binary calls it).
static uint32_t local_player_raw(void) {                       // part of 0x3318 / 0x34a0
    uint32_t single = LD32(G.base + OFF_SINGLETON);
    if (!single) return 0;
    return ((uint32_t (*)(uint32_t))P(G.base + FN_GET_LOCAL))(single);
}

// 0x3318: is x the local player (and flagged)?
static bool is_local(uint32_t x) {
    if (!x) return false;
    uint32_t single = LD32(G.base + OFF_SINGLETON);
    if (single) {
        uint32_t cur = ((uint32_t (*)(uint32_t))P(G.base + FN_GET_LOCAL))(single);
        if (x != cur && cur != 0) return false;
    }
    return (LD32(x + 0x1000u + 972u) & 1u) != 0;
}

static uint32_t padctx(void) { return LD32(G.base + OFF_PADCTX); }

// 0x35dc: current button word of the active controller slot
static uint32_t get_pad_bits(void) {
    uint32_t pc = padctx();
    if (!pc || (pc & 3u)) return 0;
    uint32_t idx = LD32(pc + 0x6000u + 2912u);
    if (idx > 8) return 0;
    return LD32(pc + idx * 2896u + 464u);
}

// 0x3ba0: "timed" focus - rising edge of the timed button starts a DurationMs window
static bool timed_focus(uint32_t pad) {
    uint32_t cur = (!S.off_timed && S.dir != 1 && (pad & timed_bit())) ? 1u : 0u;
    uint32_t edge = cur & ~(uint32_t)S.prev;
    S.prev = (uint8_t)cur;
    uint32_t now = counter_low();
    if (edge) { S.t0 = now; S.timed_on = (uint8_t)edge; }
    uint32_t on = S.timed_on;
    if (now - S.t0 >= S.ticks) on = 0;
    S.timed_on = (uint8_t)on;
    return (on & 1u) != 0;
}

// 0x3e40: 0 = off, 1 = timed, 2 = hold
static uint32_t focus_state(uint32_t pad) {
    uint32_t r = timed_focus(pad) ? 1u : 0u;
    uint32_t hb = hold_bit();
    bool hold_pressed = (!S.off_hold && (pad & hb) && hb != timed_bit());
    if (S.hold_mode == 1) {
        uint32_t cur = hold_pressed ? 1u : 0u;
        uint32_t edge = cur & ~(uint32_t)S.hold_prev;
        S.hold_prev = (uint8_t)cur;
        if (S.off_hold) {
            S.hold_toggle_on = 0;
        } else if (edge) {
            S.hold_toggle_on = (uint8_t)!S.hold_toggle_on;
        }
        if (!S.off_hold && S.hold_toggle_on && hb != timed_bit()) r = 2;
    } else {
        S.hold_prev = 0;
        S.hold_toggle_on = 0;
        if (hold_pressed) r = 2;
    }
    S.state = (uint8_t)r;
    return r;
}

// 0x3630: decides whether the player should be turned and computes the new facing into *out.
// Returns 1 when focus is active for this player. Written with gotos to mirror the binary.
static uint32_t aim_core(uint32_t pl, uint32_t *out) {
    uint32_t pad = get_pad_bits();
    uint32_t idx, frame, facing, lr, r1, r2;
    if (!focus_state(pad)) goto cleanup;
    if (G.cur36 != pl) goto cleanup;
    if (G.idx40 != LD8(pl + PL_INDEX)) goto cleanup;
    if (!is_local(pl)) goto cleanup;
    if ((int16_t)LD16(pl + PL_HP) <= 0) goto cleanup;

    idx = LD8(pl + PL_INDEX);
    r2 = G.p16;
    frame = G.frame44;
    if (LD8(pl + PL_STATE_FLAG) & 1u) {
        if (LD16(pl + PL_ACT_ST) > 2) goto L36cc;
        if (LD16(pl + PL_ACT_NO) > 5) goto L36cc;
        if (r2 == pl) goto L37dc;
        lr = 1; goto L36d8;
    }
L36cc:
    if (r2 == pl) goto L37a8;
L36d4:
    lr = 0;
L36d8:
    facing = LD16(pl + PL_FACING);
    turn_vel = 0;
    G.v20 = idx; G.v32 = lr; G.p16 = pl; G.facing28 = facing;
    goto L36f8;
L37a8:
    if (idx != G.v20) goto L36d4;
    r2 = G.frame24; facing = G.facing28; r1 = 0;
    goto L37c4;
L37dc:
    if (idx != G.v20) goto L37a0;
    if (G.v32 == 0) goto L37a0;
    r2 = G.frame24; facing = G.facing28; r1 = 1;
L37c4:
    G.v32 = r1;
    if (r2 == frame) goto L3770;
    goto L36f8;
L37a0:
    lr = 1; goto L36d8;
L36f8: {
        float speed = *(volatile float *)P(pl + PL_SPEED);
        G.frame24 = frame;
        if (!(speed > 0.0f)) goto L3770;
        float m = speed <= 2.0f ? speed : 2.0f;
        int32_t lim = (int32_t)(m * 1456.3555908203125f);           // 65536 / 45
        int32_t d = (int16_t)(uint16_t)(G.cam48 - facing);  // shortest turn
        if (S.dir == 1) {                                           // ease in and ease out
            int32_t want = (d > 6 || d < -6) ? d / 6 : d;
            if (want > lim) want = lim; else if (want < -lim) want = -lim;
            turn_vel += (want - turn_vel) / 3;
            if (want == d || (d > 0 && turn_vel > d) || (d < 0 && turn_vel < d)) turn_vel = want;
            d = turn_vel;
        }
        int32_t step = d < lim ? d : lim;
        if (-lim >= step) facing += (uint32_t)(-lim); else facing += (uint32_t)step;
        facing = (uint16_t)facing;
        G.facing28 = facing;
    }
L3770:
    *out = facing;
    if (++n_aim <= 3) DBG("[focus-mode] focus active: state=%u facing=%04x cam=%04x", S.state, facing, G.cam48);
    return 1;
cleanup:
    if (G.p16 == pl) G.p16 = 0;
    return 0;
}

// ---- monster direction ------------------------------------------------------------------
// atan(q) for 0 <= q <= 1, in BAMS (0x10000 = full turn); error below 0.25 degree
static float atan_unit(float q) { return q * (8192.0f + 2847.5f * (1.0f - q)); }

// atan2(x, z) in BAMS, same convention as the player facing
static uint32_t yaw_bams(float x, float z) {
    float ax = x < 0.0f ? -x : x, az = z < 0.0f ? -z : z;
    float a = ax <= az ? atan_unit(ax / az) : 16384.0f - atan_unit(az / ax);
    if (z < 0.0f) a = 32768.0f - a;
    if (x < 0.0f) a = -a;
    return (uint16_t)(int32_t)a;
}

// Head / tail from the skeleton, no per-species table: joints far ahead of (or behind) the monster
// and close to its centre line. Uses the model joint getter (vtable +0xd0: joint id -> world matrix).
static bool plausible_ptr(uint32_t p) { return p >= 0x08000000u && p < 0xF0000000u; }

// Each good pose "votes" for one joint per part (0 head, 1 tail, 2 body). The joint with clearly the most
// votes is used, so a jump, roll or swing cannot move the lock on its own.
static uint16_t c_votes[3][256];
static void votes_clear(void) {
    volatile uint16_t *v = &c_votes[0][0];          // volatile: must not turn into a memset call
    for (int i = 0; i < 3 * 256; i++) v[i] = 0;
}
static void vote(int part, uint8_t j, uint8_t *chosen) {
    if (c_votes[part][j] >= 240u)                    // age old votes so a better joint can still win
        for (int i = 0; i < 256; i++) c_votes[part][i] >>= 1;
    c_votes[part][j]++;
    if (*chosen == 0xFF || c_votes[part][j] > c_votes[part][*chosen] + c_votes[part][*chosen] / 4u + 1u)
        *chosen = j;
}
// is this pose about as clear as the best one seen? (the best slowly fades)
static bool good_pose(float now, float *best) {
    *best *= 0.999f;
    if (now > *best) *best = now;
    return now >= *best * 0.8f;
}

static bool part_point(uint32_t em, uint32_t pl, uint32_t part, float *ox, float *oy, float *oz) {
    uint32_t info = LD32(em + 0x1428u);                 // monster status block
    if (!plausible_ptr(info) || (info & 3u)) return false;
    uint32_t map = LD32(em + 0x498u);
    if (!plausible_ptr(map) || !plausible_ptr(LD32(em + 0x494u))) return false;
    float mx = *(volatile float *)P(info + 0x40u), mz = *(volatile float *)P(info + 0x48u);
    float ang = (float)(int16_t)LD16(info + 0x54u) * (3.14159265f / 32768.0f);
    // sine / cosine for -pi..pi
    float a = ang, fold = 1.0f;
    if (a > 1.5707963f) { a = 3.14159265f - a; fold = -1.0f; }
    if (a < -1.5707963f) { a = -3.14159265f - a; fold = -1.0f; }
    float a2 = a * a;
    float fx = a * (1.0f - a2 / 6.0f * (1.0f - a2 / 20.0f * (1.0f - a2 / 42.0f)));
    float fz = fold * (1.0f - a2 / 2.0f * (1.0f - a2 / 12.0f * (1.0f - a2 / 30.0f)));
    typedef uint32_t (*JointFn)(uint32_t, uint32_t);
    JointFn joint = (JointFn)P(LD32(LD32(pl) + 0xD0u));

    // New monster (or not seen for 10 s): forget. A short loss of target or sheathing keeps the joints.
    uint32_t now = counter_low();
    if (c_em != em || now - c_seen > 10000u * TICKS_PER_MS) {
        c_em = em; c_id[0] = c_id[1] = 0xFF; c_body = 0xFF; c_body_h = 0.0f; votes_clear(); c_score[0] = c_score[1] = 0.0f; c_calls = 0;
    }
    c_seen = now;

    // Keep looking while the monster moves; replace a joint only when a clearly better pose shows up
    // (head stretched forward, tail stretched straight back), so a swinging tail does not stick to the body.
    uint32_t call = c_calls++;
    if ((call & (call < 480u ? 3u : 7u)) == 0) {       // look more often at the start
        uint8_t id[255];
        float px[255], py[255], pz[255], fw[255], sd[255];
        uint32_t n = 0;
        int head_i = -1, tip_i = -1;
        // feet and lower legs are far below the body: never use them for the tail
        float my = *(volatile float *)P(info + 0x44u), lh = c_lock[1] - my;
        float floor_y = c_body_h > 30.0f ? my + 0.4f * c_body_h : lh > 30.0f ? my + 0.45f * lh : my + 15.0f;
        float head_s = 100.0f, tip_s = 150.0f;           // minimum distance ahead / behind
        for (uint32_t j = 0; j < 255; j++) {
            if (LD8(map + j) == 0xFF) continue;
            uint32_t m = joint(em, j);
            if (!plausible_ptr(m) || (m & 3u)) continue;
            float x = *(volatile float *)P(m + 0x30u), z = *(volatile float *)P(m + 0x38u);
            float dx = x - mx, dz = z - mz;
            if (!(dx * dx + dz * dz < 2500.0f * 2500.0f)) continue;   // not a sane world position
            float f = dx * fx + dz * fz, side = dx * fz - dz * fx;
            float y = *(volatile float *)P(m + 0x34u);
            py[n] = y; id[n] = (uint8_t)j; px[n] = x; pz[n] = z; fw[n] = f; sd[n] = side < 0.0f ? -side : side;
            if (f - 1.5f * sd[n] > head_s) { head_s = f - 1.5f * sd[n]; head_i = (int)n; }
            if (y > floor_y && -f - 0.8f * sd[n] > tip_s) { tip_s = -f - 0.8f * sd[n]; tip_i = (int)n; }
            n++;
        }
        {   // body: the centre joint about 2/3 up the torso, next to the game's lock point (never the legs)
            float lf = (c_lock[0] - mx) * fx + (c_lock[2] - mz) * fz, top = 0.0f;
            for (uint32_t i = 0; i < n; i++) {
                float along = fw[i] - lf; if (along < 0.0f) along = -along;
                if (sd[i] < 150.0f && along < 300.0f && py[i] - my > top) top = py[i] - my;
            }
            float near = 1.0e9f;
            int pick = -1;
            for (uint32_t i = 0; i < n; i++) {
                float along = fw[i] - lf; if (along < 0.0f) along = -along;
                if (!(sd[i] < 150.0f && along < 300.0f)) continue;
                float d = py[i] - (my + 0.65f * top); if (d < 0.0f) d = -d;
                if (d + sd[i] + 0.5f * along < near) { near = d + sd[i] + 0.5f * along; pick = (int)i; }
            }
            if (pick >= 0 && top > 30.0f && good_pose(top, &c_body_h)) vote(2, id[pick], &c_body);
        }
        if (head_i >= 0 && good_pose(head_s, &c_score[0])) {
            // not the snout or horn tip: the centre joint about 85% of the way forward
            float want = fw[head_i] * 0.85f, near = 1.0e9f;
            int pick = head_i;
            for (uint32_t i = 0; i < n; i++) {
                float ex = px[i] - px[head_i], ez = pz[i] - pz[head_i], eh = py[i] - py[head_i];
                if (!(ex * ex + ez * ez + eh * eh < 250.0f * 250.0f)) continue;
                float d = fw[i] - want; if (d < 0.0f) d = -d;
                if (eh < 0.0f) eh = -eh;
                if (d + sd[i] + 0.5f * eh < near) { near = d + sd[i] + 0.5f * eh; pick = (int)i; }
            }
            vote(0, id[pick], &c_id[0]);
        }
        if (tip_i >= 0 && good_pose(tip_s, &c_score[1])) {
            // Walk along the tail from its tip, always to the nearest joint further forward, so the pick
            // stays on the tail itself; stop about 70% of the way back (where the tail is usually cut).
            float want = fw[tip_i] * 0.7f, near = 1.0e9f;
            int cur = tip_i, pick = tip_i;
            for (int step = 0; step < 24; step++) {
                float d = fw[cur] - want; if (d < 0.0f) d = -d;
                if (d < near) { near = d; pick = cur; }
                if (fw[cur] >= want) break;
                int next = -1;
                float best = 350.0f * 350.0f;
                for (uint32_t i = 0; i < n; i++) {
                    if (!(py[i] > floor_y) || !(fw[i] > fw[cur] + 20.0f)) continue;
                    float ex = px[i] - px[cur], ey = py[i] - py[cur], ez = pz[i] - pz[cur];
                    float q = ex * ex + ey * ey + ez * ez;
                    if (q < best) { best = q; next = (int)i; }
                }
                if (next < 0) break;
                cur = next;
            }
            vote(1, id[pick], &c_id[1]);
        }
    }

    uint32_t want_id = part == 0 ? c_body : c_id[part - 1u];
    if (want_id == 0xFF || LD8(map + want_id) == 0xFF) return false;   // not found yet: body for now
    uint32_t m = joint(em, want_id);
    if (!plausible_ptr(m) || (m & 3u)) return false;
    float x = *(volatile float *)P(m + 0x30u), z = *(volatile float *)P(m + 0x38u);
    if (!((x - mx) * (x - mx) + (z - mz) * (z - mz) < 2500.0f * 2500.0f)) return false;
    *ox = x; *oy = *(volatile float *)P(m + 0x34u); *oz = z; n_mat = m;
    return true;
}

static float root(float v) {
#if defined(__arm__)
    float r; __asm__ volatile("vsqrt.f32 %0, %1" : "=t"(r) : "t"(v)); return r;
#else
    extern float sqrtf(float); return sqrtf(v);
#endif
}

// World point -> screen (0..1). Camera fields as in MHGURecomp runtime/hle/camera_jitter.c:
// +0x38 aspect, +0x3c vertical fov (degrees), +0x40 eye, +0x50 up, +0x60 target.
static bool project(uint32_t cam, float x, float y, float z, float *sx, float *sy) {
#define CF(o) (*(volatile float *)P(cam + (o)))
    float aspect = CF(0x38u), fov = CF(0x3Cu);
    if (!(aspect > 0.5f && aspect < 4.0f && fov > 10.0f && fov < 140.0f)) return false;
    float ex = CF(0x40u), ey = CF(0x44u), ez = CF(0x48u);
    float fx = CF(0x60u) - ex, fy = CF(0x64u) - ey, fz = CF(0x68u) - ez;
    float ux = CF(0x50u), uy = CF(0x54u), uz = CF(0x58u);
#undef CF
    float rx = fy * uz - fz * uy, ry = fz * ux - fx * uz, rz = fx * uy - fy * ux;   // forward x up
    float fl = root(fx * fx + fy * fy + fz * fz), rl = root(rx * rx + ry * ry + rz * rz);
    if (!(fl > 0.001f && rl > 0.001f)) return false;
    fx /= fl; fy /= fl; fz /= fl; rx /= rl; ry /= rl; rz /= rl;
    ux = ry * fz - rz * fy; uy = rz * fx - rx * fz; uz = rx * fy - ry * fx;          // right x forward
    float dx = x - ex, dy = y - ey, dz = z - ez;
    float depth = dx * fx + dy * fy + dz * fz;
    if (!(depth > 1.0f)) return false;                                                // behind the camera
    float h = fov * (3.14159265f / 360.0f), h2 = h * h;                               // half fov, radians
    float sn = h * (1.0f - h2 / 6.0f * (1.0f - h2 / 20.0f * (1.0f - h2 / 42.0f)));
    float cs = 1.0f - h2 / 2.0f * (1.0f - h2 / 12.0f * (1.0f - h2 / 30.0f));
    float t = sn / cs;
    // Pixels are square: on wide phone screens the camera's stored aspect (16:9) is not the picture's.
    float *io = (float *)igGetIO_Nil();
    float sw = io[2], sh = io[3];
    if (!(sw > 1.0f && sh > 1.0f)) return false;
    float view_h = sw / aspect < sh ? sw / aspect : sh;       // picture height (bars above/below if narrower)
    float sa = sw / view_h, sv = view_h / sh;
    float nx = (dx * rx + dy * ry + dz * rz) / (depth * t * sa) ;
    float ny = (dx * ux + dy * uy + dz * uz) / (depth * t) * sv;
    if (!(nx > -1.0f && nx < 1.0f && ny > -1.0f && ny < 1.0f)) return false;          // off screen
    *sx = (nx + 1.0f) * 0.5f; *sy = (1.0f - ny) * 0.5f;
    return true;
}

// original 24x24 pixel icons (bit 23 = left column): horned head, scaled hide, pointed tail
static const uint32_t ICON_HEAD[24] = { 0x000000, 0x000004, 0x000008, 0x000038, 0x000078, 0x0001F0, 0x0007F0, 0x007FE2, 0x03FFEE, 0x0FFFFC, 0x1FC7FC, 0x6FC7F8, 0xEFC7F8, 0xFFFFF0, 0x7FFFF0, 0x3FFFE0, 0x1117E0, 0x111780, 0x003F80, 0x07FF00, 0x07FC00, 0x03F800, 0x000000, 0x000000 };
static const uint32_t ICON_BODY[24] = { 0x000000, 0x03C800, 0x3FEE00, 0x33EC80, 0x79CE40, 0x7DBF60, 0x7D9F60, 0x79CE70, 0x77EDF8, 0xF3ECF8, 0xF9CE70, 0xFDBF6E, 0xFD9F66, 0xF9CE70, 0x77EDF8, 0x73ECF8, 0x79CE70, 0x7DBF60, 0x7D9F60, 0x39CE40, 0x37EC00, 0x3FEE00, 0x01C800, 0x000000 };
static const uint32_t ICON_TAIL[24] = { 0x000010, 0x000010, 0x000018, 0x000018, 0x000018, 0x000018, 0x000018, 0x00001C, 0x00001C, 0x00001C, 0x000038, 0x000038, 0x000078, 0x0000F8, 0x0001F0, 0x1E07F0, 0x1FFFE0, 0x3FFFE0, 0x3FFFC0, 0x7FFF80, 0x7FFE00, 0x7FFC00, 0x1FE000, 0x000000 };
static void draw_icon(void *dl, const uint32_t *g, float x, float y, float px, uint32_t col) {
    for (int r = 0; r < 24; r++)
        for (int c = 0; c < 24; c++) {
            if (!(g[r] & (0x800000u >> c))) continue;
            int e = c + 1;                                   // one rectangle per run of pixels
            while (e < 24 && (g[r] & (0x800000u >> e))) e++;
            ImVec2 a = { x + (float)c * px, y + (float)r * px }, b = { x + (float)e * px, a.y + px };
            ImDrawList_AddRectFilled(dl, a, b, col, 0.0f, 0);
            c = e;
        }
}

// 5x7 letters of "FOCUS", bit 4 = left column
static const uint8_t WORD[5][7] = {
    { 31, 16, 16, 30, 16, 16, 16 }, { 14, 17, 17, 17, 17, 17, 14 }, { 14, 17, 16, 16, 16, 17, 14 },
    { 17, 17, 17, 17, 17, 17, 14 }, { 15, 16, 16, 14, 1, 1, 30 } };
static uint32_t fade(uint32_t rgb, uint32_t alpha, float f) { return ((uint32_t)((float)alpha * f) << 24) | rgb; }

// rounded dark pill with a glowing reticle and "FOCUS"; fades and slides in
// top-left corner of a w x h box; the box always stays on screen
static void place(uint32_t px, uint32_t py, float w, float h, float sw, float sh, float *x, float *y) {
    *x = (sw - w) * (float)px / 100.0f;
    *y = (sh - h) * (float)py / 100.0f;
}
static float scale_of(uint32_t i) { return SCALE_VALS[i < SCALE_COUNT ? i : SCALE_COUNT - 1u]; }

// "+3" badge after D-pad up / down (3x5 digits, bit 2 = left column)
static const uint8_t DIGITS[12][5] = {
    { 7, 5, 5, 5, 7 }, { 2, 6, 2, 2, 7 }, { 7, 1, 7, 4, 7 }, { 7, 1, 7, 1, 7 }, { 5, 5, 7, 1, 1 },
    { 7, 4, 7, 1, 7 }, { 7, 4, 7, 5, 7 }, { 7, 1, 1, 1, 1 }, { 7, 5, 7, 5, 7 }, { 7, 5, 7, 1, 7 },
    { 0, 2, 7, 2, 0 }, { 0, 0, 7, 0, 0 } };                     // 10 = plus, 11 = minus
static void draw_adjust(int32_t v, uint32_t horiz) {
    float *io = (float *)igGetIO_Nil();
    float k = io[3] / 360.0f;
    void *d = igGetForegroundDrawList_Nil();
    float x = io[2] * 0.5f - 18.0f * k, y = io[3] * 0.72f, px = 2.4f * k;
    ImDrawList_AddRectFilled(d, (ImVec2){ x, y }, (ImVec2){ x + 40.0f * k, y + 18.0f * k }, 0xD81E1612u, 9.0f * k, 0);
    uint32_t a = (uint32_t)(v < 0 ? -v : v), g[3];
    int n = 0;
    if (v) g[n++] = v > 0 ? 10u : 11u;
    if (a >= 10u) g[n++] = 1u;                                   // range is -10..10
    g[n++] = a >= 10u ? a - 10u : a;
    float gx = x + 22.0f * k - (float)(4 * n - 1) * px * 0.5f;
    {   // yellow bar: lying = left / right, standing = up / down
        float cx = x + 8.0f * k, cy = y + 9.0f * k, hw = (horiz ? 4.5f : 1.5f) * k, hh = (horiz ? 1.5f : 4.5f) * k;
        ImDrawList_AddRectFilled(d, (ImVec2){ cx - hw, cy - hh }, (ImVec2){ cx + hw, cy + hh }, 0xFF20C8FFu, 1.0f * k, 0);
    }
    for (int i = 0; i < n; i++, gx += 4.0f * px)
        for (int r = 0; r < 5; r++)
            for (int c = 0; c < 3; c++)
                if (DIGITS[g[i]][r] & (4 >> c)) {
                    ImVec2 p = { gx + (float)c * px, y + 3.0f * k + (float)r * px }, q = { p.x + px, p.y + px };
                    ImDrawList_AddRectFilled(d, p, q, 0xFFFFFFFFu, 0.0f, 0);
                }
}

static void draw_notice(uint32_t accent, float t) {
    float *io = (float *)igGetIO_Nil();
    float base = io[3] / 360.0f, k = base * scale_of(S.note_size);
    void *d = igGetForegroundDrawList_Nil();
    float w = 62.0f * k, h = 18.0f * k, x, y;
    place(S.note_x, S.note_y, w, h, io[2], io[3], &x, &y);
    y += 6.0f * (t - 1.0f) * base;
    ImDrawList_AddRectFilled(d, (ImVec2){ x, y + 2.0f * k }, (ImVec2){ x + w, y + h + 2.0f * k }, fade(0, 0x50u, t), h * 0.5f, 0);
    ImDrawList_AddRectFilled(d, (ImVec2){ x, y }, (ImVec2){ x + w, y + h }, fade(0x1E1612u, 0xD8u, t), h * 0.5f, 0);
    ImVec2 c = { x + h * 0.5f, y + h * 0.5f };
    ImDrawList_AddCircleFilled(d, c, 7.0f * k, fade(accent, 0x40u, t), 32);
    ImDrawList_AddCircle(d, c, 4.5f * k, fade(accent, 0xFFu, t), 32, 1.2f * k);
    ImDrawList_AddCircleFilled(d, c, 1.6f * k, fade(accent, 0xFFu, t), 16);
    float px = 1.15f * k, gx = x + h + 3.0f * k;
    for (int n = 0; n < 5; n++, gx += 7.0f * px)
        for (int r = 0; r < 7; r++)
            for (int col = 0; col < 5; col++)
                if (WORD[n][r] & (16 >> col)) {
                    ImVec2 a = { gx + (float)col * px, y + 5.0f * k + (float)r * px }, b = { a.x + px, a.y + px };
                    ImDrawList_AddRectFilled(d, a, b, fade(0xFFFFFFu, 0xF0u, t), 0.0f, 0);
                }
}

// yaw from the player to the Target Cam monster; false when there is no usable target
static bool monster_yaw(uint32_t cam, uint32_t pl, uint32_t *yaw) {
    uint32_t sfc = LD32(G.base + OFF_FESTA_CAM);
    if (!sfc) return false;
    if (((Fn1)P(G.base + FN_TARGET_VALID))(sfc) != 1u) return false;
    uint32_t em = ((Fn1)P(G.base + FN_TARGET_ENEMY))(sfc);
    if (!em) return false;
    float pos[4] __attribute__((aligned(16))) = { 0.0f, 0.0f, 0.0f, 0.0f };
    typedef void (*LockPos)(uint32_t, float *, uint32_t, uint32_t, uint32_t);
    ((LockPos)P(G.base + FN_LOCK_POS))(em, pos, pl, 0, 0);
    c_lock[0] = pos[0]; c_lock[1] = pos[1]; c_lock[2] = pos[2];
    float tx = pos[0], ty = pos[1], tz = pos[2];                    // body = the game's lock-on point
    {   // also runs for Body, so head and tail are already learned when you switch
        float x, y, z;
        if (part_point(em, pl, S.part, &x, &y, &z)) { tx = x; ty = y; tz = z; }
    }
    float dx = tx - *(volatile float *)P(pl + PL_POS_X);
    float dz = tz - *(volatile float *)P(pl + PL_POS_Z);
    if (!(dx * dx + dz * dz > 1.0f)) return false;    // also rejects NaN
    *yaw = yaw_bams(dx, dz);
    g_tp[0] = tx; g_tp[1] = ty; g_tp[2] = tz;
    uint32_t info = LD32(em + 0x1428u);
    if (plausible_ptr(info) && !(info & 3u)) {
        n_info = info; n_mark = 1;
        g_cam = cam;
        g_off[0] = tx - *(volatile float *)P(info + 0x40u);
        g_off[1] = ty - *(volatile float *)P(info + 0x44u);
        g_off[2] = tz - *(volatile float *)P(info + 0x48u);
    }
    return true;
}

// ---- hooks ------------------------------------------------------------------------------
// hook 1 (0x3934): every frame for the camera object
static bool start_menu_open(void);
static uint32_t hook_a(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    ((Fn4)P(G.orig_a))(a, b, c, d);
    if (++n_a == 1) DBG("[focus-mode] hook A running (camera=%08x)", a);
    uint32_t pl = LD32(a + PL_CAM_PLAYER);
    if (!is_local(pl)) return 0;
    G.cur36 = pl;
    G.cam48 = (uint16_t)(LD32(a + PL_CAM_YAW) + 0x8000u);
    G.idx40 = LD8(pl + PL_INDEX);
    uint32_t r = 0;
    n_mark = 0; n_mat = 0;
    if ((int16_t)LD16(pl + PL_HUNT) > 0 && (LD8(pl + PL_STATE_FLAG) & 1u)) {
        {   // D-pad, newly pressed buttons only.
            //   L + Left / Right : switch part
            //   D-pad alone      : gunner aim adjust, standing still and not aiming
            uint32_t pad = get_pad_bits();
            uint32_t hit = pad & ~dpad_prev;
            dpad_prev = pad;
            bool aiming = aim_seen && counter_low() - aim_at < 150u * TICKS_PER_MS;
            bool idle = (int16_t)LD16(pl + 0x1000u + 1040u) <= 49;          // left stick not pushed
            if (start_menu_open()) {
                // the D-pad belongs to the menu: change nothing
            } else if (pad & PAD_L) {
                if (S.dir == 1 && S.part_btn == 3 && (hit & (PAD_LEFT | PAD_RIGHT))) {
                    S.part = (uint8_t)((S.part + ((hit & PAD_LEFT) ? 1u : PART_COUNT - 1u)) % PART_COUNT);
                    part_shown_at = counter_low(); part_shown = 1;
                    aim_free = 0;
                }
            } else if (S.dir == 1 && is_gunner(pl) && !aiming && idle && !S.dpad_off && (hit & (PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT))) {
                adj_horiz = (hit & (PAD_LEFT | PAD_RIGHT)) ? 1u : 0u;
                if ((hit & PAD_UP) && S.vaim_adj < ADJ_COUNT - 1u) S.vaim_adj++;
                if ((hit & PAD_DOWN) && S.vaim_adj > 0) S.vaim_adj--;
                if ((hit & PAD_RIGHT) && S.haim_adj < ADJ_COUNT - 1u) S.haim_adj++;
                if ((hit & PAD_LEFT) && S.haim_adj > 0) S.haim_adj--;
                adj_at = counter_low(); adj_shown = 1; cfg_dirty = 1;
            }
        }
        if (!(LD32(pl + PL_PAD_BITS) & 0x800u)) {
            uint32_t tmp;
            // Monster mode: aim at the target instead of the camera; no target = camera
            uint32_t yaw;
            uint32_t pb = S.part_btn < PART_BTN_COUNT ? PART_BTNS[S.part_btn] : 0;
            uint8_t down = (get_pad_bits() & pb) ? 1 : 0;
            if (S.dir == 1 && down && !part_prev) {
                S.part = (uint8_t)((S.part + 1u) % PART_COUNT);
                part_shown_at = counter_low();
                part_shown = 1;
            }
            part_prev = down;
            if (S.dir == 1 && monster_yaw(a, pl, &yaw)) {
                G.cam48 = yaw;
            }
            r = aim_core(pl, &tmp);
        }
    }
    g_mat = n_mat; g_info = n_info; g_mark_on = n_mark; g_has_target = n_mark;
    if (r) {
        uint32_t now = counter_low();
        if (!g_hud_on || now - g_hud_at > 150u * TICKS_PER_MS) g_note_at = now;
        g_hud_at = now;
    }
    g_hud_on = r;
    {
        static uint32_t last, lines;
        uint32_t st = LD16(pl + PL_ACT_ST) & 0x7FFFu, no = LD16(pl + PL_ACT_NO), key = (st << 16) | no;
        if (key != last && lines < 600u && !((st == 1u || st == 2u) && no <= 5u)) {
            lines++;
            DBG("[focus-mode] MOVE %02x:%03x pad=%04x%s", st, no, get_pad_bits(), free_move(pl) ? " (free)" : "");
        }
        last = key;
    }
    if (r) { r_hold_lock(pl); release_face(pl); }
    return r;
}

// Start menu open: the handler ran before but has stopped for a moment
static bool start_menu_open(void) { return menu_run_seen && counter_low() - menu_run_at > 150u * TICKS_PER_MS; }

static uint32_t hook_menu(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    menu_run_at = counter_low(); menu_run_seen = 1;
    return ((Fn4)P(orig_menu))(a, b, c, d);
}

// Ranged weapons: hold R and push the stick = walk freely while charging; let R go = face the target at once.
static uint32_t r_off_at, r_off_seen;
static bool r_snap(void) { return r_off_seen && counter_low() - r_off_at < 450u * TICKS_PER_MS; }
static bool release_face(uint32_t pl) {
    if (!r_snap() || !g_hud_on) return false;                                        // focus must be on
    if (aim_seen && counter_low() - aim_at < 150u * TICKS_PER_MS) return false;      // aim mode: hook_aim does it
    if (free_move(pl)) return false;
    bool gun = is_gunner(pl);
    if (!gun && (LD16(pl + PL_ACT_ST) & 0x7FFFu) != 16u) return false;               // else weapon actions only
    uint32_t yaw = G.cam48;
    if (gun && S.dir == 1) yaw -= (uint32_t)(((int32_t)S.haim_adj - 10) * 182);
    yaw &= 0xFFFFu;
    ST32(pl + PL_FACING, yaw);
    ST32(pl + PL_AIM_YAW, yaw);
    G.facing28 = yaw; turn_vel = 0;
    return true;
}

// The game walks the hunter the way it faces, so forcing the facing while the left stick is pushed would only
// let the hunter walk at the monster. Face the part when standing, and for a moment when a shot is fired.
static bool may_face(uint32_t pl) {
    static uint32_t fire_at, fired, prev;
    uint32_t now = counter_low(), pad = get_pad_bits();
    if (pad & ~prev & (PAD_X | PAD_A)) { fire_at = now; fired = 1; }
    {   // diagnostics: every new button while R is held, to find the fire button and the hunter's direction then
        static uint32_t lines;
        uint32_t hit = pad & ~prev & 0xFFFFu;
        if (hit && (pad & PAD_R) && lines < 150u) {
            lines++;
            DBG("[focus-mode] PRESS hit=%04x pad=%04x stick=%d yaw=%04x", hit, pad,
                (int)(int16_t)LD16(pl + 0x1000u + 1040u), LD16(pl + PL_AIM_YAW));
        }
    }
    prev = pad;
    if ((int16_t)LD16(pl + 0x1000u + 1040u) <= 49) return true;
    return fired && now - fire_at < 150u * TICKS_PER_MS;
}

static uint32_t face_part_value(uint32_t pl) {
    float dx = g_tp[0] - *(volatile float *)P(pl + PL_POS_X);
    float dz = g_tp[2] - *(volatile float *)P(pl + PL_POS_Z);
    return (yaw_bams(dx, dz) - (uint32_t)(((int32_t)S.haim_adj - 10) * 182)) & 0xFFFFu;
}

static bool r_moving(uint32_t pl) {
    return (get_pad_bits() & PAD_R) && (int16_t)LD16(pl + 0x1000u + 1040u) > 49 && is_gunner(pl);
}

// hunter yaw from its own position to the part (plus the horizontal adjust)
static uint32_t face_part(uint32_t pl) {
    float dx = g_tp[0] - *(volatile float *)P(pl + PL_POS_X);
    float dz = g_tp[2] - *(volatile float *)P(pl + PL_POS_Z);
    uint32_t yaw = (yaw_bams(dx, dz) - (uint32_t)(((int32_t)S.haim_adj - 10) * 182)) & 0xFFFFu;
    ST32(pl + PL_AIM_YAW, yaw);
    ST32(pl + PL_FACING, yaw);
    return yaw;
}

// Bowgun aim: shots go where the aim camera looks, and that camera sits beside the hunter, so turning the hunter
// at the part misses. Measure how far the part is from the middle of the camera view and turn by that much;
// it repeats every update, so it also follows while the hunter walks. Camera: +0x40 eye, +0x50 up, +0x60 target.
static bool aim_camera_at_target(uint32_t pl) {
    uint32_t cam = g_cam;
    if (!cam || LD32(cam + PL_CAM_PLAYER) != pl) return false;
    if (r_moving(pl)) { relock = 1; return true; }          // handled: leave camera, hunter and pitch alone
#define CF(o) (*(volatile float *)P(cam + (o)))
    float ex = CF(0x40u), ey = CF(0x44u), ez = CF(0x48u);
    float fx = CF(0x60u) - ex, fy = CF(0x64u) - ey, fz = CF(0x68u) - ez;
    float ux = CF(0x50u), uy = CF(0x54u), uz = CF(0x58u);
#undef CF
    float rx = fy * uz - fz * uy, ry = fz * ux - fx * uz, rz = fx * uy - fy * ux;
    float fl = root(fx * fx + fy * fy + fz * fz), rl = root(rx * rx + ry * ry + rz * rz);
    if (!(fl > 0.001f && rl > 0.001f)) return false;
    fx /= fl; fy /= fl; fz /= fl; rx /= rl; ry /= rl; rz /= rl;
    ux = ry * fz - rz * fy; uy = rz * fx - rx * fz; uz = rx * fy - ry * fx;
    float dx = g_tp[0] - ex, dy = g_tp[1] - ey, dz = g_tp[2] - ez;
    float depth = dx * fx + dy * fy + dz * fz;
    if (!(depth > 1.0f)) return false;                       // behind the camera: let the plain turn handle it

    // left / right: positive = part is right of centre; the D-pad adjust aims that far beside it
    int32_t err = (int16_t)(uint16_t)yaw_bams(dx * rx + dy * ry + dz * rz, depth) + ((int32_t)S.haim_adj - 10) * 182;
    int32_t turn = -(err > 6 || err < -6 ? err / 4 : err);   // yaw grows to the left
    if (aim_mode == 0) {
        // Bowgun: on firing the game points the hunter along the camera (camera yaw + 180 degrees), so the
        // camera must run parallel to the line from the hunter to the part, not look at the part itself.
        int32_t off = (int16_t)(uint16_t)(face_part_value(pl) - 0x8000u - LD16(cam + PL_CAM_YAW));
        static uint32_t prev;
        uint32_t pad = get_pad_bits();
        bool fire = (pad & ~prev & PAD_A) != 0;
        prev = pad;
        turn = (fire || relock || (off < 64 && off > -64)) ? off : off / 2;
        relock = 0;
    }
    // The hunter gets its own direction, from where it stands now to the part (not the camera's turn), so a
    // shot fired after walking still leaves toward the part.
    uint32_t was = LD16(pl + PL_AIM_YAW);
    uint32_t yaw = may_face(pl) ? face_part(pl) : was;
    {
        static uint32_t at, lines;
        uint32_t now = counter_low();
        if (lines < 120u && now - at > 500u * TICKS_PER_MS) {
            at = now; lines++;
            DBG("[focus-mode] aimfix pad=%04x stick=%d was=%04x set=%04x cam=%04x err=%d", get_pad_bits(), (int)(int16_t)LD16(pl + 0x1000u + 1040u),
                was, yaw, LD16(cam + PL_CAM_YAW), (int)err);
        }
    }
    ST32(cam + PL_CAM_YAW, (LD32(cam + PL_CAM_YAW) + (uint32_t)turn) & 0xFFFFu);
    if (aim_mode == 0) {   // the eased copies of the camera yaw (+0x9e4, +0x9ec) by the same step
        ST32(cam + 0x9E4u, (LD32(cam + 0x9E4u) + (uint32_t)turn) & 0xFFFFu);
        ST32(cam + 0x9ECu, (LD32(cam + 0x9ECu) + (uint32_t)turn) & 0xFFFFu);
    }

    if (!S.vaim_off) {
        float deg = (float)(int16_t)(uint16_t)yaw_bams(dx * ux + dy * uy + dz * uz, depth) * (360.0f / 65536.0f)
                    + (float)((int32_t)S.vaim_adj - 10);
        float cur = *(volatile float *)P(pl + PL_AIM_PITCH);
        if (cur >= -100.0f && cur <= 100.0f) {
            cur += deg * 2.5f * 0.25f;                       // about 2.5 pitch units per degree
            if (cur > 100.0f) cur = 100.0f;
            if (cur < -100.0f) cur = -100.0f;
            *(volatile float *)P(pl + PL_AIM_PITCH) = cur;
            *(volatile float *)P(pl + PL_AIM_PITCH + 4u) = cur;
        }
    }
    return true;
}

static bool rlock_active(void) { return rlock_seen && counter_low() - rlock_at < 150u * TICKS_PER_MS; }
static void r_hold_lock(uint32_t pl) {
    static uint32_t held;
    uint32_t pad = get_pad_bits(), now = counter_low();
    bool on = !S.rhold_off && S.dir == 1 && g_has_target && (pad & PAD_R) && is_gunner(pl)
              && !(aim_seen && now - aim_at < 150u * TICKS_PER_MS);    // the aim hook already handles it
    if (on && !held) { aim_free = 0; DBG("[focus-mode] R-hold lock"); }
    held = on;
    if (!on) return;
    if ((pad & (PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT)) && !(pad & PAD_L) && !S.lock_always) aim_free = 1;
    if (aim_free && !S.lock_always) return;
    if (aim_camera_at_target(pl)) { rlock_at = now; rlock_seen = 1; }
}

// aim hook: runs only while the local or a remote hunter is aiming a ranged weapon.
// With focus on in Monster mode, tilt the aim up / down toward the target (yaw is handled by hook 1 / 2).
static uint32_t hook_aim(uint32_t pl, uint32_t mode, uint32_t c, uint32_t d) {
    uint32_t yaw_in = LD16(pl + PL_AIM_YAW);
    float pitch_in = *(volatile float *)P(pl + PL_AIM_PITCH);
    uint32_t ret = ((Fn4)P(orig_aim))(pl, mode, c, d);
    if (!is_local(pl)) return ret;
    uint32_t now_aim = counter_low();
    if (!aim_seen || now_aim - aim_at > 150u * TICKS_PER_MS) aim_free = 0;     // new aim: lock again
    aim_mode = mode;
    aim_at = counter_low(); aim_seen = 1;                            // "aiming" for the D-pad and yaw adjust
    if (mode != 1 && mode != 2) learn_gunner(pl);
    static uint32_t logged, modes;
    if (mode < 32u && !(modes & (1u << mode))) { modes |= 1u << mode; DBG("[focus-mode] aim mode seen: %u", mode); }
    if (!(logged & 1u)) { logged |= 1u; DBG("[focus-mode] aim hook running (mode=%u)", mode); }
    if (S.dir != 1 || mode == 2) return ret;                          // mode 2 = ballista
    if (!g_hud_on || !g_has_target) return ret;
    {   // Manual aim: the game itself just turned or tilted the aim, or D-pad / left stick is being used.
        int32_t dy_game = (int16_t)(uint16_t)(LD16(pl + PL_AIM_YAW) - yaw_in);
        float dp = *(volatile float *)P(pl + PL_AIM_PITCH) - pitch_in;
        // moving with the left stick is not aiming: keep the lock while the hunter strafes
        bool moving = (int16_t)LD16(pl + 0x1000u + 1040u) > 49;
        bool input = (!moving && (dy_game > 16 || dy_game < -16 || dp > 0.5f || dp < -0.5f)) ||
                     (get_pad_bits() & (PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT));
        if (input && !S.lock_always) aim_free = 1;
        if (aim_free && !S.lock_always) return ret;
    }
    if (mode != 1 && aim_camera_at_target(pl)) return ret;     // centre the aim camera on the part
    float dx = g_tp[0] - *(volatile float *)P(pl + PL_POS_X);
    float dz = g_tp[2] - *(volatile float *)P(pl + PL_POS_Z);
    // Left stick pushed: the game moves and turns the hunter freely; the lock pulls back when it is released.
    bool snap = r_snap() && is_gunner(pl);
    bool walking = !snap && (int16_t)LD16(pl + 0x1000u + 1040u) > 49;
    // Left / right. While aiming the game turns the hunter here (yaw +0x14a0) and the aim camera follows,
    // so write both (MHGURecomp mousecam.c does the same for the mouse). Eased, with the D-pad offset.
    uint32_t want_yaw = yaw_bams(dx, dz) - (uint32_t)(((int32_t)S.haim_adj - 10) * 182);   // + = right
    uint32_t cur_yaw = LD16(pl + PL_AIM_YAW);
    int32_t turn = (int16_t)(uint16_t)(want_yaw - cur_yaw);
    if (!snap && (turn > 6 || turn < -6)) turn /= 4;
    if (walking) turn = 0;
    uint32_t new_yaw = (cur_yaw + (uint32_t)turn) & 0xFFFFu;
    if (!walking) {
        ST32(pl + PL_AIM_YAW, new_yaw);
        ST32(pl + PL_FACING, new_yaw);
    }
    uint32_t cam = g_cam;
    if (cam && LD32(cam + PL_CAM_PLAYER) == pl)
        ST32(cam + PL_CAM_YAW, (LD32(cam + PL_CAM_YAW) + (uint32_t)turn) & 0xFFFFu);
    if (!walking && !(logged & 2u)) { logged |= 2u; DBG("[focus-mode] gunner yaw %04x -> %04x (target %04x)", cur_yaw, new_yaw, want_yaw & 0xFFFFu); }
    if (S.vaim_off) return ret;
    float dy = g_tp[1] - (*(volatile float *)P(pl + PL_POS_Y) + MUZZLE_HEIGHT);
    float dist = root(dx * dx + dz * dz);
    if (!(dist > 1.0f)) return ret;
    float deg = (float)(int16_t)yaw_bams(dy, dist) * (360.0f / 65536.0f) + (float)((int32_t)S.vaim_adj - 10);
    if (deg > 45.0f) deg = 45.0f;
    if (deg < -35.0f) deg = -35.0f;
    if (mode == 1) {
        float cur = (float)(int16_t)LD16(pl + PL_AIM_LEAN);
        cur += (deg * (65536.0f / 360.0f) - cur) * 0.25f;
        *(volatile uint16_t *)P(pl + PL_AIM_LEAN) = (uint16_t)(int16_t)cur;
    } else {
        float want = deg >= 0.0f ? deg * (100.0f / 45.0f) : deg * (100.0f / 35.0f);
        float cur = *(volatile float *)P(pl + PL_AIM_PITCH);
        if (!(cur >= -100.0f && cur <= 100.0f)) return ret;
        cur += (want - cur) * 0.25f;                                          // eased, not snapped
        *(volatile float *)P(pl + PL_AIM_PITCH) = cur;
        *(volatile float *)P(pl + PL_AIM_PITCH + 4u) = cur;
    }
    return ret;
}

// Dodge and dash keep the direction the player chose. Drawn dashes (also Adept / Valor) are weapon actions, so
// they cannot be told apart by action type; the buttons tell them apart instead.
//   starts: B pressed      ends: X, A or R pressed, R let go, or back to idle / walking
// Pad word bits as in MHGURecomp docs/GAME-ACTIONS.md: X 0x1000, A 0x2000, B 0x4000.
static uint32_t ev_prev, ev_at;
static bool evading;
static bool evade_update(uint32_t pl) {
    uint32_t pad = get_pad_bits(), hit = pad & ~ev_prev, let_go = ev_prev & ~pad, now = counter_low();
    ev_prev = pad;
    if (let_go & PAD_R) { r_off_at = now; r_off_seen = 1; }
    if ((hit & (PAD_X | PAD_A | PAD_R)) || (let_go & PAD_R)) evading = false;   // R let go: charge release                              // attacking: focus again
    if (hit & PAD_B) { evading = true; ev_at = now; }
    else if (evading && now - ev_at > 200u * TICKS_PER_MS) {
        uint32_t st = LD16(pl + PL_ACT_ST) & 0x7FFFu;
        if ((st == 1 || st == 2) && LD16(pl + PL_ACT_NO) == 0) evading = false;   // idle or walking again
    }
    return evading;
}

// hook 2 (0x382c): writes the facing into the player
static uint32_t hook_b(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    uint32_t ret = ((Fn4)P(G.orig_b))(a, b, c, d);
    if (++n_b == 1) DBG("[focus-mode] hook B running (obj=%08x)", a);
    if (!G.installed) return ret;
    if (!is_local(a)) return ret;
    if ((int16_t)LD16(a + PL_HUNT) <= 0) return ret;
    if (!(LD8(a + PL_STATE_FLAG) & 1u)) return ret;
    bool evade = evade_update(a);                       // before the ZL / ZR check so no press is missed
    if (LD32(a + PL_PAD_BITS) & 0xC00u) return ret;
    if (evade) { G.facing28 = LD16(a + PL_FACING); turn_vel = 0; return ret; }
    bool gun = is_gunner(a);
    if (free_move(a)) { G.facing28 = LD16(a + PL_FACING); turn_vel = 0; return ret; }
    {   // Charging with R (hammer and others): walking counts as a weapon action, and the game walks the way the
        // hunter faces. Leave the facing alone while R has been held a moment and the stick is pushed. A fresh
        // press still turns to the target (spirit combo), and letting R go faces it (release_face).
        static uint32_t r_since, r_down;
        uint32_t now = counter_low();
        if (!(get_pad_bits() & PAD_R)) r_down = 0;
        else if (!r_down) { r_down = 1; r_since = now; }
        if (r_down && now - r_since > 250u * TICKS_PER_MS && (int16_t)LD16(a + 0x1000u + 1040u) > 49) {
            G.facing28 = LD16(a + PL_FACING); turn_vel = 0;
            return ret;
        }
    }
    if (r_moving(a)) { G.facing28 = LD16(a + PL_FACING); turn_vel = 0; return ret; }
    if (release_face(a)) return ret;
    if (rlock_active()) { G.facing28 = may_face(a) ? face_part(a) : LD16(a + PL_FACING); turn_vel = 0; return ret; }
    if (aim_free && !S.lock_always && aim_seen && counter_low() - aim_at < 150u * TICKS_PER_MS) {
        G.facing28 = LD16(a + PL_FACING); turn_vel = 0;
        return ret;
    }
    if (gun && (get_pad_bits() & PAD_R) && (int16_t)LD16(a + 0x1000u + 1040u) > 49) {   // charging on the move
        G.facing28 = LD16(a + PL_FACING); turn_vel = 0;
        return ret;
    }
    uint32_t tmp;
    if (!aim_core(a, &tmp)) return ret;
    uint32_t v   = (uint32_t)(int32_t)(int16_t)LD16(a + 0x1000u + 1040u);
    uint32_t st  = LD16(a + PL_ACT_ST);
    uint32_t no  = LD16(a + PL_ACT_NO);
    bool write_new = false;
    if (st == 16) write_new = true;
    else if ((st - 1u) <= 1u && no <= 5u) {
        // Analog kiri didorong: biarkan game yang memutar hunter (smooth seperti tanpa focus).
        // facing28 disamakan agar putaran ke arah kamera mulai dari arah hunter saat analog dilepas.
        if ((int32_t)v > 49) { G.facing28 = LD16(a + PL_FACING); return ret; }
        write_new = true;
    } else return ret;
    // ranged weapons: walking while aiming can count as a weapon action; never steer the walk there
    if (write_new && gun && !may_face(a)) { G.facing28 = LD16(a + PL_FACING); turn_vel = 0; return ret; }
    if (write_new) { ST32(a + PL_FACING, tmp); ST32(a + 0x1000u + 1184u, tmp); }
    return ret;
}

// hook 3 (0x34a0): pad bit mapping. The binary saves 16 bytes of the pad block, ANDs them with
// 0xFFFFFFFF (no-op, a former button mask) and restores them after the original returns.
static uint32_t hook_pad(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    if (++n_pad == 1) DBG("[focus-mode] pad hook running");
    uint32_t cur = local_player_raw();
    uint32_t pc = padctx();
    if (!pc || !is_local(cur) || (int16_t)LD16(cur + PL_HP) <= 0)
        return ((Fn4)P(G.orig_pad))(a, b, c, d);
    uint32_t blk = pc + 0x6B9Cu, saved[4];
    for (int i = 0; i < 4; i++) { saved[i] = LD32(blk + 4u * i); ST32(blk + 4u * i, saved[i] & 0xFFFFFFFFu); }
    uint32_t r = ((Fn4)P(G.orig_pad))(a, b, c, d);
    for (int i = 0; i < 4; i++) ST32(blk + 4u * i, saved[i]);
    return r;
}

// hook 4 (0x3388): in this build only forwards to the original, so it is not installed.

// frame hook (0xc0)
static uint32_t frame_hook(uint32_t a) {
    forge_hook_getContext();
    uint32_t r = orig_frame(a);
    if (G.base) G.frame44++;
    if (G.frame44 % 300u == 0 && n_summary < 8) {
        n_summary++;
        DBG("[focus-mode] frames=%u A=%u B=%u pad=%u aim=%u off_timed=%u off_hold=%u state=%u padbits=%08x local=%08x ms=%u",
            G.frame44, n_a, n_b, n_pad, n_aim, S.off_timed, S.off_hold, S.state, get_pad_bits(), local_player_raw(), S.ms);
    }
    return r;
}

static bool install(uint32_t base) {                          // 0x39f4
    if (G.installed) return true;
    G.base = base;
    if (!base || (base & 0xFFFu)) return false;
    forge_hook_create((void *)P(base + HK_UPDATE_A), (void *)hook_a,   (void **)&G.orig_a);
    forge_hook_create((void *)P(base + HK_UPDATE_B), (void *)hook_b,   (void **)&G.orig_b);
    forge_hook_create((void *)P(base + HK_PADMAP),   (void *)hook_pad, (void **)&G.orig_pad);
    // hook 4 (HK_LOCKON, 0x3388) only forwards to the original in the binary, so it is left out.
    G.installed = G.orig_a && G.orig_b && G.orig_pad;
    forge_hook_create((void *)P(base + HK_AIM_TURN), (void *)hook_aim, (void **)&orig_aim);   // optional
    DBG("[focus-mode] aim hook orig=%08x", orig_aim);
    forge_hook_create((void *)P(base + HK_HUNT_MENU), (void *)hook_menu, (void **)&orig_menu);   // optional
    DBG("[focus-mode] menu hook orig=%08x", orig_menu);
    DBG("[focus-mode] build v45");
    DBG("[focus-mode] base=%08x origA=%08x origB=%08x origPad=%08x installed=%u", base, G.orig_a, G.orig_b, G.orig_pad, G.installed);
    return G.installed;
}

// ---- crosshair (hold mode only) -------------------------------------------------------
EXPORT void forge_onImGuiFreeRender(void) {                   // 0x170 + 0x778
    uint32_t tick = counter_low();
    bool hud = g_hud_on && tick - g_hud_at < 150u * TICKS_PER_MS;   // no blinking between game frames
    if (preview_on && tick - preview_at > 2000u * TICKS_PER_MS) preview_on = 0;
    if (part_shown && tick - part_shown_at > 1500u * TICKS_PER_MS) part_shown = 0;
    if (preview_on) draw_notice(0x70E860u, 1.0f);
    if (g_has_target) { mon_at = tick; mon_seen = 1; }
    bool always = S.ind_always && S.dir == 1 && mon_seen && tick - mon_at < 300u * TICKS_PER_MS;
    if (adj_shown && tick - adj_at > 1500u * TICKS_PER_MS) {
        adj_shown = 0;
        if (cfg_dirty) { cfg_dirty = 0; ini_save(); }           // saved after the last press, not per press
    }
    if (adj_shown) draw_adjust((int32_t)(adj_horiz ? S.haim_adj : S.vaim_adj) - 10, adj_horiz);
    if (part_shown || preview_on || always) {
        {
            float *pio = (float *)igGetIO_Nil();
            float base = pio[3] / 360.0f, k = base * scale_of(S.part_size), bx, by;
            place(S.part_x, S.part_y, 116.0f * k, 40.0f * k, pio[2], pio[3], &bx, &by);
            float x = bx + 3.0f * k, y = by + 3.0f * k;
            void *d = igGetForegroundDrawList_Nil();
            static const uint8_t slot_part[3] = { 1, 0, 2 };
            ImDrawList_AddRectFilled(d, (ImVec2){ x - 3.0f * k, y - 3.0f * k }, (ImVec2){ x + 113.0f * k, y + 37.0f * k }, 0xC81E1612u, 7.0f * k, 0);
            for (int i = 0; i < 3; i++) {
                ImVec2 a = { x + (float)i * 38.0f * k, y }, e = { a.x + 34.0f * k, y + 34.0f * k };
                bool sel = slot_part[i] == S.part;
                if (sel) ImDrawList_AddRectFilled(d, a, e, 0xFF2878E0u, 5.0f * k, 0);
                const uint32_t *g = slot_part[i] == 1 ? ICON_HEAD : slot_part[i] == 2 ? ICON_TAIL : ICON_BODY;
                draw_icon(d, g, a.x + 2.0f * k, a.y + 2.0f * k, 1.25f * k, sel ? 0xFFFFFFFFu : 0xC0B0B0B0u);
            }
        }
    }
    if (!hud) return;
    if (!S.note_off && !preview_on) {   // green = normal, yellow = Monster mode without a target
        float t = (float)(tick - g_note_at) / (float)(180u * TICKS_PER_MS);
        draw_notice((S.dir == 1 && !g_has_target) ? 0x20C8FFu : 0x70E860u, t < 1.0f ? t : 1.0f);
    }
    if (S.ch_off) return;
    bool mon = S.dir == 1;
    if (mon ? !g_mark_on : S.state != 2) return;   // Monster mode: marker on the locked part
    float mkx = 0.5f, mky = 0.5f;
    if (mon) {   // read the newest joint / monster position and camera now
        uint32_t m = g_mat, info = g_info;
        float tx, ty, tz;
        if (m) {
            tx = *(volatile float *)P(m + 0x30u); ty = *(volatile float *)P(m + 0x34u); tz = *(volatile float *)P(m + 0x38u);
        } else {
            tx = *(volatile float *)P(info + 0x40u) + g_off[0];
            ty = *(volatile float *)P(info + 0x44u) + g_off[1];
            tz = *(volatile float *)P(info + 0x48u) + g_off[2];
        }
        if (!project(g_cam, tx, ty, tz, &mkx, &mky)) return;
    }
    float *io = (float *)igGetIO_Nil();
    float w = io[2], h = io[3];
    float u = w / 640.0f, v = h / 360.0f;
    if (v < u) u = v;
    uint32_t size_pct = SIZE_VALS[S.ch_size < SIZE_COUNT ? S.ch_size : 2];
    u = u * (float)size_pct / 100.0f;
    float cx = w * mkx, cy = h * mky;
    void *dl = igGetForegroundDrawList_Nil();
    const uint32_t col = with_alpha(COLOR_VALS[S.ch_color < COLOR_COUNT ? S.ch_color : 0], 0xEBu);
    const uint32_t dark = with_alpha(0x101010u, 0x8Cu);

    if (S.crosshair == 1) {
        ImVec2 c = { cx, cy };
        ImDrawList_AddCircle(dl, c, 7.0f * u, dark, 48, 3.0f * u);
        ImDrawList_AddCircle(dl, c, 7.0f * u, col, 48, 1.5f * u);
        ImDrawList_AddCircleFilled(dl, c, 2.6f * u, dark, 24);
        ImDrawList_AddCircleFilled(dl, c, 1.8f * u, col, 24);
        static const float dir[3][2] = { { -0.866f, -0.5f }, { 0.866f, -0.5f }, { 0.0f, 1.0f } };
        for (int i = 0; i < 3; i++) {
            float dx = dir[i][0], dy = dir[i][1];
            ImVec2 tip = { c.x + dx * 9.5f * u, c.y + dy * 9.5f * u };
            ImVec2 left = { c.x + dx * 7.0f * u - dy * 1.5f * u, c.y + dy * 7.0f * u + dx * 1.5f * u };
            ImVec2 right = { c.x + dx * 7.0f * u + dy * 1.5f * u, c.y + dy * 7.0f * u - dx * 1.5f * u };
            ImDrawList_AddTriangleFilled(dl, tip, left, right, col);
        }
        return;
    }

    ImDrawList_AddRectFilled(dl, (ImVec2){ cx - 8 * u, cy - 0.5f * u }, (ImVec2){ cx - 3 * u, cy + 0.5f * u }, col, 0.0f, 0);
    ImDrawList_AddRectFilled(dl, (ImVec2){ cx + 3 * u, cy - 0.5f * u }, (ImVec2){ cx + 8 * u, cy + 0.5f * u }, col, 0.0f, 0);
    ImDrawList_AddRectFilled(dl, (ImVec2){ cx - 0.5f * u, cy - 8 * u }, (ImVec2){ cx + 0.5f * u, cy - 3 * u }, col, 0.0f, 0);
    ImDrawList_AddRectFilled(dl, (ImVec2){ cx - 0.5f * u, cy + 3 * u }, (ImVec2){ cx + 0.5f * u, cy + 8 * u }, col, 0.0f, 0);
}

// =========================================================================================
// settings file: savedata:/focus_mode_merged.ini
// =========================================================================================
static const char INI_HEAD[] =
    "; Focus Mode settings (created automatically). Edit, then restart the game.\n"
    "; TimedEnabled: true or false - turn timed focus on or off.\n"
    "TimedEnabled = ";
static const char INI_MID1[] =
    "\n; TimedButton: L, ZL or Y - button used for timed focus.\n"
    "TimedButton = ";
static const char INI_MID2[] =
    "\n; HoldEnabled: true or false - turn hold focus on or off.\n"
    "HoldEnabled = ";
static const char INI_MID3[] =
    "\n; HoldButton: ZL, ZR, L or R - button used for hold focus.\n"
    "HoldButton = ";
static const char INI_MID4[] =
    "\n; HoldMode: Hold or Toggle - Hold = aktif saat ditahan, Toggle = tekan sekali on/off.\n"
    "HoldMode = ";
static const char INI_MID5[] =
    "\n; CrosshairStyle: 1 = Plus, 2 = Circle.\n"
    "CrosshairStyle = ";
static const char INI_MID6[] =
    "\n; CrosshairSize: 50, 75, 100, 125, 150, 175, 200 (percent).\n"
    "CrosshairSize = ";
static const char INI_COLOR[] =
    "\n; CrosshairColor: Cream, Red, Orange, Yellow, Green, Cyan, Blue or Purple.\n"
    "CrosshairColor = ";
static const char INI_OPACITY[] =
    "\n; CrosshairOpacity: 10, 25, 40, 50, 60, 75, 90, 100 (percent).\n"
    "CrosshairOpacity = ";
static const char INI_DIR[] =
    "\n; FocusTarget: Camera or Monster (the monster selected with Target Cam).\n"
    "FocusTarget = ";
static const char INI_SHOW[] =
    "\n; CrosshairEnabled: true or false. In Monster mode it marks the locked part.\n"
    "CrosshairEnabled = ";
static const char INI_PART[] =
    "\n; TargetPart: Body, Head or Tail (Monster mode).\n"
    "TargetPart = ";
static const char INI_PBTN[] =
    "\n; PartSwitchButton: Off, L3, R3 or LeftRightDpad (hold L).\n"
    "PartSwitchButton = ";
static const char INI_NOTE[] =
    "\n; FocusIndicator: true or false (FOCUS notice).\n"
    "FocusIndicator = ";
static const char INI_LAYOUT[] =
    "\n; X / Y: 1 to 100 (1 = left / top edge).\n"
    "; Size: 10 to 100 (percent) in steps of 5.";
static const char INI_VAIM[] =
    "\n; GunnerVerticalAim: true or false. GunnerAimAdjust: -10 to 10 (degrees).\n"
    "GunnerVerticalAim = ";
static const char INI_DPAD[] =
    "\n; DpadAimAdjust: true or false. PartIndicatorAlways: true or false.\n"
    "DpadAimAdjust = ";
static const char INI_HAIM[] =
    "\n; GunnerYawAdjust: -10 to 10 (degrees, + is right).\n"
    "GunnerYawAdjust = ";
static const char INI_LOCK[] =
    "\n; GunnerAimLock: Free (moving the aim releases it) or Always.\n"
    "GunnerAimLock = ";
static const char INI_RHOLD[] =
    "\n; GunnerRHoldLock: true or false.\n"
    "GunnerRHoldLock = ";
static const char INI_FREE[] =
    "\n; FreeMoves: weapon action numbers (hex, comma separated) that focus must not turn, e.g. 01a, 01b\n"
    "FreeMoves = ";
static const char INI_MID7[] =
    "\n; DurationMs: how long one press of the timed focus button keeps focus on (100-60000).\n"
    "DurationMs = ";

static char *scat(char *d, const char *s) { while (*s) *d++ = *s++; *d = 0; return d; }
static char *utoa(char *d, uint32_t v) {
    char t[12]; int n = 0;
    if (!v) t[n++] = '0';
    while (v) { t[n++] = (char)('0' + v % 10u); v /= 10u; }
    while (n) *d++ = t[--n];
    *d = 0; return d;
}
// line-start key lookup, case-insensitive; returns pointer just after the key
static const char *find_key(const char *buf, const char *key) {
    const char *p = buf;
    for (;;) {
        const char *q = p;
        while (*q == ' ') q++;
        int i = 0;
        while (key[i] && ((key[i] | 32) == (q[i] | 32))) i++;
        if (!key[i]) return q + i;
        while (*p && *p != '\n') p++;
        if (!*p) return 0;
        p++;
    }
}
static const char *skip_value_prefix(const char *v) { while (*v == ' ' || *v == '\t' || *v == '=') v++; return v; }
static uint32_t parse_u(const char *v) {
    uint32_t acc = 0;
    while ((uint8_t)(*v - '0') < 10u) { acc = acc * 10u + (uint32_t)(*v++ - '0'); if (acc > 100000u) acc = 100000u; }
    return acc;
}
static bool parse_bool(const char *v, bool *out) {
    char c = *v, lc = (char)(c | 32), l1 = (char)(v[1] | 32);
    bool on  = lc == 't' || lc == 'y' || c == '1' || (lc == 'o' && l1 == 'n');
    bool off = lc == 'f' || lc == 'n' || c == '0' || (lc == 'o' && l1 == 'f');
    if (on) { *out = true; return true; }
    if (off) { *out = false; return true; }
    return false;
}
static bool token_eq(const char *v, const char *name) {
    // match name at start of v, case-insensitive, next char must not be alnum
    int i = 0;
    while (name[i]) {
        char a = v[i], b = name[i];
        if ((a | 32) != (b | 32)) return false;
        i++;
    }
    char c = v[i];
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) return false;
    return true;
}
static bool parse_timed_btn(const char *v, uint8_t *out) {
    for (uint8_t i = 0; i < TIMED_BTN_COUNT; i++) {
        if (token_eq(v, TIMED_BTN_NAMES[i])) { *out = i; return true; }
    }
    return false;
}
static bool parse_hold_btn(const char *v, uint8_t *out) {
    for (uint8_t i = 0; i < HOLD_BTN_COUNT; i++) {
        if (token_eq(v, HOLD_BTN_NAMES[i])) { *out = i; return true; }
    }
    return false;
}
static void fix_btn_conflict(void) {
    if (timed_bit() != hold_bit()) return;
    // Keep timed button, move hold to next non-conflicting option.
    for (uint32_t i = 1; i <= HOLD_BTN_COUNT; i++) {
        uint8_t ni = (uint8_t)((S.hold_btn + i) % HOLD_BTN_COUNT);
        if (HOLD_BTNS[ni] != timed_bit()) { S.hold_btn = ni; return; }
    }
}
static void apply_ini(const char *buf) {
    // Backward compat: old "Enabled" applies to both modes unless overridden below.
    const char *p = find_key(buf, "Enabled");
    if (p) {
        bool on = false;
        if (parse_bool(skip_value_prefix(p), &on)) { S.off_timed = !on; S.off_hold = !on; }
    }
    p = find_key(buf, "TimedEnabled");
    if (p) {
        bool on = false;
        if (parse_bool(skip_value_prefix(p), &on)) S.off_timed = !on;
    }
    p = find_key(buf, "TimedButton");
    if (p) {
        uint8_t b = 0;
        if (parse_timed_btn(skip_value_prefix(p), &b)) S.timed_btn = b;
    }
    p = find_key(buf, "HoldEnabled");
    if (p) {
        bool on = false;
        if (parse_bool(skip_value_prefix(p), &on)) S.off_hold = !on;
    }
    p = find_key(buf, "HoldButton");
    if (p) {
        uint8_t b = 0;
        if (parse_hold_btn(skip_value_prefix(p), &b)) S.hold_btn = b;
    }
    p = find_key(buf, "HoldMode");
    if (p) {
        const char *v = skip_value_prefix(p);
        if (token_eq(v, "Toggle") || token_eq(v, "1")) S.hold_mode = 1;
        else if (token_eq(v, "Hold") || token_eq(v, "0")) S.hold_mode = 0;
    }
    p = find_key(buf, "CrosshairStyle");
    if (p) {
        const char *v = skip_value_prefix(p);
        if (token_eq(v, "Off") || token_eq(v, "3")) S.ch_off = 1;
        else if (token_eq(v, "Circle") || token_eq(v, "2")) S.crosshair = 1;
        else if (token_eq(v, "Plus") || token_eq(v, "1") || token_eq(v, "0")) S.crosshair = 0;
    }
    p = find_key(buf, "CrosshairSize");
    if (p) {
        uint32_t n = parse_u(skip_value_prefix(p));
        for (uint8_t i = 0; i < SIZE_COUNT; i++) if (SIZE_VALS[i] == n) { S.ch_size = i; break; }
    }
    p = find_key(buf, "CrosshairColor");
    if (p) {
        const char *v = skip_value_prefix(p);
        for (uint8_t i = 0; i < COLOR_COUNT; i++) if (token_eq(v, COLOR_NAMES[i])) { S.ch_color = i; break; }
    }
    p = find_key(buf, "CrosshairOpacity");
    if (p) {
        uint32_t n = parse_u(skip_value_prefix(p));
        for (uint8_t i = 0; i < OPACITY_COUNT; i++) if (OPACITY_VALS[i] == n) { S.ch_opacity = i; break; }
    }
    p = find_key(buf, "FocusTarget");
    if (p) {
        const char *v = skip_value_prefix(p);
        if (token_eq(v, "Monster")) S.dir = 1;
        else if (token_eq(v, "Camera")) S.dir = 0;
    }
    p = find_key(buf, "CrosshairEnabled");
    if (p) {
        const char *v = skip_value_prefix(p);
        if (token_eq(v, "false")) S.ch_off = 1;
        else if (token_eq(v, "true")) S.ch_off = 0;
    }
    p = find_key(buf, "TargetPart");
    if (p) {
        const char *v = skip_value_prefix(p);
        for (uint8_t i = 0; i < PART_COUNT; i++) if (token_eq(v, PART_NAMES[i])) S.part = i;
    }
    p = find_key(buf, "PartSwitchButton");
    if (p) {
        const char *v = skip_value_prefix(p);
        for (uint8_t i = 0; i < PART_BTN_COUNT; i++) if (token_eq(v, PART_BTN_KEYS[i])) S.part_btn = i;
        if (token_eq(v, "D-Pad")) S.part_btn = 3;
    }
    p = find_key(buf, "FocusIndicator");
    if (p) {
        const char *v = skip_value_prefix(p);
        if (token_eq(v, "false")) S.note_off = 1;
        else if (token_eq(v, "true")) S.note_off = 0;
    }
    p = find_key(buf, "NoticeX");
    if (p) {
        const char *v = skip_value_prefix(p);
        if ((uint8_t)(*v - '0') < 10u) { uint32_t n = parse_u(v); S.note_x = (uint8_t)(n > 100u ? 100u : n < 1u ? 1u : n); }
    }
    p = find_key(buf, "NoticeY");
    if (p) {
        const char *v = skip_value_prefix(p);
        if ((uint8_t)(*v - '0') < 10u) { uint32_t n = parse_u(v); S.note_y = (uint8_t)(n > 100u ? 100u : n < 1u ? 1u : n); }
    }
    p = find_key(buf, "PartIconX");
    if (p) {
        const char *v = skip_value_prefix(p);
        if ((uint8_t)(*v - '0') < 10u) { uint32_t n = parse_u(v); S.part_x = (uint8_t)(n > 100u ? 100u : n < 1u ? 1u : n); }
    }
    p = find_key(buf, "PartIconY");
    if (p) {
        const char *v = skip_value_prefix(p);
        if ((uint8_t)(*v - '0') < 10u) { uint32_t n = parse_u(v); S.part_y = (uint8_t)(n > 100u ? 100u : n < 1u ? 1u : n); }
    }
    p = find_key(buf, "NoticeSize");
    if (p) {
        const char *v = skip_value_prefix(p);
        for (uint8_t i = 0; i < SCALE_COUNT; i++) if (token_eq(v, SCALE_KEYS[i])) S.note_size = i;
    }
    p = find_key(buf, "PartIconSize");
    if (p) {
        const char *v = skip_value_prefix(p);
        for (uint8_t i = 0; i < SCALE_COUNT; i++) if (token_eq(v, SCALE_KEYS[i])) S.part_size = i;
    }
    if (S.dir == 1) S.off_hold = 0;
    p = find_key(buf, "GunnerVerticalAim");
    if (p) {
        const char *v = skip_value_prefix(p);
        if (token_eq(v, "false")) S.vaim_off = 1;
        else if (token_eq(v, "true")) S.vaim_off = 0;
    }
    p = find_key(buf, "GunnerAimAdjust");
    if (p) {
        const char *v = skip_value_prefix(p);
        bool neg = *v == '-';
        if (*v == '-' || *v == '+') v++;
        if ((uint8_t)(*v - '0') < 10u) {
            uint32_t n = parse_u(v);
            if (n > 10u) n = 10u;
            S.vaim_adj = (uint8_t)(neg ? 10u - n : 10u + n);
        }
    }
    p = find_key(buf, "DpadAimAdjust");
    if (p) {
        const char *v = skip_value_prefix(p);
        if (token_eq(v, "false")) S.dpad_off = 1;
        else if (token_eq(v, "true")) S.dpad_off = 0;
    }
    p = find_key(buf, "PartIndicatorAlways");
    if (p) {
        const char *v = skip_value_prefix(p);
        if (token_eq(v, "true")) S.ind_always = 1;
        else if (token_eq(v, "false")) S.ind_always = 0;
    }
    p = find_key(buf, "GunnerYawAdjust");
    if (p) {
        const char *v = skip_value_prefix(p);
        bool neg = *v == '-';
        if (*v == '-' || *v == '+') v++;
        if ((uint8_t)(*v - '0') < 10u) {
            uint32_t n = parse_u(v);
            if (n > 10u) n = 10u;
            S.haim_adj = (uint8_t)(neg ? 10u - n : 10u + n);
        }
    }
    p = find_key(buf, "GunnerAimLock");
    if (p) {
        const char *v = skip_value_prefix(p);
        if (token_eq(v, "Always")) S.lock_always = 1;
        else if (token_eq(v, "Free")) S.lock_always = 0;
    }
    p = find_key(buf, "GunnerRHoldLock");
    if (p) {
        const char *v = skip_value_prefix(p);
        if (token_eq(v, "false")) S.rhold_off = 1;
        else if (token_eq(v, "true")) S.rhold_off = 0;
    }
    p = find_key(buf, "FreeMoves");
    if (p) free_parse(skip_value_prefix(p));
    p = find_key(buf, "DurationMs");
    if (p) {
        uint32_t ms = parse_u(skip_value_prefix(p));
        if (ms) {
            if (ms < 100) ms = 100;
            if (ms > 60000) ms = 60000;
            S.ms = ms; S.ticks = ms * TICKS_PER_MS;
        }
    }
    fix_btn_conflict();
    S.hold_prev = 0;
    S.hold_toggle_on = 0;
}
static bool fs_write_ok(void) {
    return _ZN2nn2fs10DeleteFileEPKc && _ZN2nn2fs10CreateFileEPKcx && _ZN2nn2fs8OpenFileEPNS0_10FileHandleEPKci &&
           _ZN2nn2fs9WriteFileENS0_10FileHandleExPKvjRKNS0_11WriteOptionE && _ZN2nn2fs9FlushFileENS0_10FileHandleE &&
           _ZN2nn2fs9CloseFileENS0_10FileHandleE && _ZN2nn2fs14CommitSaveDataEPKc;
}
static void write_ini(const char *mp, const char *path) {
    if (!fs_write_ok()) return;
    char buf[3072];
    char *e = scat(buf, INI_HEAD);
    e = scat(e, S.off_timed ? "false" : "true");
    e = scat(e, INI_MID1);
    e = scat(e, TIMED_BTN_NAMES[S.timed_btn < TIMED_BTN_COUNT ? S.timed_btn : 0]);
    e = scat(e, INI_MID2);
    e = scat(e, S.off_hold ? "false" : "true");
    e = scat(e, INI_MID3);
    e = scat(e, HOLD_BTN_NAMES[S.hold_btn < HOLD_BTN_COUNT ? S.hold_btn : 0]);
    e = scat(e, INI_MID4);
    e = scat(e, HOLD_MODE_NAMES[S.hold_mode < HOLD_MODE_COUNT ? S.hold_mode : 0]);
    e = scat(e, INI_MID5);
    e = utoa(e, (uint32_t)(S.crosshair < CROSSHAIR_COUNT ? S.crosshair : 0) + 1u);
    e = scat(e, INI_MID6);
    e = utoa(e, SIZE_VALS[S.ch_size < SIZE_COUNT ? S.ch_size : 2]);
    e = scat(e, INI_COLOR);
    e = scat(e, COLOR_NAMES[S.ch_color < COLOR_COUNT ? S.ch_color : 0]);
    e = scat(e, INI_OPACITY);
    e = utoa(e, opacity_pct());
    e = scat(e, INI_DIR);
    e = scat(e, DIR_NAMES[S.dir == 1 ? 1 : 0]);
    e = scat(e, INI_SHOW);
    e = scat(e, S.ch_off ? "false" : "true");
    e = scat(e, INI_PART);
    e = scat(e, PART_NAMES[S.part < PART_COUNT ? S.part : 0]);
    e = scat(e, INI_PBTN);
    e = scat(e, PART_BTN_KEYS[S.part_btn < PART_BTN_COUNT ? S.part_btn : 0]);
    e = scat(e, INI_NOTE);
    e = scat(e, S.note_off ? "false" : "true");
    e = scat(e, INI_LAYOUT);
    e = scat(e, "\nNoticeX = ");
    e = utoa(e, S.note_x);
    e = scat(e, "\nNoticeY = ");
    e = utoa(e, S.note_y);
    e = scat(e, "\nNoticeSize = ");
    e = scat(e, SCALE_KEYS[S.note_size < SCALE_COUNT ? S.note_size : 0]);
    e = scat(e, "\nPartIconX = ");
    e = utoa(e, S.part_x);
    e = scat(e, "\nPartIconY = ");
    e = utoa(e, S.part_y);
    e = scat(e, "\nPartIconSize = ");
    e = scat(e, SCALE_KEYS[S.part_size < SCALE_COUNT ? S.part_size : 0]);
    e = scat(e, INI_VAIM);
    e = scat(e, S.vaim_off ? "false" : "true");
    e = scat(e, "\nGunnerAimAdjust = ");
    if (S.vaim_adj < 10) e = scat(e, "-");
    e = utoa(e, (uint32_t)(S.vaim_adj < 10 ? 10 - S.vaim_adj : S.vaim_adj - 10));
    e = scat(e, INI_DPAD);
    e = scat(e, S.dpad_off ? "false" : "true");
    e = scat(e, "\nPartIndicatorAlways = ");
    e = scat(e, S.ind_always ? "true" : "false");
    e = scat(e, INI_HAIM);
    if (S.haim_adj < 10) e = scat(e, "-");
    e = utoa(e, (uint32_t)(S.haim_adj < 10 ? 10 - S.haim_adj : S.haim_adj - 10));
    e = scat(e, INI_LOCK);
    e = scat(e, S.lock_always ? "Always" : "Free");
    e = scat(e, INI_RHOLD);
    e = scat(e, S.rhold_off ? "false" : "true");
    e = scat(e, INI_FREE);
    for (uint32_t i = 0; i < free_count; i++) {
        char t[8]; int k = 0;
        if (i) { t[k++] = ','; t[k++] = ' '; }
        for (int sh = 8; sh >= 0; sh -= 4) t[k++] = "0123456789abcdef"[(free_moves[i] >> sh) & 15];
        t[k] = 0;
        e = scat(e, t);
    }
    e = scat(e, INI_MID7);
    e = utoa(e, S.ms);
    e = scat(e, "\n");
    uint32_t len = (uint32_t)(e - buf), fh = 0;
    static const uint32_t opt = 1;                       // flush on write
    _ZN2nn2fs10DeleteFileEPKc(path);
    if (_ZN2nn2fs10CreateFileEPKcx(path, (int64_t)len) == 0 &&
        _ZN2nn2fs8OpenFileEPNS0_10FileHandleEPKci(&fh, path, 2) == 0) {
        if (_ZN2nn2fs9WriteFileENS0_10FileHandleExPKvjRKNS0_11WriteOptionE(fh, 0, buf, len, &opt) == 0)
            _ZN2nn2fs9FlushFileENS0_10FileHandleE(fh);
        _ZN2nn2fs9CloseFileENS0_10FileHandleE(fh);
    }
    _ZN2nn2fs14CommitSaveDataEPKc(mp);
}
static const char *save_path(char *path) {
    const char *mp = forge_fs_getSaveDataMountPoint();
    if (!mp || !*mp) mp = "savedata";
    scat(scat(path, mp), ":/focus_mode_merged.ini");
    return mp;
}
void ini_load(void) {
    if (!forge_fs_mountSaveData()) return;
    char path[96]; const char *mp = save_path(path);
    uint32_t h = 0;
    if (forge_fs_openFile(path, 1, &h)) {
        int64_t sz = 0; char buf[3072];
        forge_fs_getFileSize(h, &sz);
        uint32_t n = sz > 3071 ? 3071u : (uint32_t)sz;
        if (!forge_fs_readFile(h, 0, buf, n)) n = 0;
        buf[n] = 0;
        forge_fs_closeFile(h);
        apply_ini(buf);
    } else {
        write_ini(mp, path);
    }
    forge_fs_unmountSaveData();
}
void ini_save(void) {
    if (!forge_fs_mountSaveData()) return;
    char path[96]; const char *mp = save_path(path);
    write_ini(mp, path);
    forge_fs_unmountSaveData();
}

// =========================================================================================
// Purple-lib "Mod Options" row
// =========================================================================================
#define PURPLELIB_ROW_DISABLED 4u  /* API v5+: row is grayed out and cannot be activated */

static uint32_t g_purple_api = 0;

typedef struct {
    const char *label; const char *desc; const char *const *choices; uint32_t choice_count;
    uint32_t kind; int32_t min_val, max_val, step; const char *unit; uint32_t flags;
} PurpleRow;
typedef struct {
    uint32_t size; void *user_data;
    const char *(*get_title)(void *ud);
    uint32_t row_count;
    int (*describe_row)(void *ud, uint32_t lang, uint32_t row, PurpleRow *out);
    uint32_t (*get_value)(void *ud, uint32_t row);
    void (*set_value)(void *ud, uint32_t row, uint32_t val);
    void (*on_close)(void *ud);
    const char *(*format_value)(void *ud, uint32_t lang, uint32_t row, uint32_t val);
    void (*on_activate)(void *ud, uint32_t row);
    uint32_t reserved[3];                                      // api >= 5 has 52 bytes
} PurpleOptionsSet;
typedef struct { uint32_t api_version; int (*add_options)(const PurpleOptionsSet *set); } PurpleLibReg;

static const char *pl_title(void *ud) { (void)ud; return "Focus Mode"; }
static int pl_describe_row(void *ud, uint32_t lang, uint32_t row, PurpleRow *out) {
    (void)ud; (void)lang;
    if (row == 0) {
        out->label = "Instant Focus";
        out->desc  = "Turn instant focus on or off.";
        out->kind = 2; out->min_val = 2;
        return 1;
    }
    if (row == 1) {
        out->label = "Instant Focus Button";
        out->desc  = S.dir == 1 ? "Instant Focus is off while Focus Direction is Monster." : S.off_timed ? "Enable Instant Focus to change this." : "Button used for Instant Focus (L or ZL). Must match the in-game native Focus Lock button (L or ZL).";
        out->kind = 0;
        out->choices = TIMED_BTN_NAMES;
        out->choice_count = TIMED_BTN_COUNT;
        if ((S.off_timed || S.dir == 1) && g_purple_api >= 5) out->flags |= PURPLELIB_ROW_DISABLED;
        return 1;
    }
    if (row == 2) {
        out->label = "Manual Focus";
        out->desc  = "Turn manual focus on or off.";
        out->kind = 2; out->min_val = 2;
        return 1;
    }
    if (row == 3) {
        out->label = "Manual Focus Button";
        out->desc  = S.off_hold ? "Enable Manual Focus to change this." : "Button used for manual focus (ZL, ZR, L or R; cannot be same as Instant Button).";
        out->kind = 0;
        out->choices = HOLD_BTN_NAMES;
        out->choice_count = HOLD_BTN_COUNT;
        if (S.off_hold && g_purple_api >= 5) out->flags |= PURPLELIB_ROW_DISABLED;
        return 1;
    }
    if (row == 4) {
        out->label = "Manual Focus Mode";
        out->desc  = S.off_hold ? "Enable Manual Focus to change this." : "Hold = active while button is held. Toggle = press once to turn on/off.";
        out->kind = 0;
        out->choices = HOLD_MODE_NAMES;
        out->choice_count = HOLD_MODE_COUNT;
        if (S.off_hold && g_purple_api >= 5) out->flags |= PURPLELIB_ROW_DISABLED;
        return 1;
    }
    if (row == 5) {
        out->label = "Crosshair";
        out->desc  = S.off_hold ? "Enable Manual Focus to change this." : "Crosshair style shown while hold focus is active.";
        out->kind = 0;
        out->choices = CROSSHAIR_NAMES;
        out->choice_count = CROSSHAIR_COUNT;
        if (S.off_hold && g_purple_api >= 5) out->flags |= PURPLELIB_ROW_DISABLED;
        return 1;
    }
    if (row == 6) {
        out->label = "Crosshair Size";
        out->desc  = S.off_hold ? "Enable Manual Focus to change this." : "Change crosshair size.";
        out->kind = 0;
        out->choices = SIZE_NAMES;
        out->choice_count = SIZE_COUNT;
        if (S.off_hold && g_purple_api >= 5) out->flags |= PURPLELIB_ROW_DISABLED;
        return 1;
    }
    if (row == 7 || row == 8) {
        out->label = row == 7 ? "Crosshair Color" : "Crosshair Opacity";
        out->desc  = S.off_hold ? "Enable Manual Focus to change this." : (row == 7 ? "Change crosshair color." : "Change crosshair opacity.");
        out->kind = 0;
        out->choices = row == 7 ? COLOR_NAMES : OPACITY_NAMES;
        out->choice_count = row == 7 ? COLOR_COUNT : OPACITY_COUNT;
        if (S.off_hold && g_purple_api >= 5) out->flags |= PURPLELIB_ROW_DISABLED;
        return 1;
    }
    if (row == 9) {
        out->label = "Focus Direction";
        out->desc  = "Camera: face the camera. Monster: face the Target Cam monster.";
        out->kind = 0;
        out->choices = DIR_NAMES;
        out->choice_count = DIR_COUNT;
        return 1;
    }
    if (row >= 10 && row <= 12) {
        out->kind = 0;
        if (row == 10) {
            out->label = "Show Crosshair";
            out->desc  = "Monster mode: the crosshair sits on the locked part.";
            out->choices = SHOW_NAMES; out->choice_count = 2;
        } else if (row == 11) {
            out->label = "Target Part";
            out->desc  = "Part to face in Monster mode.";
            out->choices = PART_NAMES; out->choice_count = PART_COUNT;
        } else {
            out->label = "Part Switch Button";
            out->desc  = "Changes the part. L + Left: next, L + Right: previous.";
            out->choices = PART_BTN_NAMES; out->choice_count = PART_BTN_COUNT;
        }
        return 1;
    }
    if (row == 13) {
        out->label = "Focus Indicator";
        out->desc  = "Show a FOCUS notice while focus is active.";
        out->kind = 0;
        out->choices = SHOW_NAMES; out->choice_count = 2;
        return 1;
    }
    if (row == 14) {
        out->label = "Notice X";
        out->desc  = "1 = left edge, 100 = right edge.";
        out->kind = 0;
        out->choices = XY_NAMES; out->choice_count = XY_COUNT;
        return 1;
    }
    if (row == 15) {
        out->label = "Notice Y";
        out->desc  = "1 = top, 100 = bottom.";
        out->kind = 0;
        out->choices = XY_NAMES; out->choice_count = XY_COUNT;
        return 1;
    }
    if (row == 16) {
        out->label = "Notice Size";
        out->desc  = "A preview is shown for 2 seconds.";
        out->kind = 0;
        out->choices = SCALE_NAMES; out->choice_count = SCALE_COUNT;
        return 1;
    }
    if (row == 17) {
        out->label = "Part Icon X";
        out->desc  = "1 = left edge, 100 = right edge.";
        out->kind = 0;
        out->choices = XY_NAMES; out->choice_count = XY_COUNT;
        return 1;
    }
    if (row == 18) {
        out->label = "Part Icon Y";
        out->desc  = "1 = top, 100 = bottom.";
        out->kind = 0;
        out->choices = XY_NAMES; out->choice_count = XY_COUNT;
        return 1;
    }
    if (row == 19) {
        out->label = "Part Icon Size";
        out->desc  = "A preview is shown for 2 seconds.";
        out->kind = 0;
        out->choices = SCALE_NAMES; out->choice_count = SCALE_COUNT;
        return 1;
    }
    if (row == 20 || row == 21) {
        out->kind = 0;
        if (row == 20) {
            out->label = "Gunner Vertical Aim";
            out->desc  = "Monster mode: aim up or down at the part while aiming.";
            out->choices = SHOW_NAMES; out->choice_count = 2;
        } else {
            out->label = "Gunner Vertical Adjust";
            out->desc  = "Degrees added: + aims higher, - aims lower.";
            out->choices = ADJ_NAMES; out->choice_count = ADJ_COUNT;
        }
        return 1;
    }
    if (row == 22 || row == 23) {
        out->kind = 0;
        if (row == 22) {
            out->label = "D-Pad Aim Adjust";
            out->desc  = "Ranged weapons only (after aiming once): standing still, not aiming.";
            out->choices = SHOW_NAMES; out->choice_count = 2;
        } else {
            out->label = "Part Indicator";
            out->desc  = "Auto Hide: after switching. Always: whenever a monster is targeted.";
            out->choices = IND_NAMES; out->choice_count = 2;
        }
        return 1;
    }
    if (row == 24) {
        out->label = "Gunner Horizontal Adjust";
        out->desc  = "While aiming in Monster mode: + right, - left (degrees).";
        out->kind = 0;
        out->choices = ADJ_NAMES; out->choice_count = ADJ_COUNT;
        return 1;
    }
    if (row == 25) {
        out->desc  = "Free On Input: moving the aim releases the lock until you aim again. Always: keep locking.";
        out->label = "Gunner: Aim Lock";
        out->kind = 0;
        out->choices = LOCK_NAMES; out->choice_count = 2;
        return 1;
    }
    if (row == 26) {
        out->label = "Gunner: R-Hold Lock";
        out->desc  = "Lock the camera on the part while R is held (bowgun aim; also bow charge).";
        out->kind = 0;
        out->choices = SHOW_NAMES; out->choice_count = 2;
        return 1;
    }
    return 0;
}
static uint32_t pl_get_row(void *ud, uint32_t row) {
    (void)ud;
    if (row == 0) return S.off_timed || S.dir == 1;
    if (row == 1) return S.timed_btn;
    if (row == 2) return S.off_hold;
    if (row == 3) return S.hold_btn;
    if (row == 4) return S.hold_mode;
    if (row == 5) return S.crosshair;
    if (row == 6) return S.ch_size;
    if (row == 7) return S.ch_color;
    if (row == 8) return S.ch_opacity;
    if (row == 9) return S.dir;
    if (row == 10) return !S.ch_off;
    if (row == 11) return S.part;
    if (row == 12) return S.part_btn;
    if (row == 13) return !S.note_off;
    if (row == 14) return S.note_x - 1u;
    if (row == 20) return !S.vaim_off;
    if (row == 22) return !S.dpad_off;
    if (row == 25) return S.lock_always;
    if (row == 26) return !S.rhold_off;
    if (row == 24) return S.haim_adj;
    if (row == 23) return S.ind_always;
    if (row == 21) return S.vaim_adj;
    if (row == 15) return S.note_y - 1u;
    if (row == 16) return S.note_size;
    if (row == 17) return S.part_x - 1u;
    if (row == 18) return S.part_y - 1u;
    if (row == 19) return S.part_size;
    return 0;
}
static void pl_set_row(void *ud, uint32_t row, uint32_t val) {
    (void)ud;
    if (row == 0) {
        if (S.dir == 1) return;
        S.off_timed = (uint8_t)(val & 1u);
        if (S.off_timed) { S.prev = 0; S.timed_on = 0; }
    } else if (row == 1) {
        if (S.off_timed || S.dir == 1) return;
        if (val < TIMED_BTN_COUNT) S.timed_btn = (uint8_t)val;
        S.prev = 0; S.timed_on = 0;
        if (timed_bit() == hold_bit()) {
            // Keep timed choice; move hold to a different button.
            for (uint32_t i = 1; i <= HOLD_BTN_COUNT; i++) {
                uint8_t ni = (uint8_t)((S.hold_btn + i) % HOLD_BTN_COUNT);
                if (HOLD_BTNS[ni] != timed_bit()) { S.hold_btn = ni; break; }
            }
            S.hold_prev = 0; S.hold_toggle_on = 0;
        }
    } else if (row == 2) {
        S.off_hold = (uint8_t)(val & 1u);
        if (S.off_hold) { S.hold_prev = 0; S.hold_toggle_on = 0; }
    } else if (row == 3) {
        if (S.off_hold) return;
        if (val < HOLD_BTN_COUNT) S.hold_btn = (uint8_t)val;
        S.hold_prev = 0; S.hold_toggle_on = 0;
        if (hold_bit() == timed_bit()) {
            // Keep hold choice; move timed to the other option.
            S.timed_btn = (uint8_t)((S.timed_btn + 1) % TIMED_BTN_COUNT);
            S.prev = 0; S.timed_on = 0;
        }
    } else if (row == 4) {
        if (S.off_hold) return;
        if (val < HOLD_MODE_COUNT) S.hold_mode = (uint8_t)val;
        S.hold_prev = 0; S.hold_toggle_on = 0;
    } else if (row == 5) {
        if (S.off_hold) return;
        if (val < CROSSHAIR_COUNT) S.crosshair = (uint8_t)val;
    } else if (row == 6) {
        if (S.off_hold) return;
        if (val < SIZE_COUNT) S.ch_size = (uint8_t)val;
    } else if (row == 7) {
        if (S.off_hold) return;
        if (val < COLOR_COUNT) S.ch_color = (uint8_t)val;
    } else if (row == 8) {
        if (S.off_hold) return;
        if (val < OPACITY_COUNT) S.ch_opacity = (uint8_t)val;
    } else if (row == 9) {
        if (val < DIR_COUNT) S.dir = (uint8_t)val;
        if (S.dir == 1) { S.timed_on = 0; S.off_hold = 0; }    // Manual Focus stays usable
    } else if (row == 10) {
        if (val < 2u) S.ch_off = (uint8_t)!val;
    } else if (row == 11) {
        if (val < PART_COUNT) S.part = (uint8_t)val;
    } else if (row == 12) {
        if (val < PART_BTN_COUNT) S.part_btn = (uint8_t)val;
    } else if (row == 13) {
        if (val < 2u) S.note_off = (uint8_t)!val;
    } else if (row == 24) {
        if (val < ADJ_COUNT) S.haim_adj = (uint8_t)val;
    } else if (row == 26) {
        if (val < 2u) S.rhold_off = (uint8_t)!val;
    } else if (row == 25) {
        if (val < 2u) S.lock_always = (uint8_t)val;
    } else if (row == 22) {
        if (val < 2u) S.dpad_off = (uint8_t)!val;
    } else if (row == 23) {
        if (val < 2u) S.ind_always = (uint8_t)val;
    } else if (row == 20) {
        if (val < 2u) S.vaim_off = (uint8_t)!val;
    } else if (row == 21) {
        if (val < ADJ_COUNT) S.vaim_adj = (uint8_t)val;
    } else if (row == 14) {
        if (val < XY_COUNT) S.note_x = (uint8_t)(val + 1u);
        preview_at = counter_low(); preview_on = 1;
    } else if (row == 15) {
        if (val < XY_COUNT) S.note_y = (uint8_t)(val + 1u);
        preview_at = counter_low(); preview_on = 1;
    } else if (row == 16) {
        if (val < SCALE_COUNT) S.note_size = (uint8_t)(val);
        preview_at = counter_low(); preview_on = 1;
    } else if (row == 17) {
        if (val < XY_COUNT) S.part_x = (uint8_t)(val + 1u);
        preview_at = counter_low(); preview_on = 1;
    } else if (row == 18) {
        if (val < XY_COUNT) S.part_y = (uint8_t)(val + 1u);
        preview_at = counter_low(); preview_on = 1;
    } else if (row == 19) {
        if (val < SCALE_COUNT) S.part_size = (uint8_t)(val);
        preview_at = counter_low(); preview_on = 1;
    }
    ini_save();
}
static const char *pl_format_row(void *ud, uint32_t lang, uint32_t row, uint32_t val) {
    (void)ud; (void)lang;
    if (row == 0 || row == 2) return val ? "Off" : "On";
    if (row == 1) return (val < TIMED_BTN_COUNT) ? TIMED_BTN_NAMES[val] : "?";
    if (row == 3) return (val < HOLD_BTN_COUNT) ? HOLD_BTN_NAMES[val] : "?";
    if (row == 4) return (val < HOLD_MODE_COUNT) ? HOLD_MODE_NAMES[val] : "?";
    if (row == 5) return (val < CROSSHAIR_COUNT) ? CROSSHAIR_NAMES[val] : "?";
    if (row == 6) return (val < SIZE_COUNT) ? SIZE_NAMES[val] : "?";
    if (row == 7) return (val < COLOR_COUNT) ? COLOR_NAMES[val] : "?";
    if (row == 8) return (val < OPACITY_COUNT) ? OPACITY_NAMES[val] : "?";
    if (row == 9) return (val < DIR_COUNT) ? DIR_NAMES[val] : "?";
    if (row == 10) return (val < 2u) ? SHOW_NAMES[val] : "?";
    if (row == 11) return (val < PART_COUNT) ? PART_NAMES[val] : "?";
    if (row == 12) return (val < PART_BTN_COUNT) ? PART_BTN_NAMES[val] : "?";
    if (row == 13) return (val < 2u) ? SHOW_NAMES[val] : "?";
    if (row == 14) return (val < XY_COUNT) ? XY_NAMES[val] : "?";
    if (row == 15) return (val < XY_COUNT) ? XY_NAMES[val] : "?";
    if (row == 16) return (val < SCALE_COUNT) ? SCALE_NAMES[val] : "?";
    if (row == 17) return (val < XY_COUNT) ? XY_NAMES[val] : "?";
    if (row == 18) return (val < XY_COUNT) ? XY_NAMES[val] : "?";
    if (row == 19) return (val < SCALE_COUNT) ? SCALE_NAMES[val] : "?";
    if (row == 20) return (val < 2u) ? SHOW_NAMES[val] : "?";
    if (row == 21) return (val < ADJ_COUNT) ? ADJ_NAMES[val] : "?";
    if (row == 22) return (val < 2u) ? SHOW_NAMES[val] : "?";
    if (row == 23) return (val < 2u) ? IND_NAMES[val] : "?";
    if (row == 24) return (val < ADJ_COUNT) ? ADJ_NAMES[val] : "?";
    if (row == 25) return (val < 2u) ? LOCK_NAMES[val] : "?";
    if (row == 26) return (val < 2u) ? SHOW_NAMES[val] : "?";
    return "?";
}

// Menu order and names: related settings sit together. The first column is the setting's row in the
// pl_*_row functions above, so moving a line here moves it in the menu and nothing else.
#define MENU_COUNT 27u
static const struct { uint8_t row; const char *label; } MENU[MENU_COUNT] = {
    {  9, "Focus Direction" },
    {  2, "Manual Focus" },
    {  3, "Manual Focus Button" },
    {  4, "Manual Focus Mode" },
    {  0, "Instant Focus" },
    {  1, "Instant Focus Button" },
    { 11, "Part: Target" },
    { 12, "Part: Switch Button" },
    { 23, "Part Icon: Display" },
    { 17, "Part Icon: X" },
    { 18, "Part Icon: Y" },
    { 19, "Part Icon: Size" },
    { 10, "Crosshair: Show" },
    {  5, "Crosshair: Style" },
    {  6, "Crosshair: Size" },
    {  7, "Crosshair: Color" },
    {  8, "Crosshair: Opacity" },
    { 20, "Gunner: Vertical Aim" },
    { 25, "Gunner: Aim Lock" },
    { 26, "Gunner: R-Hold Lock" },
    { 21, "Gunner: Vertical Adjust" },
    { 24, "Gunner: Horizontal Adjust" },
    { 22, "Gunner: D-Pad Adjust" },
    { 13, "Notice: Show" },
    { 14, "Notice: X" },
    { 15, "Notice: Y" },
    { 16, "Notice: Size" }
};
static uint32_t menu_row(uint32_t i) { return i < MENU_COUNT ? MENU[i].row : MENU_COUNT; }
// Settings that only do something with Focus Direction = Monster: greyed out in Camera mode.
// Rows: part target / switch (11, 12), part icon (17-19, 23), gunner aim (20-22, 24-26).
static bool monster_only(uint32_t row) {
    return row == 11 || row == 12 || (row >= 17 && row <= 26);
}
static bool greyed(uint32_t row) { return S.dir != 1 && monster_only(row); }
static int pl_describe(void *ud, uint32_t lang, uint32_t i, PurpleRow *out) {
    int ok = pl_describe_row(ud, lang, menu_row(i), out);
    if (ok && i < MENU_COUNT) out->label = MENU[i].label;
    if (ok && greyed(menu_row(i))) {
        out->desc = "Set Focus Direction to Monster to change this.";
        if (g_purple_api >= 5) out->flags |= PURPLELIB_ROW_DISABLED;
    }
    return ok;
}
static uint32_t pl_get(void *ud, uint32_t i) { return pl_get_row(ud, menu_row(i)); }
static void pl_set(void *ud, uint32_t i, uint32_t val) { if (!greyed(menu_row(i))) pl_set_row(ud, menu_row(i), val); }
static const char *pl_format(void *ud, uint32_t lang, uint32_t i, uint32_t val) { return pl_format_row(ud, lang, menu_row(i), val); }

EXPORT void purplelib_on_register(const PurpleLibReg *reg) {   // 0x3d0c
    if (!reg || reg->api_version < 3 || !reg->add_options) return;
    g_purple_api = reg->api_version;
    PurpleOptionsSet set = { reg->api_version >= 5 ? 52u : 40u, &S, pl_title, MENU_COUNT, pl_describe,
                             pl_get, pl_set, 0, pl_format, 0, { 0, 0, 0 } };
    reg->add_options(&set);
}

// =========================================================================================
// Forge entry points
// =========================================================================================
typedef struct { uint16_t major, minor, patch; char name[64]; } InitParam;

EXPORT void forge_onLoad(InitParam *p) {                       // 0xa0c: Forge API 1.5.0
    p->major = 1; p->minor = 5; p->patch = 0;
}

EXPORT void forge_onInit(void) {                               // 0x890
    uint32_t base = forge_mem_getMainTextAddr();
    if (install(base)) {
        forge_hook_create((void *)P(base + HK_FRAME), (void *)frame_hook, (void **)&orig_frame);
        forge_log(1, "[focus-mode] installed");
    } else {
        forge_log(3, "[focus-mode] install failed");
    }
    ini_load();                                                // new in merged6
    DBG("[focus-mode] settings: off_timed=%u off_hold=%u durationMs=%u", S.off_timed, S.off_hold, S.ms);
}
