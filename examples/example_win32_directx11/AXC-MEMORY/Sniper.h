#pragma once
#include <Windows.h>
#include <vector>
#include <string>
#include <iostream>
#include <TlHelp32.h>
#include <tchar.h>
#include <mutex>
#include <future>
#include <chrono>
#include <atomic>
#include <thread>
#include <imgui_internal.h>
#include <unordered_map>
#define WIN32_LEAN_AND_MEAN
#include <winternl.h>
#include <sstream>





extern std::string MemoryLogs;

class Fast
{
public:

    struct AOBData
    {
        std::vector<DWORD_PTR> injectionAddresses;
        std::unordered_map<DWORD_PTR, std::vector<BYTE>> originalBytesMap;
        std::unordered_map<DWORD_PTR, std::vector<BYTE>> replacedBytesMap;
        bool isInjected = false;
    };






    std::unordered_map<std::string, AOBData> aobMap;

    const char* GetEmulatorRunning()
    {
        if (GetPid("HD-Player.exe") != 0)
            return "HD-Player.exe";
        else if (GetPid("HD-Player") != 0)
            return "HD-Player";
        else if (GetPid("MEmuHeadless.exe") != 0)
            return "MEmuHeadless.exe";
        else if (GetPid("LdVBoxHeadless.exe") != 0)
            return "LdVBoxHeadless.exe";
        else if (GetPid("AndroidProcess.exe") != 0)
            return "AndroidProcess.exe";
        else if (GetPid("Nox.exe") != 0)
            return "Nox.exe";
        return nullptr;
    }

    bool ToggleFunction(const std::string& functionName, const std::vector<BYTE>& scan, const std::vector<BYTE>& replace)

    {
        SYSTEM_INFO si;
        GetSystemInfo(&si);
        DWORD_PTR startAddress = (DWORD_PTR)si.lpMinimumApplicationAddress;
        DWORD_PTR endAddress = (DWORD_PTR)si.lpMaximumApplicationAddress;


        const char* emulator = GetEmulatorRunning();
        if (!emulator)
        {
            MemoryLogs = "Emulator Not Found !";
            //.AddNotification("Notification", "Emulator Not Found !", ImGui::GetColorU32(c::accent));

            Beep(2000, 300);
            return false; // <== return false if emulator not found
        }

        if (!AttackProcess(emulator))
        {
            MemoryLogs = "Failed To Attach In Process !";
            return false; // <== return false if attach fails
        }


        auto& aobData = aobMap[functionName];
        int replaceSize = static_cast<int>(replace.size());

        auto start = std::chrono::high_resolution_clock::now();

        if (aobData.injectionAddresses.empty())
        {
            MemoryLogs = "Activating ...";
            //p_notif.AddMessage("Activating ....", ICON_NOTIFICATION_FILL, c::notify::red);
       
            if (ReplacePattern(startAddress, endAddress, const_cast<BYTE*>(scan.data()), const_cast<BYTE*>(replace.data()), replaceSize, aobData))
            {
                aobData.replacedBytesMap = aobData.originalBytesMap;
                aobData.isInjected = true;
                auto end = std::chrono::high_resolution_clock::now();
                std::chrono::duration<double> duration = end - start;
                //MemoryLogs = functionName + "Activated !";
                //p_notif.AddMessage("Activated ....", ICON_NOTIFICATION_FILL, c::notify::green);
              
                Beep(250, 300);
            }
            else
            {
                //p_notif.AddMessage(" Failed To Activate ....", ICON_NOTIFICATION_FILL, c::notify::green);
                //MemoryLogs = functionName + "Failed To Activate !";
                //.AddNotification("Notification", "Failed To Activate !", ImGui::GetColorU32(c::accent));
                Beep(2000, 300);
            }
        }
        else
        {
            if (!aobData.isInjected)
            {
                MemoryLogs = "Activating ...";
                //.AddNotification("Notification", "Activating ...", ImGui::GetColorU32(c::accent));
                for (DWORD_PTR address : aobData.injectionAddresses)
                {
                    WriteProcessMemory(ProcessHandle, (LPVOID)address, aobData.replacedBytesMap[address].data(), replaceSize, 0);
                }
                aobData.isInjected = true;
                auto end = std::chrono::high_resolution_clock::now();
                std::chrono::duration<double> duration = end - start;
                //MemoryLogs = functionName + "Activated !";
                //.AddNotification("Notification", "Activated !", ImGui::GetColorU32(c::accent));
                Beep(250, 300);
            }
            else
            {
                MemoryLogs = "Deactivating ...";
                //.AddNotification("Notification", "Deactivating ...", ImGui::GetColorU32(c::accent));
                RestoreOriginalBytes(aobData);
                aobData.isInjected = false;
                auto end = std::chrono::high_resolution_clock::now();
                std::chrono::duration<double> duration = end - start;
                //MemoryLogs = functionName + "Deactivated !";
                //.AddNotification("Notification", "Deactivated ... ", ImGui::GetColorU32(c::accent));
                Beep(250, 300);
            }
        }
    }

    void RestoreOriginalBytes(AOBData& aobData)
    {
        if (aobData.injectionAddresses.empty())
            return;

        DWORD oldProtect;
        for (DWORD_PTR address : aobData.injectionAddresses)
        {
            auto it = aobData.originalBytesMap.find(address);
            if (it != aobData.originalBytesMap.end())
            {
                std::vector<BYTE>& originalBytes = it->second;
                ChangeProtection(address, originalBytes.size(), PAGE_EXECUTE_READWRITE, oldProtect);
                WriteProcessMemory(ProcessHandle, (LPVOID)address, originalBytes.data(), originalBytes.size(), nullptr);
                ChangeProtection(address, originalBytes.size(), oldProtect, oldProtect);
            }
        }


        aobData.injectionAddresses.clear();
        aobData.originalBytesMap.clear();
    }



    struct EntityWallHackHere
    {
        DWORD_PTR addressWallHack;
        std::vector<BYTE> patternWallHack;
    };

    std::vector<EntityWallHackHere> Oldspeed;
    std::vector<DWORD_PTR> Newspeed;


    bool ReplacePattern(DWORD_PTR dwStartRange, DWORD_PTR dwEndRange, BYTE* SearchAob, BYTE* ReplaceAob, int RepByteSize, AOBData& aobData)
    {
        if (RepByteSize <= 0) return false;

        std::vector<DWORD_PTR> foundedAddresses;
        FindPattern(dwStartRange, dwEndRange, SearchAob, RepByteSize, foundedAddresses);
        if (foundedAddresses.empty())
            return false;

        DWORD OldProtect;
        aobData.injectionAddresses.clear();
        aobData.originalBytesMap.clear();

        for (DWORD_PTR address : foundedAddresses)
        {
            std::vector<BYTE> originalBytes(RepByteSize);
            ReadProcessMemory(ProcessHandle, (LPCVOID)address, originalBytes.data(), RepByteSize, nullptr);


            aobData.injectionAddresses.push_back(address);
            aobData.originalBytesMap[address] = originalBytes;

            ChangeProtection(address, RepByteSize, PAGE_EXECUTE_READWRITE, OldProtect);
            WriteProcessMemory(ProcessHandle, (LPVOID)address, ReplaceAob, RepByteSize, 0);
        }

        return true;
    }



    bool SaveScope()
    {
        SYSTEM_INFO si;
        GetSystemInfo(&si);
        DWORD_PTR startAddress = reinterpret_cast<DWORD_PTR>(si.lpMinimumApplicationAddress);
        DWORD_PTR endAddress = reinterpret_cast<DWORD_PTR>(si.lpMaximumApplicationAddress);


        std::vector<BYTE> SearchWallHack = { 0xFF, 0xFF, 0xFF, 0xFF, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x60, 0x40, 0xCD, 0xCC, 0x8C, 0x3F, 0x8F, 0xC2, 0xF5, 0x3C, 0xCD, 0xCC, 0xCC, 0x3D, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3F, 0x33, 0x33, 0x13, 0x40 };
        if (!AttackProcess("HD-Player.exe"))
        {
            //.AddNotification("Notification", "Emulator Not Found !", ImGui::GetColorU32(c::accent));
            return false;
        }

        //.AddNotification("Notification", "Loading Sniper Scope...", ImGui::GetColorU32(c::accent));

        Oldspeed.clear();
        Newspeed.clear();

        if (!FindPattern(startAddress, endAddress, SearchWallHack.data(), SearchWallHack.size(), Newspeed))
        {
            //.AddNotification("Notification", "Pattern search failed.", ImGui::GetColorU32(c::accent));
            return false;
            Beep(200, 300);
        }

        if (Newspeed.empty())
        {
            //.AddNotification("Notification", "Address Not Found!", ImGui::GetColorU32(c::accent));
            return false;
            Beep(200, 300);
        }

        for (DWORD_PTR address : Newspeed)
        {
            std::vector<BYTE> originalBytes(52);
            ReadProcessMemory(ProcessHandle, (LPCVOID)address, originalBytes.data(), 52, nullptr);
            Oldspeed.push_back({ address, originalBytes });
        }

        //.AddNotification("Notification", "Sniper Scope Loaded", ImGui::GetColorU32(c::accent));
        Beep(700, 300);
        return true;
    }

    bool EnableScope()
    {
        std::vector<BYTE> replace = { 0xFF, 0xFF, 0xFF, 0xFF, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x60, 0x40, 0xCD, 0xCC, 0x8C, 0x3F, 0x8F, 0xC2, 0xF5, 0x3C, 0xCD, 0xCC, 0xCC, 0x3D, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x33, 0x33, 0x13, 0x40 };

        if (Newspeed.empty()) return false;

        for (const auto& address : Newspeed)
        {
            WriteProcessMemory(ProcessHandle, reinterpret_cast<LPVOID>(address), replace.data(), replace.size(), nullptr);
        }
        return true;
    }

    bool DisableScope()
    {
        if (Oldspeed.empty()) return false;

        for (const auto& entity : Oldspeed)
        {
            WriteProcessMemory(ProcessHandle, reinterpret_cast<LPVOID>(entity.addressWallHack), entity.patternWallHack.data(), entity.patternWallHack.size(), nullptr);
        }
        return true;
    }

    void Start(int key)
    {
        stopThread = false;
        if (scopeThread.joinable()) scopeThread.join();
        scopeThread = std::thread(&Fast::MonitorRightClick, this, key);
        scopeThread.detach();
    }

    void Stop()
    {
        stopThread = true;
        DisableScope();
    }

    void MonitorRightClick(int key)
    {
        while (!stopThread)
        {
            if (key != 0 && (GetAsyncKeyState(key) & 0x8000))
            {
                EnableScope();
                std::this_thread::sleep_for(std::chrono::milliseconds(70));
                DisableScope();

                while (!stopThread && (GetAsyncKeyState(key) & 0x8000))
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(10));
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }

    std::thread scopeThread;
    std::atomic<bool> stopThread{ false };





    DWORD ProcessId = 0;
    HANDLE ProcessHandle;

    typedef struct _MEMORY_REGION
    {
        DWORD_PTR dwBaseAddr;
        DWORD_PTR dwMemorySize;
    } MEMORY_REGION;

    int GetPid(const char* procname)
    {
        if (procname == NULL)
            return 0;

        DWORD pid = 0;
        DWORD threadCount = 0;

        HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hSnap == INVALID_HANDLE_VALUE)
            return 0;

        PROCESSENTRY32 pe;
        pe.dwSize = sizeof(PROCESSENTRY32);

        if (Process32First(hSnap, &pe))
        {
            do
            {
#ifdef UNICODE
                char exeFile[MAX_PATH];
                size_t convertedChars = 0;
                wcstombs_s(&convertedChars, exeFile, pe.szExeFile, _TRUNCATE);
                if (_stricmp(exeFile, procname) == 0)
#else
                if (_stricmp(pe.szExeFile, procname) == 0)
#endif
                {
                    if ((int)pe.cntThreads > threadCount)
                    {
                        threadCount = pe.cntThreads;
                        pid = pe.th32ProcessID;
                    }
                }
            } while (Process32Next(hSnap, &pe));
        }

        CloseHandle(hSnap);
        return pid;
    }

    BOOL AttackProcess(const char* procname)
    {
        DWORD ProcId = GetPid(procname);
        if (ProcId == 0)
            return false;

        ProcessId = ProcId;
        ProcessHandle = OpenProcess(PROCESS_ALL_ACCESS, 0, ProcessId);
        return ProcessHandle != nullptr;
    }

    bool ChangeProtection(ULONG Address, size_t size, DWORD NewProtect, DWORD& OldProtect)
    {
        return VirtualProtectEx(ProcessHandle, (LPVOID)Address, size, NewProtect, &OldProtect);
    }

    bool FindPattern(DWORD_PTR StartRange, DWORD_PTR EndRange, BYTE* SearchBytes, size_t nSearchSize, std::vector<DWORD_PTR>& AddressRet)
    {
        MEMORY_BASIC_INFORMATION mbi;
        mbi.RegionSize = 0x1000;
        DWORD_PTR dwAddress = StartRange;
        //DWORD_PTR nSearchSize = _msize(SearchBytes);

        std::vector<MEMORY_REGION> m_vMemoryRegion;


        while (VirtualQueryEx(ProcessHandle, (LPCVOID)dwAddress, &mbi, sizeof(mbi)) && (dwAddress < EndRange) && ((dwAddress + mbi.RegionSize) > dwAddress))
        {
            if ((mbi.State == MEM_COMMIT) && ((mbi.Protect & PAGE_GUARD) == 0) && (mbi.Protect != PAGE_NOACCESS) && ((mbi.AllocationProtect & PAGE_NOCACHE) != PAGE_NOCACHE))
            {
                MEMORY_REGION mData = { (DWORD_PTR)mbi.BaseAddress, mbi.RegionSize };
                m_vMemoryRegion.push_back(mData);
            }
            dwAddress = (DWORD_PTR)mbi.BaseAddress + mbi.RegionSize;
        }

        std::mutex mtx;

        auto processRegion = [&](MEMORY_REGION mData)
            {
                BYTE* pCurrMemoryData = new BYTE[mData.dwMemorySize];
                ZeroMemory(pCurrMemoryData, mData.dwMemorySize);
                DWORD_PTR dwNumberOfBytesRead = 0;


                ReadProcessMemory(ProcessHandle, (LPCVOID)mData.dwBaseAddr, pCurrMemoryData, mData.dwMemorySize, &dwNumberOfBytesRead);
                if ((int)dwNumberOfBytesRead > 0)
                {
                    DWORD_PTR dwOffset = 0;
                    int iOffset = Memfind(pCurrMemoryData, dwNumberOfBytesRead, SearchBytes, nSearchSize);
                    while (iOffset != -1)
                    {
                        dwOffset += iOffset;
                        DWORD_PTR firstByteAddress = dwOffset + mData.dwBaseAddr;

                        std::lock_guard<std::mutex> lock(mtx);
                        AddressRet.push_back(firstByteAddress);

                        dwOffset += nSearchSize;
                        iOffset = Memfind(pCurrMemoryData + dwOffset, dwNumberOfBytesRead - dwOffset - nSearchSize, SearchBytes, nSearchSize);
                    }
                }

                delete[] pCurrMemoryData;
            };


        std::vector<std::future<void>> futures;
        for (const auto& region : m_vMemoryRegion)
        {
            futures.push_back(std::async(std::launch::async, processRegion, region));
        }

        for (auto& fut : futures)
        {
            fut.get();
        }

        return true;
    }

    int Memfind(BYTE* buffer, DWORD_PTR dwBufferSize, BYTE* bstr, DWORD_PTR dwStrLen)
    {
        if (dwBufferSize < 0)
        {
            return -1;
        }
        DWORD_PTR i, j;
        for (i = 0; i < dwBufferSize; i++)
        {
            for (j = 0; j < dwStrLen; j++)
            {
                if (buffer[i + j] != bstr[j] && bstr[j] != '?')
                    break;
            }
            if (j == dwStrLen)
                return i;
        }
        return -1;
    }
};
#pragma once
