#pragma once

#include <obs-module.h>

namespace talkture {

constexpr const char *kSourceId = "talkture_source";

constexpr const char *kSettingAudioSource = "audio_source";
constexpr const char *kSettingImgSilent = "img_silent";
constexpr const char *kSettingImgSilentBlink = "img_silent_blink";
constexpr const char *kSettingImgQuiet = "img_quiet";
constexpr const char *kSettingImgQuietBlink = "img_quiet_blink";
constexpr const char *kSettingImgLoud = "img_loud";
constexpr const char *kSettingImgLoudBlink = "img_loud_blink";
constexpr const char *kSettingQuietDb = "quiet_db";
constexpr const char *kSettingLoudDb = "loud_db";
constexpr const char *kSettingHoldMs = "hold_ms";
constexpr const char *kSettingBlinkIntervalMs = "blink_interval_ms";
constexpr const char *kSettingBlinkDurationMs = "blink_duration_ms";
constexpr const char *kSettingRenderWidth = "render_width";
constexpr const char *kSettingRenderHeight = "render_height";

constexpr double kDefaultQuietDb = -45.0;
constexpr double kDefaultLoudDb = -20.0;
constexpr long long kDefaultHoldMs = 150;
constexpr long long kDefaultBlinkIntervalMs = 4000;
constexpr long long kDefaultBlinkDurationMs = 150;
constexpr long long kDefaultRenderWidth = 0;
constexpr long long kDefaultRenderHeight = 0;

void register_talkture_source();

} // namespace talkture
