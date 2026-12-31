/*
 * Copyright (c) 2024-2026 Thomas Hugo Williams
 * License MIT <https://opensource.org/licenses/MIT>
 */

#include <gmock/gmock.h>  // Needed for EXPECT_THAT.
#include <gtest/gtest.h>

extern "C" {

#include <SDL.h>

#include "../error.h"
#include "../features.h"
#include "../graphics.h"
#include "../mmb4l.h"
#include "../../third_party/spbmp.h"

// Defined in "main.c"
char *CFunctionFlash;
char *CFunctionLibrary;
ErrorState *mmb_error_state_ptr = &mmb_normal_error_state;
Features mmb_features;
Options mmb_options;
ErrorState mmb_normal_error_state;

void MMgetline(int fnbr, char *p) {}

// Defined in "common/keyboard.c"
MmResult keyboard_key_down(const SDL_Keysym *keysym) { return kError; }
MmResult keyboard_key_up(const SDL_Keysym *keysym) { return kError; }
void keyboard_text_input(const char *text) { (void) text; }

// Defined in "common/program.c"
char CurrentFile[STRINGSIZE];

// Defined in "common/prompt.c"
MmResult prompt_getc(int *ch) {
    *ch = -1;
    return kOk;
}

// Defined in "common/spbmp.c"
void spbmp_init(
    SpBmpFileReadCb file_read_cb,
    SpBmpFileWriteCb file_write_cb,
    SpBmpGetPixelCb get_pixel_cb,
    SpBmpSetPixelCb set_pixel_cb,
    SpBmpAbortCheckCb abort_check_cb) {}
SpBmpResult spbmp_read(void *file, int x, int y, void *userdata) { return kSpBmpError; }
SpBmpResult spbmp_write(void *file, SpBmpFormat format, void *userdata, int x, int y, int width,
                        int height) {
    return kSpBmpError;
}

// Defined in "common/sprite.c"
MmResult sprite_hide(MmSurface *sprite) { return kOk; }
MmResult sprite_init() { return kOk; }
MmResult sprite_term() { return kOk; }

// Defined in "core/MMBasic.c"
const char *CurrentLinePtr = NULL;
int LocalIndex = 0;

MMINTEGER getinteger(const char *p) { return 0; }
MMINTEGER getint(const char *p, MMINTEGER min, MMINTEGER max) { return 0; }
void makeargs(const char **tp, int maxargs, char *argbuf, char *argv[], int *argc,
              const DelimType *delim) {}
void perform_background_tasks() {}

}  // extern "C"

class GraphicsTest : public ::testing::Test {
   protected:
    void SetUp() override {
        graphics_init();
        OPTIONS_SET_SIMULATE(kSimulateMmb4l);
    }

    void TearDown() override {
        EXPECT_EQ(kOk, graphics_term());
    }
};

TEST_F(GraphicsTest, SpriteCreate_WithIdZero_Fails) {
    EXPECT_EQ(kGraphicsInvalidSpriteIdZero, graphics_sprite_create(0, 100, 100));
}

TEST_F(GraphicsTest, WindowCreate_GivenExistingSurface_ReturnsAlreadyExistsAndPreservesSurface) {
    EXPECT_EQ(kOk, graphics_surface_destroy_all());
    EXPECT_EQ(kOk, graphics_buffer_create(0, 8, 8));
    uint32_t *pixels = graphics_surfaces[0].pixels;

    EXPECT_EQ(kGraphicsSurfaceAlreadyExists,
              graphics_window_create(0, 320, 240, -1, -1, 1, NULL, NULL, false));
    EXPECT_EQ(kGraphicsBuffer, graphics_surfaces[0].type);
    EXPECT_EQ(pixels, graphics_surfaces[0].pixels);
}

TEST_F(GraphicsTest, Console_GivenSimulatingGamemite_IsBoth) {
    OPTIONS_SET_SIMULATE(kSimulateGamemite);

    EXPECT_EQ(kBoth, mmb_features.console);
    EXPECT_EQ(kBoth, mmb_options.console);
}

TEST_F(GraphicsTest, GetDefaultWindowTitle_GivenNoCurrentFile) {
    char title[STRINGSIZE];
    CurrentFile[0] = '\0';

    OPTIONS_SET_SIMULATE(kSimulateMmb4l);
    graphics_mode = 2;
    EXPECT_EQ(kOk, graphics_get_default_window_title(0, title, STRINGSIZE));
    EXPECT_STREQ("MMBasic - Window 0", title);
    EXPECT_EQ(kOk, graphics_get_default_window_title(1, title, STRINGSIZE));
    EXPECT_STREQ("MMBasic - Window 1", title);

    OPTIONS_SET_SIMULATE(kSimulateCmm2);
    graphics_mode = 2;
    EXPECT_EQ(kOk, graphics_get_default_window_title(0, title, STRINGSIZE));
    EXPECT_STREQ("Colour Maximite 2 - Mode 2", title);

    OPTIONS_SET_SIMULATE(kSimulateMmb4w);
    graphics_mode = 2;
    EXPECT_EQ(kOk, graphics_get_default_window_title(0, title, STRINGSIZE));
    EXPECT_STREQ("MMBasic for Windows - Mode 2", title);

    OPTIONS_SET_SIMULATE(kSimulateGamemite);
    graphics_mode = 2;
    EXPECT_EQ(kOk, graphics_get_default_window_title(0, title, STRINGSIZE));
    EXPECT_STREQ("Game*Mite", title);

    OPTIONS_SET_SIMULATE(kSimulatePicomiteVga);
    graphics_mode = 2;
    EXPECT_EQ(kOk, graphics_get_default_window_title(0, title, STRINGSIZE));
    EXPECT_STREQ("PicoMiteVGA - Mode 2", title);
}

TEST_F(GraphicsTest, GetDefaultWindowTitle_GivenCurrentFile) {
    char title[STRINGSIZE];
    snprintf(CurrentFile, STRINGSIZE, "foo/bar");

    OPTIONS_SET_SIMULATE(kSimulateMmb4l);
    graphics_mode = 2;
    EXPECT_EQ(kOk, graphics_get_default_window_title(0, title, STRINGSIZE));
    EXPECT_STREQ("MMBasic - Window 0: foo/bar", title);
    EXPECT_EQ(kOk, graphics_get_default_window_title(1, title, STRINGSIZE));
    EXPECT_STREQ("MMBasic - Window 1: foo/bar", title);

    OPTIONS_SET_SIMULATE(kSimulateCmm2);
    graphics_mode = 2;
    EXPECT_EQ(kOk, graphics_get_default_window_title(0, title, STRINGSIZE));
    EXPECT_STREQ("Colour Maximite 2 - Mode 2: foo/bar", title);

    OPTIONS_SET_SIMULATE(kSimulateMmb4w);
    graphics_mode = 2;
    EXPECT_EQ(kOk, graphics_get_default_window_title(0, title, STRINGSIZE));
    EXPECT_STREQ("MMBasic for Windows - Mode 2: foo/bar", title);

    OPTIONS_SET_SIMULATE(kSimulateGamemite);
    graphics_mode = 2;
    EXPECT_EQ(kOk, graphics_get_default_window_title(0, title, STRINGSIZE));
    EXPECT_STREQ("Game*Mite: foo/bar", title);

    OPTIONS_SET_SIMULATE(kSimulatePicomiteVga);
    graphics_mode = 2;
    EXPECT_EQ(kOk, graphics_get_default_window_title(0, title, STRINGSIZE));
    EXPECT_STREQ("PicoMiteVGA - Mode 2: foo/bar", title);

    // Title will exactly fill the buffer.
    EXPECT_EQ(kOk, graphics_get_default_window_title(0, title, 30));
    EXPECT_STREQ("PicoMiteVGA - Mode 2: foo/bar", title);

    // Title is longer than the buffer.
    EXPECT_EQ(kOk, graphics_get_default_window_title(0, title, 29));
    EXPECT_STREQ("PicoMiteVGA - Mode 2: foo/ba", title);
}

#define EXPECT_SURFACE_TYPE(id, type_, expected) \
    { \
        char out[STRINGSIZE]; \
        graphics_surfaces[id].type = type_; \
        EXPECT_EQ(kOk, graphics_type_as_string(&graphics_surfaces[id], out, STRINGSIZE)); \
        EXPECT_STREQ(expected, out); \
    }

TEST_F(GraphicsTest, TypeAsString_GivenNotSimulatingOther) {
    OPTIONS_SET_SIMULATE(kSimulateMmb4l);

    // Initialise all the surfaces as (tiny) buffers.
    EXPECT_EQ(kOk, graphics_surface_destroy_all());
    for (MmSurfaceId id = 0; id <= GRAPHICS_MAX_ID; ++id) {
        EXPECT_EQ(kOk, graphics_buffer_create(id, 8, 8));
    }

    for (MmSurfaceId id = 0; id <= GRAPHICS_MAX_ID; ++id) {
        EXPECT_SURFACE_TYPE(id, kGraphicsNone, "None");
        EXPECT_SURFACE_TYPE(id, kGraphicsWindow, "Window");
        EXPECT_SURFACE_TYPE(id, kGraphicsBuffer, "Buffer");
        EXPECT_SURFACE_TYPE(id, kGraphicsSprite, "Sprite (Active)");
        EXPECT_SURFACE_TYPE(id, kGraphicsInactiveSprite, "Sprite (Inactive)");
    }
}

TEST_F(GraphicsTest, TypeAsString_GivenSimulatingCmm2) {
    OPTIONS_SET_SIMULATE(kSimulateCmm2);

    // Initialise all the surfaces as (tiny) buffers.
    EXPECT_EQ(kOk, graphics_surface_destroy_all());
    for (MmSurfaceId id = 0; id <= GRAPHICS_MAX_ID; ++id) {
        EXPECT_EQ(kOk, graphics_buffer_create(id, 8, 8));
    }

    // Window with 0 <= id <= 63 is a "Page <id>"
    EXPECT_SURFACE_TYPE(0, kGraphicsWindow, "Page 0");
    EXPECT_SURFACE_TYPE(63, kGraphicsWindow, "Page 63");

    // Window with id >= 64 is a "Window"
    EXPECT_SURFACE_TYPE(64, kGraphicsWindow, "Window");

    // Buffer with 0 <= id <= 63 is a "Page <id>"
    EXPECT_SURFACE_TYPE(0, kGraphicsBuffer, "Page 0");
    EXPECT_SURFACE_TYPE(63, kGraphicsBuffer, "Page 63");

    // Buffer with 64 <= id <= 127 is a "Buffer <id - 63>"
    EXPECT_SURFACE_TYPE(64, kGraphicsBuffer, "Buffer 1");
    EXPECT_SURFACE_TYPE(127, kGraphicsBuffer, "Buffer 64");

    // Buffer with id >= 128 is a "Buffer"
    EXPECT_SURFACE_TYPE(128, kGraphicsBuffer, "Buffer");

    // Inactive Sprite with 128 <= id <= 191 is a "Sprite <id - 127> (Inactive)"
    EXPECT_SURFACE_TYPE(128, kGraphicsInactiveSprite, "Sprite #1 (Inactive)");
    EXPECT_SURFACE_TYPE(191, kGraphicsInactiveSprite, "Sprite #64 (Inactive)");

    // Inactive Sprite with id >= 192 is a "Sprite id (Inactive)"
    EXPECT_SURFACE_TYPE(192, kGraphicsInactiveSprite, "Sprite (Inactive)");

    // Active Sprite with 128 <= id <= 191 is a "Sprite <id - 127> (Active)"
    EXPECT_SURFACE_TYPE(128, kGraphicsSprite, "Sprite #1 (Active)");
    EXPECT_SURFACE_TYPE(191, kGraphicsSprite, "Sprite #64 (Active)");

    // Active Sprite with id >= 192 is a "Sprite id (Inactive)"
    EXPECT_SURFACE_TYPE(192, kGraphicsSprite, "Sprite (Active)");
}

TEST_F(GraphicsTest, TypeAsString_GivenSimulatingMmb4w) {
    OPTIONS_SET_SIMULATE(kSimulateMmb4w);

    // Initialise all the surfaces as (tiny) buffers.
    EXPECT_EQ(kOk, graphics_surface_destroy_all());
    for (MmSurfaceId id = 0; id <= GRAPHICS_MAX_ID; ++id) {
        EXPECT_EQ(kOk, graphics_buffer_create(id, 8, 8));
    }

    // Window with 0 <= id <= 63 is a "Page <id>"
    EXPECT_SURFACE_TYPE(0, kGraphicsWindow, "Page 0");
    EXPECT_SURFACE_TYPE(63, kGraphicsWindow, "Page 63");

    // Window with id >= 64 is a "Window"
    EXPECT_SURFACE_TYPE(64, kGraphicsWindow, "Window");

    // Buffer with 0 <= id <= 63 is a "Page <id>"
    EXPECT_SURFACE_TYPE(0, kGraphicsBuffer, "Page 0");
    EXPECT_SURFACE_TYPE(63, kGraphicsBuffer, "Page 63");

    // Buffer with 64 <= id <= 127 is a "Buffer <id - 63>"
    EXPECT_SURFACE_TYPE(64, kGraphicsBuffer, "Buffer 1");
    EXPECT_SURFACE_TYPE(127, kGraphicsBuffer, "Buffer 64");

    // Buffer with id >= 128 is a "Buffer"
    EXPECT_SURFACE_TYPE(128, kGraphicsBuffer, "Buffer");

    // Inactive Sprite with 128 <= id <= 191 is a "Sprite <id - 127> (Inactive)"
    EXPECT_SURFACE_TYPE(128, kGraphicsInactiveSprite, "Sprite #1 (Inactive)");
    EXPECT_SURFACE_TYPE(191, kGraphicsInactiveSprite, "Sprite #64 (Inactive)");

    // Inactive Sprite with id >= 192 is a "Sprite id (Inactive)"
    EXPECT_SURFACE_TYPE(192, kGraphicsInactiveSprite, "Sprite (Inactive)");

    // Active Sprite with 128 <= id <= 191 is a "Sprite <id - 127> (Active)"
    EXPECT_SURFACE_TYPE(128, kGraphicsSprite, "Sprite #1 (Active)");
    EXPECT_SURFACE_TYPE(191, kGraphicsSprite, "Sprite #64 (Active)");

    // Active Sprite with id >= 192 is a "Sprite id (Inactive)"
    EXPECT_SURFACE_TYPE(192, kGraphicsSprite, "Sprite (Active)");
}

TEST_F(GraphicsTest, TypeAsString_GivenSimulatingGamemite) {
    OPTIONS_SET_SIMULATE(kSimulateGamemite);

    // Initialise all the surfaces as (tiny) buffers.
    EXPECT_EQ(kOk, graphics_surface_destroy_all());
    for (MmSurfaceId id = 0; id <= GRAPHICS_MAX_ID; ++id) {
        EXPECT_EQ(kOk, graphics_buffer_create(id, 8, 8));
    }

    // Window with id == 0 is the "Display"
    EXPECT_SURFACE_TYPE(0, kGraphicsWindow, "Display");

    // Buffer with id == 1 is "Buffer N"
    EXPECT_SURFACE_TYPE(1, kGraphicsBuffer, "Buffer N");

    // Buffer with id == 2 is "Buffer F"
    EXPECT_SURFACE_TYPE(2, kGraphicsBuffer, "Buffer F");

    // Buffer with id == 3 is "Buffer L"
    EXPECT_SURFACE_TYPE(3, kGraphicsBuffer, "Buffer L");

    // Buffer with id == 4 is "Buffer 2"
    EXPECT_SURFACE_TYPE(4, kGraphicsBuffer, "Buffer 2");

    // Window with id >= 1 is a "Window"
    EXPECT_SURFACE_TYPE(1, kGraphicsWindow, "Window");

    // Buffer with 5 <= id <= 63 is a "Buffer"
    EXPECT_SURFACE_TYPE(5, kGraphicsBuffer, "Buffer");
    EXPECT_SURFACE_TYPE(63, kGraphicsBuffer, "Buffer");

    // Buffer with 64 <= id <= 127 is a "Buffer <id - 63>"
    EXPECT_SURFACE_TYPE(64, kGraphicsBuffer, "Buffer 1");
    EXPECT_SURFACE_TYPE(127, kGraphicsBuffer, "Buffer 64");

    // Buffer with id >= 128 is a "Buffer"
    EXPECT_SURFACE_TYPE(128, kGraphicsBuffer, "Buffer");

    // Inactive Sprite with 128 <= id <= 191 is a "Sprite <id - 127> (Inactive)"
    EXPECT_SURFACE_TYPE(128, kGraphicsInactiveSprite, "Sprite #1 (Inactive)");
    EXPECT_SURFACE_TYPE(191, kGraphicsInactiveSprite, "Sprite #64 (Inactive)");

    // Inactive Sprite with id >= 192 is a "Sprite id (Inactive)"
    EXPECT_SURFACE_TYPE(192, kGraphicsInactiveSprite, "Sprite (Inactive)");

    // Active Sprite with 128 <= id <= 191 is a "Sprite <id - 127> (Active)"
    EXPECT_SURFACE_TYPE(128, kGraphicsSprite, "Sprite #1 (Active)");
    EXPECT_SURFACE_TYPE(191, kGraphicsSprite, "Sprite #64 (Active)");

    // Active Sprite with id >= 192 is a "Sprite id (Inactive)"
    EXPECT_SURFACE_TYPE(192, kGraphicsSprite, "Sprite (Active)");
}

TEST_F(GraphicsTest, TypeAsString_GivenSimulatingPicomiteVga) {
    OPTIONS_SET_SIMULATE(kSimulatePicomiteVga);

    // Initialise all the surfaces as (tiny) buffers.
    EXPECT_EQ(kOk, graphics_surface_destroy_all());
    for (MmSurfaceId id = 0; id <= GRAPHICS_MAX_ID; ++id) {
        EXPECT_EQ(kOk, graphics_buffer_create(id, 8, 8));
    }

    // Window with id == 0 is the "Display"
    EXPECT_SURFACE_TYPE(0, kGraphicsWindow, "Display");

    // Buffer with id == 1 is "Buffer N"
    EXPECT_SURFACE_TYPE(1, kGraphicsBuffer, "Buffer N");

    // Buffer with id == 2 is "Buffer F"
    EXPECT_SURFACE_TYPE(2, kGraphicsBuffer, "Buffer F");

    // Buffer with id == 3 is "Buffer L"
    EXPECT_SURFACE_TYPE(3, kGraphicsBuffer, "Buffer L");

    // Buffer with id == 4 is "Buffer 2"
    EXPECT_SURFACE_TYPE(4, kGraphicsBuffer, "Buffer 2");

    // Window with id >= 1 is a "Window"
    EXPECT_SURFACE_TYPE(1, kGraphicsWindow, "Window");

    // Buffer with 5 <= id <= 63 is a "Buffer"
    EXPECT_SURFACE_TYPE(5, kGraphicsBuffer, "Buffer");
    EXPECT_SURFACE_TYPE(63, kGraphicsBuffer, "Buffer");

    // Buffer with 64 <= id <= 127 is a "Buffer <id - 63>"
    EXPECT_SURFACE_TYPE(64, kGraphicsBuffer, "Buffer 1");
    EXPECT_SURFACE_TYPE(127, kGraphicsBuffer, "Buffer 64");

    // Buffer with id >= 128 is a "Buffer"
    EXPECT_SURFACE_TYPE(128, kGraphicsBuffer, "Buffer");

    // Inactive Sprite with 128 <= id <= 191 is a "Sprite <id - 127> (Inactive)"
    EXPECT_SURFACE_TYPE(128, kGraphicsInactiveSprite, "Sprite #1 (Inactive)");
    EXPECT_SURFACE_TYPE(191, kGraphicsInactiveSprite, "Sprite #64 (Inactive)");

    // Inactive Sprite with id >= 192 is a "Sprite id (Inactive)"
    EXPECT_SURFACE_TYPE(192, kGraphicsInactiveSprite, "Sprite (Inactive)");

    // Active Sprite with 128 <= id <= 191 is a "Sprite <id - 127> (Active)"
    EXPECT_SURFACE_TYPE(128, kGraphicsSprite, "Sprite #1 (Active)");
    EXPECT_SURFACE_TYPE(191, kGraphicsSprite, "Sprite #64 (Active)");

    // Active Sprite with id >= 192 is a "Sprite id (Inactive)"
    EXPECT_SURFACE_TYPE(192, kGraphicsSprite, "Sprite (Active)");
}

class SurfaceWriteTest : public GraphicsTest {};

TEST_F(SurfaceWriteTest, When_IdEqualsNone_ExpectCurrentSurfaceIsNull) {
    EXPECT_EQ(kOk, graphics_surface_write(GRAPHICS_NONE));
    EXPECT_EQ(nullptr, graphics_current);
}

TEST_F(SurfaceWriteTest, When_IdIsExistingSurface_ExpectCurrentSurfaceIsExistingSurface) {
    ASSERT_EQ(kOk, graphics_buffer_create(0, 100, 100));
    EXPECT_EQ(kOk, graphics_surface_write(0));
    EXPECT_EQ(&graphics_surfaces[0], graphics_current);
}

TEST_F(SurfaceWriteTest, When_IdIsNonExistentSurface_ExpectInternalError) {
    EXPECT_EQ(kGraphicsInvalidWriteSurface, graphics_surface_write(GRAPHICS_MAX_SURFACES - 1));
}

class SurfaceWriteDefaultTest : public ::testing::TestWithParam<std::pair<OptionsSimulate, MmSurfaceId>> {
   protected:
    void SetUp() override {
        graphics_init();
        OPTIONS_SET_SIMULATE(GetParam().first);
    }

    void TearDown() override {
        EXPECT_EQ(kOk, graphics_term());
    }
};

TEST_P(SurfaceWriteDefaultTest, WhenIdIsDefaultSurface_ExpectCurrentSurfaceIsPlatformDefault) {
    const MmSurfaceId expected_id = GetParam().second;
    ASSERT_EQ(kOk, graphics_buffer_create(expected_id, 100, 100));
    EXPECT_EQ(kOk, graphics_surface_write(GRAPHICS_SURFACE_DEFAULT));
    EXPECT_EQ(&graphics_surfaces[expected_id], graphics_current);
}

INSTANTIATE_TEST_SUITE_P(
    AllGraphicsTypes,
    SurfaceWriteDefaultTest,
    ::testing::Values(
        std::make_pair(kSimulateCmm2,        MmSurfaceId(0)),
        std::make_pair(kSimulateMmb4l,       MmSurfaceId(0)),
        std::make_pair(kSimulateMmb4w,       MmSurfaceId(0)),
        std::make_pair(kSimulatePicomiteHdmi, MmSurfaceId(GRAPHICS_SURFACE_N)),
        std::make_pair(kSimulatePicomiteVga,  MmSurfaceId(GRAPHICS_SURFACE_N)),
        std::make_pair(kSimulatePicomiteVgaUsb, MmSurfaceId(GRAPHICS_SURFACE_N)),
        std::make_pair(kSimulateGamemite,    MmSurfaceId(GRAPHICS_SURFACE_N)),
        std::make_pair(kSimulatePicocalc,    MmSurfaceId(GRAPHICS_SURFACE_N))
    )
);

class SurfaceWriteTestP : public ::testing::TestWithParam<OptionsSimulate> {
   protected:
    void SetUp() override {
        sim = GetParam();
        graphics_init();
        OPTIONS_SET_SIMULATE(sim);
    }

    void TearDown() override {
        EXPECT_EQ(kOk, graphics_term());
    }

    OptionsSimulate sim;
};

TEST_P(SurfaceWriteTestP,
       CursorStashBehaviourWhenIdIsNone) {
    ASSERT_EQ(kOk, graphics_buffer_create(63, 100, 100));
    ASSERT_EQ(kOk, graphics_surface_write(63));
    graphics_current->cursor_x = 42;
    graphics_current->cursor_y = 99;
    graphics_surfaces[0].cursor_x = 7;
    graphics_surfaces[0].cursor_y = 8;

    EXPECT_EQ(kOk, graphics_surface_write(GRAPHICS_NONE));

    if (sim == kSimulateMmb4l) {
        // Does not stash cursor position on surface 0
        EXPECT_EQ(7, graphics_surfaces[0].cursor_x);
        EXPECT_EQ(8, graphics_surfaces[0].cursor_y);
    } else {
        // Stashes cursor position on surface 0
        EXPECT_EQ(42, graphics_surfaces[0].cursor_x);
        EXPECT_EQ(99, graphics_surfaces[0].cursor_y);
    }
}

TEST_P(SurfaceWriteTestP,
       CursorRestoredToNewSurfaceWhenSwitchingSurfaces) {
    ASSERT_EQ(kOk, graphics_buffer_create(62, 100, 100));
    ASSERT_EQ(kOk, graphics_buffer_create(63, 100, 100));
    ASSERT_EQ(kOk, graphics_surface_write(62));
    graphics_current->cursor_x = 42;
    graphics_current->cursor_y = 99;
    graphics_surfaces[63].cursor_x = 7;
    graphics_surfaces[63].cursor_y = 8;

    EXPECT_EQ(kOk, graphics_surface_write(63));

    if (sim == kSimulateMmb4l) {
        // Does not copy cursor position to new surface
        EXPECT_EQ(7, graphics_surfaces[63].cursor_x);
        EXPECT_EQ(8, graphics_surfaces[63].cursor_y);
    } else {
        // Copies cursor position from old surface to new surface
        EXPECT_EQ(42, graphics_surfaces[63].cursor_x);
        EXPECT_EQ(99, graphics_surfaces[63].cursor_y);
    }
}

TEST_P(SurfaceWriteTestP,
       CursorRestoredFromSurface0WhenCurrentIsNull) {
    ASSERT_EQ(kOk, graphics_buffer_create(63, 100, 100));
    // graphics_current is NULL after graphics_init(), no surface_write needed
    graphics_surfaces[0].cursor_x = 42;
    graphics_surfaces[0].cursor_y = 99;
    graphics_surfaces[63].cursor_x = 7;
    graphics_surfaces[63].cursor_y = 8;

    EXPECT_EQ(kOk, graphics_surface_write(63));

    if (sim == kSimulateMmb4l) {
        // Does not change cursor position of new surface
        EXPECT_EQ(7, graphics_surfaces[63].cursor_x);
        EXPECT_EQ(8, graphics_surfaces[63].cursor_y);
    } else {
        // COpies cursor position from surface 0 to the new surface
        EXPECT_EQ(42, graphics_surfaces[63].cursor_x);
        EXPECT_EQ(99, graphics_surfaces[63].cursor_y);
    }
}

INSTANTIATE_TEST_SUITE_P(
    AllPlatforms,
    SurfaceWriteTestP,
    testing::Range(
        static_cast<OptionsSimulate>(kSimulateUnspecified + 1),
        kSimulateCount
    ),
    [](const testing::TestParamInfo<OptionsSimulate>& info) {
        std::string s = options_simulate_to_string(info.param);
        std::replace_if(s.begin(), s.end(), [](char c) { return !std::isalnum(c); }, '_');
        return s;
    }
);
