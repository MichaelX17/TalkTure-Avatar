#include "avatar-fsm.hpp"

#include <cmath>

namespace talkture {

namespace {

constexpr std::size_t slot_idx(AvatarSlot slot) noexcept {
    return static_cast<std::size_t>(slot);
}

std::size_t pick_first_available(const std::array<bool, kAvatarSlotCount> &available,
                                 std::initializer_list<AvatarSlot> candidates) noexcept {
    for (AvatarSlot candidate : candidates) {
        const std::size_t idx = slot_idx(candidate);
        if (available[idx]) {
            return idx;
        }
    }
    return kAvatarSlotCount;
}

} // namespace

std::size_t resolve_avatar_slot(AvatarState state, bool blinking,
                                const std::array<bool, kAvatarSlotCount> &available) noexcept {
    switch (state) {
    case AvatarState::Silent:
        if (blinking) {
            return pick_first_available(available, {AvatarSlot::SilentBlink, AvatarSlot::Silent});
        }
        return pick_first_available(available, {AvatarSlot::Silent});
    case AvatarState::Quiet:
        if (blinking) {
            return pick_first_available(
                available,
                {AvatarSlot::QuietBlink, AvatarSlot::Quiet, AvatarSlot::SilentBlink,
                 AvatarSlot::Silent});
        }
        return pick_first_available(available, {AvatarSlot::Quiet, AvatarSlot::Silent});
    case AvatarState::Loud:
        if (blinking) {
            return pick_first_available(
                available,
                {AvatarSlot::LoudBlink, AvatarSlot::Loud, AvatarSlot::QuietBlink, AvatarSlot::Quiet,
                 AvatarSlot::SilentBlink, AvatarSlot::Silent});
        }
        return pick_first_available(available,
                                    {AvatarSlot::Loud, AvatarSlot::Quiet, AvatarSlot::Silent});
    }
    return pick_first_available(available, {AvatarSlot::Silent});
}

BlinkController::BlinkController(BlinkConfig config, uint32_t seed) noexcept
    : config_(sanitize(config)), rng_state_(seed != 0 ? seed : 0x54414C4Bu) {
    reset();
}

void BlinkController::configure(const BlinkConfig &config) noexcept {
    config_ = sanitize(config);
    if (config_.interval_ms <= 0.0 || config_.duration_ms <= 0.0) {
        blinking_ = false;
        time_remaining_ms_ = 0.0;
        return;
    }

    const double max_interval = config_.interval_ms * (1.0 + config_.jitter_ratio);
    if (!blinking_ && (time_remaining_ms_ <= 0.0 || time_remaining_ms_ > max_interval)) {
        time_remaining_ms_ = sample_next_interval_ms();
    } else if (blinking_ && time_remaining_ms_ > config_.duration_ms) {
        time_remaining_ms_ = config_.duration_ms;
    }
}

const BlinkConfig &BlinkController::config() const noexcept {
    return config_;
}

bool BlinkController::update(double dt_ms) noexcept {
    if (config_.interval_ms <= 0.0 || config_.duration_ms <= 0.0) {
        blinking_ = false;
        time_remaining_ms_ = 0.0;
        return false;
    }

    const double safe_dt_ms = (std::isnan(dt_ms) || dt_ms < 0.0) ? 0.0 : dt_ms;
    if (time_remaining_ms_ <= 0.0) {
        time_remaining_ms_ = blinking_ ? config_.duration_ms : sample_next_interval_ms();
    }

    time_remaining_ms_ -= safe_dt_ms;
    while (time_remaining_ms_ <= 0.0) {
        blinking_ = !blinking_;
        const double next_span = blinking_ ? config_.duration_ms : sample_next_interval_ms();
        time_remaining_ms_ += next_span;
    }

    return blinking_;
}

bool BlinkController::is_blinking() const noexcept {
    return blinking_;
}

double BlinkController::time_remaining_ms() const noexcept {
    return time_remaining_ms_;
}

void BlinkController::reset() noexcept {
    blinking_ = false;
    if (config_.interval_ms > 0.0 && config_.duration_ms > 0.0) {
        time_remaining_ms_ = sample_next_interval_ms();
    } else {
        time_remaining_ms_ = 0.0;
    }
}

BlinkConfig BlinkController::sanitize(BlinkConfig config) noexcept {
    if (std::isnan(config.interval_ms) || config.interval_ms <= 0.0) {
        config.interval_ms = 0.0;
    }
    if (std::isnan(config.duration_ms) || config.duration_ms <= 0.0) {
        config.duration_ms = 0.0;
    }
    if (std::isnan(config.jitter_ratio)) {
        config.jitter_ratio = 0.35;
    } else if (config.jitter_ratio < 0.0) {
        config.jitter_ratio = 0.0;
    } else if (config.jitter_ratio > 0.9) {
        config.jitter_ratio = 0.9;
    }
    return config;
}

double BlinkController::sample_next_interval_ms() noexcept {
    uint32_t x = rng_state_;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state_ = x;

    // Map uint32_t to [-1.0, 1.0].
    const double unit = (static_cast<double>(x) / 4294967295.0) * 2.0 - 1.0;
    const double factor = 1.0 + unit * config_.jitter_ratio;
    const double span = config_.interval_ms * factor;
    return span > 1.0 ? span : 1.0;
}

AvatarFSM::AvatarFSM(AvatarFSMConfig config) noexcept : config_(sanitize(config)) {}

void AvatarFSM::configure(const AvatarFSMConfig &config) noexcept {
    config_ = sanitize(config);
}

const AvatarFSMConfig &AvatarFSM::config() const noexcept {
    return config_;
}

AvatarState AvatarFSM::update(double db, double dt_ms) noexcept {
    const double safe_dt_ms = (std::isnan(dt_ms) || dt_ms < 0.0) ? 0.0 : dt_ms;
    const AvatarState target = classify(db);

    if (target >= state_) {
        state_ = target;
        hold_elapsed_ms_ = 0.0;
        return state_;
    }

    hold_elapsed_ms_ += safe_dt_ms;
    if (hold_elapsed_ms_ >= config_.hold_ms) {
        state_ = target;
        hold_elapsed_ms_ = 0.0;
    }

    return state_;
}

AvatarState AvatarFSM::state() const noexcept {
    return state_;
}

double AvatarFSM::hold_elapsed_ms() const noexcept {
    return hold_elapsed_ms_;
}

void AvatarFSM::reset() noexcept {
    state_ = AvatarState::Silent;
    hold_elapsed_ms_ = 0.0;
}

AvatarFSMConfig AvatarFSM::sanitize(AvatarFSMConfig config) noexcept {
    if (std::isnan(config.quiet_db)) {
        config.quiet_db = -45.0;
    }
    if (std::isnan(config.loud_db)) {
        config.loud_db = -20.0;
    }
    if (config.loud_db < config.quiet_db) {
        config.loud_db = config.quiet_db;
    }
    if (std::isnan(config.hold_ms) || config.hold_ms < 0.0) {
        config.hold_ms = 0.0;
    }
    return config;
}

AvatarState AvatarFSM::classify(double db) const noexcept {
    if (std::isnan(db)) {
        return AvatarState::Silent;
    }
    if (db >= config_.loud_db) {
        return AvatarState::Loud;
    }
    if (db >= config_.quiet_db) {
        return AvatarState::Quiet;
    }
    return AvatarState::Silent;
}

} // namespace talkture
