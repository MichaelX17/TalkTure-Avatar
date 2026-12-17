#include "avatar-fsm.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <limits>

using talkture::AvatarFSM;
using talkture::AvatarFSMConfig;
using talkture::AvatarSlot;
using talkture::AvatarState;
using talkture::BlinkConfig;
using talkture::BlinkController;
using talkture::kAvatarSlotCount;
using talkture::resolve_avatar_slot;

TEST_CASE("AvatarFSM initializes to Silent with default config", "[avatar-fsm]") {
    AvatarFSM fsm;

    REQUIRE(fsm.state() == AvatarState::Silent);
    REQUIRE(fsm.hold_elapsed_ms() == Catch::Approx(0.0));
    REQUIRE(fsm.config().quiet_db == Catch::Approx(-45.0));
    REQUIRE(fsm.config().loud_db == Catch::Approx(-20.0));
    REQUIRE(fsm.config().hold_ms == Catch::Approx(150.0));
}

TEST_CASE("AvatarFSM steps up immediately on threshold crossing", "[avatar-fsm]") {
    AvatarFSM fsm;

    SECTION("Silent to Quiet at exact threshold") {
        REQUIRE(fsm.update(-45.1, 16.0) == AvatarState::Silent);
        REQUIRE(fsm.update(-45.0, 16.0) == AvatarState::Quiet);
        REQUIRE(fsm.hold_elapsed_ms() == Catch::Approx(0.0));
    }

    SECTION("Quiet to Loud at exact threshold") {
        REQUIRE(fsm.update(-30.0, 16.0) == AvatarState::Quiet);
        REQUIRE(fsm.update(-20.1, 16.0) == AvatarState::Quiet);
        REQUIRE(fsm.update(-20.0, 16.0) == AvatarState::Loud);
    }

    SECTION("Direct Silent to Loud jump on sudden peak") {
        REQUIRE(fsm.update(-10.0, 16.0) == AvatarState::Loud);
        REQUIRE(fsm.hold_elapsed_ms() == Catch::Approx(0.0));
    }
}

TEST_CASE("AvatarFSM holds state before stepping down", "[avatar-fsm]") {
    AvatarFSM fsm({-45.0, -20.0, 150.0});

    SECTION("Quiet holds then drops to Silent after hold_ms") {
        REQUIRE(fsm.update(-35.0, 16.0) == AvatarState::Quiet);
        REQUIRE(fsm.update(-60.0, 50.0) == AvatarState::Quiet);
        REQUIRE(fsm.hold_elapsed_ms() == Catch::Approx(50.0));
        REQUIRE(fsm.update(-60.0, 99.0) == AvatarState::Quiet);
        REQUIRE(fsm.hold_elapsed_ms() == Catch::Approx(149.0));
        REQUIRE(fsm.update(-60.0, 1.0) == AvatarState::Silent);
        REQUIRE(fsm.hold_elapsed_ms() == Catch::Approx(0.0));
    }

    SECTION("Loud holds then drops to Quiet after hold_ms") {
        REQUIRE(fsm.update(-10.0, 16.0) == AvatarState::Loud);
        REQUIRE(fsm.update(-30.0, 100.0) == AvatarState::Loud);
        REQUIRE(fsm.update(-30.0, 50.0) == AvatarState::Quiet);
        REQUIRE(fsm.hold_elapsed_ms() == Catch::Approx(0.0));
    }

    SECTION("Loud drops directly to Silent after hold_ms of silence") {
        REQUIRE(fsm.update(-10.0, 16.0) == AvatarState::Loud);
        REQUIRE(fsm.update(-60.0, 149.0) == AvatarState::Loud);
        REQUIRE(fsm.update(-60.0, 1.0) == AvatarState::Silent);
    }

    SECTION("Re-entering current or higher state resets hold timer") {
        REQUIRE(fsm.update(-35.0, 16.0) == AvatarState::Quiet);
        REQUIRE(fsm.update(-60.0, 120.0) == AvatarState::Quiet);
        REQUIRE(fsm.hold_elapsed_ms() == Catch::Approx(120.0));

        // Audio returns to Quiet; hold timer must reset.
        REQUIRE(fsm.update(-40.0, 16.0) == AvatarState::Quiet);
        REQUIRE(fsm.hold_elapsed_ms() == Catch::Approx(0.0));

        // Another 120ms of silence should still hold Quiet.
        REQUIRE(fsm.update(-60.0, 120.0) == AvatarState::Quiet);
        REQUIRE(fsm.update(-60.0, 30.0) == AvatarState::Silent);
    }

    SECTION("Loud dropping through Silent into Quiet resolves to Quiet when hold expires") {
        REQUIRE(fsm.update(-10.0, 16.0) == AvatarState::Loud);
        REQUIRE(fsm.update(-60.0, 100.0) == AvatarState::Loud);
        REQUIRE(fsm.update(-30.0, 50.0) == AvatarState::Quiet);
        REQUIRE(fsm.hold_elapsed_ms() == Catch::Approx(0.0));
    }
}

TEST_CASE("AvatarFSM supports zero hold time for immediate release", "[avatar-fsm]") {
    AvatarFSM fsm({-45.0, -20.0, 0.0});

    REQUIRE(fsm.update(-10.0, 16.0) == AvatarState::Loud);
    REQUIRE(fsm.update(-60.0, 0.0) == AvatarState::Silent);
}

TEST_CASE("AvatarFSM reset clears state and hold timer", "[avatar-fsm]") {
    AvatarFSM fsm({-45.0, -20.0, 150.0});

    REQUIRE(fsm.update(-10.0, 16.0) == AvatarState::Loud);
    REQUIRE(fsm.update(-60.0, 80.0) == AvatarState::Loud);

    fsm.reset();

    REQUIRE(fsm.state() == AvatarState::Silent);
    REQUIRE(fsm.hold_elapsed_ms() == Catch::Approx(0.0));
}

TEST_CASE("AvatarFSM configure sanitizes invalid settings", "[avatar-fsm]") {
    AvatarFSM fsm;
    fsm.configure({-20.0, -40.0, -50.0});

    REQUIRE(fsm.config().quiet_db == Catch::Approx(-20.0));
    REQUIRE(fsm.config().loud_db == Catch::Approx(-20.0));
    REQUIRE(fsm.config().hold_ms == Catch::Approx(0.0));

    // When loud_db == quiet_db, crossing threshold jumps straight to Loud.
    REQUIRE(fsm.update(-20.0, 16.0) == AvatarState::Loud);
    REQUIRE(fsm.update(-25.0, 0.0) == AvatarState::Silent);
}

TEST_CASE("AvatarFSM handles infinity, NaN, and negative dt safely", "[avatar-fsm]") {
    constexpr double kInf = std::numeric_limits<double>::infinity();
    constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();

    AvatarFSM fsm({-45.0, -20.0, 100.0});

    REQUIRE(fsm.update(-kInf, 16.0) == AvatarState::Silent);
    REQUIRE(fsm.update(kNaN, 16.0) == AvatarState::Silent);
    REQUIRE(fsm.update(kInf, 16.0) == AvatarState::Loud);

    // Negative and NaN dt_ms must not advance or corrupt the hold timer.
    REQUIRE(fsm.update(-kInf, -50.0) == AvatarState::Loud);
    REQUIRE(fsm.hold_elapsed_ms() == Catch::Approx(0.0));
    REQUIRE(fsm.update(kNaN, kNaN) == AvatarState::Loud);
    REQUIRE(fsm.hold_elapsed_ms() == Catch::Approx(0.0));

    // Valid dt_ms still releases normally.
    REQUIRE(fsm.update(-kInf, 100.0) == AvatarState::Silent);
}

TEST_CASE("BlinkController alternates between open and blinking with jitter", "[blink]") {
    BlinkController blink({4000.0, 150.0, 0.35}, 12345u);

    REQUIRE_FALSE(blink.is_blinking());
    const double initial_wait = blink.time_remaining_ms();
    REQUIRE(initial_wait >= 4000.0 * 0.65);
    REQUIRE(initial_wait <= 4000.0 * 1.35);

    // Just before blink triggers: still open.
    REQUIRE_FALSE(blink.update(initial_wait - 1.0));
    // Trigger blink.
    REQUIRE(blink.update(1.0));
    REQUIRE(blink.is_blinking());
    REQUIRE(blink.time_remaining_ms() == Catch::Approx(150.0));

    // Hold blink during duration, then return to open.
    REQUIRE(blink.update(149.0));
    REQUIRE_FALSE(blink.update(1.0));
    REQUIRE_FALSE(blink.is_blinking());
    REQUIRE(blink.time_remaining_ms() >= 4000.0 * 0.65);
    REQUIRE(blink.time_remaining_ms() <= 4000.0 * 1.35);
}

TEST_CASE("BlinkController disables cleanly when interval or duration is zero", "[blink]") {
    BlinkController blink({0.0, 150.0, 0.35});
    REQUIRE_FALSE(blink.update(5000.0));
    REQUIRE_FALSE(blink.is_blinking());

    blink.configure({4000.0, 0.0, 0.35});
    REQUIRE_FALSE(blink.update(5000.0));
    REQUIRE_FALSE(blink.is_blinking());

    // Negative and NaN dt_ms are ignored safely.
    blink.configure({1000.0, 100.0, 0.0});
    REQUIRE_FALSE(blink.update(-500.0));
    REQUIRE_FALSE(blink.update(std::numeric_limits<double>::quiet_NaN()));
    REQUIRE(blink.update(1000.0));
}

TEST_CASE("resolve_avatar_slot falls back gracefully for optional slots", "[avatar-slot]") {
    constexpr auto idx = [](AvatarSlot s) { return static_cast<std::size_t>(s); };

    SECTION("Only mandatory Silent image set") {
        std::array<bool, kAvatarSlotCount> avail = {true, false, false, false, false, false};
        REQUIRE(resolve_avatar_slot(AvatarState::Silent, false, avail) == idx(AvatarSlot::Silent));
        REQUIRE(resolve_avatar_slot(AvatarState::Silent, true, avail) == idx(AvatarSlot::Silent));
        REQUIRE(resolve_avatar_slot(AvatarState::Quiet, false, avail) == idx(AvatarSlot::Silent));
        REQUIRE(resolve_avatar_slot(AvatarState::Quiet, true, avail) == idx(AvatarSlot::Silent));
        REQUIRE(resolve_avatar_slot(AvatarState::Loud, false, avail) == idx(AvatarSlot::Silent));
        REQUIRE(resolve_avatar_slot(AvatarState::Loud, true, avail) == idx(AvatarSlot::Silent));
    }

    SECTION("Silent + SilentBlink only: all states blink using SilentBlink") {
        std::array<bool, kAvatarSlotCount> avail = {true, true, false, false, false, false};
        REQUIRE(resolve_avatar_slot(AvatarState::Quiet, true, avail) ==
                idx(AvatarSlot::SilentBlink));
        REQUIRE(resolve_avatar_slot(AvatarState::Loud, true, avail) ==
                idx(AvatarSlot::SilentBlink));
    }

    SECTION("Talking without TalkingBlink keeps Talking mouth open instead of SilentBlink") {
        std::array<bool, kAvatarSlotCount> avail = {true, true, true, false, false, false};
        REQUIRE(resolve_avatar_slot(AvatarState::Silent, true, avail) ==
                idx(AvatarSlot::SilentBlink));
        REQUIRE(resolve_avatar_slot(AvatarState::Quiet, true, avail) == idx(AvatarSlot::Quiet));
        REQUIRE(resolve_avatar_slot(AvatarState::Loud, false, avail) == idx(AvatarSlot::Quiet));
        REQUIRE(resolve_avatar_slot(AvatarState::Loud, true, avail) == idx(AvatarSlot::Quiet));
    }

    SECTION("All 6 slots set selects exact state + blink image") {
        std::array<bool, kAvatarSlotCount> avail = {true, true, true, true, true, true};
        REQUIRE(resolve_avatar_slot(AvatarState::Silent, false, avail) == idx(AvatarSlot::Silent));
        REQUIRE(resolve_avatar_slot(AvatarState::Silent, true, avail) ==
                idx(AvatarSlot::SilentBlink));
        REQUIRE(resolve_avatar_slot(AvatarState::Quiet, false, avail) == idx(AvatarSlot::Quiet));
        REQUIRE(resolve_avatar_slot(AvatarState::Quiet, true, avail) ==
                idx(AvatarSlot::QuietBlink));
        REQUIRE(resolve_avatar_slot(AvatarState::Loud, false, avail) == idx(AvatarSlot::Loud));
        REQUIRE(resolve_avatar_slot(AvatarState::Loud, true, avail) == idx(AvatarSlot::LoudBlink));
    }

    SECTION("No images set returns kAvatarSlotCount") {
        std::array<bool, kAvatarSlotCount> avail = {false, false, false, false, false, false};
        REQUIRE(resolve_avatar_slot(AvatarState::Silent, false, avail) == kAvatarSlotCount);
    }
}
