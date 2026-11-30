#include <SDL.h>
#include "plume_vulkan.h"

using namespace plume;

static const char* failedStage = "SDL_CreateWindow";
static bool fail(const char* stage) {
    failedStage = stage;
    SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "EB64 failed at %s", stage);
    return false;
}

// Render one frame, then keep the window alive until Back or quit.
// A single frame avoids reusing presentation semaphores across frames.
static bool renderProbe(SDL_Window* window) {
    VulkanInterface renderer(window);
    if (!renderer.isValid()) return fail("Vulkan instance / interface");
    auto device = renderer.createDevice("");
    if (!device) return fail("Vulkan physical / logical device");
    SDL_Log("EB64 Vulkan device created");
    auto queue = device->createCommandQueue(RenderCommandListType::DIRECT);
    if (!queue) return fail("Graphics command queue");
    // Plume creates the surface in its constructor, but allocates the
    // actual swapchain images only when resize() is called.
    SDL_ClearError();
    auto swap = queue->createSwapChain(RenderSwapChainDesc(window, RenderFormat::B8G8R8A8_UNORM, 3));
    if (!swap) return fail("Swapchain object creation");
    auto* nativeSwap = static_cast<VulkanSwapChain*>(swap.get());
    if (nativeSwap->surface == VK_NULL_HANDLE) return fail("Vulkan Android surface creation");
    if (nativeSwap->pickedSurfaceFormat.format == VK_FORMAT_UNDEFINED) {
        // Android devices may expose RGBA instead of the desktop BGRA format.
        swap.reset();
        swap = queue->createSwapChain(RenderSwapChainDesc(window, RenderFormat::R8G8B8A8_UNORM, 3));
        if (!swap) return fail("RGBA swapchain object creation");
        nativeSwap = static_cast<VulkanSwapChain*>(swap.get());
        if (nativeSwap->surface == VK_NULL_HANDLE) return fail("RGBA Android surface creation");
        if (nativeSwap->pickedSurfaceFormat.format == VK_FORMAT_UNDEFINED) return fail("No compatible BGRA/RGBA surface format");
    }
    if (!swap->resize()) return fail("Swapchain resize / image allocation");
    if (swap->isEmpty()) return fail("Swapchain empty after resize");
    auto acquire = device->createCommandSemaphore();
    auto complete = device->createCommandSemaphore();
    auto fence = device->createCommandFence();
    auto cmd = queue->createCommandList();
    if (!acquire || !complete || !fence || !cmd) return fail("Command list / synchronization objects");
    uint32_t index = 0;
    if (!swap->acquireTexture(acquire.get(), &index)) return fail("Acquire swapchain image");
    auto* texture = swap->getTexture(index);
    const RenderTexture* attachment = texture;
    auto framebuffer = device->createFramebuffer(RenderFramebufferDesc(&attachment, 1));
    if (!framebuffer) return fail("Framebuffer creation");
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
    if (!presented) return fail("Present swapchain image");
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
        char message[1024];
        SDL_snprintf(message, sizeof(message), "Vulkan test failed at:\n%s\n\nSDL: %s", failedStage, SDL_GetError());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Vulkan probe diagnostics", message, window);
    }
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return ok ? 0 : 2;
}
