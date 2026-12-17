#pragma once

#include <cstdint>

namespace hocus::psp {

bool begin_application(const char* eboot_path);
void begin_video();
void end_video();
void present(const std::uint32_t* pixels, int width, int height);
std::uint64_t ticks_ms();
std::uint64_t ticks_us();
void record_effect_cache(unsigned effects, unsigned bytes);
void record_gameplay_tick(int enemies_before, int enemies_after,
                          std::uint64_t start, std::uint64_t simulated,
                          std::uint64_t mixed, std::uint64_t rendered);
void reset_gameplay_interval();
unsigned buttons();
void idle();
void log(const char* message);
void startup_error(const char* message);

} // namespace hocus::psp
