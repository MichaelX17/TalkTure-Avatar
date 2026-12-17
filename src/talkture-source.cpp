#include "talkture-source.hpp"

#include "avatar-fsm.hpp"

#include <graphics/image-file.h>
#include <obs.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <limits>
#include <mutex>
#include <random>
#include <string>
#include <vector>

namespace talkture {
namespace {

constexpr float kRetryAttachIntervalSec = 1.0f;

struct AvatarImageSlot {
#if LIBOBS_API_MAJOR_VER >= 33
    gs_image_file_ex_t image{};
#else
    gs_image_file_t image{};
#endif
    std::string path;
    bool initialized = false;

    void reset_graphics() {
        if (!initialized) {
            return;
        }
        obs_enter_graphics();
#if LIBOBS_API_MAJOR_VER >= 33
        gs_image_file_ex_free(&image);
#else
        gs_image_file_free(&image);
#endif
        obs_leave_graphics();
        image = {};
        initialized = false;
        path.clear();
    }

    void load(const std::string &new_path) {
        if (new_path == path && initialized) {
            return;
        }
        reset_graphics();
        path = new_path;
        if (path.empty()) {
            return;
        }

#if LIBOBS_API_MAJOR_VER >= 33
        gs_image_file_ex_init(&image, path.c_str(), GS_IMAGE_ALPHA_STRAIGHT);
#else
        gs_image_file_init(&image, path.c_str());
#endif
        initialized = true;

        if (image.loaded) {
            obs_enter_graphics();
#if LIBOBS_API_MAJOR_VER >= 33
            gs_image_file_ex_init_texture(&image);
#else
            gs_image_file_init_texture(&image);
#endif
            obs_leave_graphics();
        } else {
            blog(LOG_WARNING, "[talkture] Failed to load avatar image: %s", path.c_str());
            reset_graphics();
            path = new_path;
        }
    }

    void tick(uint64_t elapsed_ns) {
        if (!initialized || !image.loaded || !image.is_animated_gif) {
            return;
        }
#if LIBOBS_API_MAJOR_VER >= 33
        if (gs_image_file_ex_tick(&image, elapsed_ns)) {
            obs_enter_graphics();
            gs_image_file_ex_update_texture(&image);
            obs_leave_graphics();
        }
#else
        if (gs_image_file_tick(&image, elapsed_ns)) {
            obs_enter_graphics();
            gs_image_file_update_texture(&image);
            obs_leave_graphics();
        }
#endif
    }

    gs_texture_t *texture() const noexcept {
        if (!initialized || !image.loaded) {
            return nullptr;
        }
        return image.texture;
    }
};

struct TalkTureSource {
    obs_source_t *source = nullptr;
    obs_volmeter_t *volmeter = nullptr;

    // Lock-free audio thread -> video tick bridge (real-time audio safe).
    std::atomic<float> latest_db{-std::numeric_limits<float>::infinity()};
    std::atomic<int> volmeter_channels{1};

    // Protects non-audio-thread state shared between UI/update and graphics/tick/render.
    std::mutex state_mutex;
    AvatarFSM fsm;
    BlinkController blink;
    std::array<AvatarImageSlot, kAvatarSlotCount> images;
    uint32_t render_width = 0;
    uint32_t render_height = 0;
    std::string audio_source_name;
    bool volmeter_attached = false;
    float attach_retry_accum_sec = 0.0f;
};

const AvatarImageSlot *select_active_slot(const TalkTureSource &ctx) noexcept {
    std::array<bool, kAvatarSlotCount> available{};
    for (std::size_t i = 0; i < kAvatarSlotCount; ++i) {
        available[i] = (ctx.images[i].texture() != nullptr);
    }

    const std::size_t idx =
        resolve_avatar_slot(ctx.fsm.state(), ctx.blink.is_blinking(), available);
    return idx < kAvatarSlotCount ? &ctx.images[idx] : nullptr;
}

AvatarImageSlot *select_active_slot_mut(TalkTureSource &ctx) noexcept {
    std::array<bool, kAvatarSlotCount> available{};
    for (std::size_t i = 0; i < kAvatarSlotCount; ++i) {
        available[i] = (ctx.images[i].texture() != nullptr);
    }

    const std::size_t idx =
        resolve_avatar_slot(ctx.fsm.state(), ctx.blink.is_blinking(), available);
    return idx < kAvatarSlotCount ? &ctx.images[idx] : nullptr;
}

// Called on OBS audio thread: strictly lock-free, no allocations, no OBS calls.
void volmeter_callback(void *param, const float magnitude[MAX_AUDIO_CHANNELS],
                       const float peak[MAX_AUDIO_CHANNELS],
                       const float input_peak[MAX_AUDIO_CHANNELS]) {
    (void)magnitude;
    (void)input_peak;

    auto *ctx = static_cast<TalkTureSource *>(param);
    if (!ctx || !peak) {
        return;
    }

    int channels = ctx->volmeter_channels.load(std::memory_order_relaxed);
    if (channels < 1) {
        channels = 1;
    } else if (channels > MAX_AUDIO_CHANNELS) {
        channels = MAX_AUDIO_CHANNELS;
    }

    float max_peak_db = -std::numeric_limits<float>::infinity();
    for (int ch = 0; ch < channels; ++ch) {
        const float sample_db = peak[ch];
        if (!std::isnan(sample_db) && sample_db > max_peak_db) {
            max_peak_db = sample_db;
        }
    }

    ctx->latest_db.store(max_peak_db, std::memory_order_relaxed);
}

void detach_volmeter(TalkTureSource *ctx) {
    if (!ctx || !ctx->volmeter) {
        return;
    }
    obs_volmeter_detach_source(ctx->volmeter);
    ctx->latest_db.store(-std::numeric_limits<float>::infinity(), std::memory_order_relaxed);
    std::lock_guard<std::mutex> lock(ctx->state_mutex);
    ctx->volmeter_attached = false;
}

bool attach_volmeter_by_name(TalkTureSource *ctx, const std::string &target_name) {
    if (!ctx || !ctx->volmeter) {
        return false;
    }

    detach_volmeter(ctx);

    if (target_name.empty()) {
        return false;
    }

    obs_source_t *target = obs_get_source_by_name(target_name.c_str());
    if (!target) {
        return false;
    }

    bool attached = false;
    if (target != ctx->source) {
        attached = obs_volmeter_attach_source(ctx->volmeter, target);
        if (attached) {
            int channels = obs_volmeter_get_nr_channels(ctx->volmeter);
            if (channels < 1) {
                channels = 1;
            } else if (channels > MAX_AUDIO_CHANNELS) {
                channels = MAX_AUDIO_CHANNELS;
            }
            ctx->volmeter_channels.store(channels, std::memory_order_relaxed);
        }
    }
    obs_source_release(target);

    std::lock_guard<std::mutex> lock(ctx->state_mutex);
    ctx->volmeter_attached = attached;
    ctx->attach_retry_accum_sec = 0.0f;
    return attached;
}

const char *talkture_get_name(void *type_data) {
    (void)type_data;
    return obs_module_text("TalkTure.SourceName");
}

void talkture_get_defaults(obs_data_t *settings) {
    obs_data_set_default_string(settings, kSettingAudioSource, "");
    obs_data_set_default_string(settings, kSettingImgSilent, "");
    obs_data_set_default_string(settings, kSettingImgSilentBlink, "");
    obs_data_set_default_string(settings, kSettingImgQuiet, "");
    obs_data_set_default_string(settings, kSettingImgQuietBlink, "");
    obs_data_set_default_string(settings, kSettingImgLoud, "");
    obs_data_set_default_string(settings, kSettingImgLoudBlink, "");
    obs_data_set_default_double(settings, kSettingQuietDb, kDefaultQuietDb);
    obs_data_set_default_double(settings, kSettingLoudDb, kDefaultLoudDb);
    obs_data_set_default_int(settings, kSettingHoldMs, kDefaultHoldMs);
    obs_data_set_default_int(settings, kSettingBlinkIntervalMs, kDefaultBlinkIntervalMs);
    obs_data_set_default_int(settings, kSettingBlinkDurationMs, kDefaultBlinkDurationMs);
    obs_data_set_default_int(settings, kSettingRenderWidth, kDefaultRenderWidth);
    obs_data_set_default_int(settings, kSettingRenderHeight, kDefaultRenderHeight);
}

bool enum_audio_sources(void *param, obs_source_t *source) {
    auto *names = static_cast<std::vector<std::string> *>(param);
    if (!names || !source) {
        return true;
    }

    const uint32_t caps = obs_source_get_output_flags(source);
    if ((caps & OBS_SOURCE_AUDIO) == 0) {
        return true;
    }

    const char *name = obs_source_get_name(source);
    if (name && *name != '\0') {
        names->emplace_back(name);
    }
    return true;
}

obs_properties_t *talkture_get_properties(void *data) {
    auto *ctx = static_cast<TalkTureSource *>(data);
    obs_properties_t *props = obs_properties_create();

    obs_property_t *audio_prop = obs_properties_add_list(
        props, kSettingAudioSource, obs_module_text("TalkTure.AudioSource"), OBS_COMBO_TYPE_LIST,
        OBS_COMBO_FORMAT_STRING);
    obs_property_set_long_description(audio_prop,
                                      obs_module_text("TalkTure.AudioSource.Description"));
    obs_property_list_add_string(audio_prop, obs_module_text("TalkTure.AudioSource.None"), "");

    std::vector<std::string> audio_names;
    obs_enum_sources(enum_audio_sources, &audio_names);
    std::sort(audio_names.begin(), audio_names.end());
    audio_names.erase(std::unique(audio_names.begin(), audio_names.end()), audio_names.end());

    std::string current_audio;
    if (ctx) {
        std::lock_guard<std::mutex> lock(ctx->state_mutex);
        current_audio = ctx->audio_source_name;
    }

    bool current_found = current_audio.empty();
    for (const auto &name : audio_names) {
        obs_property_list_add_string(audio_prop, name.c_str(), name.c_str());
        if (name == current_audio) {
            current_found = true;
        }
    }
    if (!current_found) {
        const std::size_t idx = obs_property_list_add_string(audio_prop, current_audio.c_str(),
                                                             current_audio.c_str());
        obs_property_list_item_disable(audio_prop, idx, true);
    }

    const char *img_filter = obs_module_text("TalkTure.ImageFilter");

    obs_property_t *silent_prop = obs_properties_add_path(
        props, kSettingImgSilent, obs_module_text("TalkTure.ImgSilent"), OBS_PATH_FILE, img_filter,
        nullptr);
    obs_property_set_long_description(silent_prop,
                                      obs_module_text("TalkTure.ImgSilent.Description"));

    obs_property_t *silent_blink_prop = obs_properties_add_path(
        props, kSettingImgSilentBlink, obs_module_text("TalkTure.ImgSilentBlink"), OBS_PATH_FILE,
        img_filter, nullptr);
    obs_property_set_long_description(silent_blink_prop,
                                      obs_module_text("TalkTure.ImgSilentBlink.Description"));

    obs_property_t *quiet_img_prop = obs_properties_add_path(
        props, kSettingImgQuiet, obs_module_text("TalkTure.ImgQuiet"), OBS_PATH_FILE, img_filter,
        nullptr);
    obs_property_set_long_description(quiet_img_prop,
                                      obs_module_text("TalkTure.ImgQuiet.Description"));

    obs_property_t *quiet_blink_prop = obs_properties_add_path(
        props, kSettingImgQuietBlink, obs_module_text("TalkTure.ImgQuietBlink"), OBS_PATH_FILE,
        img_filter, nullptr);
    obs_property_set_long_description(quiet_blink_prop,
                                      obs_module_text("TalkTure.ImgQuietBlink.Description"));

    obs_property_t *loud_img_prop = obs_properties_add_path(
        props, kSettingImgLoud, obs_module_text("TalkTure.ImgLoud"), OBS_PATH_FILE, img_filter,
        nullptr);
    obs_property_set_long_description(loud_img_prop,
                                      obs_module_text("TalkTure.ImgLoud.Description"));

    obs_property_t *loud_blink_prop = obs_properties_add_path(
        props, kSettingImgLoudBlink, obs_module_text("TalkTure.ImgLoudBlink"), OBS_PATH_FILE,
        img_filter, nullptr);
    obs_property_set_long_description(loud_blink_prop,
                                      obs_module_text("TalkTure.ImgLoudBlink.Description"));

    obs_property_t *quiet_db_prop = obs_properties_add_float_slider(
        props, kSettingQuietDb, obs_module_text("TalkTure.QuietDb"), -96.0, 0.0, 0.5);
    obs_property_float_set_suffix(quiet_db_prop, " dB");
    obs_property_set_long_description(quiet_db_prop,
                                      obs_module_text("TalkTure.QuietDb.Description"));

    obs_property_t *loud_db_prop = obs_properties_add_float_slider(
        props, kSettingLoudDb, obs_module_text("TalkTure.LoudDb"), -96.0, 0.0, 0.5);
    obs_property_float_set_suffix(loud_db_prop, " dB");
    obs_property_set_long_description(loud_db_prop, obs_module_text("TalkTure.LoudDb.Description"));

    obs_property_t *hold_prop = obs_properties_add_int_slider(
        props, kSettingHoldMs, obs_module_text("TalkTure.HoldMs"), 0, 2000, 10);
    obs_property_int_set_suffix(hold_prop, " ms");
    obs_property_set_long_description(hold_prop, obs_module_text("TalkTure.HoldMs.Description"));

    obs_property_t *blink_interval_prop = obs_properties_add_int_slider(
        props, kSettingBlinkIntervalMs, obs_module_text("TalkTure.BlinkIntervalMs"), 0, 15000, 100);
    obs_property_int_set_suffix(blink_interval_prop, " ms");
    obs_property_set_long_description(blink_interval_prop,
                                      obs_module_text("TalkTure.BlinkIntervalMs.Description"));

    obs_property_t *blink_duration_prop = obs_properties_add_int_slider(
        props, kSettingBlinkDurationMs, obs_module_text("TalkTure.BlinkDurationMs"), 30, 1000, 10);
    obs_property_int_set_suffix(blink_duration_prop, " ms");
    obs_property_set_long_description(blink_duration_prop,
                                      obs_module_text("TalkTure.BlinkDurationMs.Description"));

    obs_property_t *width_prop = obs_properties_add_int(
        props, kSettingRenderWidth, obs_module_text("TalkTure.RenderWidth"), 0, 7680, 1);
    obs_property_int_set_suffix(width_prop, " px");
    obs_property_set_long_description(width_prop,
                                      obs_module_text("TalkTure.RenderWidth.Description"));

    obs_property_t *height_prop = obs_properties_add_int(
        props, kSettingRenderHeight, obs_module_text("TalkTure.RenderHeight"), 0, 4320, 1);
    obs_property_int_set_suffix(height_prop, " px");
    obs_property_set_long_description(height_prop,
                                      obs_module_text("TalkTure.RenderHeight.Description"));

    return props;
}

void talkture_update(void *data, obs_data_t *settings) {
    auto *ctx = static_cast<TalkTureSource *>(data);
    if (!ctx || !settings) {
        return;
    }

    const char *audio_name_cstr = obs_data_get_string(settings, kSettingAudioSource);
    const std::string new_audio_name = audio_name_cstr ? audio_name_cstr : "";

    constexpr std::array<const char *, kAvatarSlotCount> kSlotKeys = {
        kSettingImgSilent,     kSettingImgSilentBlink, kSettingImgQuiet,
        kSettingImgQuietBlink, kSettingImgLoud,        kSettingImgLoudBlink,
    };

    std::array<std::string, kAvatarSlotCount> new_paths;
    for (std::size_t i = 0; i < kAvatarSlotCount; ++i) {
        const char *cstr = obs_data_get_string(settings, kSlotKeys[i]);
        new_paths[i] = cstr ? cstr : "";
    }

    AvatarFSMConfig fsm_cfg;
    fsm_cfg.quiet_db = obs_data_get_double(settings, kSettingQuietDb);
    fsm_cfg.loud_db = obs_data_get_double(settings, kSettingLoudDb);
    fsm_cfg.hold_ms = static_cast<double>(obs_data_get_int(settings, kSettingHoldMs));

    BlinkConfig blink_cfg;
    blink_cfg.interval_ms =
        static_cast<double>(obs_data_get_int(settings, kSettingBlinkIntervalMs));
    blink_cfg.duration_ms =
        static_cast<double>(obs_data_get_int(settings, kSettingBlinkDurationMs));

    const long long raw_w = obs_data_get_int(settings, kSettingRenderWidth);
    const long long raw_h = obs_data_get_int(settings, kSettingRenderHeight);
    const uint32_t new_render_w = raw_w > 0 ? static_cast<uint32_t>(std::min(raw_w, 7680LL)) : 0;
    const uint32_t new_render_h = raw_h > 0 ? static_cast<uint32_t>(std::min(raw_h, 4320LL)) : 0;

    std::array<std::string, kAvatarSlotCount> cur_paths;
    {
        std::lock_guard<std::mutex> lock(ctx->state_mutex);
        for (std::size_t i = 0; i < kAvatarSlotCount; ++i) {
            cur_paths[i] = ctx->images[i].path;
        }
    }

    // Load changed images outside state_mutex so obs_enter_graphics() is never called
    // while holding state_mutex (avoids AB-BA deadlock with video_render).
    std::array<AvatarImageSlot, kAvatarSlotCount> staged_slots;
    std::array<bool, kAvatarSlotCount> slot_changed{};
    for (std::size_t i = 0; i < kAvatarSlotCount; ++i) {
        if (new_paths[i] != cur_paths[i]) {
            staged_slots[i].load(new_paths[i]);
            slot_changed[i] = true;
        }
    }

    bool audio_changed = false;
    {
        std::lock_guard<std::mutex> lock(ctx->state_mutex);
        ctx->fsm.configure(fsm_cfg);
        ctx->blink.configure(blink_cfg);
        ctx->render_width = new_render_w;
        ctx->render_height = new_render_h;
        for (std::size_t i = 0; i < kAvatarSlotCount; ++i) {
            if (slot_changed[i]) {
                std::swap(ctx->images[i], staged_slots[i]);
            }
        }

        if (new_audio_name != ctx->audio_source_name || !ctx->volmeter_attached) {
            ctx->audio_source_name = new_audio_name;
            ctx->attach_retry_accum_sec = 0.0f;
            audio_changed = true;
        }
    }

    // Free replaced textures outside state_mutex.
    for (std::size_t i = 0; i < kAvatarSlotCount; ++i) {
        if (slot_changed[i]) {
            staged_slots[i].reset_graphics();
        }
    }

    if (audio_changed) {
        attach_volmeter_by_name(ctx, new_audio_name);
    }
}

void talkture_load(void *data, obs_data_t *settings) {
    (void)settings;
    auto *ctx = static_cast<TalkTureSource *>(data);
    if (!ctx) {
        return;
    }

    std::string target_name;
    bool already_attached = false;
    {
        std::lock_guard<std::mutex> lock(ctx->state_mutex);
        target_name = ctx->audio_source_name;
        already_attached = ctx->volmeter_attached;
    }

    if (!already_attached && !target_name.empty()) {
        attach_volmeter_by_name(ctx, target_name);
    }
}

void *talkture_create(obs_data_t *settings, obs_source_t *source) {
    auto *ctx = new TalkTureSource();
    ctx->source = source;

    std::random_device rd;
    ctx->blink = BlinkController(BlinkConfig{}, rd());

    ctx->volmeter = obs_volmeter_create(OBS_FADER_LOG);
    if (ctx->volmeter) {
        obs_volmeter_add_callback(ctx->volmeter, volmeter_callback, ctx);
    } else {
        blog(LOG_ERROR, "[talkture] Failed to create obs_volmeter_t");
    }

    talkture_update(ctx, settings);
    return ctx;
}

void talkture_destroy(void *data) {
    auto *ctx = static_cast<TalkTureSource *>(data);
    if (!ctx) {
        return;
    }

    if (ctx->volmeter) {
        obs_volmeter_remove_callback(ctx->volmeter, volmeter_callback, ctx);
        obs_volmeter_detach_source(ctx->volmeter);
        obs_volmeter_destroy(ctx->volmeter);
        ctx->volmeter = nullptr;
    }

    std::array<AvatarImageSlot, kAvatarSlotCount> old_slots;
    {
        std::lock_guard<std::mutex> lock(ctx->state_mutex);
        for (std::size_t i = 0; i < kAvatarSlotCount; ++i) {
            std::swap(ctx->images[i], old_slots[i]);
        }
    }
    for (auto &slot : old_slots) {
        slot.reset_graphics();
    }

    delete ctx;
}

uint32_t talkture_get_width(void *data) {
    auto *ctx = static_cast<TalkTureSource *>(data);
    if (!ctx) {
        return 0;
    }
    std::lock_guard<std::mutex> lock(ctx->state_mutex);
    if (ctx->render_width > 0) {
        return ctx->render_width;
    }
    const AvatarImageSlot *slot = select_active_slot(*ctx);
    return slot ? slot->image.cx : 0;
}

uint32_t talkture_get_height(void *data) {
    auto *ctx = static_cast<TalkTureSource *>(data);
    if (!ctx) {
        return 0;
    }
    std::lock_guard<std::mutex> lock(ctx->state_mutex);
    if (ctx->render_height > 0) {
        return ctx->render_height;
    }
    const AvatarImageSlot *slot = select_active_slot(*ctx);
    return slot ? slot->image.cy : 0;
}

void talkture_video_tick(void *data, float seconds) {
    auto *ctx = static_cast<TalkTureSource *>(data);
    if (!ctx) {
        return;
    }

    const float current_db = ctx->latest_db.load(std::memory_order_relaxed);
    const double dt_ms = static_cast<double>(seconds) * 1000.0;
    const uint64_t elapsed_ns =
        seconds > 0.0f ? static_cast<uint64_t>(static_cast<double>(seconds) * 1000000000.0) : 0;

    std::string retry_target;
    {
        std::lock_guard<std::mutex> lock(ctx->state_mutex);
        ctx->fsm.update(static_cast<double>(current_db), dt_ms);
        ctx->blink.update(dt_ms);

        AvatarImageSlot *active_slot = select_active_slot_mut(*ctx);
        if (active_slot != nullptr) {
            active_slot->tick(elapsed_ns);
        }

        if (!ctx->volmeter_attached && !ctx->audio_source_name.empty()) {
            ctx->attach_retry_accum_sec += seconds > 0.0f ? seconds : 0.0f;
            if (ctx->attach_retry_accum_sec >= kRetryAttachIntervalSec) {
                ctx->attach_retry_accum_sec = 0.0f;
                retry_target = ctx->audio_source_name;
            }
        }
    }

    if (!retry_target.empty()) {
        attach_volmeter_by_name(ctx, retry_target);
    }
}

void talkture_video_render(void *data, gs_effect_t *effect) {
    auto *ctx = static_cast<TalkTureSource *>(data);
    if (!ctx || !effect) {
        return;
    }

    std::lock_guard<std::mutex> lock(ctx->state_mutex);
    const AvatarImageSlot *slot = select_active_slot(*ctx);
    if (!slot) {
        return;
    }

    gs_texture_t *tex = slot->texture();
    if (!tex) {
        return;
    }

    const uint32_t draw_w = ctx->render_width > 0 ? ctx->render_width : slot->image.cx;
    const uint32_t draw_h = ctx->render_height > 0 ? ctx->render_height : slot->image.cy;
    if (draw_w == 0 || draw_h == 0) {
        return;
    }

    const bool previous = gs_framebuffer_srgb_enabled();
    gs_enable_framebuffer_srgb(true);

    gs_eparam_t *const param = gs_effect_get_param_by_name(effect, "image");
    if (!param) {
        gs_enable_framebuffer_srgb(previous);
        return;
    }
    gs_effect_set_texture_srgb(param, tex);
    gs_draw_sprite(tex, 0, draw_w, draw_h);

    gs_enable_framebuffer_srgb(previous);
}

} // namespace

void register_talkture_source() {
    obs_source_info info{};
    info.id = kSourceId;
    info.type = OBS_SOURCE_TYPE_INPUT;
    info.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_SRGB;
    info.get_name = talkture_get_name;
    info.create = talkture_create;
    info.destroy = talkture_destroy;
    info.get_width = talkture_get_width;
    info.get_height = talkture_get_height;
    info.get_defaults = talkture_get_defaults;
    info.get_properties = talkture_get_properties;
    info.update = talkture_update;
    info.load = talkture_load;
    info.video_tick = talkture_video_tick;
    info.video_render = talkture_video_render;

    obs_register_source(&info);
}

} // namespace talkture
