/*
 * Copyright (c) 2026 Thomas Hugo Williams
 * License MIT <https://opensource.org/licenses/MIT>
 */

#include "../../keybuf.h"

static char keybuf_stub_chars[1024];
static int keybuf_stub_chars_count = 0;

int keybuf_count(void) { return 0; }
void keybuf_clear(void) { }
int keybuf_get(void) { return -1; }
bool keybuf_isatty(void) { return true; }
void keybuf_put(char ch) {
    if (keybuf_stub_chars_count < (int) sizeof(keybuf_stub_chars)) {
        keybuf_stub_chars[keybuf_stub_chars_count++] = ch;
    }
}
bool keybuf_exhausted() { return false; }

void keybuf_stub_clear(void) { keybuf_stub_chars_count = 0; }
int keybuf_stub_count(void) { return keybuf_stub_chars_count; }
char keybuf_stub_get(int index) { return keybuf_stub_chars[index]; }
