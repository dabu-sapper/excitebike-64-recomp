#include <SDL.h>
#include <vector>
#include <array>
#include "hle/rt64_application.h"

static void noInterrupt() {}

extern "C" __attribute__((visibility("default"))) int SDL_main(int, char**) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) return 1;
    SDL_Window* window = SDL_CreateWindow("EB64 RT64 startup probe",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 640, 480,
        SDL_WINDOW_VULKAN | SDL_WINDOW_FULLSCREEN_DESKTOP);
    if (!window) { SDL_Quit(); return 2; }

    // Synthetic N64 memory, not ROM data. Keep it alive until RT64 stops.
    std::vector<uint8_t> ram(8 * 1024 * 1024);
    std::array<uint8_t, 4096> header{}, dmem{}, imem{};
    std::array<uint32_t, 23> regs{};
    RT64::Application::Core core{};
    core.window = window;
    core.HEADER = header.data();
    core.RDRAM = ram.data();
    core.DMEM = dmem.data();
    core.IMEM = imem.data();
    core.MI_INTR_REG = &regs[0];
    core.DPC_START_REG = &regs[1];
    core.DPC_END_REG = &regs[2];
    core.DPC_CURRENT_REG = &regs[3];
    core.DPC_STATUS_REG = &regs[4];
    core.DPC_CLOCK_REG = &regs[5];
    core.DPC_BUFBUSY_REG = &regs[6];
    core.DPC_PIPEBUSY_REG = &regs[7];
    core.DPC_TMEM_REG = &regs[8];
    core.VI_STATUS_REG = &regs[9];
    core.VI_ORIGIN_REG = &regs[10];
    core.VI_WIDTH_REG = &regs[11];
    core.VI_INTR_REG = &regs[12];
    core.VI_V_CURRENT_LINE_REG = &regs[13];
    core.VI_TIMING_REG = &regs[14];
    core.VI_V_SYNC_REG = &regs[15];
    core.VI_H_SYNC_REG = &regs[16];
    core.VI_LEAP_REG = &regs[17];
    core.VI_H_START_REG = &regs[18];
    core.VI_V_START_REG = &regs[19];
    core.VI_V_BURST_REG = &regs[20];
    core.VI_X_SCALE_REG = &regs[21];
    core.VI_Y_SCALE_REG = &regs[22];
    core.checkInterrupts = noInterrupt;
    RT64::ApplicationConfiguration config{};
    config.detectDataPath = false;
    config.useConfigurationFile = false;
    int result = 0;
    {
        RT64::Application app(core, config);
        app.userConfig.graphicsAPI = RT64::UserConfiguration::GraphicsAPI::Vulkan;
        SDL_Log("EB64 starting full RT64 setup");
        auto status = app.setup(SDL_ThreadID());
        if (status == RT64::Application::SetupResult::Success) {
            SDL_Log("EB64 RT64 setup returned Success");
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "RT64 startup probe",
                "RT64 setup succeeded. No game ROM loaded.", window);
        } else {
            char message[128];
            SDL_snprintf(message, sizeof(message), "RT64 setup failed: code %d", static_cast<int>(status));
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "RT64 startup probe", message, window);
            result = 3;
        }
        app.end();
    }
    SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
