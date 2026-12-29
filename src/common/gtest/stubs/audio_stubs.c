/*
 * Copyright (c) 2024-2025 Thomas Hugo Williams
 * License MIT <https://opensource.org/licenses/MIT>
 */

#include "../../audio.h"

MmResult audio_background_tasks() { return kOk; }
MmResult audio_term() { return kOk; }
const char *audio_state_name(void) { return "OFF"; }
const char *audio_track_name(void) { return "OFF"; }
