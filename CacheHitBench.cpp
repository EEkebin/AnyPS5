#define main GatedFixtureMain
#include "GatedDispatchCapture.cpp"
#undef main
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <SDL_vulkan.h>
#include "prx/libSceAgcDriver/Execution/include/Presentation.hpp"
#include "prx/libSceAgcDriver/Submit/include/Dcb.hpp"

namespace {
struct alignas(256) BenchProgram {
    std::array<std::uint32_t, 13> code;
    Slot slot;
};
constexpr unsigned kernelCount = 24;
std::array<BenchProgram, kernelCount> benchPrograms{};
void PrepareBench(std::vector<std::uint32_t>& words) {
    for (unsigned i = 0; i < kernelCount; ++i) {
        auto& [code, slot] = benchPrograms[i];
        std::copy_n(ReaderCode.begin(), 8, code.begin());
        code[8] = 0x80060006u | ((129u + i) << 8);
        std::copy(ReaderCode.begin() + 8, ReaderCode.end(), code.begin() + 9);
        slot.fresh[0] = 10000u + i;
        slot.table = {Low(slot.fresh.data()), High(slot.fresh.data())};
        slot.outputDescriptor = Descriptor(slot.output.data(), sizeof(slot.output));
        Dispatch(words, code.data(), {Low(slot.table.data()), High(slot.table.data()), Low(slot.outputDescriptor.data()), High(slot.outputDescriptor.data())});
    }
}
void Measure(std::vector<std::uint32_t>& words, bool graphics, const char* phase, unsigned loops) {
    using Device = AgcDriver::VulkanDevice;
    const auto counts = Device::ComputePipelineCounts();
    const auto adopted = AgcDriverDispatchesAdoptedAhead_nid_postfix();
    double elapsed = 0;
    for (unsigned round = 0; round < loops; ++round) {
        for (auto& program : benchPrograms) program.slot.output[0] = 0;
        Packet packet{words.data(), static_cast<std::uint32_t>(words.size()), 0, {}};
        const auto begin = std::chrono::steady_clock::now();
        if (graphics) Require(sceAgcDriverSubmitDcb(&packet) == 0, "DCB submit failed");
        else Submit(0x20, words);
        AgcDriverWaitIdle_nid_postfix();
        elapsed += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin).count();
        for (unsigned i = 0; i < kernelCount; ++i)
            Require(benchPrograms[i].slot.output[0] == 10001u + 2u * i, "wrong kernel output at " + std::to_string(i) + " got " + std::to_string(benchPrograms[i].slot.output[0]));
    }
    const auto after = Device::ComputePipelineCounts();
    std::cout << "BENCH " << phase << " " << loops << " " << elapsed / loops << " " << after.created - counts.created << " " << after.ahead - counts.ahead << " " << AgcDriverDispatchesAdoptedAhead_nid_postfix() - adopted << std::endl;
}
int RunBench(bool graphics) {
    SDL_SetMainReady();
    Require(SDL_Init(SDL_INIT_VIDEO) == 0, SDL_GetError());
    auto* window = SDL_CreateWindow("AnyPS5 synthetic compute", 0, 0, 128, 128, SDL_WINDOW_VULKAN | SDL_WINDOW_HIDDEN);
    Require(window != nullptr, SDL_GetError());
    unsigned count = 0;
    Require(SDL_Vulkan_GetInstanceExtensions(window, &count, nullptr) == SDL_TRUE, SDL_GetError());
    std::vector<const char*> extensions(count);
    Require(SDL_Vulkan_GetInstanceExtensions(window, &count, extensions.data()) == SDL_TRUE, SDL_GetError());
    AgcDriver::PresentationWindow target{window, extensions, [](void* context, VkInstance instance) {
        VkSurfaceKHR surface{};
        Require(SDL_Vulkan_CreateSurface(static_cast<SDL_Window*>(context), instance, &surface) == SDL_TRUE, SDL_GetError());
        return surface;
    }, [](void*, std::uint32_t* width, std::uint32_t* height) { *width = *height = 128; }, 128, 128, {}};
    std::vector<std::uint32_t> words;
    PrepareBench(words);
    Measure(words, graphics, "prime", 1);
    Measure(words, graphics, "oldwarm", 2);
    AgcDriverAttachWindow_nid_postfix(target);
    const bool tracing = std::getenv("APS5_TRACE_FRAMES") != nullptr;
    const auto present = [&] {
        AgcDriverPresentClear_nid_postfix(target, true, nullptr, [](void*) {}, window);
    };
    if (tracing) present();
    Measure(words, graphics, "replacement", 1);
    if (tracing) { present(); present(); }
    Measure(words, graphics, "resident", 24);
    AgcDriverWaitIdle_nid_postfix();
    AgcDriverShutdown_nid_postfix();
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
}
int main(int argc, char** argv) {
    if (argc == 1) return GatedFixtureMain();
    try {
        return RunBench(std::string(argv[1]) == "graphics");
    } catch (const std::exception& e) {
        std::cerr << "BENCH FAILED " << e.what() << std::endl;
        return 1;
    }
}
