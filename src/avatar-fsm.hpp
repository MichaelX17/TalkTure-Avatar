#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace talkture {

enum class AvatarState {
    Silent = 0,
    Quiet = 1,
    Loud = 2,
};

enum class AvatarSlot : std::size_t {
    Silent = 0,
    SilentBlink = 1,
    Quiet = 2,
    QuietBlink = 3,
    Loud = 4,
    LoudBlink = 5,
};

constexpr std::size_t kAvatarSlotCount = 6;

// Returns the index [0..5] of the best available image slot for (state, blinking),
// or kAvatarSlotCount if no matching fallback slot is available.
std::size_t resolve_avatar_slot(AvatarState state, bool blinking,
                                const std::array<bool, kAvatarSlotCount> &available) noexcept;

struct AvatarFSMConfig {
    double quiet_db = -45.0;
    double loud_db = -20.0;
    double hold_ms = 150.0;
};

struct BlinkConfig {
    double interval_ms = 4000.0;
    double duration_ms = 150.0;
    double jitter_ratio = 0.35;
};

class BlinkController {
public:
    explicit BlinkController(BlinkConfig config = {}, uint32_t seed = 0x54414C4Bu) noexcept;

    void configure(const BlinkConfig &config) noexcept;
    const BlinkConfig &config() const noexcept;

    bool update(double dt_ms) noexcept;
    bool is_blinking() const noexcept;
    double time_remaining_ms() const noexcept;

    void reset() noexcept;

private:
    static BlinkConfig sanitize(BlinkConfig config) noexcept;
    double sample_next_interval_ms() noexcept;

    BlinkConfig config_;
    uint32_t rng_state_ = 0x54414C4Bu;
    bool blinking_ = false;
    double time_remaining_ms_ = 0.0;
};

class AvatarFSM {
public:
    explicit AvatarFSM(AvatarFSMConfig config = {}) noexcept;

    void configure(const AvatarFSMConfig &config) noexcept;
    const AvatarFSMConfig &config() const noexcept;

    AvatarState update(double db, double dt_ms) noexcept;
    AvatarState state() const noexcept;
    double hold_elapsed_ms() const noexcept;

    void reset() noexcept;

private:
    static AvatarFSMConfig sanitize(AvatarFSMConfig config) noexcept;
    AvatarState classify(double db) const noexcept;

    AvatarFSMConfig config_;
    AvatarState state_ = AvatarState::Silent;
    double hold_elapsed_ms_ = 0.0;
};

} // namespace talkture
