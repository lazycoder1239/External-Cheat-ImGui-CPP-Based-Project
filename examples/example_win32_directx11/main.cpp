
#include <random>
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include <d3d11.h>
#include <tchar.h>
#include "Auth/auth.hpp"
#include "AXC-MEMORY/ArpitMem.h"  
#include "AXC-MEMORY/AXC-MEMORY.h"
#include <thread>
#include "FONTS/FONTS.h"
#include <string>
#include <mutex>
#include <strsafe.h>
#include <ShlObj.h> 
#include <ShObjIdl.h> 
#include "Auth/skStr.h"
#include "imgui.h"
#include "imgui_internal.h"
#include <vector>
#include <algorithm>
#include <cmath>
#include <ctime>
#include "AXC-MEMORY/DLLInjection.h"
#include <cstdlib>
#include "AXCBrutalMem.h"
#include <map>
#include "CrackProtection.h"
#include "obfusheader.h"
#include "Custom_Checkbox.h"
#include "AXC-MEMORY/Sniper.h"




AXCMemory axctop;
ArpitMemoryV1 axcmemory;
axcbrutal axc;
static bool speedActive = false;
static bool camActive = false;
Fast        gunasniper;
static int  sniperScopeKey = VK_LBUTTON;
static bool capturingSniperKey = false;
static bool sniperScopeRunning = false;
static bool scopeSavedOnce = false;

static int* capturingKey = nullptr;
static char capturingName[64] = "";
static std::string MemoryLogs = "Waiting...";
static std::mutex  MemoryLogMutex;
static std::string MemoryLogs1 = "Waiting...";
static std::mutex  MemoryLogMutex1;
using namespace KeyAuth;
static int speedKey = 0;
static int camKey = 0;
static bool checkbox[99] = { false };
static bool isCapturingKey = false;  // Track if we're waiting for key press
static int captureStartFrame = -1;   // Debounce: ignore input on start frame

std::string name = skCrypt("GIGA-PREMIUM").decrypt(); // App name
std::string ownerid = skCrypt("z10dHyqHED").decrypt(); // Account ID
std::string secret = skCrypt("f67c18d78ecf9d934b70371cb989717238bc92691d45e06ec66537ad8b46dfdd").decrypt(); // Application secret (not used in latest C++ example)
std::string version = skCrypt("1.0").decrypt();
std::string url = skCrypt("https://keyauth.win/api/1.2/").decrypt(); // change if using KeyAuth custom domains feature
std::string path = skCrypt("").decrypt(); // (OPTIONAL) see tutorial here https://www.youtube.com/watch?v=I9rxt821gMk&t=1s
api KeyAuthApp(name, ownerid, secret, version, url);

// Data
static ID3D11Device*            g_pd3dDevice = nullptr;
static ID3D11DeviceContext*     g_pd3dDeviceContext = nullptr;
static IDXGISwapChain*          g_pSwapChain = nullptr;
static bool                     g_SwapChainOccluded = false;
static UINT                     g_ResizeWidth = 0, g_ResizeHeight = 0;
static ID3D11RenderTargetView*  g_mainRenderTargetView = nullptr;

// Forward declarations of helper functions
bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);


static const char* GetKeyName(int key) {
    if (key == 0) return "Set Key";
    if (key == VK_SHIFT) return "SHIFT";
    if (key == VK_CONTROL) return "CTRL";
    if (key == VK_MENU) return "ALT";
    if (key == VK_SPACE) return "SPACE";
    if (key == VK_TAB) return "TAB";
    if (key == VK_RETURN) return "ENTER";
    if (key == VK_ESCAPE) return "ESC";
    if (key >= 'A' && key <= 'Z') {
        static char letter[2] = { (char)key, 0 };
        return letter;
    }
    if (key >= '0' && key <= '9') {
        static char num[2] = { (char)key, 0 };
        return num;
    }
    if (key >= VK_F1 && key <= VK_F12) {
        static char fkey[8];
        sprintf_s(fkey, "F%d", key - VK_F1 + 1);
        return fkey;
    }
    return "Key";
}

static std::string GetKeyNameForVK(int vk)
{
    if (vk == 0) return "None";
    switch (vk)
    {
    case VK_LBUTTON:  return "Left Click";
    case VK_RBUTTON:  return "Right Click";
    case VK_MBUTTON:  return "Middle Click";
    case VK_XBUTTON1: return "X1 Mouse";
    case VK_XBUTTON2: return "X2 Mouse";
    }
    char name[128] = { 0 };
    UINT sc = MapVirtualKeyA(static_cast<UINT>(vk), MAPVK_VK_TO_VSC);
    LONG lParam = sc << 16;
    if (GetKeyNameTextA(lParam, name, sizeof(name)))
        return std::string(name);
    char buf[16];
    sprintf_s(buf, "VK_%02X", vk);
    return std::string(buf);
}

static inline bool IsIgnoredCaptureKey(int vk)
{
    switch (vk)
    {
    case VK_LBUTTON:
    case VK_SHIFT:   case VK_LSHIFT:   case VK_RSHIFT:
    case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL:
    case VK_MENU:    case VK_LMENU:    case VK_RMENU:
    case VK_LWIN:    case VK_RWIN:     case VK_APPS:
    case VK_CAPITAL: case VK_NUMLOCK:  case VK_SCROLL:
    case VK_TAB:    case VK_RETURN:  case VK_INSERT: case VK_DELETE:
    case VK_PRIOR:  case VK_NEXT:    case VK_HOME:   case VK_END:
    case VK_LEFT:   case VK_RIGHT:   case VK_UP:     case VK_DOWN:
        return true;
    default:
        return false;
    }
}
// Simple keybind button - FIXED
static void DrawKeybindButton(int* key, const char* hackName) {
    ImGui::SameLine();
    
    if (ImGui::Button(GetKeyName(*key))) {
        // Start capturing for THIS key
        capturingKey = key;
        strcpy_s(capturingName, hackName);
        isCapturingKey = true;
        captureStartFrame = ImGui::GetFrameCount();
        MemoryLogs = std::string(hackName) + " - Press any key...";
    }
}



static void HandleKeyCapture() {
    if (isCapturingKey) {

        if (ImGui::GetFrameCount() == captureStartFrame)
            return;

        for (int i = 0; i < 256; i++) {
            // Check if key was just pressed
            if (GetAsyncKeyState(i) & 1) {

                if (i >= 0x01 && i <= 0x07) {
                  
                    continue;
                }

                // Handle ESC to cancel
                if (i == VK_ESCAPE) {
                    isCapturingKey = false;
                    capturingKey = nullptr;
                    captureStartFrame = -1;
                    MemoryLogs = "Speed keybind cancelled";
                    Beep(800, 200);
                    return;
                }

                // Set the keyboard key
                if (capturingKey != nullptr)
                    *capturingKey = i;
                isCapturingKey = false;
                capturingKey = nullptr;
                captureStartFrame = -1;
                MemoryLogs = std::string(capturingName) + " keybind set to " + GetKeyName(i);
                Beep(500, 200);
                return;
            }
        }
    }
}

static void HandleSpeedKeybind() {

    HandleKeyCapture();

    if (!isCapturingKey && speedKey != 0 && (GetAsyncKeyState(speedKey) & 1)) {
        if (!speedActive) {
            speedActive = true;
            checkbox[15] = true;
            std::thread([]() {
                axc.ActivateSpeed();
                MemoryLogs = "Speed Hack Activated via Keybind!";
                }).detach();
        }
        else {
            speedActive = false;
            checkbox[15] = false;
            std::thread([]() {
                axc.SpeedOFF();
                MemoryLogs = "Speed Hack Deactivated via Keybind!";
                }).detach();
        }
        if (!isCapturingKey && camKey != 0 && (GetAsyncKeyState(camKey) & 1)) {
            if (!camActive) {
                camActive = true;
                checkbox[62] = true;
                std::thread([]() {
                    axc.ActivateCam();
                    MemoryLogs = "Camera Right Activated via Keybind!";
                    }).detach();
            }
            else {
                camActive = false;
                checkbox[62] = false;
                std::thread([]() {
                    axc.CamOFF();
                    MemoryLogs = "Camera Right Deactivated via Keybind!";
                    }).detach();
            }
        }
    }
}

// Simple helper function to get key name

void imguiSnowbg()
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (!window)
        return;

    const ImVec2 min = window->InnerRect.Min;
    const ImVec2 max = window->InnerRect.Max;
    const float  w = max.x - min.x;
    const float  h = max.y - min.y;

    if (w <= 5.0f || h <= 5.0f)
        return;

    // ── Tunables ────────────────────────────────────────────
    static int   target_count = 30;      // number of snowflakes
    static float speed_mul = 1.4f;    // global speed scale
    static float wind_speed = 6.0f;    // constant horizontal drift (px/s)
    // ────────────────────────────────────────────────────────

    struct Particle {
        ImVec2 pos;
        float  speed;       // fall speed (px/s)
        float  size;        // base radius (px)
        float  drift;       // per-particle sideways bias (px/s)
        float  phase;       // wobble phase (rad)
        float  wobble_freq; // individual wobble frequency
        float  spin;        // rotation angle for star shapes (rad)
        float  spin_speed;  // rotation speed (rad/s)
    };

    static bool                initialized = false;
    static std::vector<Particle> p;
    static std::mt19937          rng;
    static ImVec2                last_size(-1.f, -1.f);

    // ── One-time init ───────────────────────────────────────
    if (!initialized)
    {
        initialized = true;
        rng.seed(static_cast<uint32_t>(std::time(nullptr)));
    }

    // ── Rebuild on window resize ────────────────────────────
    if (std::fabs(last_size.x - w) > 1.f || std::fabs(last_size.y - h) > 1.f)
    {
        last_size = { w, h };
        p.clear();
        p.reserve(target_count);

        auto frand = [&](float lo, float hi) -> float {
            return lo + std::uniform_real_distribution<float>(0.f, 1.f)(rng) * (hi - lo);
            };

        for (int i = 0; i < target_count; ++i)
        {
            Particle s{};
            s.pos = { frand(0.f, w), frand(-h, h) };  // stagger vertically
            s.speed = frand(18.f, 72.f);
            s.size = frand(1.0f, 2.5f);
            s.drift = frand(-8.f, 8.f);
            s.phase = frand(0.f, 6.2832f);
            s.wobble_freq = frand(0.6f, 1.8f);
            s.spin = frand(0.f, 6.2832f);
            s.spin_speed = frand(-1.2f, 1.2f);
            p.push_back(s);
        }
    }

    // ── Delta-time (clamped) ────────────────────────────────
    float dt = ImGui::GetIO().DeltaTime;
    if (dt <= 0.f)   dt = 1.f / 60.f;
    if (dt > 1.f / 15.f) dt = 1.f / 15.f;

    ImDrawList* dl = window->DrawList;
    dl->PushClipRect(min, max, true);

    // ── Helper: draw a 6-arm snowflake star ─────────────────
    auto DrawSnowflakeStar = [&](ImDrawList* dl,
        ImVec2 center, float r,
        float angle, ImU32 col)
        {
            const int arms = 6;
            for (int a = 0; a < arms; ++a)
            {
                float theta = angle + (a * 3.14159f * 2.f / arms);
                ImVec2 tip = { center.x + cosf(theta) * r,
                                center.y + sinf(theta) * r };
                dl->AddLine(center, tip, col, 1.2f);

                // two small cross-bars per arm
                for (float t : {0.45f, 0.75f})
                {
                    ImVec2 mid = { center.x + cosf(theta) * r * t,
                                     center.y + sinf(theta) * r * t };
                    float  perp = theta + 1.5708f; // +90 deg
                    float  blen = r * 0.22f;
                    ImVec2 b1 = { mid.x + cosf(perp) * blen,
                                     mid.y + sinf(perp) * blen };
                    ImVec2 b2 = { mid.x - cosf(perp) * blen,
                                     mid.y - sinf(perp) * blen };
                    dl->AddLine(b1, b2, col, 1.0f);
                }
            }
        };

    // ── Update + render ─────────────────────────────────────
    for (auto& s : p)
    {
        // motion
        s.phase += dt * s.wobble_freq * 1.5f;
        s.spin += dt * s.spin_speed;

        float wobble = sinf(s.phase) * 9.0f;
        s.pos.y += s.speed * dt * speed_mul;
        s.pos.x += (s.drift + wobble + wind_speed) * dt * speed_mul;

        // wrap horizontally
        if (s.pos.x < -20.f) s.pos.x = w + 20.f;
        if (s.pos.x > w + 20.f) s.pos.x = -20.f;

        // respawn at top when it exits bottom
        if (s.pos.y > h + 12.f)
        {
            auto frand = [&](float lo, float hi) -> float {
                return lo + std::uniform_real_distribution<float>(0.f, 1.f)(rng) * (hi - lo);
                };
            s.pos.y = -10.f;
            s.pos.x = frand(0.f, w);
            s.speed = frand(18.f, 72.f);
            s.size = frand(1.0f, 4.5f);
            s.drift = frand(-8.f, 8.f);
            s.spin_speed = frand(-1.2f, 1.2f);
        }

        // ── Depth-based alpha: fade in from top, full by 15 % of h ──
        float depth_alpha = ImClamp(s.pos.y / (h * 0.15f), 0.f, 1.f);
        // ── Size-based alpha: tiny flakes are dimmer ─────────────────
        float size_alpha = ImClamp((s.size - 1.0f) / 3.5f, 0.3f, 1.0f);
        float base_alpha = depth_alpha * size_alpha;

        ImVec2 sp = { min.x + s.pos.x, min.y + s.pos.y };

        if (s.size <= 2.2f)
        {
            // ── Small: soft glowing dot ──────────────────────────────
            // outer glow
            dl->AddCircleFilled(sp, s.size * 3.2f,
                IM_COL32(200, 220, 255, (int)(18 * base_alpha)), 12);
            // mid glow
            dl->AddCircleFilled(sp, s.size * 1.9f,
                IM_COL32(220, 235, 255, (int)(80 * base_alpha)), 10);
            // core
            dl->AddCircleFilled(sp, s.size,
                IM_COL32(255, 255, 255, (int)(200 * base_alpha)), 8);
        }
        else
        {
            // ── Large: snowflake star with glow ──────────────────────
            float r = s.size * 2.8f;

            // glow halo
            dl->AddCircleFilled(sp, r * 1.5f,
                IM_COL32(180, 210, 255, (int)(20 * base_alpha)), 16);
            dl->AddCircleFilled(sp, r * 0.85f,
                IM_COL32(220, 235, 255, (int)(55 * base_alpha)), 12);

            // star arms
            ImU32 star_col = IM_COL32(255, 255, 255, (int)(210 * base_alpha));
            DrawSnowflakeStar(dl, sp, r, s.spin, star_col);

            // bright centre dot
            dl->AddCircleFilled(sp, s.size * 0.55f,
                IM_COL32(255, 255, 255, (int)(230 * base_alpha)), 8);
        }
    }

    dl->PopClipRect();
}

namespace var
{
    bool ModeStream;
}

char login[64];
char password[64];
char license[64];
bool authed = false;

void InputTextPlaceholder(
    const char* label,
    const char* placeholder,
    char* buffer,
    size_t buffer_size,
    bool password = false
)
{
    ImGuiInputTextFlags flags = 0;
    if (password)
        flags |= ImGuiInputTextFlags_Password;

    ImGui::InputText(label, buffer, buffer_size, flags);

    if (buffer[0] == '\0')
    {
        ImDrawList* draw = ImGui::GetWindowDrawList();
        ImVec2 min = ImGui::GetItemRectMin();
        ImVec2 max = ImGui::GetItemRectMax();

        ImVec2 box_size(max.x - min.x, max.y - min.y);
        ImVec2 text_size = ImGui::CalcTextSize(placeholder);

        ImVec2 text_pos(
            min.x + (box_size.x - text_size.x) * 0.5f,
            min.y + (box_size.y - text_size.y) * 0.5f
        );

        draw->AddText(text_pos, ImColor(150, 150, 150, 160), placeholder);
    }
}


void bypassui()
{
    // Comfortable Dark Cyan style by SouthCraftX from ImThemes
    ImGuiStyle& s = ImGui::GetStyle();

    s.FrameRounding = 0.0f;
    s.FramePadding = ImVec2(8, 6);
    s.WindowRounding = 12.f;
    s.FrameRounding  = 10.f;
    s.ChildRounding  = 12.f;
    s.PopupRounding  = 10.f;
    s.GrabRounding   = 10.f;

    s.WindowPadding  = ImVec2(20, 20);
    s.FramePadding   = ImVec2(12, 10);
    s.ItemSpacing    = ImVec2(10, 12);

    // --- Colors ---
    s.Colors[ImGuiCol_WindowBg]        = ImVec4(0.02f, 0.02f, 0.02f, 1.0f);
    s.Colors[ImGuiCol_ChildBg]         = ImVec4(0.02f, 0.02f, 0.02f, 1.0f);

    s.Colors[ImGuiCol_FrameBg]         = ImVec4(0.12f, 0.12f, 0.13f, 1.0f);
    s.Colors[ImGuiCol_FrameBgHovered]  = ImVec4(0.16f, 0.16f, 0.17f, 1.0f);
    s.Colors[ImGuiCol_FrameBgActive]   = ImVec4(0.18f, 0.18f, 0.19f, 1.0f);

    s.Colors[ImGuiCol_Border]          = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);

    s.Colors[ImGuiCol_Button]          = ImVec4(0.11f, 0.13f, 0.15f, 1.0f);
    s.Colors[ImGuiCol_ButtonHovered]   = ImVec4(0.16f, 0.18f, 0.20f, 1.0f);
    s.Colors[ImGuiCol_ButtonActive]    = ImVec4(0.20f, 0.22f, 0.24f, 1.0f);

    s.Colors[ImGuiCol_Text]            = ImVec4(1.f, 1.f, 1.f, 1.f);
}


// tiny hash for grain
static inline unsigned HashU32(unsigned x)
{
    x ^= x >> 16;
    x *= 0x7feb352d;
    x ^= x >> 15;
    x *= 0x846ca68b;
    x ^= x >> 16;
    return x;
}
bool TabButton(const char* label, bool active, float width, float height = 35.0f)
{
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.02f, 0.02f, 0.02f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.02f, 0.02f, 0.02f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.02f, 0.02f, 0.02f, 1.0f));

    bool clicked = ImGui::Button(label, ImVec2(width, height));

    ImGui::PopStyleColor(3);

    // Draw underline on hover or active
    if (ImGui::IsItemHovered() || active)
    {
        ImDrawList* draw = ImGui::GetWindowDrawList();
        ImVec2 min = ImGui::GetItemRectMin();
        ImVec2 max = ImGui::GetItemRectMax();

        ImVec2 lineStart = ImVec2(min.x + 8, max.y - 2);
        ImVec2 lineEnd = ImVec2(max.x - 8, max.y - 2);
        ImU32 lineColor = IM_COL32(217, 89, 166, 255); // Pink color

        draw->AddLine(lineStart, lineEnd, lineColor, 2.0f);
    }

    return clicked;
}


void CenterTabs(float tabWidths[], int tabCount, float leftOffset = 0.0f)
{
    float totalWidth = 0;
    for (int i = 0; i < tabCount; i++) {
        totalWidth += tabWidths[i];
    }

    float spacing = ImGui::GetStyle().ItemSpacing.x;
    totalWidth += (tabCount - 1) * spacing;

    float windowWidth = ImGui::GetWindowWidth();
    float offset = (windowWidth - totalWidth) * 0.89f - leftOffset;

    if (offset > 0) {
        ImGui::SetCursorPosX(offset);
    }
}

// Main code
int main(int, char**)
{
     //ENABLE_CRACK_PROTECTION();
  
    KeyAuthApp.init();
    // Make process DPI aware and obtain main monitor scale
    ImGui_ImplWin32_EnableDpiAwareness();
    float main_scale = ImGui_ImplWin32_GetDpiScaleForMonitor(::MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY));

    // Create application window
    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"AXC-BYPASS", nullptr };
    ::RegisterClassExW(&wc);
    HWND hwnd = CreateWindowEx(WS_EX_LAYERED, _T("AXC-BYPASS"), NULL, WS_POPUP, 0, 0, 1920, 1080, NULL, NULL, wc.hInstance, NULL);
    SetLayeredWindowAttributes(hwnd, RGB(0, 0, 0), 0, ULW_COLORKEY);
    // Initialize Direct3D
    if (!CreateDeviceD3D(hwnd))
    {
        CleanupDeviceD3D();
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }
	
    // Show the window
    ::ShowWindow(hwnd, SW_SHOWDEFAULT);
    ::UpdateWindow(hwnd);

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
   // io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;    
    // Enable Gamepad Controls
    io.Fonts->AddFontDefault();
    ImFont* bold_font = io.Fonts->AddFontFromMemoryTTF(
        Orbitron_ExtraBold,                 // RAW array (NO &)
        sizeof(Orbitron_ExtraBold),
        35.0f,
        nullptr,
        io.Fonts->GetGlyphRangesDefault()
    );

    ImFont* sans_font = io.Fonts->AddFontFromMemoryTTF(
        sans,                 // RAW array (NO &)
        sizeof(sans),
        16.0f,
        nullptr,
        io.Fonts->GetGlyphRangesDefault()
    );

    IM_ASSERT(bold_font);
    IM_ASSERT(sans_font);

    ImGui::StyleColorsDark();
    //ImGui::StyleColorsLight();

    // Setup scaling
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(main_scale);        // Bake a fixed style scale. (until we have a solution for dynamic style scaling, changing this requires resetting Style + calling this again)
    style.FontScaleDpi = main_scale;        // Set initial font scale. (using io.ConfigDpiScaleFonts=true makes this unnecessary. We leave both here for documentation purpose)

    // Setup Platform/Renderer backends
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);
 



    static int menu_state = 0;





    void calllogin();
    {
        menu_state = 8;
    
        KeyAuthApp.login(login, password);

        if (KeyAuthApp.data.success) {         
            const std::string webhookUrl = "";
            menu_state = 1;
            MemoryLogs1 =  KeyAuthApp.data.message.c_str();
        }
        else {
            MemoryLogs1 =  KeyAuthApp.data.message.c_str();
            menu_state = 0;
        }
    }

    void callreg();
    {
        menu_state = 0;


        KeyAuthApp.regstr(login, password, license);

        if (KeyAuthApp.data.success) {
         
            menu_state = 0;
            MemoryLogs1 = KeyAuthApp.data.message.c_str();
        }
        else {
            MemoryLogs1 = KeyAuthApp.data.message.c_str();
            menu_state = 0;
        }
    }

    // Our state
    bool show_demo_window = false;
    bool show_another_window = false;
    ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);


    static int currentTab = 0;  // 0=Aim, 1=Visuals, 2=Brutal, 3=Misc
    bool opened = false;

    bool closed = false;
    static bool running = true;
    bool anticheat = false;
    bool emubypass = false;
    int particles = 0;
    static bool show_login = true;
    static float text_animation = 0.00f;
    bool ModeStream;
    static float loader_animation = 0.f;
    static bool text_animation_hide = true;
    float color_edit[4];


    float input_width = 260.0f;


    // Main loop
    bool done = false;
    while (!done)
    {
        HandleSpeedKeybind();  // Add this line
      
        MSG msg;
        while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE))
        {
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
            if (msg.message == WM_QUIT)
                done = true;
        }
        if (done)
            break;

        // Handle window being minimized or screen locked
        if (g_SwapChainOccluded && g_pSwapChain->Present(0, DXGI_PRESENT_TEST) == DXGI_STATUS_OCCLUDED)
        {
            ::Sleep(10);
            continue;
        }
        g_SwapChainOccluded = false;

        // Handle window resize (we don't resize directly in the WM_SIZE handler)
        if (g_ResizeWidth != 0 && g_ResizeHeight != 0)
        {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, g_ResizeWidth, g_ResizeHeight, DXGI_FORMAT_UNKNOWN, 0);
            g_ResizeWidth = g_ResizeHeight = 0;
            CreateRenderTarget();

        }
        if (capturingSniperKey)
        {
            for (int vk = 1; vk < 256; ++vk)
            {
                if (GetAsyncKeyState(vk) & 0x8000)
                {
                    // ESC -> cancel binding
                    if (vk == VK_ESCAPE)
                    {
                        capturingSniperKey = false;
                      MemoryLogs = "Scope key binding cancelled";
                        break;
                    }

                    if (vk == VK_BACK)
                    {
                        sniperScopeKey = 0;
                        capturingSniperKey = false;
                        MemoryLogs = "Scope key cleared";
                        break;
                    }

                    if (IsIgnoredCaptureKey(vk))
                    {
                        MemoryLogs = "Key not allowed. Press another key.";
                        Sleep(150);
                        continue;
                    }

                    sniperScopeKey = vk;
                    capturingSniperKey = false;

                    if (sniperScopeRunning)
                    {
                        gunasniper.Stop();
                        gunasniper.Start(sniperScopeKey);
                    }

                    std::string keyName = GetKeyNameForVK(vk);
                    MemoryLogs = "Scope key set: " + keyName;
                    break;
                }
            }
        }

    

        // Start the Dear ImGui frameh
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
       
        bypassui();
        
        ImGui::SetNextWindowSize(ImVec2(700, 500));
        ImGui::SetNextWindowCollapsed(false, ImGuiCond_Always);
        ImGuiIO& io = ImGui::GetIO();
        if (io.DisplaySize.x > 0 && io.DisplaySize.y > 0) {
            ImGui::SetNextWindowPos(ImVec2((io.DisplaySize.x - 700) * 0.5f,
                (io.DisplaySize.y - 500) * 0.5f),
                ImGuiCond_FirstUseEver);  
        }
        ImGui::SetNextWindowSizeConstraints(ImVec2(680, 550), ImVec2(680, 550)); // Lock size

       

      
        ImGui::Begin("AXC EXTERNAL", nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse); {
            
            ImGui::SetWindowFocus();
            if (menu_state == 1)
            {
                //text
                ImGui::PushFont(bold_font);
                const char* title = OBF("AXC EXTERNAL");
                float wi = ImGui::GetWindowSize().x;
                float twe = ImGui::CalcTextSize(title).x;
                float textOffset = (wi - twe) * 0.53f;  

        
                ImGui::SetCursorPosX(textOffset);
            
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.95f, 0.55f, 0.80f, 1.0f));
                ImGui::TextUnformatted(title);
                ImGui::PopStyleColor();
                ImGui::PopFont();
                ImGui::PushFont(sans_font);


                // TAB BUTTONS
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.02f, 0.02f, 0.02f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.95f, 0.55f, 0.80f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.95f, 0.55f, 0.80f, 1.0f));
           
                float tabWidths[] = { 40.0f, 90.0f, 150.0f, 190.0f };
                CenterTabs(tabWidths, 4, 4.0f);  // 30px left from center

                if (TabButton("AIM", currentTab == 0, 80, 35)) currentTab = 0;
                ImGui::SameLine();
              /*  if (TabButton("SNIPER", currentTab == 7, 110, 35)) currentTab = 7;
                ImGui::SameLine();*/
                if (TabButton("VISUALS", currentTab == 2, 110, 35)) currentTab = 2;
                ImGui::SameLine();
                if (TabButton("BRUTAL", currentTab == 1, 110, 35)) currentTab = 1;
                ImGui::SameLine();
              
              
               
               

                ImGui::PopStyleColor(3);
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();
                ImGui::Spacing();

             
                if (currentTab == 0) {
                    
                    if (CustomCheckbox::Slide("Aimbot External!", &checkbox[1])) {
                        if (checkbox[1]) {
                            std::thread([]()
                                {
                                    axctop.aimbot();
                                }
                            ).detach();
                        }
                       
                    }

                    if (ImGui::Checkbox("Sniper Scope", &sniperScopeRunning))
                    {
                        if (sniperScopeRunning)
                        {
                            if (!scopeSavedOnce)
                            {
                                const char* emulator = gunasniper.GetEmulatorRunning();

                                if (!emulator)
                                {
                                    sniperScopeRunning = false;
                                    MemoryLogs = "Emulator not found";
                                }
                                else if (!gunasniper.AttackProcess(emulator))
                                {
                                    sniperScopeRunning = false;
                                    MemoryLogs = "Failed to attach to emulator";
                                }
                                else
                                {
                                    bool saved = gunasniper.SaveScope();
                                    if (saved)
                                    {
                                        scopeSavedOnce = true;
                                        gunasniper.EnableScope();
                                        gunasniper.Start(sniperScopeKey);
                                        MemoryLogs = "Scope enabled!";
                                    }
                                    else
                                    {
                                        sniperScopeRunning = false;
                                        MemoryLogs = "Pattern not found - launch a match first";
                                    }
                                }
                            }
                        }
                        else
                        {
                            gunasniper.Stop();
                            scopeSavedOnce = false;
                            MemoryLogs = "Scope disabled";
                        }
                    }

                    if (sniperScopeRunning)
                    {
                        std::string scopeLabel = capturingSniperKey
                            ? "Set any key..."
                            : GetKeyNameForVK(sniperScopeKey);

                        ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), "Scope Key : "); // White
                        ImGui::SameLine();

                        if (capturingSniperKey)
                            ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.0f, 1.0f), "%s", scopeLabel.c_str());
                        else
                            ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "%s", scopeLabel.c_str()); // Pink

                        if (!capturingSniperKey)
                        {
                            if (ImGui::Button("Set Key", ImVec2(90, 0)))
                                capturingSniperKey = true;

                            ImGui::SameLine();

                            if (ImGui::Button("Clear", ImVec2(90, 0)))
                            {
                                sniperScopeKey = 0;
                                capturingSniperKey = false;
                                if (sniperScopeRunning)
                                {
                                    gunasniper.Stop();
                                    gunasniper.Start(0);
                                }
                                MemoryLogs = "Scope key cleared";
                            }

                            ImGui::SameLine();

                            if (ImGui::Button("Reset", ImVec2(90, 0)))
                            {
                                sniperScopeKey = VK_LBUTTON;
                                capturingSniperKey = false;
                                if (sniperScopeRunning)
                                {
                                    gunasniper.Stop();
                                    gunasniper.Start(sniperScopeKey);
                                }
                                MemoryLogs = "Scope key reset to Left Click";
                            }
                        }
                        else
                        {
                            if (ImGui::Button("Cancel", ImVec2(90, 0)))
                                capturingSniperKey = false;
                        }
                    }
                   /* if (CustomCheckbox::Slide("No Recoil", &checkbox[2]))
                    {
                        if (checkbox[2])
                            std::thread([]()
                        {
                            axctop.norecoil();
                       
                                }).detach();
                    }*/
                ImGui::Spacing();
                 /*   if (CustomCheckbox::Slide("2x Scope Tracking On/Off", &checkbox[3]))
                    {
                        if (checkbox[3])
                            std::thread([]()
                                {
                                    axctop.trackingtwox();

                                }).detach();
                        else
                        {
                            std::thread([]()
                                {
                                    axctop.deactivate2x();
                                }).detach();
                        }
                    }*/

                    ImGui::Spacing();
                   /* if (CustomCheckbox::Slide("4x Scope Tracking", &checkbox[4]))
                    {
                        if (checkbox[4])
                            std::thread([]()
                                {
                                    axctop.trackingfourx();

                                }).detach();
                        else
                        {
                            std::thread([]()
                                {
                                    axctop.deactivate4x();
                                }).detach();
                        }
                    }*/

                    //if (CustomCheckbox::Slide("No Reload", &checkbox[5]))
                    //{
                    //    if (checkbox[5])
                    //        std::thread([]()
                    //            {
                    //                axctop.noreload();

                    //            }).detach();
                    //}

                }


                //SNIPER FUNCTIONS
                if (currentTab == 7)
                {
                  /*  if (CustomCheckbox::Slide("Load Sniper Scope", &checkbox[19]))
                    {
                        if (checkbox[19])
                        {
                            std::thread([]()
                                {
                                    if (axcmacro.SaveScope())
                                    {
                                        MemoryLogs = "Scope Hack Loaded!";
                                        Beep(1000, 300);
                                    }
                                    else
                                    {
                                        MemoryLogs = "Failed to Load Scope Hack!";
                                        Beep(500, 300);
                                    }
                                }).detach();
                        }
                    }
                    ImGui::Spacing();
                    if (CustomCheckbox::Slide("Scope Hack ON/OFF", &checkbox[16]))
                    {
                        if (checkbox[16]) {
                            std::thread([]() {
                                if (axcmacro.EnableScope()) {
                                    MemoryLogs = "Scope Hack Activated!";
                                    Beep(500, 500);
                                }
                                else {
                                    MemoryLogs = "Failed to Activate Scope Hack!";
                                }
                                }).detach();
                        }
                        else {
                          
                        }
                    }
                    ImGui::Spacing();*/

                  /*  if (CustomCheckbox::Slide("Sniper Switch", &checkbox[18]))
                    {
                        if (checkbox[18])
                            std::thread([]()
                        {
                                    axctop.sniperswitch();

                                }).detach();
                    }*/
                    ImGui::Spacing();
                   /* if (CustomCheckbox::Slide("Glitch Fire On/Off", &checkbox[21]))
                    {
                        if (checkbox[21])
                            std::thread([]()
                                {
                                    axctop.glitchfire();

                                }).detach();
                        else
                        {
                            std::thread([]()
                                {
                                    axctop.glitchfireoff();

                                }).detach();
                        }

                    }*/
                    ImGui::Spacing();
                    if (CustomCheckbox::Slide("Wall Hack On/Off", &checkbox[22]))
                    {
                        if (checkbox[22])
                            std::thread([]()
                                {
                                    axctop.wallhack();

                                }).detach();
                        else
                        {
                            std::thread([]()
                                {
                                    axctop.wallhackoff();

                                }).detach();
                        }
                    }

                }



                if (currentTab == 1) {
                    //Sniper Section

                   /* if (CustomCheckbox::Slide("Load Sniper Scope", &checkbox[19]))
                            {
                                if (checkbox[19])
                                {
                                    std::thread([]()
                                        {
                                            if (axcmacro.SaveScope())
                                            {
                                                MemoryLogs = "Scope Hack Loaded!";
                                                Beep(1000, 300);
                                            }
                                            else
                                            {
                                                MemoryLogs = "Failed to Load Scope Hack!";
                                                Beep(500, 300);
                                            }
                                        }).detach();
                                }
                            }
                            ImGui::Spacing();
                            if (CustomCheckbox::Slide("Scope Hack ON/OFF", &checkbox[16]))
                            {
                                if (checkbox[16]) {
                                    std::thread([]() {
                                        if (axcmacro.EnableScope()) {
                                            MemoryLogs = "Scope Hack Activated!";
                                            Beep(500, 500);
                                        }
                                        else {
                                            MemoryLogs = "Failed to Activate Scope Hack!";
                                        }
                                        }).detach();
                                }
                                else {
                                  
                                }
                            }*/

                    if (CustomCheckbox::Neo("Load Speed Hack", &checkbox[7]))
                    {
                        if (checkbox[7])
                            std::thread([]()
                                {
                                    axc.SaveSpeedAoB();

                                }).detach();
                    }
                    ImGui::Spacing();
                    if (ImGui::Checkbox("Speed ON/OFF", &checkbox[15]))
                    {
                        if (checkbox[15])
                        {
                            std::thread([]()
                                {
                                    axc.ActivateSpeed();
                                    speedActive = true;
                                }).detach();
                        }
                        else
                        {
                            std::thread([]()
                                {
                                    axc.SpeedOFF();
                                    speedActive = false;
                                }).detach();
                        }
                    }
                    DrawKeybindButton(&speedKey, "Speed");
                 

                    ImGui::Spacing();
                    if (CustomCheckbox::Slide("Vision Hack On/Off", &checkbox[8]))
                    {
                        if (checkbox[8])
                            std::thread([]()
                                {
                                    axctop.visionhack();

                                }).detach();
                        else
                        {
                            std::thread([]()
                                {
                                    axctop.visionoff();
                                }).detach();
                        }
                    }
                    
                    ImGui::Spacing();
                    if (CustomCheckbox::Slide("Wall Hack On/Off", &checkbox[22]))
                    {
                        if (checkbox[22])
                            std::thread([]()
                                {
                                    axctop.wallhack();

                                }).detach();
                        else
                        {
                            std::thread([]()
                                {
                                    axctop.wallhackoff();

                                }).detach();
                        }
                    }
                    if (CustomCheckbox::Neo("Load Glitch Fire", &checkbox[69]))
                    {
                        if (checkbox[69])
                            std::thread([]()
                                {
                                    axc.SaveCameraAoB();

                                }).detach();
                    }
                    ImGui::Spacing();
                    if (ImGui::Checkbox("Glitch Fire ON/OFF", &checkbox[62]))
                    {
                        if (checkbox[62])
                        {
                            std::thread([]()
                                {
                                    axc.ActivateCam();
                                  
                                }).detach();
                        }
                        else
                        {
                            std::thread([]()
                                {
                                    axc.CamOFF();
                                 
                                }).detach();
                        }
                    }
                  

                 

                }
                if (currentTab == 2) {
                    //VISUALS TAB

                    if (CustomCheckbox::Slide("Setup Chams/Fix Chams", &checkbox[13]))
                    {
                        if (checkbox[13])
                        {
                            std::thread([]()
                                {
                                    FixChams();
                                }).detach();
                        }
                    }

                    ImGui::Spacing();
                   /* if (CustomCheckbox::Slide("Alternate Chams", &checkbox[34]))
                    {
                        if (checkbox[34])
                        {
                            std::thread([]()
                                {
                                    ChamsBlueBOX();
                                }).detach();
                        }
                       
                    }
                    ImGui::Spacing();*/


                    if (CustomCheckbox::Slide("Chams Menu", &checkbox[6]))
                    {
                        if (checkbox[6])
                        {
                            std::thread([]()
                                {
                                    ChamsMenu();

                                }).detach();
                        }
                    }
                    ImGui::Spacing();
                    if (CustomCheckbox::Slide("Pin On Top", &checkbox[24]))
                    {
                        if (checkbox[24])
                        {
                            std::thread taskThread([hwnd]()
                                {
                                    SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
                                });
                            taskThread.detach();
                        }
                        else
                        {
                            std::thread taskThread([hwnd]()
                                {
                                    SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
                                });
                            taskThread.detach();
                        }
                    }

                    ImGui::Spacing();
                    if (ModeStream = CustomCheckbox::Slide("Streamer Mode", &var::ModeStream))
                    {
                        if (ModeStream)
                        {

                            if (var::ModeStream)
                            {
                                MemoryLogs = "Streamer Mode Enabled";
                                SetWindowDisplayAffinity(GetActiveWindow(), WDA_EXCLUDEFROMCAPTURE);
                                ITaskbarList* pTaskList = NULL;
                                HRESULT initRet = CoInitialize(NULL);
                                HRESULT createRet = CoCreateInstance(CLSID_TaskbarList,
                                    NULL,
                                    CLSCTX_INPROC_SERVER,
                                    IID_ITaskbarList,
                                    (LPVOID*)&pTaskList);

                                if (createRet == S_OK)
                                {

                                    pTaskList->DeleteTab(GetActiveWindow());

                                    pTaskList->Release();
                                }

                                CoUninitialize();
                            }
                            else
                            {
                                MemoryLogs = "Streamer Mode Disabled";
                                SetWindowDisplayAffinity(GetActiveWindow(), WDA_NONE);
                                ITaskbarList* pTaskList = NULL;
                                HRESULT initRet = CoInitialize(NULL);
                                HRESULT createRet = CoCreateInstance(CLSID_TaskbarList,
                                    NULL,
                                    CLSCTX_INPROC_SERVER,
                                    IID_ITaskbarList,
                                    (LPVOID*)&pTaskList);

                                if (createRet == S_OK)
                                {
                                    pTaskList->AddTab(GetActiveWindow());

                                    pTaskList->Release();
                                }

                                CoUninitialize();
                            }




                        }
                    }

                    //if (CustomCheckbox::Slide("Bypass Emulator Detection!", &checkbox[4]))
                    //{
                    //    if (checkbox[1])
                    //    {
                    //        std::thread([]()
                    //            {
                    //                axctop.emubypass();
                    //            }).detach();
                    //    }
                    //    else
                    //    {
                    //        // Handle disable if needed
                    //    }
                    //}
                 

           
                }
                //Exit Button
                ImGui::SetCursorPos(ImVec2(620, 22));
                if (ImGui::Button("X"))
                {
                    running = false;
                }


                //DEV NAME

              /*  ImGui::SetCursorPos(ImVec2(530, 405));
                ImGui::Text("Dev-axc-trio");*/


         //memory Logs
                ImVec2 win = ImGui::GetWindowSize();
                float panelHeight = 55.0f;

                ImGui::SetCursorPos(ImVec2(0, win.y - panelHeight - 10));
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Text("");
                ImGui::SameLine();
                ImGui::TextColored(ImVec4(0.95f, 0.55f, 0.80f, 1.0f), "%s", MemoryLogs.c_str());
                ImGui::PopFont();
            }

            else if (menu_state == 0)
            {
                //LOGIN
                ImGui::PushFont(bold_font);
                ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));

 
                const char* title = OBF("AXC EXTERNAL");
                float windowWidth = ImGui::GetWindowWidth();
                float textWidth = ImGui::CalcTextSize(title).x;
                float textOffset = (windowWidth - textWidth) * 0.53f;

                ImGui::SetCursorPosX(textOffset);


                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.95f, 0.55f, 0.80f, 1.0f));
                ImGui::TextUnformatted(title);
                ImGui::PopStyleColor();

                ImGui::SetCursorPosX(20); // Adjust separator position
               
                ImGui::Separator();
                ImGui::Spacing();
                ImGui::PopFont();
                ImGui::PushFont(sans_font);

                ImGui::BeginChild("Inputs", ImVec2(600, 400), false);

               
                ImGui::SetCursorPosY(20);
                ImGui::Indent((450 - 230) * 0.5f);

             
                ImGui::PushItemWidth(370);
                InputTextPlaceholder("##user", "Username", login, 32);
                ImGui::Spacing();
                InputTextPlaceholder("##pass", "Password", password, 32);
                ImGui::Spacing();
                InputTextPlaceholder("##lic", "Key", license, 32);
                ImGui::PopItemWidth();

                ImGui::Spacing();

				ImGui::SetCursorPos(ImVec2(190, 210));
                if (ImGui::Button(OBF("Login"), ImVec2(OBF(220), OBF(48))))
                {
                
                    MemoryLogs1 = "Please Wait", "Authenticating with server";

                    std::thread([]() {
                        KeyAuthApp.login(login, password);
                        if (KeyAuthApp.data.success)
                        {
                            authed = true;
                            menu_state = 1;
                        }
                        else
                        {
                            MemoryLogs1 =  KeyAuthApp.data.message.c_str();
                            menu_state = 0;
                            authed = false;
                        }
                        }).detach();
                }
                ImGui::SetCursorPos(ImVec2(160, 270));
                if (ImGui::Button(OBF("Register"), ImVec2(OBF(280), OBF(47)))) 
                {
                    menu_state = 3;

                    MemoryLogs = "Please Wait", "Authenticating with server";

                    std::thread([]() {
                        KeyAuthApp.regstr(login, password, license);
                        if (KeyAuthApp.data.success)
                        {
                            authed = true;

                            MemoryLogs1 =  KeyAuthApp.data.message.c_str();
                        }
                        else
                        {
                            authed = false;
                            MemoryLogs1 = KeyAuthApp.data.message.c_str();
                            menu_state = 0;
                        }
                        }).detach();

                }
                ImGui::PopStyleColor();
                ImGui::EndChild(); 
                ImVec2 win = ImGui::GetWindowSize();
                float panelHeight = 55.0f;

                ImGui::SetCursorPos(ImVec2(10, win.y - panelHeight - 10));

                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Text("");
                ImGui::SameLine();
                ImGui::TextColored(ImVec4(0.95f, 0.55f, 0.80f, 1.0f), "%s", MemoryLogs1.c_str());
                ImGui::PopFont();

            }
   
           

        } ImGui::End();

        if (!running)
        {
            PostQuitMessage(0);
        }
        

        // Rendering
        ImGui::Render();
        const float clear_color_with_alpha[4] = { 0.0f, 0.0f,0.0f, 0.0f };
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clear_color_with_alpha);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        // Present
        HRESULT hr = g_pSwapChain->Present(1, 0);   // Present with vsync
        //HRESULT hr = g_pSwapChain->Present(0, 0); // Present without vsync
        g_SwapChainOccluded = (hr == DXGI_STATUS_OCCLUDED);
    }


    // Cleanup
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    ::DestroyWindow(hwnd);
    ::UnregisterClassW(wc.lpszClassName, wc.hInstance);

    return 0;
}

// Helper functions

bool CreateDeviceD3D(HWND hWnd)
{
    // Setup swap chain
    // This is a basic setup. Optimally could use e.g. DXGI_SWAP_EFFECT_FLIP_DISCARD and handle fullscreen mode differently. See #8979 for suggestions.
    DXGI_SWAP_CHAIN_DESC sd;
    ZeroMemory(&sd, sizeof(sd));
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createDeviceFlags = 0;
    //createDeviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0, };
    HRESULT res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res == DXGI_ERROR_UNSUPPORTED) // Try high-performance WARP software driver if hardware is not available.
        res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res != S_OK)
        return false;

    CreateRenderTarget();
    return true;
}

void CleanupDeviceD3D()
{
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = nullptr; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = nullptr; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
}

void CreateRenderTarget()
{
    ID3D11Texture2D* pBackBuffer;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_mainRenderTargetView);
    pBackBuffer->Release();
}

void CleanupRenderTarget()
{
    if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = nullptr; }
}

// Forward declare message handler from imgui_impl_win32.cpp
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// Win32 message handler
// You can read the io.WantCaptureMouse, io.WantCaptureKeyboard flags to tell if dear imgui wants to use your inputs.
// - When io.WantCaptureMouse is true, do not dispatch mouse input data to your main application, or clear/overwrite your copy of the mouse data.
// - When io.WantCaptureKeyboard is true, do not dispatch keyboard input data to your main application, or clear/overwrite your copy of the keyboard data.
// Generally you may always pass all inputs to dear imgui, and hide them from your application based on those two flags.
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg)
    {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED)
            return 0;
        g_ResizeWidth = (UINT)LOWORD(lParam); // Queue resize
        g_ResizeHeight = (UINT)HIWORD(lParam);
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU) // Disable ALT application menu
            return 0;
        break;
    case WM_DESTROY:
        ::PostQuitMessage(0);
        return 0;
    }
    return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}
