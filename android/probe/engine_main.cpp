#include <SDL.h>
#include "plume_vulkan.h"

using namespace plume;

// Render one frame, then keep the window alive until Back or quit.
// A single frame avoids reusing presentation semaphores across frames.
static bool renderProbe(SDL_Window* window) {
    VulkanInterface renderer(window);
    if (!renderer.isValid()) return false;
    auto device = renderer.createDevice("");
    if (!device) return false;
    SDL_Log("EB64 Vulkan device created");
    auto queue = device->createCommandQueue(RenderCommandListType::DIRECT);
    if (!queue) return false;
    auto swap = queue->createSwapChain(RenderSwapChainDesc(window, RenderFormat::B8G8R8A8_UNORM, 3));
    if (!swap || swap->isEmpty()) return false;
    auto acquire = device->createCommandSemaphore();
    auto complete = device->createCommandSemaphore();
    auto fence = device->createCommandFence();
    auto cmd = queue->createCommandList();
    if (!acquire || !complete || !fence || !cmd) return false;
    uint32_t index = 0;
    if (!swap->acquireTexture(acquire.get(), &index)) return false;
    auto* texture = swap->getTexture(index);
    const RenderTexture* attachment = texture;
    auto framebuffer = device->createFramebuffer(RenderFramebufferDesc(&attachment, 1));
    if (!framebuffer) return false;
    cmd->begin();
    cmd->barriers(RenderBarrierStage::GRAPHICS, RenderTextureBarrier(texture, RenderTextureLayout::COLOR_WRITE));
    cmd->setFramebuffer(framebuffer.get());
    cmd->clearColor(0, RenderColor(0.05f, 0.65f, 0.25f, 1.0f));
    cmd->barriers(RenderBarrierStage::ALL, RenderTextureBarrier(texture, RenderTextureLayout::PRESENT));
    cmd->end();
    const RenderCommandList* list = cmd.get();
    RenderCommandSemaphore* wait = acquire.get();
    RenderCommandSemaphore* signal = complete.get();
    queue->executeCommandLists(&list, 1, &wait, 1, &signal, 1, fence.get());
    const bool presented = swap->present(index, &signal, 1);
    queue->waitForCommandFence(fence.get());
    vkDeviceWaitIdle(static_cast<VulkanDevice*>(device.get())->vk);
    if (!presented) return false;
    SDL_Log("EB64 Vulkan green frame presented");
    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT || event.type == SDL_APP_WILLENTERBACKGROUND ||
                (event.type == SDL_KEYDOWN && (event.key.keysym.sym == SDLK_ESCAPE || event.key.keysym.sym == SDLK_AC_BACK))) running = false;
        }
        SDL_Delay(16);
    }
    return true;
}

extern "C" __attribute__((visibility("default"))) int SDL_main(int, char**) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) return 1;
    SDL_Window* window = SDL_CreateWindow("EB64 Vulkan probe", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 640, 480, SDL_WINDOW_VULKAN | SDL_WINDOW_FULLSCREEN_DESKTOP);
    bool ok = window && renderProbe(window);
    if (!ok) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "EB64 Vulkan probe failed: %s", SDL_GetError());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Vulkan probe", "Vulkan test failed. See Android logcat for EB64 messages.", window);
    }
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return ok ? 0 : 2;
}
