#define main ExistingRuntimeImageTest
#include "RuntimeImages.cpp"
#undef main
#include "prx/libSceAgcDriver/Execution/include/PerformanceTrace.hpp"
#include "prx/libSceAgcDriver/Execution/include/Presentation.hpp"
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <SDL_vulkan.h>

void RunSiblingPair(AgcDriver::VulkanDevice& device) {
    auto sampledCode = code;
    sampledCode[4] = 0xf0800808u;
    auto& texels = textures.front();
    texels.fill(0x3e800000u);
    const auto buffer = reinterpret_cast<std::uintptr_t>(output.data());
    const auto image = reinterpret_cast<std::uintptr_t>(texels.data());
    std::array<std::uint32_t, 16> user{std::uint32_t(buffer), std::uint32_t(buffer >> 32), 256u, 0x31016facu,
        std::uint32_t(image >> 8), std::uint32_t(image >> 40) | (22u << 20u) | (3u << 30u), 7u, 0x900003acu,
        0, 0, 0, 0, 0x92u};
    const ShaderRecompiler::ShaderComputeStageInfo compute{{32u, 1u, 1u}, 0, {false, false, false}, false, 1};
    const ShaderRecompiler::RecompileRequest request{
        {ShaderRecompiler::ShaderStage::Compute, reinterpret_cast<std::uintptr_t>(sampledCode.data()), sampledCode, 0u, {}},
        {32u, 0u, user, compute, std::nullopt, std::nullopt, {}}, device.Target(), {0u, 0u, 0u, 128u}};
    const auto handle = ShaderRecompiler::PrepareShader(request);
    const auto present = [&] {
        AgcDriver::PerformanceTrace::Present(128, 128, &device);
        Require(device.AcquireImage() && device.PresentClear(128, 128, true), "could not submit a synthetic present");
        device.FinishPresent();
        device.QueuePresent();
    };
    const auto before = device.ComputePipelineCounts().created;
    present();
    for (const auto selector : {1u, 4u}) {
        user[7] = 0x900001acu | (selector << 9);
        output.fill(0xdeadbeefu);
        const auto invocation = ShaderRecompiler::PreparedShaderInvocation::TryCreate(request, handle);
        Require(invocation.has_value(), "source handle changed");
        ShaderRecompiler::SrtRuntime runtime;
        runtime.userData = user;
        runtime.shaderBase = request.shader.codeAddress;
        const auto shader = invocation->Materialize(*invocation->Capture(runtime));
        device.Dispatch(*shader, 1, 1, 1);
        device.WaitIdle();
        for (unsigned i = 0; i < 32; ++i) Require(output[i] == (selector == 1u ? 0x3f800000u : 0x3e800000u), "incorrect sampled alpha");
    }
    present();
    AgcDriver::PerformanceTrace::StopOutput();
    std::cout << "two dispatches, 64 correct lanes, native pipelines created " << device.ComputePipelineCounts().created - before << '\n';
}

int main() {
    try {
        SDL_SetMainReady();
        Require(SDL_Init(SDL_INIT_VIDEO) == 0, SDL_GetError());
        auto* window = SDL_CreateWindow("Synthetic compute image", 0, 0, 128, 128, SDL_WINDOW_VULKAN | SDL_WINDOW_HIDDEN);
        Require(window != nullptr, SDL_GetError());
        unsigned count = 0;
        Require(SDL_Vulkan_GetInstanceExtensions(window, &count, nullptr) == SDL_TRUE, SDL_GetError());
        std::vector<const char*> extensions(count);
        Require(SDL_Vulkan_GetInstanceExtensions(window, &count, extensions.data()) == SDL_TRUE, SDL_GetError());
        AgcDriver::PresentationWindow target{window, extensions, [](void* ptr, VkInstance instance) {
            VkSurfaceKHR surface{};
            Require(SDL_Vulkan_CreateSurface(static_cast<SDL_Window*>(ptr), instance, &surface) == SDL_TRUE, SDL_GetError());
            return surface;
        }, [](void*, std::uint32_t* width, std::uint32_t* height) { *width = *height = 128; }, 128, 128, {}};
        {
            AgcDriver::VulkanDevice device(&target);
            RunSiblingPair(device);
        }
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

