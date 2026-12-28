/*
 * Copyright (c) 2026 Thomas Hugo Williams
 * License MIT <https://opensource.org/licenses/MIT>
 */

#include <gtest/gtest.h>
#include <string>

extern "C" {

#include "../console.h"
#include "../console_private.h"
#include "../options.h"

Options mmb_options = {};

static ConsoleState *console_state = nullptr;
static int cursor_x = 0;
static int cursor_y = 0;
static int cursor_sync_count = 0;

MmResult console_init_platform(ConsoleState *state) {
    console_state = state;
    state->width = 10;
    state->height = 4;
    state->x = 0;
    state->y = 0;
    return kOk;
}

MmResult console_term_platform() {
    return kOk;
}

MmResult console_sync_size(int timeout_ms) {
    (void) timeout_ms;
    console_state->width = 10;
    console_state->height = 4;
    return kOk;
}

MmResult console_sync_cursor_pos(int timeout_ms) {
    (void) timeout_ms;
    ++cursor_sync_count;
    console_state->x = cursor_x;
    console_state->y = cursor_y;
    return kOk;
}

void console_putc_raw(char c);
void console_putc_raw_n(const char *p, int count);

}

static std::string raw_output;

extern "C" {

void console_putc_raw(char c) {
    raw_output.push_back(c);
}

void console_putc_raw_n(const char *p, int count) {
    raw_output.append(p, count);
}

}

class ConsolePutcTest : public ::testing::Test {
protected:
    void SetUp() override {
        raw_output.clear();
        cursor_x = 0;
        cursor_y = 0;
        cursor_sync_count = 0;
        mmb_options = {};

        ASSERT_EQ(kOk, console_init(false));
        ASSERT_EQ(kOk, console_sync());
        cursor_sync_count = 0;
        raw_output.clear();
    }

    void TearDown() override {
        EXPECT_EQ(kOk, console_term());
    }
};

TEST_F(ConsolePutcTest, SgrDoesNotAdvanceCursorAndIsWrittenUnchanged) {
    const std::string output = "A\033[31mB";
    for (char c : output) {
        console_putc(c);
    }

    int x = -1;
    int y = -1;
    ASSERT_EQ(kOk, console_get_cursor_pos(&x, &y));

    EXPECT_EQ(2, x);
    EXPECT_EQ(0, y);
    EXPECT_EQ(0, cursor_sync_count);
    EXPECT_EQ(output, raw_output);
}

TEST_F(ConsolePutcTest, ConsoleWriteKeepsSgrOutOfCursorTracking) {
    const std::string output = "A\033[31mB";
    EXPECT_EQ(output.size(), console_write(output.data(), output.size()));

    int x = -1;
    int y = -1;
    ASSERT_EQ(kOk, console_get_cursor_pos(&x, &y));

    EXPECT_EQ(2, x);
    EXPECT_EQ(0, y);
    EXPECT_EQ(output, raw_output);
}

TEST_F(ConsolePutcTest, NonSgrCsiResynchronizesCursorPosition) {
    cursor_x = 4;
    cursor_y = 2;
    const std::string sequence = "\033[5;5H";
    for (char c : sequence) {
        console_putc(c);
    }

    int x = -1;
    int y = -1;
    ASSERT_EQ(kOk, console_get_cursor_pos(&x, &y));

    EXPECT_EQ(4, x);
    EXPECT_EQ(2, y);
    EXPECT_EQ(1, cursor_sync_count);
    EXPECT_EQ(sequence, raw_output);
}
