#define IMGUI_DEFINE_MATH_OPERATORS
#include "render.h"
#include "../settings.h"
#include "../../ext/imgui/vendors/Dear ImGui/imgui.h"
#include "../../ext/imgui/vendors/Dear ImGui/imgui_internal.h"
#include "../../ext/imgui/vendors/Dear ImGui/backends/imgui_impl_dx11.h"
#include "../../ext/imgui/vendors/Dear ImGui/backends/imgui_impl_win32.h"
#include <dwmapi.h>
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dwmapi.lib")

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam))
        return true;

    switch (msg)
    {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED)
            return 0;
        if (render->detail)
        {
            render->detail->resize_width = (UINT)LOWORD(lParam);
            render->detail->resize_height = (UINT)HIWORD(lParam);
        }
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU)
            return 0;
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

render_t::render_t()
{
    detail = std::make_unique<detail_t>();
}

render_t::~render_t()
{
    destroy_imgui();
    destroy_device();
    destroy_window();
}

void render_t::create_render_target()
{
    ID3D11Texture2D* back_buffer = nullptr;
    detail->swap_chain->GetBuffer(0, IID_PPV_ARGS(&back_buffer));
    if (back_buffer)
    {
        detail->device->CreateRenderTargetView(back_buffer, nullptr, &detail->render_target_view);
        back_buffer->Release();
    }
}

void render_t::cleanup_render_target()
{
    if (detail->render_target_view)
    {
        detail->render_target_view->Release();
        detail->render_target_view = nullptr;
    }
}

bool render_t::create_window()
{
    detail->window_class.cbSize = sizeof(detail->window_class);
    detail->window_class.style = CS_CLASSDC;
    detail->window_class.lpszClassName = "HaikuWindow";
    detail->window_class.hInstance = GetModuleHandleA(0);
    detail->window_class.lpfnWndProc = wnd_proc;

    RegisterClassExA(&detail->window_class);

    detail->window = CreateWindowExA(
        WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOOLWINDOW,
        detail->window_class.lpszClassName,
        "Haiku",
        WS_POPUP,
        0, 0,
        GetSystemMetrics(SM_CXSCREEN),
        GetSystemMetrics(SM_CYSCREEN),
        nullptr, nullptr,
        detail->window_class.hInstance,
        nullptr
    );

    if (!detail->window)
        return false;

    SetLayeredWindowAttributes(detail->window, RGB(0, 0, 0), 255, LWA_ALPHA);

    MARGINS margins = { -1, -1, -1, -1 };
    DwmExtendFrameIntoClientArea(detail->window, &margins);

    ShowWindow(detail->window, SW_SHOW);
    UpdateWindow(detail->window);

    return true;
}

bool render_t::create_device()
{
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = detail->window;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    D3D_FEATURE_LEVEL feature_level;
    D3D_FEATURE_LEVEL feature_levels[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };

    HRESULT res = D3D11CreateDeviceAndSwapChain(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        0,
        feature_levels,
        2,
        D3D11_SDK_VERSION,
        &sd,
        &detail->swap_chain,
        &detail->device,
        &feature_level,
        &detail->device_context
    );

    if (res == DXGI_ERROR_UNSUPPORTED)
    {
        res = D3D11CreateDeviceAndSwapChain(
            nullptr,
            D3D_DRIVER_TYPE_WARP,
            nullptr,
            0,
            feature_levels,
            2,
            D3D11_SDK_VERSION,
            &sd,
            &detail->swap_chain,
            &detail->device,
            &feature_level,
            &detail->device_context
        );
    }

    if (res != S_OK)
        return false;

    create_render_target();
    return true;
}

bool render_t::create_imgui()
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;

    apply_theme();

    // Load fonts
    default_font = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\tahoma.ttf", 13.0f);
    bold_font = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\tahomabd.ttf", 13.0f);

    if (!ImGui_ImplWin32_Init(detail->window))
        return false;

    if (!ImGui_ImplDX11_Init(detail->device, detail->device_context))
        return false;

    return true;
}

void render_t::destroy_window()
{
    if (detail->window)
    {
        DestroyWindow(detail->window);
        UnregisterClassA(detail->window_class.lpszClassName, detail->window_class.hInstance);
    }
}

void render_t::destroy_device()
{
    cleanup_render_target();
    if (detail->swap_chain) detail->swap_chain->Release();
    if (detail->device_context) detail->device_context->Release();
    if (detail->device) detail->device->Release();
}

void render_t::destroy_imgui()
{
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
}

void render_t::apply_theme()
{
    ImGuiStyle& style = ImGui::GetStyle();

    // Colors from settings
    ImVec4 accent_color = ImVec4(settings::theme::accent[0], settings::theme::accent[1], settings::theme::accent[2], 1.0f);
    ImVec4 window_color = ImVec4(settings::theme::window[0], settings::theme::window[1], settings::theme::window[2], 1.0f);
    ImVec4 child_color = ImVec4(settings::theme::child[0], settings::theme::child[1], settings::theme::child[2], 1.0f);
    ImVec4 outline_color = ImVec4(settings::theme::outline[0], settings::theme::outline[1], settings::theme::outline[2], 1.0f);
    ImVec4 text_title_color = ImVec4(settings::theme::text_title[0], settings::theme::text_title[1], settings::theme::text_title[2], 1.0f);
    ImVec4 text_color = ImVec4(settings::theme::text[0], settings::theme::text[1], settings::theme::text[2], 1.0f);
    ImVec4 inline_color = ImVec4(settings::theme::inline_color[0], settings::theme::inline_color[1], settings::theme::inline_color[2], 1.0f);

    // Apply style
    style.ScrollbarSize = 0.0f;
    style.WindowPadding = ImVec2(6, 6);
    style.FramePadding = ImVec2(6, 3);
    style.WindowBorderSize = 1.0f;
    style.FrameRounding = 3.0f;
    style.WindowRounding = 4.0f;

    style.Colors[ImGuiCol_WindowBg] = window_color;
    style.Colors[ImGuiCol_ChildBg] = child_color;
    style.Colors[ImGuiCol_PopupBg] = window_color;
    style.Colors[ImGuiCol_Border] = outline_color;
    style.Colors[ImGuiCol_Text] = text_color;
    style.Colors[ImGuiCol_CheckMark] = accent_color;
    style.Colors[ImGuiCol_Button] = child_color;
    style.Colors[ImGuiCol_ButtonHovered] = inline_color;
    style.Colors[ImGuiCol_ButtonActive] = outline_color;
    style.Colors[ImGuiCol_FrameBg] = child_color;
    style.Colors[ImGuiCol_FrameBgHovered] = inline_color;
    style.Colors[ImGuiCol_FrameBgActive] = outline_color;
    style.Colors[ImGuiCol_SliderGrab] = accent_color;
    style.Colors[ImGuiCol_SliderGrabActive] = accent_color;
    style.Colors[ImGuiCol_Header] = child_color;
    style.Colors[ImGuiCol_HeaderHovered] = inline_color;
    style.Colors[ImGuiCol_HeaderActive] = outline_color;
}

void render_t::start_render()
{
    MSG msg;
    while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    // Handle resize
    if (detail->resize_width != 0 && detail->resize_height != 0)
    {
        cleanup_render_target();
        detail->swap_chain->ResizeBuffers(0, detail->resize_width, detail->resize_height, DXGI_FORMAT_UNKNOWN, 0);
        detail->resize_width = detail->resize_height = 0;
        create_render_target();
    }

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    // Toggle menu
    if (GetAsyncKeyState(settings::misc::menu_key) & 1)
        running = !running;
}

void render_t::end_render()
{
    ImGui::Render();

    float clear_color[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    detail->device_context->OMSetRenderTargets(1, &detail->render_target_view, nullptr);
    detail->device_context->ClearRenderTargetView(detail->render_target_view, clear_color);

    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    HRESULT hr = detail->swap_chain->Present(0, 0);
    detail->swap_chain_occluded = (hr == DXGI_STATUS_OCCLUDED);
}
// THIS IS PART 2 - APPEND TO PART 1

void render_t::render_menu()
{
    ImGuiIO& io = ImGui::GetIO();
    ImGuiStyle& style = ImGui::GetStyle();

    // Color helpers
    ImVec4 accent_color = ImVec4(settings::theme::accent[0], settings::theme::accent[1], settings::theme::accent[2], 1.0f);
    ImVec4 window_color = ImVec4(settings::theme::window[0], settings::theme::window[1], settings::theme::window[2], 1.0f);
    ImVec4 child_color = ImVec4(settings::theme::child[0], settings::theme::child[1], settings::theme::child[2], 1.0f);
    ImVec4 outline_color = ImVec4(settings::theme::outline[0], settings::theme::outline[1], settings::theme::outline[2], 1.0f);
    ImVec4 text_title_color = ImVec4(settings::theme::text_title[0], settings::theme::text_title[1], settings::theme::text_title[2], 1.0f);
    ImVec4 inline_color = ImVec4(settings::theme::inline_color[0], settings::theme::inline_color[1], settings::theme::inline_color[2], 1.0f);

    ImGui::SetNextWindowSize(ImVec2(650, 450), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(io.DisplaySize * 0.5f, ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));

    ImGui::Begin("Haiku", &running, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar);

    ImVec2 window_pos = ImGui::GetWindowPos();
    ImVec2 window_size = ImGui::GetWindowSize();
    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    // Draw header background
    draw_list->AddRectFilledMultiColor(
        window_pos,
        ImVec2(window_pos.x + window_size.x, window_pos.y + 25),
        ImGui::ColorConvertFloat4ToU32(child_color),
        ImGui::ColorConvertFloat4ToU32(child_color),
        ImGui::ColorConvertFloat4ToU32(window_color),
        ImGui::ColorConvertFloat4ToU32(window_color)
    );

    // Draw border
    draw_list->AddRect(
        ImVec2(window_pos.x + 1, window_pos.y + 1),
        ImVec2(window_pos.x + window_size.x - 1, window_pos.y + window_size.y - 1),
        ImGui::ColorConvertFloat4ToU32(accent_color)
    );

    // Draw glow if enabled
    if (settings::theme::menu_glow)
    {
        ImGui::GetBackgroundDrawList()->AddShadowRect(
            ImVec2(window_pos.x + 1, window_pos.y + 1),
            ImVec2(window_pos.x + window_size.x - 1, window_pos.y + window_size.y - 1),
            ImGui::ColorConvertFloat4ToU32(accent_color),
            settings::theme::glow_amount,
            ImVec2(0, 0)
        );
    }

    // Title
    ImGui::SetCursorPosX(6);
    ImGui::TextColored(accent_color, "Haiku");

    // Close button
    ImGui::SameLine(window_size.x - 20);
    if (ImGui::Button("X", ImVec2(15, 15)))
        running = false;

    // Tab bar with border
    ImGui::PushStyleColor(ImGuiCol_Border, inline_color);
    ImGui::BeginChild("##outer_border", ImGui::GetContentRegionAvail(), true, ImGuiWindowFlags_NoScrollbar);
    draw_list->AddRect(
        ImVec2(ImGui::GetWindowPos().x + 1, ImGui::GetWindowPos().y + 1),
        ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowSize().x - 1, ImGui::GetWindowPos().y + ImGui::GetWindowSize().y - 1),
        ImGui::ColorConvertFloat4ToU32(outline_color)
    );

    ImGui::PushStyleColor(ImGuiCol_ChildBg, window_color);
    ImGui::PushStyleColor(ImGuiCol_Border, outline_color);
    ImGui::BeginChild("##middle_border", ImGui::GetContentRegionAvail(), true, ImGuiWindowFlags_NoScrollbar);
    draw_list->AddRect(
        ImVec2(ImGui::GetWindowPos().x + 1, ImGui::GetWindowPos().y + 1),
        ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowSize().x - 1, ImGui::GetWindowPos().y + ImGui::GetWindowSize().y - 1),
        ImGui::ColorConvertFloat4ToU32(inline_color)
    );

    // Render tabs
    render_tab_bar();

    // Render content based on selected tab
    ImGui::PopStyleColor(2);

    ImGui::EndChild();
    ImGui::EndChild();
    ImGui::PopStyleColor();

    ImGui::End();
}

void render_t::render_tab_bar()
{
    ImGuiStyle& style = ImGui::GetStyle();

    ImVec4 accent_color = ImVec4(settings::theme::accent[0], settings::theme::accent[1], settings::theme::accent[2], 1.0f);
    ImVec4 window_color = ImVec4(settings::theme::window[0], settings::theme::window[1], settings::theme::window[2], 1.0f);
    ImVec4 child_color = ImVec4(settings::theme::child[0], settings::theme::child[1], settings::theme::child[2], 1.0f);
    ImVec4 text_title_color = ImVec4(settings::theme::text_title[0], settings::theme::text_title[1], settings::theme::text_title[2], 1.0f);
    ImVec4 inline_color = ImVec4(settings::theme::inline_color[0], settings::theme::inline_color[1], settings::theme::inline_color[2], 1.0f);

    float total_width = ImGui::GetWindowSize().x;
    float tab_count = (float)tab_names.size();
    float spacing = 4.0f;
    float button_width = (total_width - spacing * (tab_count - 1)) / tab_count;

    for (size_t i = 0; i < tab_names.size(); i++)
    {
        if (i == 0)
            ImGui::SetCursorPos(ImVec2(2, 2));

        ImVec4 darker = window_color;
        darker.x = (darker.x - 0.04f < 0.0f) ? 0.0f : darker.x - 0.04f;
        darker.y = (darker.y - 0.04f < 0.0f) ? 0.0f : darker.y - 0.04f;
        darker.z = (darker.z - 0.04f < 0.0f) ? 0.0f : darker.z - 0.04f;

        if (current_tab == i)
        {
            ImGui::PushStyleColor(ImGuiCol_Button, ImGui::ColorConvertFloat4ToU32(darker));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::ColorConvertFloat4ToU32(window_color));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImGui::ColorConvertFloat4ToU32(darker));
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertFloat4ToU32(accent_color));
        }
        else
        {
            ImGui::PushStyleColor(ImGuiCol_Button, ImGui::ColorConvertFloat4ToU32(window_color));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::ColorConvertFloat4ToU32(child_color));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImGui::ColorConvertFloat4ToU32(darker));
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertFloat4ToU32(text_title_color));
        }

        if (ImGui::Button(tab_names[i].c_str(), ImVec2(button_width - 1, 20)))
            current_tab = i;

        ImGui::PopStyleColor(4);

        if (i < tab_names.size() - 1)
            ImGui::SameLine(0.0f, spacing);
    }

    // Render tab content
    ImGui::PushStyleColor(ImGuiCol_ChildBg, window_color);
    ImGui::BeginChild("##tab_content", ImGui::GetContentRegionAvail(), false, ImGuiWindowFlags_NoScrollbar);

    switch (current_tab)
    {
    case 0: render_aimbot_tab(); break;
    case 1: render_visuals_tab(); break;
    case 2: render_movement_tab(); break;
    case 3: render_misc_tab(); break;
    case 4: render_style_tab(); break;
    }

    ImGui::EndChild();
    ImGui::PopStyleColor();
}
// THIS IS PART 3 - APPEND TO PART 2

void render_t::render_aimbot_tab()
{
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4 accent_color = ImVec4(settings::theme::accent[0], settings::theme::accent[1], settings::theme::accent[2], 1.0f);
    ImVec4 child_color = ImVec4(settings::theme::child[0], settings::theme::child[1], settings::theme::child[2], 1.0f);
    ImVec4 outline_color = ImVec4(settings::theme::outline[0], settings::theme::outline[1], settings::theme::outline[2], 1.0f);
    ImVec4 inline_color = ImVec4(settings::theme::inline_color[0], settings::theme::inline_color[1], settings::theme::inline_color[2], 1.0f);
    ImVec4 text_title_color = ImVec4(settings::theme::text_title[0], settings::theme::text_title[1], settings::theme::text_title[2], 1.0f);

    float column_width = (ImGui::GetContentRegionAvail().x - style.ItemSpacing.x) / 2.0f;

    // Left column
    ImGui::BeginChild("##aimbot_left", ImVec2(column_width, 0), false);
    {
        ImGui::PushStyleColor(ImGuiCol_ChildBg, child_color);
        ImGui::PushStyleColor(ImGuiCol_Border, inline_color);
        ImGui::BeginChild("##aimbot_settings", ImVec2(0, 200), true);
        {
            ImGui::GetWindowDrawList()->AddRect(
                ImVec2(ImGui::GetWindowPos().x + 1, ImGui::GetWindowPos().y + 1),
                ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowSize().x - 1, ImGui::GetWindowPos().y + ImGui::GetWindowSize().y - 1),
                ImGui::ColorConvertFloat4ToU32(outline_color)
            );
            ImGui::GetWindowDrawList()->AddLine(
                ImVec2(ImGui::GetWindowPos().x + 2, ImGui::GetWindowPos().y + 2),
                ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowSize().x - 2, ImGui::GetWindowPos().y + 2),
                ImGui::ColorConvertFloat4ToU32(accent_color)
            );

            ImGui::TextColored(text_title_color, "Aimbot");

            ImGui::Checkbox("Enabled", &settings::aimbot::enabled);

            const char* aim_types[] = { "Mouse", "Memory", "Silent" };
            ImGui::Text("Aim Type");
            ImGui::Combo("##aim_type", &settings::aimbot::aim_type, aim_types, IM_ARRAYSIZE(aim_types));

            const char* hitboxes[] = { "Head", "HumanoidRootPart" };
            ImGui::Text("Hitbox");
            ImGui::Combo("##hitbox", &settings::aimbot::hitbox, hitboxes, IM_ARRAYSIZE(hitboxes));

            ImGui::Checkbox("Smoothing", &settings::aimbot::smoothing);
            if (settings::aimbot::smoothing)
            {
                ImGui::SliderFloat("##smoothing_value", &settings::aimbot::smoothing_value, 0.1f, 1.0f, "%.2f");
            }
        }
        ImGui::EndChild();
        ImGui::PopStyleColor(2);
    }
    ImGui::EndChild();

    ImGui::SameLine();

    // Right column
    ImGui::BeginChild("##aimbot_right", ImVec2(column_width, 0), false);
    {
        ImGui::PushStyleColor(ImGuiCol_ChildBg, child_color);
        ImGui::PushStyleColor(ImGuiCol_Border, inline_color);
        ImGui::BeginChild("##fov_settings", ImVec2(0, 200), true);
        {
            ImGui::GetWindowDrawList()->AddRect(
                ImVec2(ImGui::GetWindowPos().x + 1, ImGui::GetWindowPos().y + 1),
                ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowSize().x - 1, ImGui::GetWindowPos().y + ImGui::GetWindowSize().y - 1),
                ImGui::ColorConvertFloat4ToU32(outline_color)
            );
            ImGui::GetWindowDrawList()->AddLine(
                ImVec2(ImGui::GetWindowPos().x + 2, ImGui::GetWindowPos().y + 2),
                ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowSize().x - 2, ImGui::GetWindowPos().y + 2),
                ImGui::ColorConvertFloat4ToU32(accent_color)
            );

            ImGui::TextColored(text_title_color, "FOV Settings");

            ImGui::Checkbox("Enable FOV", &settings::aimbot::enable_fov);
            if (settings::aimbot::enable_fov)
            {
                ImGui::SliderInt("##fov", &settings::aimbot::fov, 10, 1000);
            }

            ImGui::Checkbox("Draw FOV", &settings::aimbot::draw_fov);
            ImGui::SameLine();
            ImGui::ColorEdit3("##fov_color", settings::aimbot::fov_color, ImGuiColorEditFlags_NoInputs);

            ImGui::Checkbox("Fill FOV", &settings::aimbot::fill_fov);
            ImGui::SameLine();
            ImGui::ColorEdit4("##fill_fov_color", settings::aimbot::fill_fov_color, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
        }
        ImGui::EndChild();
        ImGui::PopStyleColor(2);
    }
    ImGui::EndChild();
}

void render_t::render_visuals_tab()
{
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4 accent_color = ImVec4(settings::theme::accent[0], settings::theme::accent[1], settings::theme::accent[2], 1.0f);
    ImVec4 child_color = ImVec4(settings::theme::child[0], settings::theme::child[1], settings::theme::child[2], 1.0f);
    ImVec4 outline_color = ImVec4(settings::theme::outline[0], settings::theme::outline[1], settings::theme::outline[2], 1.0f);
    ImVec4 inline_color = ImVec4(settings::theme::inline_color[0], settings::theme::inline_color[1], settings::theme::inline_color[2], 1.0f);
    ImVec4 text_title_color = ImVec4(settings::theme::text_title[0], settings::theme::text_title[1], settings::theme::text_title[2], 1.0f);

    float column_width = (ImGui::GetContentRegionAvail().x - style.ItemSpacing.x) / 2.0f;

    // Left column
    ImGui::BeginChild("##visuals_left", ImVec2(column_width, 0), false);
    {
        ImGui::PushStyleColor(ImGuiCol_ChildBg, child_color);
        ImGui::PushStyleColor(ImGuiCol_Border, inline_color);
        ImGui::BeginChild("##esp_settings", ImVec2(0, 0), true);
        {
            ImGui::GetWindowDrawList()->AddRect(
                ImVec2(ImGui::GetWindowPos().x + 1, ImGui::GetWindowPos().y + 1),
                ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowSize().x - 1, ImGui::GetWindowPos().y + ImGui::GetWindowSize().y - 1),
                ImGui::ColorConvertFloat4ToU32(outline_color)
            );
            ImGui::GetWindowDrawList()->AddLine(
                ImVec2(ImGui::GetWindowPos().x + 2, ImGui::GetWindowPos().y + 2),
                ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowSize().x - 2, ImGui::GetWindowPos().y + 2),
                ImGui::ColorConvertFloat4ToU32(accent_color)
            );

            ImGui::TextColored(text_title_color, "Player ESP");

            ImGui::Checkbox("Enabled", &settings::visuals::enabled);

            ImGui::Checkbox("Box", &settings::visuals::box);
            ImGui::SameLine();
            ImGui::ColorEdit4("##box_color", settings::visuals::box_color, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);

            ImGui::Checkbox("Box Glow", &settings::visuals::box_glow);
            ImGui::SameLine();
            ImGui::ColorEdit4("##box_glow_color", settings::visuals::box_glow_color, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);

            ImGui::Checkbox("Name", &settings::visuals::name);
            ImGui::SameLine();
            ImGui::ColorEdit4("##name_color", settings::visuals::name_color, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);

            ImGui::Checkbox("Distance", &settings::visuals::distance);
            ImGui::SameLine();
            ImGui::ColorEdit4("##distance_color", settings::visuals::distance_color, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);

            ImGui::Checkbox("Tool", &settings::visuals::tool);
            ImGui::SameLine();
            ImGui::ColorEdit4("##tool_color", settings::visuals::tool_color, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);

            ImGui::Checkbox("Health Bar", &settings::visuals::health_bar);
            ImGui::SameLine();
            ImGui::ColorEdit4("##health_bar_color", settings::visuals::health_bar_color, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);

            ImGui::Checkbox("Tracers", &settings::visuals::tracers);
            ImGui::SameLine();
            ImGui::ColorEdit4("##tracers_color", settings::visuals::tracers_color, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);

            ImGui::Checkbox("Skeleton", &settings::visuals::skeleton);
            ImGui::SameLine();
            ImGui::ColorEdit4("##skeleton_color", settings::visuals::skeleton_color, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
        }
        ImGui::EndChild();
        ImGui::PopStyleColor(2);
    }
    ImGui::EndChild();

    ImGui::SameLine();

    // Right column
    ImGui::BeginChild("##visuals_right", ImVec2(column_width, 0), false);
    {
        ImGui::PushStyleColor(ImGuiCol_ChildBg, child_color);
        ImGui::PushStyleColor(ImGuiCol_Border, inline_color);
        ImGui::BeginChild("##visual_settings", ImVec2(0, 0), true);
        {
            ImGui::GetWindowDrawList()->AddRect(
                ImVec2(ImGui::GetWindowPos().x + 1, ImGui::GetWindowPos().y + 1),
                ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowSize().x - 1, ImGui::GetWindowPos().y + ImGui::GetWindowSize().y - 1),
                ImGui::ColorConvertFloat4ToU32(outline_color)
            );
            ImGui::GetWindowDrawList()->AddLine(
                ImVec2(ImGui::GetWindowPos().x + 2, ImGui::GetWindowPos().y + 2),
                ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowSize().x - 2, ImGui::GetWindowPos().y + 2),
                ImGui::ColorConvertFloat4ToU32(accent_color)
            );

            ImGui::TextColored(text_title_color, "Visual Settings");

            ImGui::Checkbox("Use Display Name", &settings::visuals::use_display_name);

            const char* fonts[] = { "Default", "Custom" };
            ImGui::Text("Font");
            ImGui::Combo("##font", &settings::visuals::font, fonts, IM_ARRAYSIZE(fonts));
        }
        ImGui::EndChild();
        ImGui::PopStyleColor(2);
    }
    ImGui::EndChild();
}

void render_t::render_movement_tab()
{
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4 accent_color = ImVec4(settings::theme::accent[0], settings::theme::accent[1], settings::theme::accent[2], 1.0f);
    ImVec4 child_color = ImVec4(settings::theme::child[0], settings::theme::child[1], settings::theme::child[2], 1.0f);
    ImVec4 outline_color = ImVec4(settings::theme::outline[0], settings::theme::outline[1], settings::theme::outline[2], 1.0f);
    ImVec4 inline_color = ImVec4(settings::theme::inline_color[0], settings::theme::inline_color[1], settings::theme::inline_color[2], 1.0f);
    ImVec4 text_title_color = ImVec4(settings::theme::text_title[0], settings::theme::text_title[1], settings::theme::text_title[2], 1.0f);

    ImGui::PushStyleColor(ImGuiCol_ChildBg, child_color);
    ImGui::PushStyleColor(ImGuiCol_Border, inline_color);
    ImGui::BeginChild("##movement_settings", ImVec2(0, 0), true);
    {
        ImGui::GetWindowDrawList()->AddRect(
            ImVec2(ImGui::GetWindowPos().x + 1, ImGui::GetWindowPos().y + 1),
            ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowSize().x - 1, ImGui::GetWindowPos().y + ImGui::GetWindowSize().y - 1),
            ImGui::ColorConvertFloat4ToU32(outline_color)
        );
        ImGui::GetWindowDrawList()->AddLine(
            ImVec2(ImGui::GetWindowPos().x + 2, ImGui::GetWindowPos().y + 2),
            ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowSize().x - 2, ImGui::GetWindowPos().y + 2),
            ImGui::ColorConvertFloat4ToU32(accent_color)
        );

        ImGui::TextColored(text_title_color, "Movement");

        ImGui::Checkbox("Fly Hack", &settings::movement::fly);
        if (settings::movement::fly)
        {
            ImGui::SliderFloat("##fly_speed", &settings::movement::fly_speed, 1.0f, 100.0f, "Speed: %.1f");
        }

        ImGui::Checkbox("CFrame Speed", &settings::movement::cframe_speed);
        if (settings::movement::cframe_speed)
        {
            ImGui::SliderFloat("##cframe_speed", &settings::movement::cframe_speed_value, 1.0f, 100.0f, "Speed: %.1f");
        }

        ImGui::Checkbox("Infinite Jump", &settings::movement::infinite_jump);

        ImGui::Checkbox("Custom Jump Power", &settings::movement::custom_jump_power);
        if (settings::movement::custom_jump_power)
        {
            ImGui::SliderFloat("##jump_power", &settings::movement::custom_jump_power_value, 1.0f, 300.0f, "Power: %.1f");
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleColor(2);
}

void render_t::render_misc_tab()
{
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4 accent_color = ImVec4(settings::theme::accent[0], settings::theme::accent[1], settings::theme::accent[2], 1.0f);
    ImVec4 child_color = ImVec4(settings::theme::child[0], settings::theme::child[1], settings::theme::child[2], 1.0f);
    ImVec4 outline_color = ImVec4(settings::theme::outline[0], settings::theme::outline[1], settings::theme::outline[2], 1.0f);
    ImVec4 inline_color = ImVec4(settings::theme::inline_color[0], settings::theme::inline_color[1], settings::theme::inline_color[2], 1.0f);
    ImVec4 text_title_color = ImVec4(settings::theme::text_title[0], settings::theme::text_title[1], settings::theme::text_title[2], 1.0f);

    ImGui::PushStyleColor(ImGuiCol_ChildBg, child_color);
    ImGui::PushStyleColor(ImGuiCol_Border, inline_color);
    ImGui::BeginChild("##misc_settings", ImVec2(0, 0), true);
    {
        ImGui::GetWindowDrawList()->AddRect(
            ImVec2(ImGui::GetWindowPos().x + 1, ImGui::GetWindowPos().y + 1),
            ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowSize().x - 1, ImGui::GetWindowPos().y + ImGui::GetWindowSize().y - 1),
            ImGui::ColorConvertFloat4ToU32(outline_color)
        );
        ImGui::GetWindowDrawList()->AddLine(
            ImVec2(ImGui::GetWindowPos().x + 2, ImGui::GetWindowPos().y + 2),
            ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowSize().x - 2, ImGui::GetWindowPos().y + 2),
            ImGui::ColorConvertFloat4ToU32(accent_color)
        );

        ImGui::TextColored(text_title_color, "Misc");

        ImGui::Text("Menu Key: INSERT");
        ImGui::Text("Press INSERT to toggle menu");
    }
    ImGui::EndChild();
    ImGui::PopStyleColor(2);
}

void render_t::render_style_tab()
{
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4 accent_color = ImVec4(settings::theme::accent[0], settings::theme::accent[1], settings::theme::accent[2], 1.0f);
    ImVec4 child_color = ImVec4(settings::theme::child[0], settings::theme::child[1], settings::theme::child[2], 1.0f);
    ImVec4 outline_color = ImVec4(settings::theme::outline[0], settings::theme::outline[1], settings::theme::outline[2], 1.0f);
    ImVec4 inline_color = ImVec4(settings::theme::inline_color[0], settings::theme::inline_color[1], settings::theme::inline_color[2], 1.0f);
    ImVec4 text_title_color = ImVec4(settings::theme::text_title[0], settings::theme::text_title[1], settings::theme::text_title[2], 1.0f);

    ImGui::PushStyleColor(ImGuiCol_ChildBg, child_color);
    ImGui::PushStyleColor(ImGuiCol_Border, inline_color);
    ImGui::BeginChild("##style_settings", ImVec2(0, 0), true);
    {
        ImGui::GetWindowDrawList()->AddRect(
            ImVec2(ImGui::GetWindowPos().x + 1, ImGui::GetWindowPos().y + 1),
            ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowSize().x - 1, ImGui::GetWindowPos().y + ImGui::GetWindowSize().y - 1),
            ImGui::ColorConvertFloat4ToU32(outline_color)
        );
        ImGui::GetWindowDrawList()->AddLine(
            ImVec2(ImGui::GetWindowPos().x + 2, ImGui::GetWindowPos().y + 2),
            ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowSize().x - 2, ImGui::GetWindowPos().y + 2),
            ImGui::ColorConvertFloat4ToU32(accent_color)
        );

        ImGui::TextColored(text_title_color, "Theme Customization");

        ImGui::Text("Accent");
        if (ImGui::ColorEdit3("##accent", settings::theme::accent, ImGuiColorEditFlags_NoInputs))
            apply_theme();

        ImGui::Text("Window");
        if (ImGui::ColorEdit3("##window", settings::theme::window, ImGuiColorEditFlags_NoInputs))
            apply_theme();

        ImGui::Text("Child");
        if (ImGui::ColorEdit3("##child", settings::theme::child, ImGuiColorEditFlags_NoInputs))
            apply_theme();

        ImGui::Text("Outline");
        if (ImGui::ColorEdit3("##outline", settings::theme::outline, ImGuiColorEditFlags_NoInputs))
            apply_theme();

        ImGui::Text("Text Title");
        if (ImGui::ColorEdit3("##text_title", settings::theme::text_title, ImGuiColorEditFlags_NoInputs))
            apply_theme();

        ImGui::Text("Text");
        if (ImGui::ColorEdit3("##text", settings::theme::text, ImGuiColorEditFlags_NoInputs))
            apply_theme();

        ImGui::Text("Inline");
        if (ImGui::ColorEdit3("##inline", settings::theme::inline_color, ImGuiColorEditFlags_NoInputs))
            apply_theme();

        ImGui::Checkbox("Menu Glow", &settings::theme::menu_glow);
        if (settings::theme::menu_glow)
        {
            ImGui::SliderFloat("##glow_amount", &settings::theme::glow_amount, 0.0f, 100.0f, "Glow: %.1f");
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleColor(2);
}