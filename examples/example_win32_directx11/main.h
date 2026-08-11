#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include <d3d11.h>
#include <string>
#include <tchar.h>
#include "Fonts.h"
#include "imgui_settings.h"
#include "images.h"

#include <d3d11.h>
#include <D3DX11.h> 
#include "Protection/RSecurity.h"
#include <TlHelp32.h>
#pragma comment (lib, "d3dx11.lib")
#define IMGUI_DEFINE_MATH_OPERATORS
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include "imgui_internal.h"

#include <d3d11.h>
#include <tchar.h>
#include <Windows.h>
#include <iostream>
#include <D3DX11tex.h>
#pragma comment(lib, "D3DX11.lib")
#include <dwmapi.h>
#include <string>
#include "imgui_settings.h"

#pragma comment(lib, "urlmon.lib")
#include <urlmon.h>
#include <stdio.h>

#include "chrono"


#include <ShObjIdl_core.h>

#pragma comment(lib,"Wininet.lib")
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "ntdll.lib")


#include "imgui.h"
#include "imgui_impl_win32.h"
#include <tchar.h>


#define IMGUI_DEFINE_MATH_OPERATORS
#include <imgui_internal.h>

#include <d3d9.h>
#include <d3dx9.h>
#pragma comment (lib, "d3dx9.lib")

#define IMGUI_DEFINE_MATH_OPERATORS
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include "imgui_internal.h"
#include <d3d11.h>
#include <tchar.h>
#include <Windows.h>
#include <iostream>
#include <D3DX11tex.h>
#pragma comment(lib, "D3DX11.lib")
#include <dwmapi.h>
#include <strsafe.h>
#include <ShObjIdl_core.h>
#include <wininet.h>
#include <Psapi.h>
#include <cstring>
#include <array>
#include <thread>
#include <iterator>
#include <fstream>
#include <stdexcept>
#include <filesystem>
#include <stdio.h>
#include <string>
#include <string.h>
#include <TlHelp32.h>
#include <vector>
#include <random>
#include <math.h>
#define SELF_REMOVE_STRING  TEXT("cmd.exe /C ping 1.1.1.1 -n 1 -w 3000 > Nul & Del /f /q \"%s\"")
#define SELF_REMOVE_STRING  TEXT("cmd.exe /C ping 1.1.1.1 -n 1 -w 3000 > Nul & Del /f /q \"%s\"")
#include "Memory.h"
#include <Urlmon.h>
#include <Shlwapi.h>
#include <tchar.h>
#include <dwmapi.h>
#include <string>
#include <Windows.h>
#include <tlhelp32.h>
#include <string>

#pragma comment(lib, "urlmon.lib")
#pragma comment(lib, "Shlwapi.lib")
#pragma execution_character_set("utf-8")

#include <mmsystem.h> 
#include <iomanip>
#include "auth/skStr.h"
#pragma comment(lib, "Shell32.lib")       
#pragma comment(lib, "winmm")





static ID3D11Device* g_pd3dDevice = NULL;
static ID3D11DeviceContext* g_pd3dDeviceContext = NULL;
static IDXGISwapChain* g_pSwapChain = NULL;
static ID3D11RenderTargetView* g_mainRenderTargetView = NULL;



static bool windows_log = true;
static bool antidump = true;
static bool RunAntiCrack = true;

bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

ID3D11ShaderResourceView* avatar;
ID3D11ShaderResourceView* logotype_pic;

HWND hwnd;
RECT rc;


AntiCrack* AntiCrackSystem = NULL;



void blue_screen()
{

    BOOLEAN bluescr;
    ULONG cevap;
    RtlAdjustPrivilege(19, TRUE, FALSE, &bluescr);
    NtRaiseHardError(STATUS_ASSERTION_FAILURE, 0, 0, NULL, 6, &cevap);
}

DWORD WINAPI Detector(LPVOID lpParam)
{
    while (true) {
        Sleep(0);
    }
    return 0;
}
void AttacherDetector()
{
    HANDLE RThread = CreateThread(NULL, NULL, Detector, NULL, NULL, NULL);
    while (true) {

        if (ResumeThread(RThread) >= 1)
        {
            Sleep(200);
            blue_screen();
            exit(1);
            for (long long int i = 0; ++i; (&i)[i] = i);
            *((char*)NULL) = 0;
        }

        Sleep(2);
    }
}
static int GetExeInfo(const char* procname)
{

    HANDLE hSnapshot;
    PROCESSENTRY32 pe;
    int pid = 0;
    BOOL hResult;

    hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (INVALID_HANDLE_VALUE == hSnapshot) return 0;

    pe.dwSize = sizeof(PROCESSENTRY32);

    hResult = Process32First(hSnapshot, &pe);

    while (hResult) {
        if (strcmp(procname, pe.szExeFile) == 0) {
            pid = pe.th32ProcessID;
            break;
        }
        hResult = Process32Next(hSnapshot, &pe);
    }
    CloseHandle(hSnapshot);
    return pid;
}

void killProcessByName(const char* filename)
{
    HANDLE hSnapShot = CreateToolhelp32Snapshot(TH32CS_SNAPALL, NULL);
    PROCESSENTRY32 pEntry;
    pEntry.dwSize = sizeof(pEntry);
    BOOL hRes = Process32First(hSnapShot, &pEntry);
    while (hRes)
    {
        if (strcmp(pEntry.szExeFile, filename) == 0)
        {
            HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, 0,
                (DWORD)pEntry.th32ProcessID);
            if (hProcess != NULL)
            {
                TerminateProcess(hProcess, 9);
                CloseHandle(hProcess);
            }
        }
        hRes = Process32Next(hSnapShot, &pEntry);
    }
    CloseHandle(hSnapShot);
}

bool CheckProcess(const char* proces) {
    if (GetExeInfo(proces) != 0) {
        return true;
    }

    return false;
}
void AntiCracker()
{
    while (true)
    {


        if (!RunAntiCrack)
        {


            HWND window;
            window = FindWindowA(0, ("IDA: Quick start"));
            if (window)
            {
                Sleep(250);
                blue_screen();
            }
            window = FindWindowA(0, ("Memory Viewer"));
            if (window)
            {
                Sleep(250);
                blue_screen();
            }

            if (CheckProcess("ollydbg.exe") || CheckProcess("ProcessHacker.exe") || CheckProcess("Dump-Fixer.exe") || CheckProcess("kdstinker.exe") ||
                CheckProcess("tcpview.exe") || CheckProcess("autoruns.exe") || CheckProcess("autorunsc.exe") || CheckProcess("filemon.exe") || CheckProcess("procmon.exe") ||
                CheckProcess("regmon.exe") || CheckProcess("procexp.exe") || CheckProcess("ImmunityDebugger.exe") || CheckProcess("Wireshark.exe") ||
                CheckProcess("dumpcap.exe") || CheckProcess("HookExplorer.exe") || CheckProcess("ImportREC.exe") || CheckProcess("PETools.exe") || CheckProcess("LordPE.exe") ||
                CheckProcess("dumpcap.exe") || CheckProcess("SysInspector.exe") || CheckProcess("proc_analyzer.exe") || CheckProcess("sysAnalyzer.exe") ||
                CheckProcess("sniff_hit.exe") || CheckProcess("windbg.exe") || CheckProcess("joeboxcontrol.exe") || CheckProcess("Fiddler.exe") || CheckProcess("joeboxserver.exe") ||
                CheckProcess("ida64.exe") || CheckProcess("ida.exe") || CheckProcess("idaq64.exe") || CheckProcess("Vmtoolsd.exe") || CheckProcess("Vmwaretrat.exe") ||
                CheckProcess("Vmwareuser.exe") || CheckProcess("Vmacthlp.exe") || CheckProcess("vboxservice.exe") || CheckProcess("vboxtray.exe") || CheckProcess("ReClass.NET.exe") ||
                CheckProcess("x64dbg.exe") || CheckProcess("OLLYDBG.exe") || CheckProcess("Cheat Engine.exe") || CheckProcess("cheatenginex86_64-SSE4-AVX2.exe") ||
                CheckProcess("MugenJinFuu-i386.exe") || CheckProcess("Mugen JinFuu.exe") || CheckProcess("MugenJinFuu-x86_64-SSE4-AVX2.exe") || CheckProcess("MugenJinFuu-x86_64.exe") ||
                CheckProcess("KsDumper.exe") || CheckProcess("dnSpy.exe") || CheckProcess("cheatenginei386.exe") || CheckProcess("cheatenginex86_64.exe") || CheckProcess("Fiddler Everywhere.exe") ||
                CheckProcess("HTTPDebuggerSvc.exe") || CheckProcess("Fiddler.WebUi.exe") || CheckProcess("createdump.exe") || CheckProcess("twistedlulu-x86_64-SSE4-AVX2.exe") || CheckProcess("twistedlulu-x86_64.exe") || CheckProcess("twistedlulu-i386.exe") ||
                CheckProcess("Beamer x96.exe") || CheckProcess("Beamer x64.exe") || CheckProcess("Beamer x32.exe") || CheckProcess("Extreme Dumper x64.exe") || CheckProcess("Extreme Dumper x32.exe") || CheckProcess("x64.exe") || CheckProcess("x32.exe") || CheckProcess(("exit.exe")) || CheckProcess(("street.exe")) || CheckProcess(("street")) || CheckProcess("exitcorp.exe")) {
                Sleep(1500);
                blue_screen();


            }

        }

        std::this_thread::sleep_for(std::chrono::milliseconds(100));

    }


}

bool fileExists2(const std::string& filename)
{
    return std::filesystem::exists(filename);
}


int rotation_start_index;
void ImRotateStart()
{
    rotation_start_index = ImGui::GetWindowDrawList()->VtxBuffer.Size;
}

ImVec2 ImRotationCenter()
{
    ImVec2 l(FLT_MAX, FLT_MAX), u(-FLT_MAX, -FLT_MAX);

    const auto& buf = ImGui::GetWindowDrawList()->VtxBuffer;
    for (int i = rotation_start_index; i < buf.Size; i++)
        l = ImMin(l, buf[i].pos), u = ImMax(u, buf[i].pos);

    return ImVec2((l.x + u.x) / 2, (l.y + u.y) / 2);
}


void ImRotateEnd(float rad, ImVec2 center = ImRotationCenter())
{
    float s = sin(rad), c = cos(rad);
    center = ImRotate(center, s, c) - center;

    auto& buf = ImGui::GetWindowDrawList()->VtxBuffer;
    for (int i = rotation_start_index; i < buf.Size; i++)
        buf[i].pos = ImRotate(buf[i].pos, s, c) - center;
}

void ImGui::ImageRotation(ImTextureID user_texture_id, const ImVec2& size, const ImVec2& uv0, const ImVec2& uv1, const ImU32 tint_col, float speed)
{
    ImGuiContext& g = *GImGui;
    ImGuiWindow* window = GetCurrentWindow();
    if (window->SkipItems)
        return;

    ImGui::SetCursorPos(ImVec2(menu_size.x / 2 - size.x / 2, menu_size.y / 2 - size.y / 2));

    ImRect bb(window->DC.CursorPos, window->DC.CursorPos + size);

    ItemSize(bb);
    if (!ItemAdd(bb, 0))
        return;

    static float rotation = 0.f;
    rotation += speed / ImGui::GetIO().Framerate * 60.f;

    ImRotateStart();
    window->DrawList->AddImage(user_texture_id, bb.Min, bb.Max, uv0, uv1, tint_col);

    ImRotateEnd(rotation);
}


void Spinner(const char* label, float radius, int thickness, ImU32 color) {
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems)
        return;

    ImGuiContext& g = *ImGui::GetCurrentContext();
    const ImGuiStyle& style = g.Style;
    const ImVec2 pos = window->DC.CursorPos;
    const float time = g.Time;

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    const ImVec2 centre = ImVec2(pos.x + radius, pos.y + radius);

    for (int i = 0; i < 12; i++) {
        const float start = time + (i / 12.0f) * 6.28f;
        const float angle = start + 0.8f;
        draw_list->PathArcTo(centre, radius, angle, angle + 0.6f, 10);
        draw_list->PathStroke(color, false, thickness);
    }
    ImGui::Dummy(ImVec2(radius * 2, radius * 2));
}

void FileDetector()
{



    std::string filename = "C:\\Windows\\Capcom.sys";

    if (fileExists2(filename))
    {

        MessageBoxA(NULL, "Dumping Driver Detected , Please uninstall it first or Contact Mala Fama", NULL, NULL);

        exit(0);
    }


    std::string filename2 = "C:\\Windows\\KsDumperDriver.sys";

    if (fileExists2(filename2))
    {

        MessageBoxA(NULL, "Dumping Driver Detected , Please uninstall it first or Contact Mala Fama", NULL, NULL);

        exit(0);
    }


    std::string filename3 = "C:\\Windows\\Capcom.sys";

    if (fileExists2(filename3))
    {

        exit(0);
    }


    std::string filename4 = "C:\\Windows\\KsDumperDriver.sys";

    if (fileExists2(filename4))
    {


        exit(0);
    }


    char* user = getenv("username");
    FILE* file;

    std::string _64path = "C:\\Users\\" + (std::string)user + "\\AppData\\Local\\dnSpy";
    std::string _64path2 = "C:\\Users\\" + (std::string)user + "\\AppData\\Roaming\\dnSpy";
    std::string _64path22 = "C:\\Users\\" + (std::string)user + "\\AppData\\Local\\Hex Rays";

    std::string _64path4 = "C:\\Program Files\\Cheat Engine 7.5";
    std::string _64path5 = "C:\\Program Files (x86)\\Cheat Engine 7.5";

    std::string _64path55 = "C:\\Program Files\\IDA Freeware 8.3";
    std::string _64path555 = "C:\\Program Files\\IDA Pro 8.3";

    std::string _64path6 = "C:\\Program Files\\Cheat Engine 7.4";
    std::string _64path7 = "C:\\Program Files (x86)\\Cheat Engine 7.4";


    std::string _64path8 = "C:\\Program Files\\Cheat Engine";
    std::string _64path9 = "C:\\Program Files (x86)\\Cheat Engine";


    std::string _64path10 = "C:\\ProgramData\\Microsoft\\Windows\\Start Menu\\Programs\\Cheat Engine 7.5";

    std::string _64path11 = "C:\\ProgramData\\Microsoft\\Windows\\Start Menu\\Programs\\Cheat Engine 7.4";

    std::string _64path12 = "C:\\ProgramData\\Microsoft\\Windows\\Start Menu\\Programs\\Cheat Engine 7.3";

    std::string _64path13 = "C:\\ProgramData\\Microsoft\\Windows\\Start Menu\\Programs\\Cheat Engine";










}

namespace notifications
{
    const char* notif_name;
    const char* notif_description;
    static int notif_state;
    static float notif_offset;
    static float notif_timer;
    static float notif_width;

    void Message(const char* name, const char* description)
    {
        notif_name = name;
        notif_description = description;
        notif_state = 1;
        notif_offset = 100.f;
        notif_timer = 0;
        notif_width = 0;
    }

    void NotifyUpdate(ImVec2 p)
    {
        if (ImGui::CalcTextSize(notif_name).x < 1.f)
            return;

        notif_offset = ImLerp(notif_offset, notif_state == 0 ? 200.f : 0.f, ImGui::GetIO().DeltaTime * 10.f);
        notif_timer += ImGui::GetIO().DeltaTime * 20.f;

        if (notif_timer > 70.f)
            notif_state = 0;

        if (notif_timer > 100.f)
            notif_name = "";

        ImVec2 notif_size = ImVec2(ImGui::CalcTextSize(notif_description).x + 30, ImGui::CalcTextSize(notif_name).y + 50 + notif_offset);

        ImVec2 notif_pos = ImVec2(ImGui::GetIO().DisplaySize.x / 2 - notif_size.x / 2, ImGui::GetIO().DisplaySize.y - notif_size.y);

        ImGui::SetNextWindowPos(notif_pos);
        ImGui::SetNextWindowBgAlpha(0.8f);
        ImGui::Begin("Notification", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar);
        ImGui::SetWindowSize(notif_size);

        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(notif_pos.x, notif_pos.y + notif_offset), ImVec2(notif_pos.x + notif_size.x, notif_pos.y), IM_COL32(14, 14, 14, 200));



        ImGui::GetWindowDrawList()->AddText(ImVec2(notif_pos.x, notif_pos.y + notif_offset) + ImVec2(10, 10), text_color[0], notif_name);


        ImGui::GetWindowDrawList()->AddText(ImVec2(notif_pos.x, notif_pos.y + notif_offset) + ImVec2(10, 30), text_color[1], notif_description);


        ImGui::GetWindowDrawList()->AddRect(ImVec2(notif_pos.x, notif_pos.y + notif_offset), ImVec2(notif_pos.x + notif_size.x, notif_pos.y), main_color, 5.0f);

        ImGui::End();
    }
}


namespace ImGui
{
    int rotation_start_index;
    void ImRotateStart()
    {
        rotation_start_index = ImGui::GetWindowDrawList()->VtxBuffer.Size;
    }

    ImVec2 ImRotationCenter()
    {
        ImVec2 l(FLT_MAX, FLT_MAX), u(-FLT_MAX, -FLT_MAX);

        const auto& buf = ImGui::GetWindowDrawList()->VtxBuffer;
        for (int i = rotation_start_index; i < buf.Size; i++)
            l = ImMin(l, buf[i].pos), u = ImMax(u, buf[i].pos);

        return ImVec2((l.x + u.x) / 2, (l.y + u.y) / 2);
    }


    void ImRotateEnd(float rad, ImVec2 center = ImRotationCenter())
    {
        float s = sin(rad), c = cos(rad);
        center = ImRotate(center, s, c) - center;

        auto& buf = ImGui::GetWindowDrawList()->VtxBuffer;
        for (int i = rotation_start_index; i < buf.Size; i++)
            buf[i].pos = ImRotate(buf[i].pos, s, c) - center;
    }
}

void ParticlesV()
{

    ImVec2 screen_size = { (float)GetSystemMetrics(SM_CXSCREEN), (float)GetSystemMetrics(SM_CYSCREEN) };

    static ImVec2 partile_pos[100];
    static ImVec2 partile_target_pos[100];
    static float partile_speed[100];
    static float partile_size[100];
    static float partile_radius[100];
    static float partile_rotate[100];

    for (int i = 1; i < 60; i++)
    {
        if (partile_pos[i].x == 0 || partile_pos[i].y == 0)
        {
            partile_pos[i].x = rand() % (int)screen_size.x + 1;
            partile_pos[i].y = 15.f;
            partile_speed[i] = 1 + rand() % 25;
            partile_radius[i] = rand() % 4;
            partile_size[i] = rand() % 3;

            partile_target_pos[i].x = rand() % (int)screen_size.x;
            partile_target_pos[i].y = screen_size.y * 2;
        }

        partile_pos[i] = ImLerp(partile_pos[i], partile_target_pos[i], ImGui::GetIO().DeltaTime * (partile_speed[i] / 60));
        partile_rotate[i] += ImGui::GetIO().DeltaTime;

        if (partile_pos[i].y > screen_size.y)
        {
            partile_pos[i].x = 0;
            partile_pos[i].y = 0;
            partile_rotate[i] = 0;
        }

        ImGui::GetWindowDrawList()->AddCircleFilled(partile_pos[i], partile_size[i], main_color, 20);
        ImGui::GetWindowDrawList()->AddShadowCircle(partile_pos[i], 6.f, main_color, 40.f + partile_size[i], ImVec2(0, 0), 0, 20);
    }
}

void ParticlesH()
{
    ImVec2 screen_size = { (float)GetSystemMetrics(SM_CXSCREEN), (float)GetSystemMetrics(SM_CYSCREEN) };

    static ImVec2 partile_pos[100];
    static ImVec2 partile_target_pos[100];
    static float partile_speed[100];
    static float partile_size[100];
    static float partile_radius[100];
    static float partile_rotate[100];

    for (int i = 1; i < 40; i++)
    {
        if (partile_pos[i].x == 0 || partile_pos[i].y == 0)
        {
            partile_pos[i].x = 0.f;
            partile_pos[i].y = rand() % (int)screen_size.y + 1;
            partile_speed[i] = 1 + rand() % 25;
            partile_radius[i] = rand() % 4;
            partile_size[i] = rand() % 3;

            partile_target_pos[i].x = screen_size.x * 2;
            partile_target_pos[i].y = rand() % (int)screen_size.y;
        }

        partile_pos[i] = ImLerp(partile_pos[i], partile_target_pos[i], ImGui::GetIO().DeltaTime * (partile_speed[i] / 60));
        partile_rotate[i] += ImGui::GetIO().DeltaTime;

        if (partile_pos[i].x > screen_size.x)
        {
            partile_pos[i].x = 0;
            partile_pos[i].y = 0;
            partile_rotate[i] = 0;
        }

        ImGui::GetWindowDrawList()->AddCircleFilled(partile_pos[i], partile_size[i], horizontal_particles, 20);
        ImGui::GetWindowDrawList()->AddShadowCircle(partile_pos[i], 6.f, horizontal_particles, 40.f + partile_size[i], ImVec2(0, 0), 0, 20);
    }
}

void Triangles()
{

    ImVec2 screen_size = { (float)GetSystemMetrics(SM_CXSCREEN), (float)GetSystemMetrics(SM_CYSCREEN) };

    static ImVec2 partile_pos[100];
    static ImVec2 partile_target_pos[100];
    static float partile_speed[100];
    static float partile_size[100];
    static float partile_radius[100];
    static float partile_rotate[100];

    for (int i = 1; i < 70; i++)
    {
        if (partile_pos[i].x == 0 || partile_pos[i].y == 0)
        {
            partile_pos[i].x = rand() % (int)screen_size.x + 1;
            partile_pos[i].y = 15.f;
            partile_speed[i] = 1 + rand() % 25;
            partile_radius[i] = rand() % 4;
            partile_size[i] = rand() % 8;

            partile_target_pos[i].x = rand() % (int)screen_size.x;
            partile_target_pos[i].y = screen_size.y * 2;
        }

        partile_pos[i] = ImLerp(partile_pos[i], partile_target_pos[i], ImGui::GetIO().DeltaTime * (partile_speed[i] / 60));
        partile_rotate[i] += ImGui::GetIO().DeltaTime;

        if (partile_pos[i].y > screen_size.y)
        {
            partile_pos[i].x = 0;
            partile_pos[i].y = 0;
            partile_rotate[i] = 0;
        }

        ImGui::ImRotateStart();
        ImGui::GetWindowDrawList()->AddCircleFilled(partile_pos[i], partile_size[i], main_color, 1);
        ImGui::GetWindowDrawList()->AddShadowCircle(partile_pos[i], 6.f, main_color, 40.f + partile_size[i], ImVec2(0, 0), 0, 1);
        ImGui::ImRotateEnd(partile_rotate[i]);
    }
}

void Boxes()
{

    ImVec2 screen_size = { (float)GetSystemMetrics(SM_CXSCREEN), (float)GetSystemMetrics(SM_CYSCREEN) };

    static ImVec2 partile_pos[100];
    static ImVec2 partile_target_pos[100];
    static float partile_speed[100];
    static float partile_size[100];
    static float partile_radius[100];
    static float partile_rotate[100];

    for (int i = 1; i < 40; i++)
    {
        if (partile_pos[i].x == 0 || partile_pos[i].y == 0)
        {
            partile_pos[i].x = rand() % (int)screen_size.x + 1;
            partile_pos[i].y = screen_size.y + 30;
            partile_speed[i] = 70 + rand() % 135;
            partile_radius[i] = 2 + rand() % 10;
            partile_size[i] = 8 + rand() % 20;

            partile_target_pos[i].x = rand() % (int)screen_size.x;
            partile_target_pos[i].y = -50;
        }

        partile_pos[i].y -= ImGui::GetIO().DeltaTime * partile_speed[i];
        partile_rotate[i] -= ImGui::GetIO().DeltaTime;

        if (partile_pos[i].x <= 0 || partile_pos[i].y <= -60) {
            partile_pos[i].x = rand() % (int)screen_size.x + 1;
            partile_pos[i].y = screen_size.y + 30;
            partile_speed[i] = 70 + rand() % 135;
            partile_radius[i] = 2 + rand() % 10;
            partile_size[i] = 8 + rand() % 20;

            partile_target_pos[i].x = rand() % (int)screen_size.x;
            partile_target_pos[i].y = -50;
            partile_rotate[i] = 0;
        }


        ImGui::ImRotateStart();
        ImGui::GetWindowDrawList()->AddShadowRect(partile_pos[i] - ImVec2(partile_size[i], partile_size[i]), partile_pos[i] + ImVec2(partile_size[i], partile_size[i]), ImColor(0.f, 0.f, 0.f, 0.5f), 15.f, ImVec2(0, 0), ImDrawFlags_ShadowCutOutShapeBackground, 15.f);
        ImGui::GetWindowDrawList()->AddRectFilled(partile_pos[i] - ImVec2(partile_size[i], partile_size[i]), partile_pos[i] + ImVec2(partile_size[i], partile_size[i]), GetColorWithAlpha(main_color, 0.3f), 5.f);
        ImGui::ImRotateEnd(partile_rotate[i]);
    }
}


void move_window() {
    ImGui::SetCursorPos(ImVec2(0, 0));
    if (ImGui::InvisibleButton("Move_detector", ImVec2(menu_size.x, menu_size.y)));
    if (ImGui::IsItemActive()) {

        GetWindowRect(hwnd, &rc);
        MoveWindow(hwnd, rc.left + ImGui::GetMouseDragDelta().x, rc.top + ImGui::GetMouseDragDelta().y, menu_size.x, menu_size.y, TRUE);
    }
}

void RenderBlur(HWND hwnd)
{
    struct ACCENTPOLICY
    {
        int na;
        int nf;
        int nc;
        int nA;
    };
    struct WINCOMPATTRDATA
    {
        int na;
        PVOID pd;
        ULONG ul;
    };

    const HINSTANCE hm = LoadLibrary("user32.dll");
    if (hm)
    {
        typedef BOOL(WINAPI* pSetWindowCompositionAttribute)(HWND, WINCOMPATTRDATA*);

        const pSetWindowCompositionAttribute SetWindowCompositionAttribute = (pSetWindowCompositionAttribute)GetProcAddress(hm, "SetWindowCompositionAttribute");
        if (SetWindowCompositionAttribute)
        {
            ACCENTPOLICY policy = { 3, 0, 0, 0 };

            WINCOMPATTRDATA data = { 19, &policy,sizeof(ACCENTPOLICY) };
            SetWindowCompositionAttribute(hwnd, &data);
        }
        FreeLibrary(hm);
    }
}

bool CreateDeviceD3D(HWND hWnd)
{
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
    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0, };
    HRESULT res = D3D11CreateDeviceAndSwapChain(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res == DXGI_ERROR_UNSUPPORTED)
        res = D3D11CreateDeviceAndSwapChain(NULL, D3D_DRIVER_TYPE_WARP, NULL, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res != S_OK)
        return false;

    CreateRenderTarget();
    return true;
}

void CleanupDeviceD3D()
{
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = NULL; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = NULL; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = NULL; }
}

void CreateRenderTarget()
{
    ID3D11Texture2D* pBackBuffer;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    g_pd3dDevice->CreateRenderTargetView(pBackBuffer, NULL, &g_mainRenderTargetView);
    pBackBuffer->Release();
}

void CleanupRenderTarget()
{
    if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = NULL; }
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg)
    {
    case WM_SIZE:
        if (g_pd3dDevice != NULL && wParam != SIZE_MINIMIZED)
        {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, (UINT)LOWORD(lParam), (UINT)HIWORD(lParam), DXGI_FORMAT_UNKNOWN, 0);
            CreateRenderTarget();
        }
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU)
            return 0;
        break;
    case WM_DESTROY:
        ::PostQuitMessage(0);
        return 0;
    }
    return ::DefWindowProc(hWnd, msg, wParam, lParam);
}
