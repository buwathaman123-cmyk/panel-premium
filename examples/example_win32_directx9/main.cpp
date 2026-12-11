


//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY

//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY

//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM

#define  IMGUI_DEFINE_MATH_OPERATORS
#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"
#include <d3d11.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <vector>
#include <fstream>
#include <cstdio>
#include <tchar.h>
#include <string>

#include "gui.hpp"
#include "hashes.hpp"
#include "blur.hpp"
#include "bytes.hpp"
#include "shader_bg.hpp"
#include "spotify.hpp"
#include "gifbg.hpp"
#include "notification.hpp"
#include <windows.h>
#include <shellapi.h>
//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM
extern IMGUI_IMPL_API void ImGui_ImplDX11_InvalidateDeviceObjects();
extern IMGUI_IMPL_API bool ImGui_ImplDX11_CreateDeviceObjects();

#pragma comment( lib, "windowscodecs.lib" )

// Loads a font file into memory and hands it to ImGui. Returns nullptr instead of asserting
// when the file is missing or unreadable; callers decide whether to skip or fall back.
static ImFont* LoadFontFile(ImGuiIO& io, const char* path, float pixels,
                            const ImWchar* ranges, const ImFontConfig* cfgTemplate = nullptr) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in) return nullptr;
    const std::streamoff size = in.tellg();
    if (size <= 0 || size > 268435456) return nullptr;
    std::vector<unsigned char> data(static_cast<std::size_t>(size));
    in.seekg(0);
    if (!in.read(reinterpret_cast<char*>(data.data()), size)) return nullptr;
    ImFontConfig cfg = cfgTemplate ? *cfgTemplate : ImFontConfig();
    // ImGui copies the buffer because FontDataOwnedByAtlas is false; the vector can die here.
    cfg.FontDataOwnedByAtlas = false;
    return io.Fonts->AddFontFromMemoryTTF(data.data(), static_cast<int>(data.size()),
                                          pixels, &cfg, ranges);
}

// Base font slot: a missing file must not abort the process or shift later font indices.
static ImFont* LoadFontOrDefault(ImGuiIO& io, const char* path, float pixels,
                                 const ImWchar* ranges, const ImFontConfig* cfgTemplate) {
    if (ImFont* font = LoadFontFile(io, path, pixels, ranges, cfgTemplate)) return font;
    fprintf(stderr, "[fonts] missing %s; using default font\n", path);
    ImFontConfig fallback;
    fallback.SizePixels = pixels;
    fallback.OversampleH = 1;
    fallback.PixelSnapH = true;
    return io.Fonts->AddFontDefault(&fallback);
}

// Merge font: a missing optional face is skipped; MergeMode does not consume a Fonts slot,
// so later font indices stay stable.
static void LoadFontMerge(ImGuiIO& io, const char* path, float pixels,
                          const ImWchar* ranges, const ImFontConfig* cfgTemplate) {
    if (!LoadFontFile(io, path, pixels, ranges, cfgTemplate))
        fprintf(stderr, "[fonts] missing merge font %s\n", path);
}

static void RebuildFonts(float scale)
{
    ImGuiIO& io = ImGui::GetIO();
    ImGui_ImplDX11_InvalidateDeviceObjects();
    io.Fonts->Clear();

    const char* regular_candidates[] = {
        "PingFangSC-Regular.ttf",
        "PingFang SC Regular.ttf",
        "PingFang.ttc",
        "C:\\Windows\\Fonts\\PingFangSC-Regular.ttf",
        "C:\\Windows\\Fonts\\PingFang.ttc",
        "C:\\Windows\\Fonts\\seguisb.ttf"
    };
    const char* regular_font = nullptr;
    for (int i = 0; i < IM_ARRAYSIZE(regular_candidates); ++i) {
        if (::GetFileAttributesA(regular_candidates[i]) != INVALID_FILE_ATTRIBUTES) {
            regular_font = regular_candidates[i];
            break;
        }
    }

    // Optional Sinhala face. The menu's own strings are Latin/CJK/Cyrillic, so nothing is merged
    // unless a Sinhala-capable TTF sits beside the exe; adding one later needs no code change.
    static const char* sinhala_candidates[] = {
        "NotoSansSinhala-Regular.ttf",
        "NotoSerifSinhala-Regular.ttf",
        "NotoSansSinhala-Regular.otf",
        "C:\\Windows\\Fonts\\NotoSansSinhala-Regular.ttf"
    };
    const char* sinhala_font = nullptr;
    for (int i = 0; i < IM_ARRAYSIZE(sinhala_candidates); ++i) {
        if (::GetFileAttributesA(sinhala_candidates[i]) != INVALID_FILE_ATTRIBUTES) {
            sinhala_font = sinhala_candidates[i];
            break;
        }
    }
    if (!sinhala_font)
        fprintf(stderr, "[fonts] no Sinhala face found; Sinhala glyphs unavailable\n");

    ImFontConfig text_config;
    text_config.OversampleH = 3;
    text_config.PixelSnapH = true;
    text_config.RasterizerMultiply = 1.0f;
    text_config.FontBuilderFlags |= (1 << 3); // ImGuiFreeTypeBuilderFlags_LightHinting
    const ImWchar* text_ranges = io.Fonts->GetGlyphRangesChineseSimplifiedCommon();
    // Latin + Latin-1 + Latin Extended-A (Turkish) + Cyrillic for the menu's languages.
    static const ImWchar ui_ranges[] = { 0x0020, 0x00FF, 0x0100, 0x017F, 0x0400, 0x052F, 0 };

    // Poppins is the new UI face. It has no Cyrillic, so every Poppins size merges PingFang for the
    // Chinese common set and Museo for Russian; the Latin stems stay Poppins'.
    ImFontConfig ui_config = text_config;
    ui_config.OversampleH = 1;
    ui_config.RasterizerMultiply = 1.0f;

    static const ImWchar cyr_ranges[] = { 0x0400, 0x052F, 0 };
    static const ImWchar sinhala_ranges[] = { 0x0D80, 0x0DFF, 0 }; // Sinhala letters, digits, punctuation
    auto add_face = [&](const char* path, float px, bool cjk) -> ImFont* {
        ImFont* f = LoadFontOrDefault(io, path, px, ui_ranges, &ui_config);
        if (regular_font && cjk) {
            ImFontConfig m;
            m.MergeMode = true;
            m.OversampleH = 3;
            m.PixelSnapH = true;
            m.RasterizerMultiply = 1.10f;
            LoadFontMerge(io, regular_font, px, text_ranges, &m);
        }
        ImFontConfig cy;
        cy.MergeMode = true;
        cy.PixelSnapH = true;
        LoadFontMerge(io, "MuseoSansCyrl-700.ttf", px, cyr_ranges, &cy);
        if (sinhala_font) {
            ImFontConfig sg;
            sg.MergeMode = true;
            sg.PixelSnapH = true;
            LoadFontMerge(io, sinhala_font, px, sinhala_ranges, &sg);
        }
        return f;
    };

    add_face("Poppins-Regular.ttf", 15.0f * scale, true); // 0: body

    static const ImWchar icon_ranges[] = { ICON_MIN_FA, ICON_MAX_FA, 0 };
    ImFontConfig icons_config;
    icons_config.MergeMode = true;
    icons_config.PixelSnapH = true;
    LoadFontMerge(io, "fa-solid-900.ttf", 14.0f * scale, icon_ranges, &icons_config);

    add_face("Poppins-SemiBold.ttf", 30.0f * scale, true);  // 1: large headings
    add_face("Poppins-Bold.ttf", 40.0f * scale, false);     // 2: wordmark
    add_face("Poppins-Regular.ttf", 17.0f * scale, true);   // 3
    add_face("Poppins-SemiBold.ttf", 17.0f * scale, true);  // 4: popup / brand titles
    add_face("Poppins-Medium.ttf", 17.0f * scale, true);    // 5
    add_face("Poppins-SemiBold.ttf", 12.5f * scale, true);  // 6: group titles

    // Caption face baked at the size it is drawn at, icons merged at the same size.
    ImFontConfig caption_config = ui_config;
    ImFont* caption = LoadFontOrDefault(io, "Poppins-Medium.ttf", 13.0f * scale, ui_ranges, &caption_config);
    if (regular_font) {
        ImFontConfig m;
        m.MergeMode = true;
        m.PixelSnapH = true;
        m.RasterizerMultiply = 1.10f;
        LoadFontMerge(io, regular_font, 13.0f * scale, text_ranges, &m);
    }
    ImFontConfig caption_icons = icons_config;
    LoadFontMerge(io, "fa-solid-900.ttf", 13.0f * scale, icon_ranges, &caption_icons); // 7
    if (sinhala_font) {
        ImFontConfig sg;
        sg.MergeMode = true;
        sg.PixelSnapH = true;
        LoadFontMerge(io, sinhala_font, 13.0f * scale, sinhala_ranges, &sg);
    }

    // Lyrics faces (indices stay put at the end).
    add_face("Poppins-SemiBold.ttf", 22.0f * scale, true);  // 8
    add_face("Poppins-Medium.ttf", 17.0f * scale, true);    // 9

    io.Fonts->Build();
    ImGui_ImplDX11_CreateDeviceObjects();
}

using namespace ImGui;

#define ALPHA    ( ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_InputRGB | ImGuiColorEditFlags_Float | ImGuiColorEditFlags_NoDragDrop | ImGuiColorEditFlags_PickerHueBar | ImGuiColorEditFlags_NoBorder )
#define NO_ALPHA ( ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoAlpha | ImGuiColorEditFlags_InputRGB | ImGuiColorEditFlags_Float | ImGuiColorEditFlags_NoDragDrop | ImGuiColorEditFlags_PickerHueBar | ImGuiColorEditFlags_NoBorder )

ID3D11ShaderResourceView* avatar{ };
ID3D11ShaderResourceView* bg{ };

// Data. The device and the context are deliberately not static: shaders/*.h reach for them by
// extern, which is the contract that whole shader set is written against.
ID3D11Device*                   g_pd3dDevice = nullptr;
ID3D11DeviceContext*            g_pd3dDeviceContext = nullptr;
ID3D11RenderTargetView*         g_mainRenderTargetView = nullptr;
static IDXGISwapChain*          g_pSwapChain = nullptr;
static UINT                     g_ResizeWidth = 0, g_ResizeHeight = 0;

// Forward declarations of helper functions
bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// ---------------------------------------------------------------------------------------------
// Texture loading. The D3D9 build used D3DX for this; D3DX11 is not shipped with the Windows SDK
// any more, so decoding goes through WIC (which is, and reads the embedded JPEG and the PNG on
// disk alike). Straight - not premultiplied - BGRA, because that is what ImGui's blend expects.
// ---------------------------------------------------------------------------------------------

static Microsoft::WRL::ComPtr<IWICImagingFactory> g_wic;

static bool EnsureWIC()
{
    if (g_wic)
        return true;
    ::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); // already-initialised is not an error here
    return SUCCEEDED(::CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(g_wic.ReleaseAndGetAddressOf())));
}

static bool CreateTextureFromDecoder(IWICBitmapDecoder* decoder, ID3D11ShaderResourceView** out)
{
    using Microsoft::WRL::ComPtr;

    ComPtr<IWICBitmapFrameDecode> frame;
    if (FAILED(decoder->GetFrame(0, frame.GetAddressOf())))
        return false;

    ComPtr<IWICFormatConverter> converter;
    if (FAILED(g_wic->CreateFormatConverter(converter.GetAddressOf())))
        return false;
    if (FAILED(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppBGRA,
            WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom)))
        return false;

    UINT w = 0, h = 0;
    if (FAILED(converter->GetSize(&w, &h)) || w == 0 || h == 0)
        return false;

    std::vector<unsigned char> pixels((size_t)w * h * 4);
    if (FAILED(converter->CopyPixels(nullptr, w * 4, (UINT)pixels.size(), pixels.data())))
        return false;

    // Full mip chain: these are drawn far smaller than they are stored (a 30px avatar out of a
    // much bigger source), and a mipless downscale is exactly the sparkle D3DX's mips avoided.
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = w;
    desc.Height = h;
    desc.MipLevels = 0;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
    desc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;

    ComPtr<ID3D11Texture2D> tex;
    if (FAILED(g_pd3dDevice->CreateTexture2D(&desc, nullptr, tex.GetAddressOf())))
        return false;

    g_pd3dDeviceContext->UpdateSubresource(tex.Get(), 0, nullptr, pixels.data(), w * 4, 0);

    if (FAILED(g_pd3dDevice->CreateShaderResourceView(tex.Get(), nullptr, out)))
        return false;

    g_pd3dDeviceContext->GenerateMips(*out);
    return true;
}

bool LoadTextureFromMemory(const void* data, size_t size, ID3D11ShaderResourceView** out) // not static: spotify.cpp uploads cover art through it
{
    if (!EnsureWIC() || !g_pd3dDevice || !data || size == 0)
        return false;

    Microsoft::WRL::ComPtr<IWICStream> stream;
    if (FAILED(g_wic->CreateStream(stream.GetAddressOf())))
        return false;
    if (FAILED(stream->InitializeFromMemory((WICInProcPointer)const_cast<void*>(data), (DWORD)size)))
        return false;

    Microsoft::WRL::ComPtr<IWICBitmapDecoder> decoder;
    if (FAILED(g_wic->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand,
            decoder.GetAddressOf())))
        return false;

    return CreateTextureFromDecoder(decoder.Get(), out);
}

static bool LoadTextureFromFile(const wchar_t* path, ID3D11ShaderResourceView** out)
{
    if (!EnsureWIC() || !g_pd3dDevice || !path)
        return false;

    Microsoft::WRL::ComPtr<IWICBitmapDecoder> decoder;
    if (FAILED(g_wic->CreateDecoderFromFilename(path, nullptr, GENERIC_READ,
            WICDecodeMetadataCacheOnDemand, decoder.GetAddressOf())))
        return false;

    return CreateTextureFromDecoder(decoder.Get(), out);
}

// ---------------------------------------------------------------------------------------------
// Login screen (shown instead of the menu until the user signs in). This is UI flow only: the
// Login button and the Enter key both hand control straight to the main menu.
// ---------------------------------------------------------------------------------------------
static bool g_logged_in = false;
static char g_login_user[64] = "";
static char g_login_pass[64] = "";

static void DrawLoginScreen(ImVec2 display_size)
{
    ImGuiIO& io = ImGui::GetIO();
    const float s = gui.m_scale;
    const ImVec4 accent = gui.accent_color.to_vec4(1.f, false);

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(display_size);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
    ImGui::Begin("##login", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);

    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImVec2 pos = ImGui::GetWindowPos();
    const ImVec2 size = ImGui::GetWindowSize();

    // Backdrop: dark vertical gradient plus a soft accent glow behind the card.
    draw->AddRectFilledMultiColor(pos, pos + size,
        IM_COL32(11, 15, 27, 255), IM_COL32(11, 15, 27, 255),
        IM_COL32(4, 6, 12, 255), IM_COL32(4, 6, 12, 255));

    const ImVec2 glow = pos + ImVec2(size.x * 0.5f, size.y * 0.36f);
    for (int i = 0; i < 34; ++i) {
        const float t = (i + 1) / 34.f;
        const float a = (1.f - t) * 0.05f;
        draw->AddCircleFilled(glow, 420.f * s * t, ImColor(accent.x, accent.y, accent.z, a), 56);
    }

    const float grid = 44.f * s;
    for (float x = 0.f; x < size.x; x += grid)
        draw->AddLine(pos + ImVec2(x, 0), pos + ImVec2(x, size.y), IM_COL32(255, 255, 255, 5));
    for (float y = 0.f; y < size.y; y += grid)
        draw->AddLine(pos + ImVec2(0, y), pos + ImVec2(size.x, y), IM_COL32(255, 255, 255, 5));

    // Card.
    const ImVec2 card_size(360.f * s, 320.f * s);
    const ImVec2 card_min(pos.x + (size.x - card_size.x) * 0.5f, pos.y + (size.y - card_size.y) * 0.5f);
    const ImVec2 card_max = card_min + card_size;

    for (int i = 14; i > 0; --i)
        draw->AddRectFilled(card_min - ImVec2((float)i, (float)i) * s, card_max + ImVec2((float)i, (float)i) * s,
            IM_COL32(0, 0, 0, 5), 18.f * s);
    draw->AddRectFilled(card_min, card_max, IM_COL32(13, 16, 26, 248), 16.f * s);
    draw->AddRect(card_min, card_max, IM_COL32(255, 255, 255, 16), 16.f * s, 0, 1.f);

    ImFont* word_font = io.Fonts->Fonts.Size > 2 ? io.Fonts->Fonts[2] : ImGui::GetFont();
    const float word_px = 34.f * s;
    const char* word = "neverlose";
    const ImVec2 word_sz = word_font->CalcTextSizeA(word_px, FLT_MAX, 0.f, word);
    const ImVec2 word_pos(card_min.x + (card_size.x - word_sz.x) * 0.5f, card_min.y + 24.f * s);
    draw->AddText(word_font, word_px, word_pos, gui.text.to_im_color(), word);
    draw->AddCircleFilled(word_pos + ImVec2(word_sz.x + 5.f * s, word_sz.y * 0.70f), 3.2f * s, gui.accent_color.to_im_color());

    const char* tagline = "R E L O A D E D";
    const ImVec2 tag_sz = ImGui::CalcTextSize(tagline);
    draw->AddText(ImVec2(card_min.x + (card_size.x - tag_sz.x) * 0.5f, card_min.y + 68.f * s),
        gui.text_disabled.to_im_color(), tagline);

    draw->AddLine(card_min + ImVec2(30.f * s, 92.f * s), card_min + ImVec2(card_size.x - 30.f * s, 92.f * s),
        IM_COL32(255, 255, 255, 14));

    // Form. The InputText in this project's ImGui fork right-aligns every field to the current
    // window's width instead of honouring SetCursorScreenPos, so the fields live inside a child
    // window that is exactly as wide as the form. That keeps them inside the card.
    const ImVec2 form_pos = card_min + ImVec2(30.f * s, 112.f * s);
    const float form_w = card_size.x - 60.f * s;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.f, 0.f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.f * s);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(12.f * s, 10.f * s));
    ImGui::PushStyleColor(ImGuiCol_Text, gui.text.to_vec4(1.f, false));
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, gui.text_disabled.to_vec4(1.f, false));

    ImGui::SetCursorScreenPos(form_pos);
    ImGui::BeginChild("##login_form", ImVec2(form_w, 90.f * s), false,
        ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    ImGui::SetCursorPos(ImVec2(0.f, 0.f));
    ImGui::SetNextItemWidth(form_w);
    ImGui::InputTextWithHint("##username", "Username", g_login_user, IM_ARRAYSIZE(g_login_user));

    ImGui::SetCursorPos(ImVec2(0.f, 47.f * s));
    ImGui::SetNextItemWidth(form_w);
    const bool enter = ImGui::InputTextWithHint("##password", "Password", g_login_pass, IM_ARRAYSIZE(g_login_pass),
        ImGuiInputTextFlags_Password | ImGuiInputTextFlags_EnterReturnsTrue);

    ImGui::EndChild();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(3);

    // Login button: drawn by hand because this project's ImGui::Button ignores style colours
    // (it paints itself with the menu palette, and pressing it opens a Discord invite).
    const ImVec2 button_pos = card_min + ImVec2(30.f * s, 230.f * s);
    const ImVec2 button_size(form_w, 42.f * s);
    ImGui::SetCursorScreenPos(button_pos);
    const bool login_clicked = ImGui::InvisibleButton("##login", button_size);
    const bool login_hovered = ImGui::IsItemHovered();
    const bool login_held = ImGui::IsItemActive();

    {
        ImDrawList* bdraw = ImGui::GetWindowDrawList();
        const ImVec2 button_max = button_pos + button_size;
        const ImVec4 button_fill = login_held ? ImVec4(accent.x * 0.82f, accent.y * 0.82f, accent.z * 0.82f, 1.f)
            : login_hovered ? ImVec4(ImMin(accent.x + 0.08f, 1.f), ImMin(accent.y + 0.08f, 1.f), ImMin(accent.z + 0.08f, 1.f), 1.f)
            : accent;
        bdraw->AddRectFilled(button_pos, button_max, ImColor(button_fill), 8.f * s);
        ImFont* button_font = ImGui::GetFont();
        const char* button_label = "Login";
        const ImVec2 label_size = button_font->CalcTextSizeA(ImGui::GetFontSize(), FLT_MAX, 0.f, button_label);
        bdraw->AddText(button_font, ImGui::GetFontSize(), button_pos + (button_size - label_size) * 0.5f,
            IM_COL32(255, 255, 255, 255), button_label);
    }

    const char* hint = "Press ENTER to sign in";
    const ImVec2 hint_sz = ImGui::CalcTextSize(hint);
    draw->AddText(ImVec2(card_min.x + (card_size.x - hint_sz.x) * 0.5f, card_min.y + 284.f * s),
        gui.text_disabled.to_im_color(), hint);

    if (login_clicked || enter || ImGui::IsKeyPressed(ImGuiKey_Enter)) {
        if (g_login_user[0] != '\0')
            gui.user_name = g_login_user;
        g_logged_in = true;
        gui.m_anim = 0.f; // restart the menu's entrance animation on the main window
    }

    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
}

// The exe is built into Release\, while the fonts and the other runtime assets sit one level up
// in the project folder. Running the exe by double-clicking it used to leave the app with no
// fonts (and no GIF), so pick the folder that actually contains the assets.
static void UseAssetDirectory()
{
    wchar_t exe_path[MAX_PATH] = {};
    if (!::GetModuleFileNameW(nullptr, exe_path, MAX_PATH))
        return;

    std::wstring dir(exe_path);
    const size_t slash = dir.find_last_of(L"\\/");
    if (slash == std::wstring::npos)
        return;
    dir.resize(slash);

    const std::wstring local_probe = dir + L"\\Poppins-Regular.ttf";
    if (::GetFileAttributesW(local_probe.c_str()) != INVALID_FILE_ATTRIBUTES)
        return;

    const std::wstring parent = dir + L"\\..";
    const std::wstring parent_probe = parent + L"\\Poppins-Regular.ttf";
    if (::GetFileAttributesW(parent_probe.c_str()) != INVALID_FILE_ATTRIBUTES)
        ::SetCurrentDirectoryW(parent.c_str());
}

// Main code
static int RunApplication()
{
    UseAssetDirectory();
    // Create application window. Borderless (WS_POPUP) and exactly the size of the menu: the
    // custom UI is the only thing on screen - no title bar, no empty canvas around it.
    //ImGui_ImplWin32_EnableDpiAwareness();
    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"NeverloseReloaded", nullptr };
    ::RegisterClassExW(&wc);

    const int window_w = 800, window_h = 600;
    const int screen_w = ::GetSystemMetrics(SM_CXSCREEN);
    const int screen_h = ::GetSystemMetrics(SM_CYSCREEN);
    HWND hwnd = ::CreateWindowExW(WS_EX_APPWINDOW, wc.lpszClassName, L"Neverlose Reloaded", WS_POPUP,
        (screen_w - window_w) / 2, (screen_h - window_h) / 2, window_w, window_h,
        nullptr, nullptr, wc.hInstance, nullptr);

    // Initialize Direct3D
    if (!CreateDeviceD3D(hwnd))
    {
        CleanupDeviceD3D();
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    // Show the window
    ::ShowWindow(hwnd, SW_SHOW);
    ::UpdateWindow(hwnd);

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls

    // Setup Dear ImGui style
    ImGui::StyleColorsDark();

    // Setup Platform/Renderer backends
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);
    spotify::start(); // polls the Windows media session on its own thread from here on
    gifbg::start();   // decodes the player's background GIF on another

    // Load Fonts
    // - If no fonts are loaded, dear imgui will use the default font. You can also load multiple fonts and use ImGui::PushFont()/PopFont() to select them.
    // - AddFontFromFileTTF() will return the ImFont* so you can store it if you need to select the font among multiple.
    // - If the file cannot be loaded, the function will return a nullptr. Please handle those errors in your application (e.g. use an assertion, or display an error and quit).
    // - The fonts will be rasterized at a given size (w/ oversampling) and stored into a texture when calling ImFontAtlas::Build()/GetTexDataAsXXXX(), which ImGui_ImplXXXX_NewFrame below will call.
    // - Use '#define IMGUI_ENABLE_FREETYPE' in your imconfig file to use Freetype for higher quality font rendering.
    // - Read 'docs/FONTS.md' for more instructions and details.
    // - Remember that in C/C++ if you want to include a backslash \ in a string literal you need to write a double backslash \\ !
    RebuildFonts(1.0f);

    // Our state. The clear color matches the menu's body, so the rounded corners of the UI
    // blend into the window instead of showing the old grey ImGui backdrop.
    ImVec4 clear_color = ImVec4(0.024f, 0.031f, 0.051f, 1.00f);

    ImGuiStyle default_style = ImGui::GetStyle();

    static float last_scale = 1.0f;
    static bool  menu_dragging = false;
    static POINT menu_drag_cursor{};

    // Main loop
    bool done = false;
    while (!done)
    {
        if (gui.m_scale != last_scale) {
            RebuildFonts(gui.m_scale);
            last_scale = gui.m_scale;

            // The borderless host is exactly the size of the menu, so it follows the menu scale.
            const int w = (int)(800.f * gui.m_scale + 0.5f);
            const int h = (int)(600.f * gui.m_scale + 0.5f);
            RECT r{}; ::GetWindowRect(hwnd, &r);
            const int x = ImClamp((int)r.left, 0, ImMax(0, screen_w - w));
            const int y = ImClamp((int)r.top, 0, ImMax(0, screen_h - h));
            ::SetWindowPos(hwnd, nullptr, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
        }

        ImGui::GetStyle() = default_style;
        ImGui::GetStyle().ScaleAllSizes(gui.m_scale);
        gui.apply_style_colors(); // the reset above restores the dark style colors - re-apply the theme
        // FontGlobalScale is NOT modified here because fonts are already rasterized at the correct size natively!

        // Poll and handle messages (inputs, window resize, etc.)
        // See the WndProc() function below for our to dispatch events to the Win32 backend.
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

        // Handle window resize (we don't resize directly in the WM_SIZE handler)
        if (g_ResizeWidth != 0 && g_ResizeHeight != 0)
        {
            CleanupRenderTarget();
            blur::on_device_reset(); // its ping-pong targets are sized to the back buffer
            g_pSwapChain->ResizeBuffers(0, g_ResizeWidth, g_ResizeHeight, DXGI_FORMAT_UNKNOWN, 0);
            g_ResizeWidth = g_ResizeHeight = 0;
            CreateRenderTarget();
        }

        // Start the Dear ImGui frame
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        static bool textures_tried = false;
        if ( !textures_tried ) {
            textures_tried = true; // one attempt: a missing file must not re-decode every frame
            LoadTextureFromMemory( esliboganet, sizeof esliboganet, &avatar );
            // Optional full-window backdrop (bg.png in the working folder). The old build
            // pointed at an absolute path on the author's machine, which never resolved here.
            LoadTextureFromFile( L"bg.png", &bg );
        }

        blur::device = g_pd3dDevice;
        blur::context = g_pd3dDeviceContext;

        if ( !g_logged_in ) {
            DrawLoginScreen( io.DisplaySize );
        } else {

        static bool bools[50]{};
        static int ints[50]{}, combo = 0;
        std::vector < const char* > items = { "Head", "Chest", "Stomach", "Legs" };
        static char buf[64];

        static float color[4] = { 1.f, 1.f, 1.f, 1.f };
        static ImVec2 gui_pos, gui_size;
        static float focus_anim = 0.f;
        // Popup plumbing (click position, open/close animation, placement) lives in gui now -
        // see gui.popup_begin()/row_popup()/popup_position().

        PushStyleVar( ImGuiStyleVar_WindowPadding, ImVec2( 0, 0 ) );

        // The host window is borderless and exactly the size of the menu, so the menu always
        // starts at the client area's origin - there is no empty ImGui canvas around the UI.
        ImGui::SetNextWindowPos( ImVec2( 0, 0 ), ImGuiCond_Always );
        ImGui::SetNextWindowSize( ImVec2( 800 * gui.m_scale, 600 * gui.m_scale ), ImGuiCond_Always );
        // NoBringToFrontOnFocus: a click inside the menu used to focus it at EndFrame, which moved
        // it in front of an open popup *before that frame was rendered* - the popup spent its
        // closing frame behind the menu, then reappeared on top as it faded. The menu never has
        // to cover anything (popups and tooltips always belong above it), so it never reorders.
        ImGui::Begin( "Hello, world!", NULL, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus );
        {

            auto window = GetCurrentWindow( );
            auto draw   = window->DrawList;
            auto pos    = window->Pos;
            auto size   = window->Size;
            auto style  = GetStyle( );

            gui.m_anim = ImLerp( gui.m_anim, 1.f, 0.045f );

            if ( bg )
                GetBackgroundDrawList( )->AddImage( bg, ImVec2( 0, 0 ), io.DisplaySize );

            // Chrome geometry, shared with imgui.cpp's menu background (160 sidebar / 64 command
            // bar). Kept in design pixels here and multiplied by the UI scale, so a scale change
            // moves the layout with the chrome instead of leaving it stuck in device pixels.
            const float ui       = gui.m_scale;
            const float side_w   = 190.f * ui;
            const float top_h    = 64.f * ui;
            const float content_x = side_w + 15.f * ui;
            const float content_y = top_h + 17.f * ui;

            gui.name_plate( pos, side_w );

            // Renders the background effect for this frame. It has to run with the menu window
            // current (the effects ask ImGui whether it is hovered) and before ImGui::Render(),
            // which is what lets the chrome record the view up in Begin() and still get this
            // frame's pixels out of it.
            shader_bg::update( size, pos );

            gui.user_profile(pos + ImVec2(14.f * ui, size.y - 60.f * ui),
                             pos + ImVec2(side_w - 14.f * ui, size.y - 14.f * ui), avatar);

            SetCursorPos( ImVec2( 12.f * ui, 76.f * ui ) );
            BeginChild( "##tabs", ImVec2( side_w - 24.f * ui, size.y - 150.f * ui ) );
            static bool visuals_expanded = false;
            gui.group_title( "VISION" );

            static float visuals_anim = 0.f;

            bool visuals_active = (gui.m_tab == 1);
            
            if ( gui.tab( ICON_FA_IMAGE, "Visuals", visuals_active ) ) {
                if ( !visuals_expanded ) {
                    visuals_expanded = true;
                    if (gui.m_tab != 1) {
                        gui.m_tab = 1;
                        gui.m_anim = 0.f;
                    }
                }
            }

            visuals_anim = ImLerp(visuals_anim, visuals_expanded ? 1.f : 0.f, io.DeltaTime * 12.f);

            if ( visuals_anim > 0.01f ) {
                auto window = GetCurrentWindow();
                ImVec2 cursor_before = window->DC.CursorPos;
                float total_height = 1.f * (32.f * ui + ImGui::GetStyle().ItemSpacing.y);

                window->DrawList->PushClipRect(cursor_before, cursor_before + ImVec2(GetWindowWidth(), total_height * visuals_anim), true);
                
                ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * visuals_anim);
                
                if ( gui.tab( ICON_FA_MAGIC, "Shader", gui.m_tab == 1, 10.f ) && gui.m_tab != 1 )
                    gui.m_tab = 1, gui.m_anim = 0.f;
                    
                ImGui::PopStyleVar();
                window->DrawList->PopClipRect();
                
                window->DC.CursorPos.y = cursor_before.y + (total_height * visuals_anim);
            }

            Spacing( ), Spacing( );

            gui.group_title( "SYSTEM" );

            if ( gui.tab( ICON_FA_PALETTE, "Interface", gui.m_tab == 0 ) && gui.m_tab != 0 ) {
                gui.m_tab = 0, gui.m_anim = 0.f;
                visuals_expanded = false;
            }

            EndChild( );

            static std::vector<config_entry> configs = {
                { "This",                       false, 6, 6 },
                { "Menu",                       false, 5, 5 },
                { "Is",                    false, 4, 4 },
                { "Created",                    false, 3, 3 },
                { "By",                    false, 2, 2 },
                { "kdt255",                    false, 1, 1 },
            };
            static int selected_cfg = 0;

            // ---- command bar: preset selector, quick appearance buttons, search ----
            const float bar_h = 30.f * ui;

            SetCursorPos( ImVec2( side_w + 18.f * ui, 17.f * ui ) );
            ImVec2 preset_btn_pos = ImGui::GetCursorScreenPos();

            const bool has_cfg = !configs.empty() && selected_cfg >= 0 && selected_cfg < (int)configs.size();
            std::string current_cfg_name = has_cfg ? configs[selected_cfg].name : "None";

            // The dropdown is sized to the preset name (within limits) instead of clipping it.
            const ImVec2 cfg_text_sz = ImGui::CalcTextSize(current_cfg_name.c_str());
            const float  chevron_w   = ImGui::CalcTextSize(ICON_FA_CHEVRON_DOWN).x;
            const float  drop_w      = ImClamp(cfg_text_sz.x + chevron_w + 40.f * ui, 125.f * ui, 300.f * ui);
            const float  btn_w       = 35.f * ui + drop_w;

            ImGui::SetCursorScreenPos(preset_btn_pos);
            bool save_clicked = ImGui::InvisibleButton("##top_save_btn", ImVec2(35.f * ui, bar_h));
            bool save_hovered = ImGui::IsItemHovered();

            ImGui::SetCursorScreenPos(preset_btn_pos + ImVec2(35.f * ui, 0));
            bool drop_clicked = ImGui::InvisibleButton("##top_drop_btn", ImVec2(drop_w, bar_h));
            bool drop_hovered = ImGui::IsItemHovered();

            if (save_clicked && has_cfg) {
                PushNotification(gui.tr("Config Saved"), gui.trf("Saved changes to %s", current_cfg_name.c_str()));
            }

            bool preset_hovered = save_hovered || drop_hovered;
            static float preset_btn_anim = 0.f;
            preset_btn_anim = ImLerp(preset_btn_anim, preset_hovered ? 1.f : 0.f, io.DeltaTime * 15.f);

            draw->AddRectFilled(preset_btn_pos, preset_btn_pos + ImVec2(btn_w, bar_h),
                gui.frame_inactive.to_im_color(0.55f + preset_btn_anim * 0.3f), 9.f * ui);
            draw->AddRect(preset_btn_pos, preset_btn_pos + ImVec2(btn_w, bar_h),
                gui.border.to_im_color(0.85f), 9.f * ui, 0, 1.f * ui);

            float save_icon_y = (bar_h - ImGui::CalcTextSize(ICON_FA_SAVE).y) * 0.5f;
            draw->AddText(preset_btn_pos + ImVec2(12.f * ui, save_icon_y), save_hovered ? gui.accent_color.to_im_color() : gui.text.to_im_color(), ICON_FA_SAVE);
            draw->AddLine(preset_btn_pos + ImVec2(35.f * ui, 0), preset_btn_pos + ImVec2(35.f * ui, bar_h), gui.divider.to_im_color(1.f, false));

            // Centered in the space left of the chevron, clipped only if the name hit the cap
            const float label_area = drop_w - chevron_w - 24.f * ui;
            float text_x = 35.f * ui + 12.f * ui + (label_area - ImMin(cfg_text_sz.x, label_area)) * 0.5f;
            float text_y = (bar_h - cfg_text_sz.y) * 0.5f;
            draw->PushClipRect(preset_btn_pos + ImVec2(35.f * ui, 0), preset_btn_pos + ImVec2(35.f * ui + 12.f * ui + label_area, bar_h), true);
            draw->AddText(preset_btn_pos + ImVec2(text_x, text_y), gui.text.to_im_color(), current_cfg_name.c_str());
            draw->PopClipRect();

            draw->AddText(preset_btn_pos + ImVec2(btn_w - chevron_w - 12.f * ui, text_y + 2.f * ui), gui.text_disabled.to_im_color(), ICON_FA_CHEVRON_DOWN);

            gui.config_popup("PresetPopupAnim", drop_clicked, configs, selected_cfg, preset_btn_pos + ImVec2(35.f * ui, bar_h + 6.f * ui));

            // Quick appearance buttons. They sit left of the *expanded* search field, so the field
            // can still grow over the command bar without covering them.
            const float qbtn = bar_h;
            float quick_x = ImMax(preset_btn_pos.x + btn_w + 12.f * ui,
                                  size.x - 18.f * ui - 250.f * ui - (2.f * qbtn + 7.f * ui) - 10.f * ui);
            const ImVec2 paint_pos(quick_x, 17.f * ui);
            const ImVec2 ui_pos(quick_x + qbtn + 7.f * ui, 17.f * ui);

            static float paint_anim = 0.f, ui_anim_btn = 0.f;
            const bool paint_hover = ImGui::IsMouseHoveringRect(paint_pos, paint_pos + ImVec2(qbtn, qbtn));
            const bool ui_hover    = ImGui::IsMouseHoveringRect(ui_pos, ui_pos + ImVec2(qbtn, qbtn));
            paint_anim = ImLerp(paint_anim, paint_hover ? 1.f : 0.f, io.DeltaTime * 15.f);
            ui_anim_btn = ImLerp(ui_anim_btn, ui_hover ? 1.f : 0.f, io.DeltaTime * 15.f);

            draw->AddRectFilled(paint_pos, paint_pos + ImVec2(qbtn, qbtn),
                gui.frame_inactive.to_im_color(0.55f + paint_anim * 0.3f), 9.f * ui);
            draw->AddRect(paint_pos, paint_pos + ImVec2(qbtn, qbtn), gui.border.to_im_color(0.85f), 9.f * ui, 0, 1.f * ui);
            draw->AddRectFilled(ui_pos, ui_pos + ImVec2(qbtn, qbtn),
                gui.frame_inactive.to_im_color(0.55f + ui_anim_btn * 0.3f), 9.f * ui);
            draw->AddRect(ui_pos, ui_pos + ImVec2(qbtn, qbtn), gui.border.to_im_color(0.85f), 9.f * ui, 0, 1.f * ui);

            // Accent swatch: the plate is the button, the swatch inside it is the live colour.
            gui.accent_swatch("##hdr_accent", ImRect(paint_pos + ImVec2(8.f * ui, 8.f * ui),
                                                     paint_pos + ImVec2(qbtn - 8.f * ui, qbtn - 8.f * ui)));

            ImGui::SetCursorScreenPos(ui_pos);
            const bool ui_clicked = ImGui::InvisibleButton("##hdr_ui", ImVec2(qbtn, qbtn));
            {
                const ImVec2 icon_sz = ImGui::CalcTextSize(ICON_FA_EXPAND);
                draw->AddText(ui_pos + ImVec2(IM_ROUND((qbtn - icon_sz.x) * 0.5f), IM_ROUND((qbtn - icon_sz.y) * 0.5f)),
                    ui_hover ? gui.accent_color.to_im_color() : gui.text.to_im_color(), ICON_FA_EXPAND);
            }

            // Small appearance card: theme + UI scale. The scale drives gui.m_scale, which rebuilds
            // the font atlas and resizes the host window on the next frame.
            {
                static const char* scale_names[]  = { "75%", "100%", "125%", "150%", "175%", "200%" };
                static const float scale_values[] = { 0.75f, 1.f, 1.25f, 1.5f, 1.75f, 2.f };
                int scale_idx = 1;
                for ( int i = 0; i < IM_ARRAYSIZE( scale_values ); ++i )
                    if ( ImFabs( gui.m_scale - scale_values[ i ] ) < 0.02f ) scale_idx = i;

                bool ui_wants = false;
                const float ua = gui.popup_animation( "##quick_ui", ui_clicked, ui_wants );
                if ( gui.begin_popup_card_at( "##quick_ui", ui_wants, ua,
                        ui_pos + ImVec2( qbtn, qbtn + 8.f * ui ), ImVec2( 0.f, 0.f ), 216.f, 12.f ) ) {
                    const char* themes[] = { "Dark", "Light" };
                    int theme_idx = gui.theme;
                    ImGui::PushStyleVar( ImGuiStyleVar_ItemSpacing, ImVec2( 0.f, 2.f * ui ) );
                    ImGui::TextColored( gui.text_disabled.to_vec4( 1.f, false ), "%s", "APPEARANCE" );
                    ImGui::Dummy( ImVec2( 0.f, 4.f * ui ) );
                    if ( gui.popup_option( ICON_FA_PALETTE, "Theme", themes, IM_ARRAYSIZE( themes ), &theme_idx ) )
                        gui.apply_theme( theme_idx );
                    if ( gui.popup_option( ICON_FA_EXPAND, "UI Scale", scale_names, IM_ARRAYSIZE( scale_names ), &scale_idx ) )
                        gui.m_scale = scale_values[ scale_idx ];
                    ImGui::PopStyleVar( );
                    gui.end_popup_card( );
                }
            }

            const int search_tab = gui.search_bar(pos + ImVec2(size.x - 18.f * ui, 17.f * ui));
            if (search_tab >= 0 && search_tab != gui.m_tab) {
                gui.m_tab = search_tab;
                gui.m_anim = 0.f;
                visuals_expanded = search_tab == 1;
            }
            
            
            PushStyleVar( ImGuiStyleVar_ItemSpacing, ImVec2( 0, 0 ) );

            PopStyleVar( );

            PushStyleVar( ImGuiStyleVar_Alpha, gui.m_anim );
            PushStyleVar( ImGuiStyleVar_ItemSpacing, ImVec2( 8, 8 ) );

            SetCursorPos( ImVec2( content_x, content_y - 5.f * ui * gui.m_anim ) );
            BeginChild( "##childs", ImVec2( size.x - content_x - 15.f * ui, size.y - content_y - 18.f * ui ), false, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse );

            const auto draw_tab = [&](int tab) {
            static const char* tab_names[] = { "Interface", "Shader" };
            gui.search_scope_begin(tab, tab >= 0 && tab < IM_ARRAYSIZE(tab_names) ? tab_names[tab] : "");
            switch ( tab ) {

            case 0: { // Interface - theme, accent and UI scale in one obvious place
                static const ImVec4 preset_accent[ 6 ] = {
                    { 0.494f, 0.357f, 1.000f, 1.f }, // violet (default)
                    { 0.275f, 0.784f, 0.965f, 1.f }, // cyan
                    { 0.290f, 0.867f, 0.596f, 1.f }, // emerald
                    { 1.000f, 0.353f, 0.541f, 1.f }, // rose
                    { 1.000f, 0.702f, 0.278f, 1.f }, // amber
                    { 0.404f, 0.596f, 1.000f, 1.f }, // azure
                };
                static color_value accent_edit;
                static const char* themes[]     = { "Dark", "Light" };
                static const char* scale_names[]  = { "75%", "100%", "125%", "150%", "175%", "200%" };
                static const float scale_values[] = { 0.75f, 1.f, 1.25f, 1.5f, 1.75f, 2.f };
                static const char* langs[]      = { "English", "Russian", "Turkish" };

                gui.begin_grid( 2 );

                gui.grid_col( 0 );
                gui.grid_box( "APPEARANCE", k_auto_height ); {

                    int theme_idx = gui.theme;
                    gui.row_begin( );
                    if ( ImGui::Combo( "Theme", &theme_idx, themes, IM_ARRAYSIZE( themes ) ) )
                        gui.apply_theme( theme_idx );

                    accent_edit.a = gui.accent_color.to_vec4( 1.f, false );
                    accent_edit.gradient = false;
                    gui.row_color( "Accent Color", &accent_edit, "The accent used across the whole menu." );
                    gui.accent_color = { accent_edit.a.x, accent_edit.a.y, accent_edit.a.z, accent_edit.a.w };

                    // Quick palette - one click changes the accent everywhere (chrome, glows, tabs).
                    {
                        gui.row_begin( );
                        ImGui::TextUnformatted( gui.tr( "Quick Accent" ) );
                        ImDrawList* swl = ImGui::GetWindowDrawList( );
                        const ImVec2 p = ImGui::GetCursorScreenPos( );
                        const float rad = 9.f * gui.m_scale, gap = 10.f * gui.m_scale;
                        for ( int i = 0; i < IM_ARRAYSIZE( preset_accent ); ++i ) {
                            ImGui::PushID( i );
                            const ImVec2 c( p.x + rad + i * ( rad * 2.f + gap ), p.y + rad );
                            ImGui::SetCursorScreenPos( c - ImVec2( rad, rad ) );
                            if ( ImGui::InvisibleButton( "##accent_preset", ImVec2( rad * 2.f, rad * 2.f ) ) )
                                gui.accent_color = { preset_accent[ i ].x, preset_accent[ i ].y, preset_accent[ i ].z, 1.f };
                            const bool hov = ImGui::IsItemHovered( );
                            swl->AddCircleFilled( c, rad + ( hov ? 2.f : 0.f ) * gui.m_scale,
                                ImGui::ColorConvertFloat4ToU32( preset_accent[ i ] ), 24 );
                            swl->AddCircle( c, rad + ( hov ? 2.f : 0.f ) * gui.m_scale,
                                IM_COL32( 255, 255, 255, hov ? 90 : 40 ), 24, 1.f * gui.m_scale );
                            ImGui::PopID( );
                        }
                        ImGui::SetCursorScreenPos( ImVec2( p.x, p.y + rad * 2.f + 8.f * gui.m_scale ) );
                    }

                    int scale_idx = 1;
                    for ( int i = 0; i < IM_ARRAYSIZE( scale_values ); ++i )
                        if ( ImFabs( gui.m_scale - scale_values[ i ] ) < 0.02f ) scale_idx = i;
                    gui.row_begin( );
                    if ( ImGui::Combo( "UI Scale", &scale_idx, scale_names, IM_ARRAYSIZE( scale_names ) ) )
                        gui.m_scale = scale_values[ scale_idx ];

                    int lang_idx = gui.language;
                    gui.row_begin( );
                    if ( ImGui::Combo( "Language", &lang_idx, langs, IM_ARRAYSIZE( langs ) ) )
                        gui.language = lang_idx;

                } gui.end_group_box( );

                gui.grid_col( 1 );
                gui.grid_box( "CLIENT", k_auto_height ); {
                    shader_bg::state_t& sh = shader_bg::state( );
                    gui.row_checkbox( "Background Effects", &sh.enabled, "Draw the animated shader behind the menu." );
                    gui.row_checkbox( "Spotify", &gui.spotify_widget, "Show the Spotify player over the menu." );
                    gui.row_checkbox( "Lyrics", &gui.spotify_lyrics, "Fetch and follow the track's lyrics." );
                    gui.row_checkbox( "Animated Backdrop", &gui.spotify_gif, "Use the GIF in spotify_gif\\ as the backdrop." );
                } gui.end_group_box( );

                gui.end_grid( );
                break;
            }

            case 1: { // Visuals -> Shader
                shader_bg::state_t& sh = shader_bg::state( );

                const float weights[] = { 0.42f, 0.58f };
                gui.begin_grid( 2, weights );

                gui.grid_col( 0 );
                gui.grid_box( "BACKGROUND", k_auto_height ); {
                    gui.row_begin( );
                    const float settings_label_w = ImMax( ImGui::CalcTextSize( gui.tr( "Opacity" ) ).x,
                        ImGui::CalcTextSize( gui.tr( "Speed" ) ).x ) / gui.m_scale;
                    if ( gui.row_options_begin( "##shader_settings", ImMax( 216.f, settings_label_w + 128.f ) ) ) {
                        int opacity = ( int )IM_ROUND( sh.opacity * 100.f );
                        if ( ImGui::SliderInt( "Opacity", &opacity, 0, 100, "%d%%" ) )
                            sh.opacity = opacity / 100.f;

                        int speed = ( int )IM_ROUND( sh.speed * 100.f );
                        if ( ImGui::SliderInt( "Speed", &speed, 0, 300, "%d%%" ) )
                            sh.speed = speed / 100.f;
                        gui.row_options_end( );
                    }
                    ImGui::Checkbox( "Enabled", &sh.enabled );
                    gui.info_tooltip( "Enabled", "Draw the selected effect behind the menu's panels." );

                    gui.row_begin( );
                    const float blur_label_w = ImGui::CalcTextSize( gui.tr( "Blur Intensity" ) ).x / gui.m_scale;
                    if ( gui.row_options_begin( "##shader_blur_settings", ImMax( 240.f, blur_label_w + 128.f ) ) ) {
                        int intensity = ( int )IM_ROUND( sh.blur_intensity );
                        if ( ImGui::SliderInt( "Blur Intensity", &intensity, 0, 30, "%d px" ) )
                            sh.blur_intensity = ( float )intensity;
                        gui.row_options_end( );
                    }
                    ImGui::Checkbox( "Blur On Shader", &sh.blur_enabled );
                    gui.info_tooltip( "Blur On Shader", "Blur the selected effect behind the menu." );
                } gui.end_group_box( );

                gui.grid_col( 1 );
                const float saved_spacing = gui.row_spacing;
                const float saved_padding = gui.box_pad_y;
                gui.row_spacing = 3.f;
                gui.box_pad_y = 6.f;
                gui.grid_box( "EFFECT", 0.f, true ); {
                    for ( int i = 0; i < shader_bg::count( ); ++i ) {
                        char label[ 64 ];
                        ImFormatString( label, IM_ARRAYSIZE( label ), "%s  %s",
                            shader_bg::icon( i ), shader_bg::name( i ) );
                        if ( gui.framed_row( label, sh.selected == i ) )
                            sh.selected = i;
                    }
                } gui.end_group_box( );
                gui.row_spacing = saved_spacing;
                gui.box_pad_y = saved_padding;

                gui.end_grid( );
                break;
            }
            }
            gui.search_scope_end();
            };
            draw_tab(gui.m_tab);

            EndChild( );

            // Register real rows in unvisited tabs. Hidden children skip input and rendering;
            // row registration happens before SkipItems in the shared widget implementations.
            if (gui.search_index_pass()) {
                const ImVec2 saved_cursor = window->DC.CursorPos;
                const ImVec2 saved_cursor_max = window->DC.CursorMaxPos;
                ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0.f);
                ImGui::BeginDisabled();
                const int search_tabs[] = { 0, 1 };
                for (int tab : search_tabs) {
                    if (tab == gui.m_tab)
                        continue;
                    ImGui::PushID(tab);
                    ImGui::SetCursorScreenPos(window->Pos - ImVec2(10000.f, 10000.f));
                    ImGui::BeginChild("##search_index", ImVec2(size.x - 200.f, size.y - 91.f), false,
                        ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings);
                    draw_tab(tab);
                    ImGui::EndChild();
                    ImGui::PopID();
                }
                ImGui::EndDisabled();
                ImGui::PopStyleVar();
                window->DC.CursorPos = saved_cursor;
                window->DC.CursorMaxPos = saved_cursor_max;
            }

            PopStyleVar( 2 );

            // Menu background darkening on popup open has been disabled as requested
            focus_anim = 0.f;
            gui_pos = window->Pos;
            gui_size = window->Size;

            // Grab only on empty space (no widget under the cursor). NoPopupHierarchy: popups
            // opened from inside the menu count as its "children" by default, so grabbing a
            // popup's empty space used to drag the whole menu - the popup drags itself instead.
            if ( !menu_dragging && ImGui::IsMouseClicked( 0 ) && !ImGui::IsAnyItemHovered( ) &&
                 ImGui::IsWindowHovered( ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_NoPopupHierarchy ) ) {
                menu_dragging = true;
                ::GetCursorPos( &menu_drag_cursor );
            }

        } ImGui::End( );

        PopStyleVar( );

        // The menu fills the whole borderless host, so dragging it moves the real window.
        // Tracked in screen coordinates so the window follows the pointer without jitter.
        if ( menu_dragging ) {
            if ( io.MouseDown[ 0 ] ) {
                POINT cursor_pos{};
                ::GetCursorPos( &cursor_pos );
                RECT window_rect{};
                ::GetWindowRect( hwnd, &window_rect );
                ::SetWindowPos( hwnd, nullptr,
                    window_rect.left + ( cursor_pos.x - menu_drag_cursor.x ),
                    window_rect.top  + ( cursor_pos.y - menu_drag_cursor.y ),
                    0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE );
                menu_drag_cursor = cursor_pos;
            } else {
                menu_dragging = false;
            }
        }

        // Its own top-level window, submitted after the menu so it floats above it.
        gui.spotify_widget_draw( );

        } // g_logged_in

        // Rendering
        DrawNotifications();
        ImGui::EndFrame();
        ImGui::Render();

        const float clear_with_alpha[4] = { clear_color.x * clear_color.w, clear_color.y * clear_color.w,
                                            clear_color.z * clear_color.w, clear_color.w };
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clear_with_alpha);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        g_pSwapChain->Present(1, 0); // vsync
    }

    spotify::stop();
    gifbg::stop();
    blur::shutdown();
    shader_bg::shutdown();
    if (avatar) { avatar->Release(); avatar = nullptr; }
    if (bg) { bg->Release(); bg = nullptr; }
    g_wic.Reset();
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    ::DestroyWindow(hwnd);
    ::UnregisterClassW(wc.lpszClassName, wc.hInstance);

    return 0;
}

// Windows-subsystem entry point: the app is built as a GUI application, so launching it never
// opens a console window. (HideConsole is a safety net for builds started from an existing one.)
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    if (HWND console = ::GetConsoleWindow())
        ::ShowWindow(console, SW_HIDE);
    return RunApplication();
}

// Helper functions

bool CreateDeviceD3D(HWND hWnd)
{
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;  // taken from the window
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    // The blur copies straight out of the back buffer, so it has to be usable as a texture too.
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT | DXGI_USAGE_SHADER_INPUT;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    sd.OutputWindow = hWnd;

    const UINT flags = 0;
    const D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
    D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;

    HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
        levels, (UINT)IM_ARRAYSIZE(levels), D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice,
        &level, &g_pd3dDeviceContext);
    if (hr == DXGI_ERROR_UNSUPPORTED) // no hardware device: fall back to WARP
        hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, flags,
            levels, (UINT)IM_ARRAYSIZE(levels), D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice,
            &level, &g_pd3dDeviceContext);
    if (FAILED(hr))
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
    ID3D11Texture2D* back = nullptr;
    if (SUCCEEDED(g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&back))) && back)
    {
        g_pd3dDevice->CreateRenderTargetView(back, nullptr, &g_mainRenderTargetView);
        back->Release();
    }
}

void CleanupRenderTarget()
{
    if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = nullptr; }
}

// Forward declare message handler from imgui_impl_win32.cpp
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM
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
//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM//   DEV 1 N ONLY MARCO XITERZZ ON TOPP BABYY
//https://discord.gg/tph2hQzaM
