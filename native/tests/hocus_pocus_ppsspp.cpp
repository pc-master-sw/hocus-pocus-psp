#include "audio.h"
#include "psp_platform.h"
#include "psp_video.h"
#include "save.h"

#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>
#include <algorithm>
#include <cstdint>
#include <pspctrl.h>
#include <pspkernel.h>
#include <stdexcept>
#include <vector>

namespace {

bool mixed_signal{};

void check_output(void*, Uint8* stream, int bytes) {
    mixed_signal |= std::any_of(stream, stream + bytes,
                                [](Uint8 sample) { return sample != 0; });
}

void check_audio() {
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_AUDIO) != 0) throw std::runtime_error(SDL_GetError());
    if (Mix_OpenAudio(44100, AUDIO_S16SYS, 2, 1024) != 0) {
        throw std::runtime_error(Mix_GetError());
    }
    Mix_SetPostMix(check_output, nullptr);
    constexpr char signature[] = "Creative Voice File";
    std::vector<std::uint8_t> voc(signature, signature + sizeof(signature) - 1);
    voc.insert(voc.end(), {0x1a, 26, 0, 0, 0, 0, 0, 1, 2, 16, 0, 131, 0});
    for (int i = 0; i < 4096; ++i) voc.push_back(i % 16 < 8 ? 64 : 192);
    voc.push_back(0);
    auto wave = hocus::decode_voc_to_wav(voc);
    auto* rw = SDL_RWFromConstMem(wave.data(), static_cast<int>(wave.size()));
    auto* chunk = rw ? Mix_LoadWAV_RW(rw, 1) : nullptr;
    if (!chunk || Mix_PlayChannel(0, chunk, 0) < 0) {
        throw std::runtime_error(Mix_GetError());
    }
    const auto timeout = hocus::psp::ticks_ms() + 3000;
    while (Mix_Playing(0) && hocus::psp::ticks_ms() < timeout) hocus::psp::idle();
    const bool completed = Mix_Playing(0) == 0;
    Mix_HaltChannel(0);
    Mix_FreeChunk(chunk);
    Mix_CloseAudio();
    SDL_Quit();
    if (!completed || !mixed_signal) throw std::runtime_error("Fixture audio failed");
    hocus::psp::log("FIXTURE PCM MIXED");
}

void check_save() {
    auto save = hocus::SaveFile::blank();
    constexpr char path[] = "FIXTURE.SAV";
    save.set_slot(0, "PSP", {1, 2}, 1, 100);
    save.write(path);
    save.set_slot(0, "PSP", {1, 3}, 1, 200);
    save.write(path);
    const auto slot = hocus::SaveFile::load(path).slot(0);
    if (!slot.occupied || slot.score != 200) throw std::runtime_error("Fixture save failed");
    std::filesystem::rename(path, "FIXTURE.SAV.native.prev");
    const auto recovered = hocus::SaveFile::load_or_default(path);
    if (recovered.slot(0).score != 200) throw std::runtime_error("Fixture recovery failed");
    recovered.write(path);
    if (hocus::SaveFile::load(path).slot(0).score != 200) {
        throw std::runtime_error("Recovered save was not committed");
    }
    hocus::psp::log("FIXTURE SAVE RELOAD");
}

void draw_bars(int width) {
    constexpr int height = hocus::psp::frame_height;
    std::vector<std::uint32_t> pixels(width * height, 0x000000ff);
    for (int y = 0; y < height; ++y) {
        auto first = pixels.begin() + y * width;
        std::fill_n(first, width / 3, 0x00ff0000);
        std::fill_n(first + width / 3, width / 3, 0x0000ff00);
    }
    hocus::psp::present(pixels.data(), width, height);
}

} // namespace

int main(int argc, char** argv) {
    using namespace hocus::psp;
    if (!begin_application(argc > 0 ? argv[0] : nullptr)) {
        startup_error("Fixture could not open its folder");
        sceKernelExitGame();
        return 1;
    }
    try {
        check_audio();
        check_save();
        begin_video();
        draw_bars(320);
        log("FIXTURE ORIGINAL");
        while (!(buttons() & PSP_CTRL_RIGHT)) idle();
        draw_bars(max_frame_width);
        log("FIXTURE WIDE");
        while (!(buttons() & PSP_CTRL_CROSS)) idle();
        end_video();
        log("FIXTURE EXIT");
    } catch (const std::exception& error) {
        startup_error(error.what());
    }
    sceKernelExitGame();
    return 0;
}
