#include <Windows.h>
#include <cstdio>
#include "render/render.h"
#include "settings.h"

int main()
{
    // Create console for debug output
    AllocConsole();
    FILE* f;
    freopen_s(&f, "CONOUT$", "w", stdout);

    printf("Haiku - Initializing...\n");

    // Create window
    if (!render->create_window())
    {
        printf("[ERROR] Failed to create window\n");
        Sleep(5000);
        return 1;
    }
    printf("[OK] Window created\n");

    // Create D3D11 device
    if (!render->create_device())
    {
        printf("[ERROR] Failed to create D3D11 device\n");
        Sleep(5000);
        return 1;
    }
    printf("[OK] D3D11 device created\n");

    // Initialize ImGui
    if (!render->create_imgui())
    {
        printf("[ERROR] Failed to initialize ImGui\n");
        Sleep(5000);
        return 1;
    }
    printf("[OK] ImGui initialized\n");

    printf("\n=================================\n");
    printf("Haiku UI - Ready\n");
    printf("Press INSERT to toggle menu\n");
    printf("=================================\n\n");

    // Main render loop
    while (true)
    {
        render->start_render();

        if (render->running)
        {
            render->render_menu();
        }

        render->end_render();
    }

    return 0;
}