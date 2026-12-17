#include "psp_platform.h"
#include "psp_video.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <pspctrl.h>
#include <pspdebug.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspkernel.h>
#include <psppower.h>
#include <unistd.h>

PSP_MODULE_INFO("Hocus Pocus PSP", PSP_MODULE_USER, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU);
PSP_MAIN_THREAD_STACK_SIZE_KB(128);

namespace hocus::psp {
namespace {

constexpr int stride = 512;
constexpr int texture_height = 256;
constexpr int buffer_bytes = stride * lcd_height * sizeof(std::uint32_t);
alignas(64) std::uint32_t display_list[2048];
alignas(64) std::uint32_t texture[texture_height][stride];

struct Sample {
    std::uint64_t total{};
    unsigned peak{};

    void add(std::uint64_t elapsed) {
        total += elapsed;
        peak = std::max(peak, static_cast<unsigned>(elapsed));
    }
};

struct GameplayPerf {
    unsigned ticks{};
    unsigned gaps_over_67_ms{};
    Sample tick_gap;
    Sample simulation;
    Sample sound;
    Sample frame;
    Sample present;
};

GameplayPerf gameplay_perf[3];
std::uint64_t previous_tick{};
int pending_present = -1;
unsigned cached_effects{};
unsigned cached_bytes{};
int cpu_clock_result{};

void write_gameplay_perf() {
    if (gameplay_perf[0].ticks + gameplay_perf[1].ticks + gameplay_perf[2].ticks == 0) {
        return;
    }
    if (auto* file = std::fopen("HOC_PERF.TXT", "w")) {
        std::fprintf(file, "Hocus Pocus PSP R2\nCPU_MHZ=%d BUS_MHZ=%d CLOCK_RESULT=%d "
                           "CACHED_EFFECTS=%u CACHED_BYTES=%u\n",
                     scePowerGetCpuClockFrequencyInt(), scePowerGetBusClockFrequencyInt(),
                     cpu_clock_result, cached_effects, cached_bytes);
        const char* labels[] = {"NO_ENEMIES", "ENEMIES", "SPAWN"};
        for (int i = 0; i < 3; ++i) {
            const auto& row = gameplay_perf[i];
            std::fprintf(file, "%s TICKS=%u GAP_OVER_67MS=%u GAP_US=%llu MAX_GAP_US=%u\n"
                               "SIM_US=%llu MAX_SIM_US=%u SOUND_US=%llu MAX_SOUND_US=%u "
                               "FRAME_US=%llu MAX_FRAME_US=%u PRESENT_US=%llu MAX_PRESENT_US=%u\n",
                         labels[i], row.ticks, row.gaps_over_67_ms,
                         static_cast<unsigned long long>(row.tick_gap.total), row.tick_gap.peak,
                         static_cast<unsigned long long>(row.simulation.total), row.simulation.peak,
                         static_cast<unsigned long long>(row.sound.total), row.sound.peak,
                         static_cast<unsigned long long>(row.frame.total), row.frame.peak,
                         static_cast<unsigned long long>(row.present.total), row.present.peak);
        }
        std::fclose(file);
    }
}

struct Vertex {
    std::uint16_t u, v;
    std::int16_t x, y, z;
};

int exit_callback(int, int, void*) {
    sceKernelExitGame();
    return 0;
}

int callback_thread(SceSize, void*) {
    const int callback = sceKernelCreateCallback("Hocus HOME", exit_callback, nullptr);
    if (callback >= 0) {
        sceKernelRegisterExitCallback(callback);
        sceKernelSleepThreadCB();
    }
    return 0;
}

} // namespace

bool begin_application(const char* eboot_path) {
    cpu_clock_result = scePowerSetClockFrequency(333, 333, 166);
    const int thread = sceKernelCreateThread("Hocus callbacks", callback_thread,
                                             0x11, 0x1000, 0, nullptr);
    if (thread >= 0) sceKernelStartThread(thread, 0, nullptr);
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    const char* end = eboot_path ? std::strrchr(eboot_path, '/') : nullptr;
    if (!end) return true;
    char directory[1024];
    const std::size_t length = end - eboot_path + 1;
    if (length >= sizeof(directory)) return false;
    std::memcpy(directory, eboot_path, length);
    directory[length] = '\0';
    return chdir(directory) == 0;
}

void begin_video() {
    sceGuInit();
    sceGuStart(GU_DIRECT, display_list);
    sceGuDrawBuffer(GU_PSM_8888, nullptr, stride);
    sceGuDispBuffer(lcd_width, lcd_height, reinterpret_cast<void*>(buffer_bytes), stride);
    sceGuOffset(2048 - lcd_width / 2, 2048 - lcd_height / 2);
    sceGuViewport(2048, 2048, lcd_width, lcd_height);
    sceGuScissor(0, 0, lcd_width, lcd_height);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_BLEND);
    sceGuFinish();
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

void end_video() {
    sceGuDisplay(GU_FALSE);
    sceGuTerm();
    write_gameplay_perf();
}

void present(const std::uint32_t* pixels, int width, int height) {
    const auto started = pending_present >= 0 ? ticks_us() : 0;
    sceGuStart(GU_DIRECT, display_list);
    sceGuClearColor(0xff000000u);
    sceGuClear(GU_COLOR_BUFFER_BIT);

    if (pixels && width > 0 && width <= max_frame_width && height == frame_height) {
        for (int y = 0; y < height; ++y) {
            const auto* row = pixels + y * width;
            std::transform(row, row + width, texture[y], gu_pixel);
        }
        sceKernelDcacheWritebackRange(texture, height * sizeof(texture[0]));
        sceGuEnable(GU_TEXTURE_2D);
        sceGuTexMode(GU_PSM_8888, 0, 0, GU_FALSE);
        sceGuTexImage(0, stride, texture_height, stride, texture);
        sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGB);
        sceGuTexFilter(GU_NEAREST, GU_NEAREST);
        sceGuTexWrap(GU_CLAMP, GU_CLAMP);
        sceGuTexFlush();

        const auto view = fit(width);
        constexpr int strip_width = 32;
        const int strips = (width + strip_width - 1) / strip_width;
        auto* vertices = static_cast<Vertex*>(sceGuGetMemory(strips * 2 * sizeof(Vertex)));
        for (int i = 0; i < strips; ++i) {
            const int left = i * strip_width;
            const int right = std::min(left + strip_width, width);
            vertices[i * 2] = {
                static_cast<std::uint16_t>(left), 0,
                static_cast<std::int16_t>(view.x + left * view.width / width),
                static_cast<std::int16_t>(view.y), 0};
            vertices[i * 2 + 1] = {
                static_cast<std::uint16_t>(right), static_cast<std::uint16_t>(height),
                static_cast<std::int16_t>(view.x + right * view.width / width),
                static_cast<std::int16_t>(view.y + view.height), 0};
        }
        sceGuDrawArray(GU_SPRITES, GU_TEXTURE_16BIT | GU_VERTEX_16BIT | GU_TRANSFORM_2D,
                       strips * 2, nullptr, vertices);
    }

    sceGuFinish();
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
    if (pending_present >= 0) {
        gameplay_perf[pending_present].present.add(ticks_us() - started);
        pending_present = -1;
    }
}

std::uint64_t ticks_ms() {
    return ticks_us() / 1000;
}

std::uint64_t ticks_us() {
    return sceKernelGetSystemTimeWide();
}

void record_effect_cache(unsigned effects, unsigned bytes) {
    cached_effects = effects;
    cached_bytes = bytes;
}

void record_gameplay_tick(int enemies_before, int enemies_after,
                          std::uint64_t start, std::uint64_t simulated,
                          std::uint64_t mixed, std::uint64_t rendered) {
    const int group = enemies_after > enemies_before ? 2
                    : enemies_before > 0 || enemies_after > 0 ? 1 : 0;
    auto& stats = gameplay_perf[group];
    ++stats.ticks;
    if (previous_tick != 0) {
        const auto gap = start - previous_tick;
        stats.tick_gap.add(gap);
        if (gap > 67000) ++stats.gaps_over_67_ms;
    }
    previous_tick = start;
    stats.simulation.add(simulated - start);
    stats.sound.add(mixed - simulated);
    stats.frame.add(rendered - mixed);
    pending_present = group;
}

void reset_gameplay_interval() {
    previous_tick = 0;
    pending_present = -1;
}

unsigned buttons() {
    SceCtrlData pad{};
    if (sceCtrlPeekBufferPositive(&pad, 1) != 1) return 0;
    unsigned result = pad.Buttons;
    if (pad.Lx < 80) result |= PSP_CTRL_LEFT;
    if (pad.Lx > 176) result |= PSP_CTRL_RIGHT;
    if (pad.Ly < 80) result |= PSP_CTRL_UP;
    if (pad.Ly > 176) result |= PSP_CTRL_DOWN;
    return result;
}

void idle() {
    sceKernelDelayThread(1000);
}

void log(const char* message) {
    if (auto* file = std::fopen("HOCUS.LOG", "a")) {
        std::fprintf(file, "%s\n", message);
        std::fclose(file);
    }
}

void startup_error(const char* message) {
    log(message);
    pspDebugScreenInit();
    pspDebugScreenPrintf("Hocus Pocus - PSP\n\nNo se pudo iniciar.\n\n");
    if (std::strstr(message, "HOCUS.EXE") || std::strstr(message, "HOCUS.DAT") ||
        std::strstr(message, "hocus.dat")) {
        pspDebugScreenPrintf("Se requiere HOCUS.EXE y HOCUS.DAT (registrada 1.1).\n"
                             "Copialos junto a EBOOT.PBP.\n\n");
    } else {
        pspDebugScreenPrintf("%s\n\n", message);
    }
    pspDebugScreenPrintf("Detalles en HOCUS.LOG.\nCruz: volver al menu de PSP\n");
    while (buttons() & PSP_CTRL_CROSS) sceKernelDelayThread(16000);
    while (!(buttons() & PSP_CTRL_CROSS)) sceKernelDelayThread(16000);
}

} // namespace hocus::psp
