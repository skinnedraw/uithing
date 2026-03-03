#pragma once
#include <Windows.h>
#include <d3d11.h>
#include <memory>
#include <vector>
#include <string>

// Forward declarations
struct ID3D11Device;
struct ID3D11DeviceContext;
struct IDXGISwapChain;
struct ID3D11RenderTargetView;
struct ImFont;

class render_t
{
public:
    render_t();
    ~render_t();

    bool create_window();
    bool create_device();
    bool create_imgui();

    void destroy_window();
    void destroy_device();
    void destroy_imgui();

    void start_render();
    void end_render();
    void render_menu();

    bool running = true;

    // Public so wnd_proc can access it
    struct detail_t
    {
        WNDCLASSEXA window_class{};
        HWND window = nullptr;
        ID3D11Device* device = nullptr;
        ID3D11DeviceContext* device_context = nullptr;
        IDXGISwapChain* swap_chain = nullptr;
        ID3D11RenderTargetView* render_target_view = nullptr;
        UINT resize_width = 0;
        UINT resize_height = 0;
        bool swap_chain_occluded = false;
    };

    std::unique_ptr<detail_t> detail;

private:
    // Fonts
    ImFont* default_font = nullptr;
    ImFont* bold_font = nullptr;

    // Menu state
    int current_tab = 0;
    std::vector<std::string> tab_names = { "Aimbot", "Visuals", "Movement", "Misc", "Style" };

    // Menu rendering functions
    void render_tab_bar();
    void render_aimbot_tab();
    void render_visuals_tab();
    void render_movement_tab();
    void render_misc_tab();
    void render_style_tab();

    // Helper functions
    void apply_theme();
    void create_render_target();
    void cleanup_render_target();
};

// Global instance
inline std::unique_ptr<render_t> render = std::make_unique<render_t>();