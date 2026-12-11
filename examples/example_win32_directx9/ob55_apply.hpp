#pragma once

// Optional Windows-side loader for the byte table in ob55_patches.hpp.
//
// ob55_patches.hpp deliberately stays dependency-free so the definitions can be reviewed and
// reused on any platform. This header supplies the other half: it locates `search` inside a running
// emulator process and writes `replace` at `match + replace_offset`. The explicit-size scan mirrors
// AXCMemory::FindPatternEx/ReplacePatternEx (no `_msize()` guessing) and writes only `replace_size`
// bytes, so a short replacement such as Aim FOV's four bytes cannot clobber the surrounding code.
//
// Nothing here runs on its own: the panel invokes it from an explicit user action. Every function
// is a no-op when the process is missing, the region is not readable/writable, or no match exists.

#include <Windows.h>
#include <TlHelp32.h>
#include <tchar.h>
#include <algorithm>
#include <cstddef>
#include <cstring>
#include <vector>

#include "ob55_patches.hpp"

namespace ob55 {

// Locates the emulator's Android-side process. BlueStacks 5 and MSI App Player (a BlueStacks-derived
// build) both host the guest under HD-Player.exe; the other names keep the helper usable with the
// emulators the surrounding panel code already targets.
inline DWORD FindEmulatorPid() {
    static constexpr const char* candidates[] = {
        "HD-Player.exe", "HD-Player", "AndroidProcess.exe",
        "Nox.exe", "MEmuHeadless.exe", "LdVBoxHeadless.exe",
    };
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32 entry{};
    entry.dwSize = sizeof(entry);
    for (const char* name : candidates) {
        if (!Process32First(snapshot, &entry)) continue;
        do {
            if (_tcsicmp(entry.szExeFile, name) == 0) {
                const DWORD pid = entry.th32ProcessID;
                CloseHandle(snapshot);
                return pid;
            }
        } while (Process32Next(snapshot, &entry));
    }
    CloseHandle(snapshot);
    return 0;
}

namespace detail {

// Writes `size` bytes, temporarily making the target page writable, then reads the bytes back to
// confirm the write actually landed. Returns false (and changes nothing further) on any failure.
inline bool WriteBytes(HANDLE process, DWORD_PTR address, const unsigned char* bytes, std::size_t size) {
    DWORD old_protect = 0;
    if (!VirtualProtectEx(process, (LPVOID)address, size, PAGE_EXECUTE_READWRITE, &old_protect)) return false;
    SIZE_T written = 0;
    const bool wrote = WriteProcessMemory(process, (LPVOID)address, (LPCVOID)bytes, size, &written) && written == size;
    DWORD unused = 0;
    VirtualProtectEx(process, (LPVOID)address, size, old_protect, &unused);
    if (!wrote) return false;
    std::vector<unsigned char> check(size);
    SIZE_T read = 0;
    if (!ReadProcessMemory(process, (LPCVOID)address, check.data(), size, &read) || read != size) return false;
    return std::memcmp(check.data(), bytes, size) == 0;
}

// Scans committed executable regions in bounded chunks and applies `bytes` at every match. Restricting
// the scan to code pages keeps a coincidental byte sequence in heap or graphics data from being
// overwritten; both OB55 signatures are instruction streams. Returns the number of verified writes.
inline int ScanAndWrite(DWORD pid, const unsigned char* search, std::size_t search_size,
                        std::size_t offset, const unsigned char* bytes, std::size_t byte_size) {
    if (!pid || !search || !bytes || !search_size || !byte_size) return 0;
    HANDLE process = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_QUERY_INFORMATION, FALSE, pid);
    if (!process) return 0;

    int written = 0;
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    const std::size_t chunk = 8u << 20;
    std::vector<unsigned char> buffer;
    for (DWORD_PTR address = (DWORD_PTR)info.lpMinimumApplicationAddress;
         address < (DWORD_PTR)info.lpMaximumApplicationAddress;) {
        MEMORY_BASIC_INFORMATION region{};
        if (!VirtualQueryEx(process, (LPCVOID)address, &region, sizeof(region))) break;
        const DWORD_PTR next = (DWORD_PTR)region.BaseAddress + region.RegionSize;
        if (next <= address) break;
        const DWORD executable = PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
        if (region.State == MEM_COMMIT && !(region.Protect & (PAGE_GUARD | PAGE_NOACCESS)) &&
            (region.Protect & executable)) {
            const std::size_t size = region.RegionSize;
            for (std::size_t base = 0; base < size; base += chunk) {
                const std::size_t span = std::min(chunk, size - base);
                // Over-read by search_size-1 so a match starting near the chunk edge is still
                // complete; only start positions inside the chunk are considered, so no match is
                // applied twice.
                const std::size_t read_size = std::min(span + search_size - 1, size - base);
                buffer.resize(read_size);
                SIZE_T got = 0;
                if (!ReadProcessMemory(process, (LPCVOID)((DWORD_PTR)region.BaseAddress + base),
                                       buffer.data(), read_size, &got) || got < search_size) continue;
                for (std::size_t i = 0; i < span && i + search_size <= got; ++i) {
                    if (std::memcmp(buffer.data() + i, search, search_size) != 0) continue;
                    const DWORD_PTR target = (DWORD_PTR)region.BaseAddress + base + i + offset;
                    if (WriteBytes(process, target, bytes, byte_size)) ++written;
                }
            }
        }
        address = next;
    }
    CloseHandle(process);
    return written;
}

} // namespace detail

// Applies one table entry to the process behind `pid`; returns the number of verified writes.
inline int ApplyPatch(DWORD pid, const Patch& patch) {
    if (patch.replace_offset + patch.replace_size > patch.search_size) return 0;
    return detail::ScanAndWrite(pid, patch.search, patch.search_size,
                                patch.replace_offset, patch.replace, patch.replace_size);
}

// Writes the original bytes back over the replacement, undoing ApplyPatch. The scan has to match the
// *patched* form (search with the replacement already in place), because the original bytes are gone
// once ApplyPatch ran; only `replace_size` bytes are restored, at `replace_offset`.
inline int RestorePatch(DWORD pid, const Patch& patch) {
    if (!patch.search || !patch.replace || !patch.search_size || !patch.replace_size) return 0;
    if (patch.replace_offset + patch.replace_size > patch.search_size) return 0;
    std::vector<unsigned char> patched(patch.search, patch.search + patch.search_size);
    std::memcpy(patched.data() + patch.replace_offset, patch.replace, patch.replace_size);
    return detail::ScanAndWrite(pid, patched.data(), patch.search_size,
                                patch.replace_offset, patch.search + patch.replace_offset, patch.replace_size);
}

} // namespace ob55
