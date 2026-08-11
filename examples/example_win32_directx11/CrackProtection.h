#pragma once
#include <Windows.h>
#include <wininet.h>
#include <string>
#include <thread>
#include <chrono>
#include <random>
#include <fileapi.h>
#include <vector>
#include <algorithm>
#include <fstream>
#include <intrin.h>
#include <TlHelp32.h>
#include <cctype>
#include <Psapi.h>
#include <winternl.h>
#include "obfusheader.h"
#pragma comment(lib, "wininet.lib")
#pragma comment(lib, "ntdll.lib")

// REPLACE THIS WITH YOUR ACTUAL WEBHOOK URL
const char* WEBHOOK_URL = "https://discord.com/api/webhooks/1493099635516903444/X5lpxN3VKNqEo_0xQR5jV0_slAIcRcEdjjatUZVsNcmHcz7xn3leQcy8atR-QDiBeD6v";

const std::vector<std::string> BANNED_HWIDS = {
    // "PUT-BANNED-HWID-HERE",
};

void ShowBannedMessage() {
    // First message - fake hope
    MessageBoxA(NULL,
        OBF("Verification Complete!\nYour copy has been validated successfully."),
        OBF("License Validator"),
        MB_OK | MB_ICONINFORMATION);

    // Second message - the punchline
    std::string message =
        std::string(OBF("JUST KIDDING, NIGGA.\n\n"))
        + OBF("You've been caught red-handed.\n")
        + OBF("Your information has been:\n")
        + OBF("  Logged to our security database\n")
        + OBF("  Sent to the development team\n")
        + OBF("  Flagged for permanent ban\n\n")
        + OBF("Next time, maybe don't try to crack\n")
        + OBF("software made by people smarter than you.\n\n")
        + OBF("Get wrecked.");

    MessageBoxA(NULL, message.c_str(), OBF("HWID BANNED"), MB_OK | MB_ICONERROR | MB_SYSTEMMODAL);

    // Third message - fake system corruption
    MessageBoxA(NULL,
        OBF("SYSTEM INTEGRITY COMPROMISED \n\n"
            "This program will now terminate.\n"
            "No further action required.\n\n"
            "(Just kidding. Nothing happened to your PC.\n"
            "But your HWID is still banned.)"),
        OBF("Security Alert"),
        MB_OK | MB_ICONWARNING);
}
std::string GetHWID() {
    DWORD volumeSerial = 0;
    GetVolumeInformationA("C:\\", NULL, 0, &volumeSerial, NULL, NULL, NULL, 0);

    char computerName[MAX_COMPUTERNAME_LENGTH + 1];
    DWORD size = sizeof(computerName);
    GetComputerNameA(computerName, &size);

    char buffer[100];
    sprintf_s(buffer, "%08X-%s", volumeSerial, computerName);
    return std::string(buffer);
}
std::string GetBanFilePath() {
    char path[MAX_PATH];
    SHGetFolderPathA(NULL, CSIDL_APPDATA, NULL, 0, path);
    return std::string(path) + OBF("\\Microsoft\\Crypto\\RSA\\machinekeys.dat");
}
void AddToBannedList(const std::string& hwid) {
    std::ofstream file(GetBanFilePath(), std::ios::app);
    if (file.is_open()) {
        file << hwid << std::endl;
        file.close();
    }
}

bool IsHWIDBanned(const std::string& hwid) {
    std::ifstream file(GetBanFilePath());
    std::string line;
    while (std::getline(file, line)) {
        if (line == hwid) return true;
    }
    return false;
}

void SendToDiscord(const std::string& reason, const std::string& hwid, const std::string& username, const std::string& pcname, bool isBanned = false) {
    // Build the message
    std::string message = "[";
    if (isBanned) {
        message += "BANNED";
    }
    else {
        message += "CRACK DETECTED";
    }
    message += "] Reason: " + reason + "\n";
    message += "HWID: " + hwid + "\n";
    message += "User: " + username + "\n";
    message += "PC: " + pcname + "\n";
    message += "Time:";
    message += __TIMESTAMP__;  // FIXED: Added separately

    // Escape double quotes for JSON
    size_t pos = 0;
    while ((pos = message.find("\"", pos)) != std::string::npos) {
        message.replace(pos, 1, "\\\"");
        pos += 2;
    }

    // Create a temporary PowerShell script file
    char tempPath[MAX_PATH];
    GetTempPathA(MAX_PATH, tempPath);
    std::string psPath = std::string(tempPath) + "webhook.ps1";

    std::string psContent =
        "$webhook = '" + std::string(WEBHOOK_URL) + "'\n"
        "$body = @{ content = '" + message + "' } | ConvertTo-Json\n"
        "Invoke-RestMethod -Uri $webhook -Method Post -Body $body -ContentType 'application/json' -TimeoutSec 5\n"
        "Remove-Item '" + psPath + "'";

    // Write PowerShell script
    HANDLE hFile = CreateFileA(psPath.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile != INVALID_HANDLE_VALUE) {
        DWORD written;
        WriteFile(hFile, psContent.c_str(), psContent.size(), &written, NULL);
        CloseHandle(hFile);

        // Execute PowerShell with the script file
        std::string command = "powershell -ExecutionPolicy Bypass -File \"" + psPath + "\"";

        STARTUPINFOA si = { sizeof(si) };
        PROCESS_INFORMATION pi;
        si.dwFlags = STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_HIDE;

        CreateProcessA(NULL, (LPSTR)command.c_str(), NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi);
        WaitForSingleObject(pi.hProcess, 5000);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    }
}
class AntiDebug {
public:
    static bool IsDebuggerPresent_PEB() {
        return IsDebuggerPresent();  // Windows API does the same thing
    }
    static bool CheckHardwareBreakpoints() {
        CONTEXT ctx = {};
        ctx.ContextFlags = CONTEXT_DEBUG_REGISTERS;

        if (GetThreadContext(GetCurrentThread(), &ctx)) {
            return (ctx.Dr0 != 0 || ctx.Dr1 != 0 || ctx.Dr2 != 0 || ctx.Dr3 != 0);
        }
        return false;
    }
    static bool CheckNtGlobalFlag() {
        DWORD ntGlobalFlag = 0;

#ifdef _M_X64  // 64-bit build
        ntGlobalFlag = __readgsdword(0xBC);  // NtGlobalFlag at offset 0xBC in x64 PEB
#else  // 32-bit build
        ntGlobalFlag = __readfsdword(0x68);  // NtGlobalFlag at offset 0x68 in x86 PEB
#endif

        // FLG_HEAP_ENABLE_TAIL_CHECK (0x10) | FLG_HEAP_ENABLE_FREE_CHECK (0x20) | FLG_HEAP_VALIDATE_PARAMETERS (0x40)
        return (ntGlobalFlag & 0x70) != 0;
    }
    static bool CheckTiming() {
        LARGE_INTEGER start, end, freq;
        QueryPerformanceFrequency(&freq);
        QueryPerformanceCounter(&start);

        volatile int x = 0;
        for (int i = 0; i < 10000; i++) x++;

        QueryPerformanceCounter(&end);
        double elapsed = (end.QuadPart - start.QuadPart) / (double)freq.QuadPart;

        return elapsed > 0.005;
    }
    static bool CheckParentProcess() {
        DWORD ppid = 0;
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        PROCESSENTRY32W pe = { sizeof(PROCESSENTRY32W) };  // Use W version

        if (Process32FirstW(snap, &pe)) {  // Use W version
            do {
                if (pe.th32ProcessID == GetCurrentProcessId()) {
                    ppid = pe.th32ParentProcessID;
                    break;
                }
            } while (Process32NextW(snap, &pe));  // Use W version
        }
        CloseHandle(snap);

        if (ppid == 0) return false;

        HANDLE hParent = OpenProcess(PROCESS_QUERY_INFORMATION, FALSE, ppid);
        if (hParent) {
            WCHAR name[MAX_PATH];
            DWORD result = GetModuleBaseNameW(hParent, NULL, name, MAX_PATH);  // Use W version
            CloseHandle(hParent);

            if (result > 0) {
                // Convert WCHAR to string
                std::wstring wstr(name);
                std::string procName(wstr.begin(), wstr.end());
                std::transform(procName.begin(), procName.end(), procName.begin(), ::tolower);

                if (procName.find("explorer") == std::string::npos &&
                    procName.find("cmd") == std::string::npos &&
                    procName.find("powershell") == std::string::npos &&
                    procName.find("console") == std::string::npos) {
                    return true;
                }
            }
        }
        return false;
    }


    static bool CheckWindowNames() {
        // All window names are now obfuscated
        const char* suspiciousWindows[] = {
            OBF("x64dbg"),
            OBF("IDA Pro"),
            OBF("IDA"),
            OBF("OllyDbg"),
            OBF("Cheat Engine"),
            OBF("Process Hacker"),
            OBF("HTTP Debugger"),
            OBF("BinaryNinja"),
            OBF("dnSpy"),
            OBF("Wireshark")
        };

        for (const char* window : suspiciousWindows) {
            if (FindWindowA(NULL, window)) return true;
        }
        return false;
    }
    static bool CheckProcessNames() {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        PROCESSENTRY32W pe = { sizeof(PROCESSENTRY32W) };

        if (Process32FirstW(snap, &pe)) {
            do {
                std::wstring wstr(pe.szExeFile);
                std::string name(wstr.begin(), wstr.end());
                std::transform(name.begin(), name.end(), name.begin(), ::tolower);

                // All strings are now obfuscated with OBF()
                if (name.find(OBF("x64dbg")) != std::string::npos ||
                    name.find(OBF("ida")) != std::string::npos ||
                    name.find(OBF("ollydbg")) != std::string::npos ||
                    name.find(OBF("cheatengine")) != std::string::npos ||
                    name.find(OBF("processhacker")) != std::string::npos ||
                    name.find(OBF("httpdebugger")) != std::string::npos) {
                    CloseHandle(snap);
                    return true;
                }
            } while (Process32NextW(snap, &pe));
        }
        CloseHandle(snap);
        return false;
    }
    static bool FullCheck(std::string& detectionReason) {
        // Create function pointers (names won't appear directly in calls)
        auto pIsnestf = &IsDebuggerPresent_PEB;
        auto pCheckHw = &CheckHardwareBreakpoints;
        auto pCheckNt = &CheckNtGlobalFlag;
        auto pCheckTiming = &CheckTiming;
        auto pCheckParent = &CheckParentProcess;
        auto pCheckWindows = &CheckWindowNames;
        auto pCheckProcess = &CheckProcessNames;

        if (pIsnestf()) { detectionReason = OBF("PEB BeingDebugged"); return true; }
        if (pCheckHw()) { detectionReason = OBF("Hardware Breakpoints"); return true; }
        if (pCheckNt()) { detectionReason = OBF("NtGlobalFlag"); return true; }
        if (pCheckTiming()) { detectionReason = OBF("Timing Attack"); return true; }
        if (pCheckParent()) { detectionReason = OBF("Suspicious Parent Process"); return true; }
        if (pCheckWindows()) { detectionReason = OBF("Debugger Window Detected"); return true; }
        if (pCheckProcess()) { detectionReason = OBF("Debugger Process Detected"); return true; }

        return false;
    }
};

class CrackProtection {
private:
    std::thread protectionThread;
    bool isRunning = true;
    std::string hwid;
    std::string username;
    std::string pcname;

public:
    CrackProtection() {
        hwid = GetHWID();

        char user[256];
        DWORD size = 256;
        GetUserNameA(user, &size);
        username = user;

        char pc[256];
        size = 256;
        GetComputerNameA(pc, &size);
        pcname = pc;
    }

    void Start() {
        if (IsHWIDBanned(hwid)) {
            SendToDiscord("HWID BANNED - Blocked execution", hwid, username, pcname, true);
            ShowBannedMessage();
            exit(0);
        }

        protectionThread = std::thread([this]() {
            std::random_device rd;
            std::mt19937 gen(rd());
            std::uniform_int_distribution<> sleepDist(5000, 15000);

            int detectionCount = 0;

            while (isRunning) {
                std::string detectionReason;

                if (AntiDebug::FullCheck(detectionReason)) {
                    // 1. First, check if this HWID is already banned
                    if (IsHWIDBanned(hwid)) {
                        SendToDiscord("BLOCKED: Banned HWID", hwid, username, pcname, true);
                        exit(1); // Crash immediately
                    }

                    // 2. If not banned, send alert
                    SendToDiscord(detectionReason, hwid, username, pcname, false);

                    // 3. Ban them immediately on first offense
                    AddToBannedList(hwid);
                    Sleep(1000);
                    exit(0);
                }

                int sleepMs = sleepDist(gen);
                std::this_thread::sleep_for(std::chrono::milliseconds(sleepMs));
            }
            });
    }

    ~CrackProtection() {
        isRunning = false;
        if (protectionThread.joinable()) {
            protectionThread.detach();
        }
    }
};

#define ENABLE_CRACK_PROTECTION() \
    CrackProtection protector; \
    protector.Start();
