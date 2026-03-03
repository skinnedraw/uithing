#pragma once
#include <Windows.h>

namespace settings
{
    // Theme colors
    namespace theme
    {
        inline float accent[3] = { 50.0f / 255.0f, 94.0f / 255.0f, 252.0f / 255.0f };
        inline float window[3] = { 24.0f / 255.0f, 25.0f / 255.0f, 28.0f / 255.0f };
        inline float child[3] = { 11.0f / 255.0f, 11.0f / 255.0f, 13.0f / 255.0f };
        inline float outline[3] = { 0.0f, 0.0f, 0.0f };
        inline float text_title[3] = { 107.0f / 255.0f, 107.0f / 255.0f, 108.0f / 255.0f };
        inline float text[3] = { 156.0f / 255.0f, 156.0f / 255.0f, 157.0f / 255.0f };
        inline float inline_color[3] = { 39.0f / 255.0f, 39.0f / 255.0f, 39.0f / 255.0f };
        inline bool menu_glow = false;
        inline float glow_amount = 30.0f;
    }

    // Visual ESP settings
    namespace visuals
    {
        inline bool enabled = false;
        inline bool box = false;
        inline float box_color[4]{ 1.f, 1.f, 1.f, 1.f };
        inline bool box_glow = false;
        inline float box_glow_color[4]{ 1.f, 1.f, 1.f, 1.f };
        inline bool name = false;
        inline float name_color[4]{ 1.f, 1.f, 1.f, 1.f };
        inline bool distance = false;
        inline float distance_color[4]{ 1.f, 1.f, 1.f, 1.f };
        inline bool tool = false;
        inline float tool_color[4]{ 1.f, 1.f, 1.f, 1.f };
        inline bool health_bar = false;
        inline float health_bar_color[4]{ 1.f, 1.f, 1.f, 1.f };
        inline bool tracers = false;
        inline float tracers_color[4]{ 1.f, 1.f, 1.f, 1.f };
        inline bool skeleton = false;
        inline float skeleton_color[4]{ 1.f, 1.f, 1.f, 1.f };
        inline int font = 0; // 0 = Default, 1 = Custom
        inline bool use_display_name = false;
    }

    // Aimbot settings
    namespace aimbot
    {
        inline bool enabled = false;
        inline int aim_type = 0;  // 0 = Mouse, 1 = Memory, 2 = Silent
        inline int hitbox = 0;  // 0 = Head, 1 = HumanoidRootPart
        inline bool prediction = false;
        inline float prediction_x = 1.0f;
        inline float prediction_y = 1.0f;
        inline bool enable_fov = false;
        inline int fov = 60;
        inline bool draw_fov = false;
        inline float fov_color[3]{ 1.f, 1.f, 1.f };
        inline bool fill_fov = false;
        inline float fill_fov_color[4]{ 1.f, 1.f, 1.f, 0.3f };
        inline bool smoothing = false;
        inline float smoothing_value = 0.1f;
    }

    // Movement settings
    namespace movement
    {
        inline bool fly = false;
        inline float fly_speed = 1.0f;
        inline bool cframe_speed = false;
        inline float cframe_speed_value = 1.0f;
        inline bool infinite_jump = false;
        inline bool custom_jump_power = false;
        inline float custom_jump_power_value = 50.0f;
    }

    // Misc settings
    namespace misc
    {
        inline bool menu_open = true;
        inline int menu_key = VK_INSERT;
    }
}