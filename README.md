# Neverlose Reloaded

> [!WARNING]
> This project originally started as a DX9 project and was later converted to DX11.
> Please do not download or use it expecting a DX9 version.
>
> This is a 1:1 recreation of the Neverlose Reloaded menu.
> It does not contain anything that gets injected into the game.

<p align="center">
  <img src="assets/1.png" alt="Neverlose Reloaded menu — Rage page" width="820" />
</p>

<p align="center"><strong>C++17 · Dear ImGui · Win32 · Direct3D 11</strong></p>

Neverlose Reloaded is a Windows desktop UI project built with Dear ImGui. It explores a compact, dark interface with a blue accent, custom controls, nested popups, and a multi-page navigation layout.

The repository includes the UI application and its Dear ImGui source, Windows/rendering backends, example project, visual references, and supporting UI components. The screenshots below are interface showcases: the labels and controls shown are not evidence of game-side functionality. The menu does not attach to a game or change settings on its own; the OB55 byte definitions in `ob55_patches.hpp` are metadata, and `ob55_apply.hpp` provides an optional Windows-side loader that only runs when the user explicitly triggers it from the Launcher page.

## Highlights

- **Multi-page layout:** Rage, Legit, Visuals, Players, World, Shader, and Miscellaneous sections.
- **Custom controls:** animated toggles, sliders, combo boxes, multi-select lists, color pickers, pill buttons, and nested setting panels.
- **Visual styling:** dark and light presentations, blue accent colors, rounded cards, spacing, and compact typography.
- **Rendering experiments:** Win32 input, Direct3D 11 rendering, blur and shader effects, and animated background support.
- **C++17 codebase:** built around Dear ImGui with a Windows Visual Studio example project.

## Free Fire / OB55 Notes

The **Launcher** page groups Free Fire emulator guidance: BlueStacks 5 and MSI App Player selection, memory and CPU-core reference values, a wired-network reminder, and the OB55 patch controls. Those values are starting points to configure inside the emulator; the panel does not rewrite emulator settings.

The two OB55 entries in `examples/example_win32_directx9/ob55_patches.hpp` (`GUEST RESET` and `Aim Fov`) keep the exact search/replace bytes supplied for them. `ob55_apply.hpp` adds an optional loader that scans the emulator's process for an exact match and writes only `replace_size` bytes at `match + replace_offset`; the Launcher page exposes explicit **Apply OB55 Patches** and **Restore** actions, and nothing is applied at startup. Each module is switched on separately — Guest Reset and Aim Fov on the Rage / Other pages, the two bypass modules and Speed Hack on the Launcher page's **OB55 MODULES** card. Restore deliberately ignores those switches so a module switched off after applying is still reversible.

## Fonts

`main.cpp` loads the bundled faces through `LoadFontFile`, which reads a `.ttf` into memory and hands it to `AddFontFromMemoryTTF`; `AddFontFromFileTTF` is no longer used anywhere in the application. If a face is missing or unreadable, a base slot falls back to `AddFontDefault` at the same pixel size, while an optional merge face (CJK, Cyrillic, or icon font) is skipped and reported as `[fonts] missing merge font …` on stderr. A missing font therefore degrades rendering instead of aborting the process or shifting the hardcoded font indices used by the drawing code. The twelve `.ttf`/`.TTF` files must sit beside `Neverlose.exe`; a font kept in a subfolder, or a shortcut whose "Start in" directory differs, will not find them.

Sinhala coverage is opt-in and needs no code change to enable: drop `NotoSansSinhala-Regular.ttf` (or `NotoSerifSinhala-Regular.ttf`) beside the exe and it is merged into every face for `U+0D80–U+0DFF`. Without such a face the loader logs one `[fonts] no Sinhala face found` line and Sinhala text would render as missing glyphs; the menu's own labels remain English/Russian/Turkish, so Sinhala strings are a separate translation task.

## Screenshots

<table>
  <tr>
    <td align="center"><img src="assets/1.png" alt="Rage page with main and anti-aim panels" width="100%" /><br /><sub>Rage page and main controls</sub></td>
    <td align="center"><img src="assets/2.png" alt="Pitch settings with combo boxes, toggles, and a multi-select popup" width="100%" /><br /><sub>Nested settings and multi-select popup</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="assets/3.png" alt="Rage page with an expanded selection list" width="100%" /><br /><sub>Selection controls</sub></td>
    <td align="center"><img src="assets/4.png" alt="Pitch settings and slider tooltip" width="100%" /><br /><sub>Sliders, tooltips, and secondary panels</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="assets/5.png" alt="Legit page with a color picker" width="100%" /><br /><sub>Legit page and color editing</sub></td>
    <td align="center"><img src="assets/6.png" alt="Color picker with font and text options" width="100%" /><br /><sub>Color, font, and text settings</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="assets/7.png" alt="Weather options in a nested popup" width="100%" /><br /><sub>Nested weather options</sub></td>
    <td align="center"><img src="assets/8.png" alt="Grenade trajectory style and opacity options" width="100%" /><br /><sub>Style, visibility, and opacity options</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="assets/9.png" alt="Visuals page with ESP item groups" width="100%" /><br /><sub>Visuals page and grouped item controls</sub></td>
    <td align="center"><img src="assets/10.png" alt="Light theme with user settings and Players page" width="100%" /><br /><sub>Light theme and menu preferences</sub></td>
  </tr>
</table>

## Build and Run

### Requirements

- Windows
- Visual Studio with the **Desktop development with C++** workload
- A Windows SDK and an installed MSVC platform toolset supported by the project
- A Direct3D 11-capable graphics device

### Visual Studio

1. Clone this repository:

   ```powershell
   git clone https://github.com/kdt255/Neverlose-Reloaded.git
   cd Neverlose-Reloaded
   ```

2. Open `examples/imgui_examples.sln` in Visual Studio.
3. Select **Release** and **x64** in the configuration toolbar.
4. Choose **Build → Build Solution**.
5. Run the `example_win32_directx9` project from Visual Studio. The generated executable is placed under `examples/example_win32_directx9/Release/`.

The solution and project directory keep the historical `directx9` name, but the current example uses the **Direct3D 11** backend. If Visual Studio reports that a platform toolset is missing, open the project properties and select a toolset installed on your machine.

### Command Line

Run this from a Visual Studio Developer PowerShell or Developer Command Prompt:

```powershell
msbuild .\examples\imgui_examples.sln -p:Configuration=Release -p:Platform=x64
```

## Repository Layout

| Path | Contents |
| --- | --- |
| `assets/` | Menu screenshots and visual references used in this README. |
| `backends/` | Dear ImGui platform and renderer backends. |
| `docs/` | Dear ImGui documentation and integration notes. |
| `examples/example_win32_directx9/` | The Windows UI application, Visual Studio project, and supporting components. |
| `audit/` | UI probes, comparison references, and audit materials; not required to build the example. |
| `imgui*.cpp`, `imgui*.h`, `imstb_*.h` | Dear ImGui core and bundled headers. |

## AI Disclosure

**Note:** AI (Artificial Intelligence) was used while creating this menu.

## License and Credits

This project is released under the MIT License; see [`LICENSE`](LICENSE). The repository also contains Dear ImGui and other third-party components. Their original notices and license terms continue to apply; see the included component documentation and the [Dear ImGui license](https://github.com/ocornut/imgui/blob/v1.89.7/LICENSE.txt).
