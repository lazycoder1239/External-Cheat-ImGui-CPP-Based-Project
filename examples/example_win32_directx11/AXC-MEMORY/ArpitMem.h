#pragma once
#include <Windows.h>
#include <vector>
#include <unordered_map>
#include <cstdint>
#include <TlHelp32.h>
#include <string>
#include <mutex>

extern std::string MemoryLogs;
extern std::mutex  MemoryLogMutex;

class ArpitMemoryV1
{
public:
    ArpitMemoryV1() = default;
    ~ArpitMemoryV1()
    {
        detach();
    }

    // ---------------- PROCESS ----------------
    bool attach(DWORD pid)
    {
        detach();
        processHandle = OpenProcess(
            PROCESS_VM_READ |
            PROCESS_VM_WRITE |
            PROCESS_VM_OPERATION |
            PROCESS_QUERY_INFORMATION,
            FALSE,
            pid
        );
        return processHandle != nullptr;
    }

    void detach()
    {
        if (processHandle)
        {
            CloseHandle(processHandle);
            processHandle = nullptr;
        }
        foundAddresses.clear();
        originalBytes.clear();
    }

    // ---------------- AOB STRUCT ----------------
    struct Pattern
    {
        std::vector<uint8_t> bytes;
        std::vector<bool>    mask;
    };

    // ---------------- SCAN ----------------
    void scan(const Pattern& pattern)
    {
        foundAddresses.clear();

        SYSTEM_INFO si;
        GetSystemInfo(&si);

        MEMORY_BASIC_INFORMATION mbi{};
        uintptr_t addr = (uintptr_t)si.lpMinimumApplicationAddress;
        uintptr_t end = (uintptr_t)si.lpMaximumApplicationAddress;

        while (addr < end)
        {
            if (!VirtualQueryEx(processHandle, (LPCVOID)addr, &mbi, sizeof(mbi)))
                break;

            if (mbi.State == MEM_COMMIT &&
                !(mbi.Protect & PAGE_NOACCESS) &&
                !(mbi.Protect & PAGE_GUARD))
            {
                scan_region((uintptr_t)mbi.BaseAddress, mbi.RegionSize, pattern);
            }

            addr += mbi.RegionSize;
        }
    }

    // ---------------- PATCH ----------------
    void patch(const std::vector<uint8_t>& replace)
    {
        for (auto addr : foundAddresses)
        {
            std::vector<uint8_t> old(replace.size());
            ReadProcessMemory(processHandle, (LPCVOID)addr, old.data(), old.size(), nullptr);
            originalBytes[addr] = old;

            WriteProcessMemory(processHandle, (LPVOID)addr, replace.data(), replace.size(), nullptr);
        }
    }

    void restore()
    {
        for (auto& it : originalBytes)
        {
            WriteProcessMemory(
                processHandle,
                (LPVOID)it.first,
                it.second.data(),
                it.second.size(),
                nullptr
            );
        }
        originalBytes.clear();
    }

    // ======================================================
    // =============== YOUR ACTIVATE / OFF ==================
    // ======================================================
    struct PatchJob
    {
        Pattern pattern;
        std::vector<uint8_t> replace;
    };


    void anticheaton()
    {
        {
            std::lock_guard<std::mutex> lock(MemoryLogMutex);
            MemoryLogs = "Searching for Emulator...";
        }

        // 1. Get PID internally
        DWORD pid = GetPidByExeName(L"HD-Player.exe");
        if (!pid)
        {
            std::lock_guard<std::mutex> lock(MemoryLogMutex);
            MemoryLogs = "Emulator not found!";
            return;
        }

        {
            std::lock_guard<std::mutex> lock(MemoryLogMutex);
            MemoryLogs = "Emulator found! Attaching...";
        }

        // 2. Attach once
        if (!attach(pid))
        {
            std::lock_guard<std::mutex> lock(MemoryLogMutex);
            MemoryLogs = "Failed to attach to process!";
            return;
        }

        // 3. Define ALL AOBs here
        std::vector<PatchJob> jobs =
        {
            {
                {
                    { 0x30, 0x48, 0x2D, 0xE9, 0x08, 0xB0, 0x8D, 0xE2, 0x00, 0x40, 0xA0, 0xE1, 0xEB, 0x0C, 0x02, 0xE3 },
                    { true,true,true,true,true,true,true,true,true,true,true,true,true,true,true,true }
                },
                { 0x00, 0x00, 0xA0, 0xE3, 0x1E, 0xFF, 0x2F, 0xE1 }
            },
            {
                {
                    { 0xF0, 0x4F, 0x2D, 0xE9, 0x1C, 0xB0, 0x8D, 0xE2, 0x04, 0xD0, 0x4D, 0xE2, 0x00, 0x50, 0xA0, 0xE1, 0x18, 0x02, 0x9F, 0xE5, 0x01, 0x40, 0xA0, 0xE1, 0x00, 0x00, 0x8F, 0xE0, 0x00, 0x00, 0xD0, 0xE5, 0x00, 0x00, 0x50, 0xE3, 0x06, 0x00, 0x00 },
                    { true,true,true,true,true,true,true,true,true,true,true,true,true,true,true,true,
                      true,true,true,true,true,true,true,true,true,true,true,true,true,true,true,true,
                      true,true,true,true,true,true,true }
                },
                { 0x00, 0x00, 0xA0, 0xE3, 0x1E, 0xFF, 0x2F, 0xE1 }
            },
            {
                {
                    { 0x70, 0x4C, 0x2D, 0xE9, 0x10, 0xB0, 0x8D, 0xE2, 0x00, 0x40, 0xA0, 0xE1, 0x7C, 0x01, 0x9F, 0xE5, 0x00, 0x00, 0x8F, 0xE0, 0x00, 0x00, 0xD0, 0xE5, 0x00, 0x00, 0x50, 0xE3, 0x06, 0x00, 0x00, 0x1A, 0x6C, 0x01, 0x9F, 0xE5, 0x00, 0x00, 0x9F, 0xE7, 0x00, 0x00, 0x90, 0xE5, 0x10, 0xA9, 0x02, 0xEB, 0x60, 0x01, 0x9F, 0xE5, 0x01, 0x10, 0xA0, 0xE3, 0x00, 0x10, 0xCF, 0xE7, 0x4F, 0x5C, 0x0B, 0xE3, 0x00, 0x10, 0xA0, 0xE3, 0x01, 0x50, 0x40, 0xE3 },
                    { true,true,true,true,true,true,true,true,true,true,true,true,true,true,true,true,
                      true,true,true,true,true,true,true,true,true,true,true,true,true,true,true,true,
                      true,true,true,true,true,true,true,true,true,true,true,true,true,true,true,true,
                      true,true,true,true,true,true,true,true,true,true,true,true,true,true,true,true,
                      true,true,true,true,true,true,true,true }
                },
                { 0x00, 0x00, 0xA0, 0xE3, 0x1E, 0xFF, 0x2F, 0xE1 }
            }
        };

        // 4. Scan + patch each AOB
        int totalPatched = 0;
        int index = 1;

        for (const auto& job : jobs)
        {
            {
                std::lock_guard<std::mutex> lock(MemoryLogMutex);
                MemoryLogs = "Scanning AOB " + std::to_string(index) + "...";
            }

            scan(job.pattern);

            if (!foundAddresses.empty())
            {
                int hits = (int)foundAddresses.size();
                patch(job.replace);
                totalPatched += hits;

                std::lock_guard<std::mutex> lock(MemoryLogMutex);
                MemoryLogs = "AOB " + std::to_string(index) +
                    " patched (" + std::to_string(hits) + " hits)";
            }
            else
            {
                std::lock_guard<std::mutex> lock(MemoryLogMutex);
                MemoryLogs = "AOB " + std::to_string(index) + " not found";
            }

            index++;
        }

        // Final status
        {
            std::lock_guard<std::mutex> lock(MemoryLogMutex);
            if (totalPatched > 0)
                MemoryLogs = "Finished: Total patches = " + std::to_string(totalPatched);
            else
                MemoryLogs = "Finished: No patterns matched";
        }

    }
    void emubypass()
    {
        {
            std::lock_guard<std::mutex> lock(MemoryLogMutex);
            MemoryLogs = "Searching for Emulator...";
        }

        // 1. Get PID internally
        DWORD pid = GetPidByExeName(L"HD-Player.exe");
        if (!pid)
        {
            std::lock_guard<std::mutex> lock(MemoryLogMutex);
            MemoryLogs = "Emulator not found!";
            return;
        }

        {
            std::lock_guard<std::mutex> lock(MemoryLogMutex);
            MemoryLogs = "Emulator found! Attaching...";
        }

        // 2. Attach once
        if (!attach(pid))
        {
            std::lock_guard<std::mutex> lock(MemoryLogMutex);
            MemoryLogs = "Failed to attach to process!";
            return;
        }


        // 3. Define ALL AOBs here
        std::vector<PatchJob> jobs =
        {
            {
                // -------- AOB 1 --------
                {
                    { 0x01, 0x00, 0xA0, 0xE3, 0x00, 0x10, 0xA0, 0xE3, 0x83, 0xCD, 0x00, 0xEB, 0x00, 0x00, 0x56, 0xE1 },
                    { true, true, true, true, true, true, true, true, true, true, true, true, true, true, true, true }
                },
                { 0x00, 0x00, 0xA0, 0xE3, 0x00, 0x10, 0xA0, 0xE3, 0x83, 0xCD, 0x00, 0xEB, 0x00, 0x00, 0x56, 0xE1 }
            },

            {
                // -------- AOB 2 --------
                {
                    { 0x54, 0x01, 0x87, 0xE5, 0x00, 0x70, 0x94, 0xE5, 0x01, 0x10, 0x9F, 0xE7, 0x00, 0x00, 0x91, 0xE5 },
                    { true, true, true, true, true, true, true, true, true, true, true, true, true, true, true, true }
                },
                { 0x58, 0x01, 0x87, 0xE5, 0x00, 0x70, 0x94, 0xE5, 0x01, 0x10, 0x9F, 0xE7, 0x00, 0x00, 0x91, 0xE5 }
            },

            {
                // -------- AOB 3 (optional) --------
                {
                    { 0x38, 0x51, 0x87, 0xE5, 0x1C, 0x50, 0x94, 0xE5, 0x00, 0x00, 0x55, 0xE3, 0x01, 0x00, 0x00, 0x1A },
                    { true, true, true, true, true, true, true, true, true, true, true, true, true, true, true, true }
                },
                { 0x30, 0x51, 0x87, 0xE5, 0x00, 0x70, 0x94, 0xE5, 0xCC, 0x50, 0x96, 0xE5, 0x00, 0x00, 0x57, 0xE3 }
            }
        };

        // 4. Scan + patch each AOB
     // 4. Scan + patch each AOB
        int totalPatched = 0;
        int index = 1;

        for (const auto& job : jobs)
        {
            {
                std::lock_guard<std::mutex> lock(MemoryLogMutex);
                MemoryLogs = "Scanning AOB " + std::to_string(index) + "...";
            }

            scan(job.pattern);

            if (!foundAddresses.empty())
            {
                int hits = (int)foundAddresses.size();
                patch(job.replace);
                totalPatched += hits;

                std::lock_guard<std::mutex> lock(MemoryLogMutex);
                MemoryLogs = "AOB " + std::to_string(index) +
                    " patched (" + std::to_string(hits) + " hits)";
            }
            else
            {
                std::lock_guard<std::mutex> lock(MemoryLogMutex);
                MemoryLogs = "AOB " + std::to_string(index) + " not found";
            }

            index++;
        }

        // Final status
        {
            std::lock_guard<std::mutex> lock(MemoryLogMutex);
            if (totalPatched > 0)
                MemoryLogs = "Finished: Total patches = " + std::to_string(totalPatched);
            else
                MemoryLogs = "Finished: No patterns matched";
        }

    }
    void ActivateSpeed()
    {
        DWORD pid = GetPidByExeName(L"HD-Player.exe");
        if (!pid)
            return;

        if (!attach(pid))
            return;

        Pattern speedPattern{
            {
                0x02, 0x2B, 0x07, 0x3D,
                0x02, 0x2B, 0x07, 0x3D
            },
            {
                true, true, true, true,
                true, true, true, true
            }
        };

        scan(speedPattern);

        std::vector<uint8_t> replaceBytes = {
            0xE3, 0xA5, 0x9B, 0x3C,
            0xE3, 0xA5, 0x9B, 0x3C
        };

        patch(replaceBytes);
    }

    void SpeedOFF()
    {
        restore();
        detach();
    }

private:
    HANDLE processHandle = nullptr;

    std::vector<uintptr_t> foundAddresses;
    std::unordered_map<uintptr_t, std::vector<uint8_t>> originalBytes;

    void scan_region(uintptr_t base, size_t size, const Pattern& pattern)
    {
        if (size < pattern.bytes.size())
            return;

        std::vector<uint8_t> buffer(size);
        if (!ReadProcessMemory(processHandle, (LPCVOID)base, buffer.data(), size, nullptr))
            return;

        for (size_t i = 0; i <= size - pattern.bytes.size(); ++i)
        {
            bool ok = true;
            for (size_t j = 0; j < pattern.bytes.size(); ++j)
            {
                if (pattern.mask[j] && buffer[i + j] != pattern.bytes[j])
                {
                    ok = false;
                    break;
                }
            }
            if (ok)
                foundAddresses.push_back(base + i);
        }
    }

    // ---------------- PID BY NAME ----------------
    static DWORD GetPidByExeName(const wchar_t* exeName)
    {
        DWORD pid = 0;
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE)
            return 0;

        PROCESSENTRY32W pe{};
        pe.dwSize = sizeof(pe);

        if (Process32FirstW(snap, &pe))
        {
            do
            {
                if (_wcsicmp(pe.szExeFile, exeName) == 0)
                {
                    pid = pe.th32ProcessID;
                    break;
                }
            } while (Process32NextW(snap, &pe));
        }
        CloseHandle(snap);
        return pid;
    }
};
