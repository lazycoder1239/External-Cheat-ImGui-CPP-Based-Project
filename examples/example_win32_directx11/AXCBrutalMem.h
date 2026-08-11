#pragma once

#include <Windows.h>
#include <vector>
#include <string>
#include <memory>
#include <algorithm>
#include <thread>
#include <future>
#include <mutex>
#include <unordered_map>
#include <cstdint>
#include <cstring>


#include <TlHelp32.h>
#include <winternl.h>

#pragma comment(lib, "ntdll.lib")


extern std::string MemoryLogs;
extern std::mutex  MemoryLogMutex;
extern std::string MemoryLogs1;
extern std::mutex  MemoryLogMutex1;


class ThreadSafeLogger {
public:
    static void Log(const std::string& message) {
        std::lock_guard<std::mutex> lock(MemoryLogMutex);
        MemoryLogs = message;
    }

    static void Log1(const std::string& message) {
        std::lock_guard<std::mutex> lock(MemoryLogMutex1);
        MemoryLogs1 = message;
    }

    static void Append(const std::string& message) {
        std::lock_guard<std::mutex> lock(MemoryLogMutex);
        MemoryLogs += message;
    }

    static void Append1(const std::string& message) {
        std::lock_guard<std::mutex> lock(MemoryLogMutex1);
        MemoryLogs1 += message;
    }
};

struct MEMORY_REGION {
    uintptr_t dwBaseAddr;
    size_t dwMemorySize;
};

class axcbrutal {
public:
    DWORD ProcessId = 0;
    HANDLE ProcessHandle = nullptr;

    // Fast process ID retrieval
    int GetPid(const char* procname) const {
        if (!procname) return 0;

        DWORD pid = 0;
        DWORD threadCount = 0;

        HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hSnap == INVALID_HANDLE_VALUE) return 0;

        PROCESSENTRY32 pe = { sizeof(PROCESSENTRY32) };

        if (Process32First(hSnap, &pe)) {
            do {
#ifdef UNICODE
                char exeFile[MAX_PATH];
                if (wcstombs(exeFile, pe.szExeFile, MAX_PATH) > 0) {
                    if (_stricmp(exeFile, procname) == 0 && static_cast<int>(pe.cntThreads) > threadCount) {
                        threadCount = pe.cntThreads;
                        pid = pe.th32ProcessID;
                    }
                }
#else
                if (_stricmp(pe.szExeFile, procname) == 0 && static_cast<int>(pe.cntThreads) > threadCount) {
                    threadCount = pe.cntThreads;
                    pid = pe.th32ProcessID;
                }
#endif
            } while (Process32Next(hSnap, &pe));
        }

        CloseHandle(hSnap);
        return pid;
    }

    
    const char* GetEmulatorRunning() const {
        static const char* emulators[] = {
            "HD-Player.exe", "LdVBoxHeadless.exe", "MEmuHeadless.exe",
            "AndroidProcess.exe", "aow_exe.exe", "NoxVMHandle.exe"
        };

        for (const char* emu : emulators) {
            if (GetPid(emu) != 0) return emu;
        }
        return nullptr;
    }


    std::vector<uintptr_t> NewSpeed, NewCamera, NewWallHack, NewcamraHack;
    std::vector<uintptr_t> Newscope2, Newglich, Newsniperscope, Newsniperswitch;
    std::vector<uintptr_t> Newscopetracking;

    std::unordered_map<uintptr_t, std::vector<BYTE>> SpeedoriginalBytesMap;
    std::unordered_map<uintptr_t, std::vector<BYTE>> CameraoriginalBytesMap;
    std::unordered_map<uintptr_t, std::vector<BYTE>> WallHackoriginalBytesMap;
    std::unordered_map<uintptr_t, std::vector<BYTE>> camraHackoriginalBytesMap;
    std::unordered_map<uintptr_t, std::vector<BYTE>> scope2originalBytesMap;
    std::unordered_map<uintptr_t, std::vector<BYTE>> glichoriginalBytesMap;
    std::unordered_map<uintptr_t, std::vector<BYTE>> sniperscopeoriginalBytesMap;
    std::unordered_map<uintptr_t, std::vector<BYTE>> scopetrackingoriginalBytesMap;
    std::unordered_map<uintptr_t, std::vector<BYTE>> sniperswitchoriginalBytesMap;


    bool AttackProcess(const char* procname) {
        DWORD ProcId = GetPid(GetEmulatorRunning());
        if (ProcId == 0) {
            ThreadSafeLogger::Log("Emulator Not Found !");
            return false;
        }

        ProcessId = ProcId;
        if (ProcessHandle) CloseHandle(ProcessHandle);
        ProcessHandle = OpenProcess(PROCESS_ALL_ACCESS, FALSE, ProcessId);
        return ProcessHandle != nullptr;
    }

   
    bool FindPattern(uintptr_t StartRange, uintptr_t EndRange,
        const BYTE* SearchBytes, std::vector<uintptr_t>& AddressRet) {
        if (!ProcessHandle) return false;

        MEMORY_BASIC_INFORMATION mbi;
        uintptr_t dwAddress = StartRange;
        size_t nSearchSize = 0;

        // Calculate search size
        for (size_t i = 0; SearchBytes[i] != 0x00 || SearchBytes[i + 1] != 0x00; i++) {
            nSearchSize++;
            if (i > 1024) break;
        }

        if (nSearchSize == 0) return false;

        std::vector<MEMORY_REGION> regions;
        regions.reserve(1024);

        // Collect memory regions
        while (VirtualQueryEx(ProcessHandle, reinterpret_cast<LPCVOID>(dwAddress),
            &mbi, sizeof(mbi)) && dwAddress < EndRange) {
            if (mbi.State == MEM_COMMIT && (mbi.Protect & PAGE_GUARD) == 0 &&
                mbi.Protect != PAGE_NOACCESS && (mbi.AllocationProtect & PAGE_NOCACHE) != PAGE_NOCACHE) {
                regions.push_back({ reinterpret_cast<uintptr_t>(mbi.BaseAddress), mbi.RegionSize });
            }
            dwAddress = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
        }

        std::mutex mtx;
        std::vector<std::future<void>> futures;
        futures.reserve(regions.size());

        for (const auto& region : regions) {
            futures.emplace_back(std::async(std::launch::async, [this, region, SearchBytes, nSearchSize, &AddressRet, &mtx]() {
                std::vector<BYTE> buffer(region.dwMemorySize);
                SIZE_T bytesRead = 0;

                if (ReadProcessMemory(ProcessHandle, reinterpret_cast<LPCVOID>(region.dwBaseAddr),
                    buffer.data(), region.dwMemorySize, &bytesRead)) {
                    uintptr_t offset = 0;
                    int idx = FastMemFind(buffer.data(), bytesRead, SearchBytes, nSearchSize);

                    while (idx != -1) {
                        offset += idx;
                        uintptr_t address = offset + region.dwBaseAddr;

                        {
                            std::lock_guard<std::mutex> lock(mtx);
                            AddressRet.push_back(address);
                        }

                        offset += nSearchSize;
                        if (offset >= bytesRead) break;
                        idx = FastMemFind(buffer.data() + offset, bytesRead - offset - nSearchSize,
                            SearchBytes, nSearchSize);
                    }
                }
                }));
        }

        for (auto& fut : futures) {
            fut.wait();
        }

        return !AddressRet.empty();
    }

    int FastMemFind(const BYTE* buffer, size_t bufferSize,
        const BYTE* pattern, size_t patternSize) const {
        if (bufferSize < patternSize) return -1;

        for (size_t i = 0; i <= bufferSize - patternSize; ++i) {
            bool found = true;
            for (size_t j = 0; j < patternSize; ++j) {
                if (pattern[j] != 0xCC && pattern[j] != 0x00 && pattern[j] != buffer[i + j]) {
                    found = false;
                    break;
                }
            }
            if (found) return static_cast<int>(i);
        }
        return -1;
    }

   
    class MemoryProtectionGuard {
        HANDLE hProcess;
        uintptr_t address;
        size_t size;
        DWORD oldProtect;
    public:
        MemoryProtectionGuard(HANDLE process, uintptr_t addr, size_t sz)
            : hProcess(process), address(addr), size(sz), oldProtect(0) {
            VirtualProtectEx(hProcess, reinterpret_cast<LPVOID>(address), size,
                PAGE_EXECUTE_READWRITE, &oldProtect);
        }

        ~MemoryProtectionGuard() {
            VirtualProtectEx(hProcess, reinterpret_cast<LPVOID>(address), size,
                oldProtect, &oldProtect);
        }
    };

    bool WriteMemory(uintptr_t address, const std::vector<BYTE>& data) {
        MemoryProtectionGuard guard(ProcessHandle, address, data.size());
        return WriteProcessMemory(ProcessHandle, reinterpret_cast<LPVOID>(address),
            data.data(), data.size(), nullptr) != FALSE;
    }

    // Speed Hack Methods
    bool SaveSpeedAoB() {
        if (!AttackProcess("HD-Player.exe")) {
            ThreadSafeLogger::Log("Emulator Not Found !");
            return false;
        }

        SYSTEM_INFO si;
        GetSystemInfo(&si);
        uintptr_t startAddress = reinterpret_cast<uintptr_t>(si.lpMinimumApplicationAddress);
        uintptr_t endAddress = reinterpret_cast<uintptr_t>(si.lpMaximumApplicationAddress);

        std::vector<BYTE> SearchSpeed = { 0x40, 0x02, 0x2B, 0x07, 0x3D, 0x02, 0x2B, 0x07, 0x3D, 0x02, 0x2B, 0x07, 0x3D, 0x00, 0x00, 0x00, 0x00, 0x9B, 0x6C, 0xF2 };

        ThreadSafeLogger::Log("Speed Hack : Loading !");
        NewSpeed.clear();

        if (FindPattern(startAddress, endAddress, SearchSpeed.data(), NewSpeed)) {
            ThreadSafeLogger::Log("Speed Hack : Loaded !");
            return false;
        }

        if (NewSpeed.empty()) {
            ThreadSafeLogger::Log("Address Not Found!");
            return false;
        }

        return true;
    }


    bool SaveCameraAoB() {
        if (!AttackProcess("HD-Player.exe")) {
          MemoryLogs = "Emulator Not Found !";
            return false;
        }

        SYSTEM_INFO si;
        GetSystemInfo(&si);
        uintptr_t startAddress1 = reinterpret_cast<uintptr_t>(si.lpMinimumApplicationAddress);
        uintptr_t endAddress1 = reinterpret_cast<uintptr_t>(si.lpMaximumApplicationAddress);

        std::vector<BYTE> SearchCam = { 0xC0, 0x41, 0x00, 0x00, 0x10, 0xC1, 0x00, 0x00, 0x90, 0xC1, 0x00, 0x00, 0x70, 0x41, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC0, 0x3F, 0x00, 0x00, 0x00, 0x3F, 0x00, 0x00, 0x80, 0x3F, 0x00, 0x00, 0x80, 0x3F };

      MemoryLogs = "Glitch Fire : Loading !";
        NewCamera.clear();

        if (FindPattern(startAddress1, endAddress1, SearchCam.data(), NewCamera)) {
            MemoryLogs = "Glitch Fire : Loaded !";
            return false;
        }

        return true;
    }


    bool ActivateCam() {
        std::vector<BYTE> replace = { 0xC0, 0x41, 0x00, 0x00, 0x10, 0xC1, 0x00, 0x00, 0x90, 0xC1, 0x00, 0x00, 0x70, 0x41, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC0, 0x00, 0x00, 0x00, 0x00, 0x3C, 0x00, 0x00, 0x80, 0x3F, 0x00, 0x00, 0x80, 0x3F };

        if (NewCamera.empty()) return false;

        for (const auto& address : NewCamera) {
            if (!WriteMemory(address, replace)) {
                ThreadSafeLogger::Append("Failed to write memory at address\n");
                continue;
            }
        }

        ThreadSafeLogger::Log("Glitch Fire : Activated !");
        Beep(500, 500);
        return true;
    }

    bool CamOFF() {
        std::vector<BYTE> replace = { 0xC0, 0x41, 0x00, 0x00, 0x10, 0xC1, 0x00, 0x00, 0x90, 0xC1, 0x00, 0x00, 0x70, 0x41, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC0, 0x3F, 0x00, 0x00, 0x00, 0x3F, 0x00, 0x00, 0x80, 0x3F, 0x00, 0x00, 0x80, 0x3F };

        if (NewCamera.empty()) return false;

        for (const auto& address : NewCamera) {
            WriteMemory(address, replace);
        }

        ThreadSafeLogger::Log("Gltich Fire : Deactivated !");
        Beep(500, 500);
        return true;
    }

    bool ActivateSpeed() {
        std::vector<BYTE> replace = { 0x40, 0x02, 0x2B, 0x9B, 0x3C, 0x02, 0x2B, 0x9B, 0x3C, 0x02, 0x2B, 0x07, 0x3D, 0x00, 0x00, 0x00, 0x00, 0x9B, 0x6C, 0xF2 };

        if (NewSpeed.empty()) return false;

        for (const auto& address : NewSpeed) {
            if (!WriteMemory(address, replace)) {
                ThreadSafeLogger::Append("Failed to write memory at address\n");
                continue;
            }
        }

        ThreadSafeLogger::Log("Speed Hack : Activated !");
        Beep(500, 500);
        return true;
    }

    bool SpeedOFF() {
        std::vector<BYTE> replace = { 0x40, 0x02, 0x2B, 0x07, 0x3D, 0x02, 0x2B, 0x07, 0x3D, 0x02, 0x2B, 0x07, 0x3D, 0x00, 0x00, 0x00, 0x00, 0x9B, 0x6C, 0xF2 };

        if (NewSpeed.empty()) return false;

        for (const auto& address : NewSpeed) {
            WriteMemory(address, replace);
        }

        ThreadSafeLogger::Log("Speed Hack : Deactivated !");
        Beep(500, 500);
        return true;
    }

    // Camera Hack Methods
  
    bool ActivateCamera() {
        std::vector<BYTE> replace1 = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x96, 0x40,
                                        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                        0x00, 0x00, 0x80, 0xBF, 0x00, 0x00, 0x00, 0x00,
                                        0x00, 0x00, 0x80, 0xBF, 0x00, 0x00, 0x00, 0x00,
                                        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3F,
                                        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

        if (NewCamera.empty()) return false;

        for (const auto& address : NewCamera) {
            if (!WriteMemory(address, replace1)) {
                ThreadSafeLogger::Append("Failed to write memory at address\n");
                continue;
            }
        }

        ThreadSafeLogger::Log("Camera Right : Activated !");
        Beep(500, 500);
        return true;
    }

    bool CameraOFF() {
        std::vector<BYTE> replace = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3F,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x80, 0xBF, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x80, 0xBF, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3F,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

        if (NewCamera.empty()) return false;

        for (const auto& address : NewCamera) {
            WriteMemory(address, replace);
        }

        ThreadSafeLogger::Log("Camera Right : Deactivated !");
        Beep(500, 500);
        return true;
    }

    // Wall Hack Methods
    bool tryingmethod() {
        if (!AttackProcess("HD-Player.exe")) {
            ThreadSafeLogger::Log("Emulator Not Found !");
            return false;
        }

        SYSTEM_INFO si;
        GetSystemInfo(&si);
        uintptr_t startAddress = reinterpret_cast<uintptr_t>(si.lpMinimumApplicationAddress);
        uintptr_t endAddress = reinterpret_cast<uintptr_t>(si.lpMaximumApplicationAddress);

        std::vector<BYTE> SearchSpeed = { 0x3f, 0xae, 0x47, 0x81, 0x3f, 0x00, 0x1a, 0xb7,
                                           0xee, 0xdc, 0x3a, 0x9f, 0xed, 0x30, 0x00, 0x4f,
                                           0xe2, 0x43, 0x2a, 0xb0, 0xee, 0xef, 0x0a, 0x60,
                                           0xf4, 0x43, 0x6a, 0xf0, 0xee, 0x1c, 0x00, 0x8a,
                                           0xe2, 0x43, 0x5a, 0xf0, 0xee, 0x8f };
        std::vector<BYTE> SearchCameraHack = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3F,
                                                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                0x00, 0x00, 0x80, 0xBF, 0x00, 0x00, 0x00, 0x00,
                                                0x00, 0x00, 0x80, 0xBF, 0x00, 0x00, 0x00, 0x00,
                                                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3F };

        ThreadSafeLogger::Log("Camera & Wall Hack : Loading");
        NewWallHack.clear();
        NewcamraHack.clear();

        FindPattern(startAddress, endAddress, SearchSpeed.data(), NewWallHack);
        FindPattern(startAddress, endAddress, SearchCameraHack.data(), NewcamraHack);

        if (NewWallHack.empty() && NewcamraHack.empty()) {
            ThreadSafeLogger::Log("No Addresses Found!");
            return false;
        }

        if (!NewWallHack.empty()) {
            ThreadSafeLogger::Log("Wall Hack : Loaded");
        }

        if (!NewcamraHack.empty()) {
            ThreadSafeLogger::Log("Camera Hack : Loaded");
        }

        return true;
    }

    bool ActivateWallHack() {
        std::vector<BYTE> replace = { 0xbf, 0xae, 0x47, 0x81, 0x3f, 0x00, 0x1a, 0xb7,
                                       0xee, 0xdc, 0x3a, 0x9f, 0xed, 0x30, 0x00, 0x4f,
                                       0xe2, 0x43, 0x2a, 0xb0, 0xee, 0xef, 0x0a, 0x60,
                                       0xf4, 0x43, 0x6a, 0xf0, 0xee, 0x1c, 0x00, 0x8a,
                                       0xe2, 0x43, 0x5a, 0xf0, 0xee, 0x8f };

        if (NewWallHack.empty()) {
            ThreadSafeLogger::Log("No addresses found!");
            return false;
        }

        for (const auto& address : NewWallHack) {
            if (!WriteMemory(address, replace)) {
                ThreadSafeLogger::Append("Failed to write memory at address\n");
                continue;
            }
        }

        ThreadSafeLogger::Log("Wall Hack : Activated !");
        Beep(500, 500);
        return true;
    }

    bool OFFWallHack() {
        std::vector<BYTE> replace = { 0x3f, 0xae, 0x47, 0x81, 0x3f, 0x00, 0x1a, 0xb7,
                                       0xee, 0xdc, 0x3a, 0x9f, 0xed, 0x30, 0x00, 0x4f,
                                       0xe2, 0x43, 0x2a, 0xb0, 0xee, 0xef, 0x0a, 0x60,
                                       0xf4, 0x43, 0x6a, 0xf0, 0xee, 0x1c, 0x00, 0x8a,
                                       0xe2, 0x43, 0x5a, 0xf0, 0xee, 0x8f };

        if (NewWallHack.empty()) return false;

        for (const auto& address : NewWallHack) {
            WriteMemory(address, replace);
        }

        ThreadSafeLogger::Log("Wall Hack : Deactivated !");
        Beep(500, 500);
        return true;
    }

    // Camera Hack
    bool ActivatecamraHack() {
        std::vector<BYTE> replace = { 0x00, 0x00, 0x00, 0x00, 0x22, 0x8E, 0xC3, 0x40,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x80, 0xBF, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x80, 0xBF, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3F };

        if (NewcamraHack.empty()) {
            ThreadSafeLogger::Log("No addresses found!");
            return false;
        }

        for (const auto& address : NewcamraHack) {
            if (!WriteMemory(address, replace)) {
                ThreadSafeLogger::Append("Failed to write memory at address\n");
                continue;
            }
        }

        ThreadSafeLogger::Log("Camera Hack : Activated !");
        Beep(500, 500);
        return true;
    }

    bool OFFcamraHack() {
        std::vector<BYTE> replace = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3F,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x80, 0xBF, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x80, 0xBF, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3F };

        if (NewcamraHack.empty()) return false;

        for (const auto& address : NewcamraHack) {
            WriteMemory(address, replace);
        }

        ThreadSafeLogger::Log("Camera Hack : Deactivated !");
        Beep(500, 500);
        return true;
    }

    // Scope 2x Methods
    bool scop2() {
        std::vector<BYTE> replace = { 0xc0,0x3f,0x33,0x33,0x13,0x40,0x00,0x00,0xf0,0x3f,0x00,0x00,0x80,0x4c };

        if (Newscope2.empty()) {
            ThreadSafeLogger::Log("No addresses found!");
            return false;
        }

        for (const auto& address : Newscope2) {
            if (!WriteMemory(address, replace)) {
                ThreadSafeLogger::Append("Failed to write memory at address\n");
                continue;
            }
        }

        ThreadSafeLogger::Log("Scope 2x : Activated !");
        Beep(500, 500);
        return true;
    }

    bool OFFWscop2() {
        std::vector<BYTE> replace = { 0xc0,0x3f,0x33,0x33,0x13,0x40,0x00,0x00,0xf0,0x3f,0x00,0x00,0x80,0x3f };

        if (Newscope2.empty()) return false;

        for (const auto& address : Newscope2) {
            WriteMemory(address, replace);
        }

        ThreadSafeLogger::Log("Scope 2x : Deactivated !");
        Beep(500, 500);
        return true;
    }

    // Glitch Fire Methods
    bool glichfire() {
        std::vector<BYTE> replace = { 0x00, 0xC0, 0x30, 0x00, 0x00, 0x00, 0x3F };

        if (Newglich.empty()) {
            ThreadSafeLogger::Log("No addresses found!");
            return false;
        }

        for (const auto& address : Newglich) {
            if (!WriteMemory(address, replace)) {
                ThreadSafeLogger::Append("Failed to write memory at address\n");
                continue;
            }
        }

        ThreadSafeLogger::Log("Glitch Fire : Activated !");
        Beep(500, 500);
        return true;
    }

    bool OFFglichfire() {
        std::vector<BYTE> replace = { 0x00, 0xC0, 0x3F, 0x00, 0x00, 0x00, 0x3F, 0x00, 0x00, 0x80, 0x3F, 0x00, 0x00, 0x00, 0x40 };

        if (Newglich.empty()) return false;

        for (const auto& address : Newglich) {
            WriteMemory(address, replace);
        }

        ThreadSafeLogger::Log("Glitch Fire : Deactivated !");
        Beep(500, 500);
        return true;
    }

    // Sniper Scope Methods
    bool sniperscop() {
        std::vector<BYTE> replace = { 0xFF, 0xFF, 0xFF, 0xFF, 0x08, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x60, 0x40, 0xCD, 0xCC, 0x8C, 0x3F,
                                       0x8F, 0xC2, 0xF5, 0x3C, 0xCD, 0xCC, 0xCC, 0x3D,
                                       0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3F,
                                       0x33, 0x33, 0x13, 0x40, 0x00, 0x00, 0xB0, 0x3F,
                                       0x00, 0x00, 0x80, 0x3F, 0x01 };

        if (Newsniperscope.empty()) {
            ThreadSafeLogger::Log("No addresses found!");
            return false;
        }

        for (const auto& address : Newsniperscope) {
            if (!WriteMemory(address, replace)) {
                ThreadSafeLogger::Append("Failed to write memory at address\n");
                continue;
            }
        }

        ThreadSafeLogger::Log("Sniper Scope : Activated !");
        Beep(500, 500);
        return true;
    }

    bool OFFsniperscop() {
        std::vector<BYTE> replace = { 0xFF, 0xFF, 0xFF, 0xFF, 0x08, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x60, 0x40, 0xCD, 0xCC, 0x8C, 0x3F,
                                       0x8F, 0xC2, 0xF5, 0x3C, 0xCD, 0xCC, 0xCC, 0x3D,
                                       0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3F,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x01,
                                       0x33, 0x33, 0x13, 0x40, 0x00, 0x00, 0xB0, 0x3F,
                                       0x00, 0x00, 0x80, 0x3F, 0x01 };

        if (Newsniperscope.empty()) return false;

        for (const auto& address : Newsniperscope) {
            WriteMemory(address, replace);
        }

        ThreadSafeLogger::Log("Sniper Scope : Deactivated !");
        Beep(500, 500);
        return true;
    }

    // Sniper Switch Methods
    bool scosniperswitchp() {
        std::vector<BYTE> replace = { 0x42, 0x00, 0x00, 0x3F, 0x42, 0x3F, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x3F, 0x3F, 0x3F,
                                       0x3B, 0x00, 0x00, 0x29, 0x3D, 0x00, 0x00, 0x00,
                                       0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80,
                                       0x3F, 0x00, 0x00, 0x20, 0x41, 0x00, 0x00, 0x34, 0x42, 0x01 };

        if (Newsniperswitch.empty()) {
            ThreadSafeLogger::Log("No addresses found!");
            return false;
        }

        for (const auto& address : Newsniperswitch) {
            if (!WriteMemory(address, replace)) {
                ThreadSafeLogger::Append("Failed to write memory at address\n");
                continue;
            }
        }

        ThreadSafeLogger::Log("Sniper Switch : Activated !");
        Beep(500, 500);
        return true;
    }

    bool OFFscosniperswitchp() {
        std::vector<BYTE> replace = { 0x42, 0x00, 0x00, 0xB4, 0x42, 0x96, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x3F, 0x00, 0x00, 0x80, 0x3E, 0x00, 0x00, 0x00,
                                       0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80,
                                       0x3F, 0x00, 0x00, 0x20, 0x41, 0x00, 0x00, 0x34, 0x42, 0x01 };

        if (Newsniperswitch.empty()) return false;

        for (const auto& address : Newsniperswitch) {
            WriteMemory(address, replace);
        }

        ThreadSafeLogger::Log("Sniper Switch : Deactivated !");
        Beep(500, 500);
        return true;
    }

    // All Methods Combined
    bool allmethod() {
        if (!AttackProcess("HD-Player.exe")) {
            ThreadSafeLogger::Log("Emulator Not Found !");
            return false;
        }

        SYSTEM_INFO si;
        GetSystemInfo(&si);
        uintptr_t startAddress = reinterpret_cast<uintptr_t>(si.lpMinimumApplicationAddress);
        uintptr_t endAddress = reinterpret_cast<uintptr_t>(si.lpMaximumApplicationAddress);

        std::vector<BYTE> SearchSpeed = { 0x3f, 0xae, 0x47, 0x81, 0x3f, 0x00, 0x1a, 0xb7,
                                           0xee, 0xdc, 0x3a, 0x9f, 0xed, 0x30, 0x00, 0x4f,
                                           0xe2, 0x43, 0x2a, 0xb0, 0xee, 0xef, 0x0a, 0x60,
                                           0xf4, 0x43, 0x6a, 0xf0, 0xee, 0x1c, 0x00, 0x8a,
                                           0xe2, 0x43, 0x5a, 0xf0, 0xee, 0x8f };
        std::vector<BYTE> SearchCameraHack = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3F,
                                                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                0x00, 0x00, 0x80, 0xBF, 0x00, 0x00, 0x00, 0x00,
                                                0x00, 0x00, 0x80, 0xBF, 0x00, 0x00, 0x00, 0x00,
                                                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3F };
        std::vector<BYTE> SearchScope2x = { 0xc0,0x3f,0x33,0x33,0x13,0x40,0x00,0x00,0xf0,0x3f,0x00,0x00,0x80,0x3f };
        std::vector<BYTE> SearchGlichFire = { 0x00, 0xC0, 0x3F, 0x00, 0x00, 0x00, 0x3F, 0x00, 0x00, 0x80, 0x3F, 0x00, 0x00, 0x00, 0x40 };
        std::vector<BYTE> SearchSniperScope = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x8E, 0x03, 0x00,
                                                 0xEE, 0x90, 0x03, 0x00, 0xFF, 0xFF, 0xFF, 0xFF,
                                                 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x60, 0x40,
                                                 0xCD, 0xCC, 0x8C, 0x3F, 0x8F, 0xC2, 0xF5, 0x3C,
                                                 0xCD, 0xCC, 0xCC, 0x3D, 0x06, 0x00, 0x00, 0x00,
                                                 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                 0x00, 0x00, 0xF0, 0x41, 0x00, 0x00, 0x48, 0x42,
                                                 0x00, 0x00, 0x00, 0x3F, 0x33, 0x33, 0x13, 0x40,
                                                 0x00, 0x00, 0xB0, 0x3F, 0x00, 0x00, 0x80, 0x3F, 0x01 };
        std::vector<BYTE> SearchSniperSwitch = { 0x42, 0x00, 0x00, 0xB4, 0x42, 0x96, 0x00, 0x00,
                                                  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                  0x3F, 0x00, 0x00, 0x80, 0x3E, 0x00, 0x00, 0x00,
                                                  0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80,
                                                  0x3F, 0x00, 0x00, 0x20, 0x41, 0x00, 0x00, 0x34, 0x42, 0x01 };

        ThreadSafeLogger::Log("Please Wait Reading This Memory !");

        NewWallHack.clear();
        NewcamraHack.clear();
        Newscope2.clear();
        Newglich.clear();
        Newsniperscope.clear();
        Newsniperswitch.clear();

        FindPattern(startAddress, endAddress, SearchSpeed.data(), NewWallHack);
        FindPattern(startAddress, endAddress, SearchCameraHack.data(), NewcamraHack);
        FindPattern(startAddress, endAddress, SearchScope2x.data(), Newscope2);
        FindPattern(startAddress, endAddress, SearchGlichFire.data(), Newglich);
        FindPattern(startAddress, endAddress, SearchSniperScope.data(), Newsniperscope);
        FindPattern(startAddress, endAddress, SearchSniperSwitch.data(), Newsniperswitch);

        if (NewWallHack.empty() && NewcamraHack.empty() && Newscope2.empty() &&
            Newglich.empty() && Newsniperscope.empty() && Newsniperswitch.empty()) {
            ThreadSafeLogger::Log("No Addresses Found!");
            return false;
        }

        if (!NewWallHack.empty()) ThreadSafeLogger::Log("Wall Hack: Loaded");
        if (!NewcamraHack.empty()) ThreadSafeLogger::Log("Camera Hack: Loaded");
        if (!Newscope2.empty()) ThreadSafeLogger::Log("Scope 2x Hack: Loaded");
        if (!Newglich.empty()) ThreadSafeLogger::Log("GlitchFire Hack: Loaded");
        if (!Newsniperscope.empty()) ThreadSafeLogger::Log("SniperScope Hack: Loaded");
        if (!Newsniperswitch.empty()) {
            ThreadSafeLogger::Log("All Steps Are Done Play Now !");
            Beep(500, 500);
        }

        return true;
    }

    // Original Bytes Methods
    bool SpeedOriginalBytes(uintptr_t address) {
        std::vector<BYTE> bytes(256);

        if (ReadProcessMemory(ProcessHandle, reinterpret_cast<LPCVOID>(address), bytes.data(), bytes.size(), nullptr)) {
            SpeedoriginalBytesMap[address] = bytes;
            return true;
        }

        ThreadSafeLogger::Append("Failed to read memory at address: " + std::to_string(address) + "\n");
        return false;
    }

    bool RevertSpeed() {
        if (SpeedoriginalBytesMap.empty()) {
            ThreadSafeLogger::Log("No changes to revert");
            return false;
        }

        for (const auto& entry : SpeedoriginalBytesMap) {
            uintptr_t address = entry.first;
            const std::vector<BYTE>& bytes = entry.second;

            if (WriteProcessMemory(ProcessHandle, reinterpret_cast<LPVOID>(address), bytes.data(), bytes.size(), nullptr)) {
                ThreadSafeLogger::Append("Successfully reverted changes at address: " + std::to_string(address) + "\n");
            }
            else {
                ThreadSafeLogger::Append("Failed to revert changes at address: " + std::to_string(address) + "\n");
                return false;
            }
        }
        SpeedoriginalBytesMap.clear();
        return true;
    }

    std::vector<BYTE> IntToByteArray(int value) {
        std::vector<BYTE> byteArray(sizeof(value));
        BYTE* pValue = reinterpret_cast<BYTE*>(&value);

        for (size_t i = 0; i < sizeof(value); ++i) {
            byteArray[i] = pValue[i];
        }

        return byteArray;
    }

    void ReWrite(std::string type, DWORD_PTR dwStartRange, DWORD_PTR dwEndRange, BYTE* Search, BYTE* Replace) {
        if (!AttackProcess(GetEmulatorRunning()))
            ThreadSafeLogger::Log(type + ": An unexpected error occurred");

        ThreadSafeLogger::Log("Applying - " + type);
        bool Status = ReplacePattern(dwStartRange, dwEndRange, Search, Replace);
        if (Status)
            ThreadSafeLogger::Log(type + " - Disable !");
        else
            ThreadSafeLogger::Log(type + " : Failed to Enable!");

        CloseHandle(ProcessHandle);
    }

    void deWrite(std::string type, DWORD_PTR dwStartRange, DWORD_PTR dwEndRange, BYTE* Search, BYTE* Replace) {
        if (!AttackProcess(GetEmulatorRunning()))
            ThreadSafeLogger::Log(type + ": An unexpected error occurred");

        bool Status = ReplacePattern(dwStartRange, dwEndRange, Search, Replace);
        if (Status)
            ThreadSafeLogger::Log(type + " - Disabled!");
        else
            ThreadSafeLogger::Log(type + " : Failed to Disable!");

        CloseHandle(ProcessHandle);
    }

    bool ReplacePattern(DWORD_PTR dwStartRange, DWORD_PTR dwEndRange, BYTE* SearchAob, BYTE* ReplaceAob) {
        int RepByteSize = _msize(ReplaceAob);
        if (RepByteSize <= 0) return false;
        std::vector<DWORD_PTR> foundedAddress;
        FindPattern(dwStartRange, dwEndRange, SearchAob, foundedAddress);
        if (foundedAddress.empty())
            return false;

        DWORD OldProtect;
        for (int i = 0; i < foundedAddress.size(); i++) {
            VirtualProtectEx(ProcessHandle, (LPVOID)foundedAddress[i], RepByteSize, PAGE_EXECUTE_READWRITE, &OldProtect);
            WriteProcessMemory(ProcessHandle, (LPVOID)foundedAddress[i], ReplaceAob, RepByteSize, 0);
            VirtualProtectEx(ProcessHandle, (LPVOID)foundedAddress[i], RepByteSize, PAGE_EXECUTE_READ, &OldProtect);
        }

        return true;
    }

    bool ChangePattern(DWORD_PTR dwStartRange, DWORD_PTR dwEndRange, BYTE* Search, BYTE* Replace) {
        if (!AttackProcess(GetEmulatorRunning())) return false;

        bool Status = ReplacePattern(dwStartRange, dwEndRange, Search, Replace);
        if (Status) return true;
        else return false;

        CloseHandle(ProcessHandle);
    }

    bool HookPattern(DWORD_PTR dwStartRange, DWORD_PTR dwEndRange, BYTE* SearchAob, BYTE* ReplaceAob, std::vector<DWORD_PTR>& AddressRet) {
        if (!AttackProcess(GetEmulatorRunning())) return false;
        int RepByteSize = _msize(ReplaceAob);
        if (RepByteSize <= 0) return false;

        if (AddressRet.empty()) {
            FindPattern(dwStartRange, dwEndRange, SearchAob, AddressRet);
            if (AddressRet.empty()) return false;

            DWORD OldProtect;
            for (int i = 0; i < AddressRet.size(); i++) {
                WriteProcessMemory(ProcessHandle, (LPVOID)AddressRet[i], ReplaceAob, RepByteSize, 0);
            }

            return true;
        }
        else {
            DWORD OldProtect;
            for (int i = 0; i < AddressRet.size(); i++) {
                WriteProcessMemory(ProcessHandle, (LPVOID)AddressRet[i], ReplaceAob, RepByteSize, 0);
            }
            return true;
        }
        CloseHandle(ProcessHandle);
    }
};
