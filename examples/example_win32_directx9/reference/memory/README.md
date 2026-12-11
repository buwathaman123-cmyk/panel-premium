# Reference memory-access headers

The six headers in this folder are vendored **unmodified** as reference material for process-memory
access patterns. They are not part of the build: no source file in the example includes them, and
`ob55_apply.hpp` — the loader the Launcher actually uses — does not depend on any of them.

| File | What it provides |
| --- | --- |
| `AXC-MEMORY.h` | OB55 pattern tables (wall-hack on/off, glitch fire) plus `class AXCMemory` with region walking and pattern search/replace |
| `AXC-MACRO.h` | `ZwReadVirtualMemory` / `ZwWriteVirtualMemory` / `ZwProtectVirtualMemory` declarations and `class Memoryh` |
| `AXCMem.h` | A second `class AXCMemory` implementation, including emulator detection via `GetPid` |
| `ArpitMem.h` | `class ArpitMemoryV1` — attach/detach, region enumeration, read/write |
| `DLLInjection.h` | `class DLLManager` — remote-thread injection, download/load helpers |
| `Sniper.h` | `class Fast` — AOB scanning with wildcards, hook and injection helpers |

## Why they are not compiled together

The set is not a coherent drop-in library, and mixing it with the existing loader would create
conflicting definitions:

- `AXC-MEMORY.h` and `AXCMem.h` both define `class AXCMemory`; including both in one translation unit
  is a redefinition error.
- Five of the six declare `extern std::string MemoryLogs;` (`DLLInjection.h` adds `MemoryLogs1`);
  none of them defines it, so linking any of them requires a definition in the host program.
- `AXC-MACRO.h` declares `extern "C" NTSTATUS ZwReadVirtualMemory(...)` with default arguments and
  adds `#pragma comment(lib, "ntdll.lib")`; those symbols still need definitions at link time.
- `Sniper.h` includes `<imgui_internal.h>`, so it only parses where the Dear ImGui headers are on the
  include path.
- `AXC-MACRO.h` redefines `WIN32_LEAN_AND_MEAN` and pulls in `<winternl.h>`, which can shift struct
  layouts for other headers in the same translation unit.

## Licence

None of the six files carries a licence header or attribution. They are included as reference code
exactly as supplied; confirm provenance and redistribution terms before shipping them in any release
build.

## Relationship to the project's own loader

`ob55_apply.hpp` was written for this project rather than copied from these headers. It opens the
guest process with `PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_QUERY_INFORMATION` (not
`PROCESS_ALL_ACCESS`), walks committed regions in 8 MiB chunks with an over-read of `search_size - 1`
so matches spanning a chunk boundary are found exactly once, writes only `replace_size` bytes at
`match + replace_offset`, and verifies every write by reading it back. The reference implementations
make different trade-offs — some request `PROCESS_ALL_ACCESS`, some scan a whole region in one pass —
so they were not merged into that logic.

Note that `AXC-MEMORY.h` carries its own OB55 pattern tables (wall-hack on/off, glitch fire). Those
are reference data and are **not** wired into `ob55_patches.hpp`; that table remains the single source
of truth for what the Launcher applies.
