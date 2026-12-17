#include "talkture-source.hpp"

#include <obs-module.h>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("talkture", "en-US")

const char *obs_module_name(void) {
    return "TalkTure Avatar";
}

const char *obs_module_description(void) {
    return "Audio-reactive multi-state avatar source for OBS Studio.";
}

bool obs_module_load(void) {
    talkture::register_talkture_source();
    blog(LOG_INFO, "[talkture] Plugin loaded successfully");
    return true;
}

void obs_module_unload(void) {
    blog(LOG_INFO, "[talkture] Plugin unloaded");
}
