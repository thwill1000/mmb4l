/*
 * Copyright (c) 2021-2026 Thomas Hugo Williams
 * License MIT <https://opensource.org/licenses/MIT>
 */

#include <filesystem>
#include <gtest/gtest.h>

extern "C" {

#include "../codepage.h"
#include "../cstring.h"
#include "../options.h"
#include "../utility.h"

// Defined in "common/prompt.c"
MmResult prompt_getc(int *ch) {
    *ch = -1;
    return kOk;
}

}

#if defined(_WIN32)
    #define EXPECTED_DEFAULT_EDITOR "Internal"
#else
    #define EXPECTED_DEFAULT_EDITOR "Nano"
#endif

class OptionsTest : public ::testing::Test {

protected:

    std::string home;
    std::filesystem::path test_dir;

    void SetUp() override {
        // Create a temporary test directory structure
        test_dir = std::filesystem::temp_directory_path() / "options_test";

        // Clean up any existing test directory
        if (std::filesystem::exists(test_dir)) {
            std::filesystem::remove_all(test_dir);
        }

        // Create test directory structure
        std::filesystem::create_directories(test_dir);

        // Store user's home directory
        char home_[PATH_MAX];
        ASSERT_EQ(kOk, file_get_home(home_, sizeof(home_)));
        home = home_;
    }

    void TearDown() override {
        // Clean up test directory
        if (std::filesystem::exists(test_dir)) {
            std::filesystem::remove_all(test_dir);
        }
    }

};

static char options_test_buf[1024];

static void write_line_to_buf(const char *line) {
    cstring_cat(options_test_buf, line, sizeof(options_test_buf));
    cstring_cat(options_test_buf, "\n", sizeof(options_test_buf));
}

static void expect_options_have_defaults(Options *options) {
    EXPECT_EQ(kRadians, options->angle);
    EXPECT_EQ(true, options->audio);
    EXPECT_EQ(false, options->autorun);
    EXPECT_EQ(true, options->auto_scale);
    EXPECT_EQ(false, options->base);
    EXPECT_EQ(3, SDL_AtomicGet(&options->break_key));
    EXPECT_EQ(NULL, options->codepage);
    EXPECT_EQ(kSerial, options->console);
    EXPECT_EQ(0x1, options->default_type); // 0x1 = T_NBR
    EXPECT_STREQ(EXPECTED_DEFAULT_EDITOR, options->editor);
    EXPECT_EQ(false, options->explicit_type);
    EXPECT_STREQ("FILES\r\n", options->fn_keys[0]);
    EXPECT_STREQ("RUN\r\n", options->fn_keys[1]);
    EXPECT_STREQ("LIST\r\n", options->fn_keys[2]);
    EXPECT_STREQ("EDIT\r\n", options->fn_keys[3]);
    EXPECT_STREQ("AUTOSAVE \"\"\202", options->fn_keys[4]);
    EXPECT_STREQ("XMODEM RECEIVE \"\"\202", options->fn_keys[5]);
    EXPECT_STREQ("XMODEM SEND \"\"\202", options->fn_keys[6]);
    EXPECT_STREQ("EDIT \"\"\202", options->fn_keys[7]);
    EXPECT_STREQ("LIST \"\"\202", options->fn_keys[8]);
    EXPECT_STREQ("RUN \"\"\202", options->fn_keys[9]);
    EXPECT_STREQ("", options->fn_keys[10]);
    EXPECT_STREQ("", options->fn_keys[11]);
    EXPECT_EQ(kTitle, options->list_case);
    EXPECT_EQ(LOGGER_DEFAULT_LEVEL, options->log);
    EXPECT_STREQ("", options->search_path);
    EXPECT_EQ(true, options->syntax_highlight);
    EXPECT_EQ(4, options->tab);
    EXPECT_EQ(true, options->zboolean);
    EXPECT_EQ(2.71828, options->zfloat);
    EXPECT_EQ(1945, options->zinteger);
    EXPECT_STREQ("wombat", options->zstring);
}

TEST_F(OptionsTest, Init) {
    Options options;
    options_init(&options);

    expect_options_have_defaults(&options);
}

static void given_non_default_options(Options *options) {
    options->angle = kDegrees;
    strcpy(options->editor, "Vi");
    options->list_case = kLower;
    options->log = kLoggerLevelDebug;
    strcpy(options->search_path, "/foo/bar");
    options->simulate = kSimulateCmm2;
    options->tab = 8;
    options->zboolean = false;
    options->zfloat = 3.142;
    options->zinteger = 42;
    strcpy(options->zstring, "snafu");
}

TEST_F(OptionsTest, HasDefaultValue) {
    Options options;
    options_init(&options);

    for (const OptionsDefinition *def = options_definitions; def->name; ++def) {
        EXPECT_EQ(true, options_has_default_value(&options, def->id));
    }

    given_non_default_options(&options);
    for (const OptionsDefinition *def = options_definitions; def->name; ++def) {
        switch (def->id) {
            case kOptionAngle:
            case kOptionEditor:
            case kOptionListCase:
            case kOptionLog:
            case kOptionSearchPath:
            case kOptionSimulate:
            case kOptionTab:
            case kOptionZBoolean:
            case kOptionZFloat:
            case kOptionZInteger:
            case kOptionZString:
                EXPECT_EQ(false, options_has_default_value(&options, def->id));
                break;
            default:
                EXPECT_EQ(true, options_has_default_value(&options, def->id));
                break;
        }
    }
}

TEST_F(OptionsTest, Save_GivenAllOptionsAtDefaults) {
    Options options;
    options_init(&options);

    std::filesystem::path filename = test_dir / "save_give_all_options_at_defaults";
    EXPECT_EQ(kOk, options_save(&options, filename.string().c_str()));

    // Expect an empty file.
    FILE *f = fopen(filename.string().c_str(), "r");
    char line[256];
    EXPECT_TRUE(f);
    EXPECT_STREQ(NULL, fgets(line, 256, f));
    EXPECT_TRUE(feof(f));
    fclose(f);
}

// Note only non-default values are saved.
static void expect_saved_content_for_non_default_options(const char *filename) {
    FILE *f = fopen(filename, "r");
    char line[256];
    EXPECT_STREQ(fgets(line, 256, f), "case = \"Lower\"\n");
    EXPECT_STREQ(fgets(line, 256, f), "editor = \"Vi\"\n");
    EXPECT_STREQ(fgets(line, 256, f), "search-path = \"/foo/bar\"\n");
    EXPECT_STREQ(fgets(line, 256, f), "tab = 8\n");
    EXPECT_STREQ(fgets(line, 256, f), "zboolean = false\n");
    EXPECT_STREQ(fgets(line, 256, f), "zfloat = 3.142\n");
    EXPECT_STREQ(fgets(line, 256, f), "zinteger = 42\n");
    EXPECT_STREQ(fgets(line, 256, f), "zstring = \"snafu\"\n");
    EXPECT_FALSE(fgets(line, 256, f));
    EXPECT_TRUE(feof(f));
    fclose(f);
}

TEST_F(OptionsTest, Save_GivenNonDefaultOptions) {
    Options options;
    options_init(&options);
    given_non_default_options(&options);

    std::filesystem::path filename = test_dir / "save_given_non_default_options";
    EXPECT_EQ(kOk, options_save(&options, filename.string().c_str()));
    expect_saved_content_for_non_default_options(filename.string().c_str());
}

TEST_F(OptionsTest, Save_GivenNonDefaultOptions_GivenDirectoryDoesNotExist) {
    Options options;
    options_init(&options);
    given_non_default_options(&options);

    std::filesystem::path filename = test_dir / "save_given_dir" / "myfile.options";
    EXPECT_EQ(kFileNotFound, options_save(&options, filename.string().c_str()));
}

TEST_F(OptionsTest, Save_GivenPathIsDirectory) {
    Options options;
    options_init(&options);
    given_non_default_options(&options);

    std::filesystem::path filename = test_dir / "save_given_path_is_directory";
    std::filesystem::create_directory(filename);
    EXPECT_EQ(kIsADirectory, options_save(&options, filename.string().c_str()));
}

TEST_F(OptionsTest, Save_GivenInvalidPath) {
    Options options;
    options_init(&options);
    given_non_default_options(&options);

    std::filesystem::path filename = test_dir / "subdir" / "save_given_path_is_directory";
    EXPECT_EQ(kFileNotFound, options_save(&options, filename.string().c_str()));
}

TEST_F(OptionsTest, Save_GivenPathIsExistingReadOnlyFile) {
    Options options;
    options_init(&options);
    given_non_default_options(&options);

    // Create the file
    std::filesystem::path filename = test_dir / "save_given_path_is_existing_read_only_file";
    ASSERT_EQ(kOk, file_mkfile(filename.string().c_str(), ""));

    // Make the file readonly
    std::filesystem::permissions(filename, std::filesystem::perms::owner_read,
                                 std::filesystem::perm_options::replace);

    EXPECT_EQ(kPermissionDenied, options_save(&options, filename.string().c_str()));

    // Delete the file so it doesn't affect other tests
    std::filesystem::remove(filename);
}

TEST_F(OptionsTest, Load) {
    std::filesystem::path filename = test_dir / "load";
    FILE *f = fopen(filename.string().c_str(), "w");
    fprintf(f, "case = Upper\n");
    fprintf(f, "editor = Vi\n");
    fprintf(f, "tab = 8\n");
    fprintf(f, "zboolean = true\n");
    fprintf(f, "zfloat = 3.142\n");
    fprintf(f, "zstring = \"foo bar\"\n");
    fclose(f);

    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_load(&options, filename.string().c_str(), NULL));
    EXPECT_STREQ(options.editor, "Vi");
    EXPECT_EQ(kUpper, options.list_case);
    EXPECT_EQ(8, options.tab);
    EXPECT_EQ(options.zboolean, true);
    EXPECT_DOUBLE_EQ(options.zfloat, 3.142);
    EXPECT_STREQ(options.zstring, "foo bar");
}

TEST_F(OptionsTest, Load_GivenAdditionalWhitespace) {
    std::filesystem::path filename = test_dir / "load_given_additional_whitespace";
    FILE *f = fopen(filename.string().c_str(), "w");
    fprintf(f, "tab = 8  \n");                           // Trailing whitespace
    fprintf(f, "  zboolean = true\n");                   // Leading whitespace
    fprintf(f, "zfloat   =   3.142    \n");              // Whitespace around equals
    fprintf(f, "\tzstring\t \t=\t \t\"foo bar\"\t\n\t"); // tab characters everywhere
    fclose(f);

    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_load(&options, filename.string().c_str(), NULL));
    EXPECT_EQ(8, options.tab);
    EXPECT_EQ(options.zboolean, true);
    EXPECT_DOUBLE_EQ(options.zfloat, 3.142);
    EXPECT_STREQ(options.zstring, "foo bar");
}

TEST_F(OptionsTest, Load_GivenEmptyAndWhitespaceOnlyLines) {
    std::filesystem::path filename = test_dir / "load_given_empty_and_whitespace_only_lines";
    FILE *f = fopen(filename.string().c_str(), "w");
    fprintf(f, "\n");
    fprintf(f, "zboolean = true\n");
    fprintf(f, "    \n");
    fprintf(f, "tab = 8\n");
    fprintf(f, "\r\n");
    fprintf(f, "zfloat = 3.142\n");
    fprintf(f, "  \t  \t \n");
    fprintf(f, "zstring = \"foo bar\"\n");
    fclose(f);

    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_load(&options, filename.string().c_str(), NULL));
    EXPECT_EQ(options.zboolean, true);
    EXPECT_EQ(8, options.tab);
    EXPECT_DOUBLE_EQ(options.zfloat, 3.142);
    EXPECT_STREQ(options.zstring, "foo bar");
}

TEST_F(OptionsTest, Load_GivenHashComments) {
    std::filesystem::path filename = test_dir / "load_given_hash_comments";
    FILE *f = fopen(filename.string().c_str(), "w");
    fprintf(f, "  # Hello World\n");
    fprintf(f, "zboolean = true # Trailing comment\n");
    fprintf(f, "# Leading comment zboolean = false\n");
    fprintf(f, "tab = 8\n");
    fprintf(f, "zfloat = 3.142\n");
    fprintf(f, "zstring = \"foo bar\"\n");
    fclose(f);

    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_load(&options, filename.string().c_str(), NULL));
    EXPECT_EQ(options.zboolean, true);
    EXPECT_EQ(8, options.tab);
    EXPECT_DOUBLE_EQ(options.zfloat, 3.142);
    EXPECT_STREQ(options.zstring, "foo bar");
}

TEST_F(OptionsTest, Load_GivenSemicolonComments) {
    std::filesystem::path filename = test_dir / "load_given_semicolon_comments";
    FILE *f = fopen(filename.string().c_str(), "w");
    fprintf(f, "  ; Hello World\n");
    fprintf(f, "zboolean = true ; Trailing comment\n");
    fprintf(f, "; Leading comment zboolean = false\n");
    fprintf(f, "tab = 8\n");
    fprintf(f, "zfloat = 3.142\n");
    fprintf(f, "zstring = \"foo bar\"\n");
    fclose(f);

    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_load(&options, filename.string().c_str(), NULL));
    EXPECT_EQ(options.zboolean, true);
    EXPECT_EQ(8, options.tab);
    EXPECT_DOUBLE_EQ(options.zfloat, 3.142);
    EXPECT_STREQ(options.zstring, "foo bar");
}

TEST_F(OptionsTest, Load_GivenWarnings_AndCallbackProvided) {
    std::filesystem::path filename = test_dir / "load_given_warnings_and_callback_provided";
    FILE *f = fopen(filename.string().c_str(), "w");
    fprintf(f,
            "foo = true\n"
            "zboolean = 42\n"
            "# comment\n"
            "tab = \"Hello World\"\n"
            "zfloat = true\n"
            "zstring = 3.142\n"
            "search-path = \"/does/not/exist\"\n"
            "bar");
    fclose(f);

    options_test_buf[0] = '\0';
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_load(&options, filename.string().c_str(), &write_line_to_buf));
    EXPECT_STREQ(
            "line 1: Unknown option 'foo'.\n"
            "line 2: Invalid value for option 'zboolean'.\n"
            "line 4: Invalid value for option 'tab'.\n"
            "line 5: Invalid value for option 'zfloat'.\n"
            "line 7: No such file or directory for option 'search path'.\n"
            "line 8: Invalid format for option.\n",
            options_test_buf);
}

TEST_F(OptionsTest, Load_GivenWarnings_AndCallbackNotProvided) {
    std::filesystem::path filename = test_dir / "load_given_warnings_and_callback_not_provided";
    FILE *f = fopen(filename.string().c_str(), "w");
    fprintf(f,
            "foo = true\n"
            "zboolean = 42\n"
            "# comment"
            "tab = \"Hello World\"\n"
            "zfloat = true\n"
            "zstring = 3.142\n"
            "search-path = \"/does/not/exist\"\n"
            "bar");
    fclose(f);

    options_test_buf[0] = '\0';
    Options options;
    options_init(&options);

    EXPECT_EQ(kUnknownOption, options_load(&options, filename.string().c_str(), NULL));
    EXPECT_STREQ("", options_test_buf);
}

TEST_F(OptionsTest, LoadSaveRoundtrip) {
    std::filesystem::path filename = test_dir / "load_save_roundtrip";
    options_test_buf[0] = '\0';
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_save(&options, filename.string().c_str()));
    EXPECT_EQ(kOk, options_load(&options, filename.string().c_str(), &write_line_to_buf));
    EXPECT_STREQ("", options_test_buf);

    expect_options_have_defaults(&options);
}

TEST_F(OptionsTest, Load_GivenFileDoesNotExist) {
    std::filesystem::path filename = test_dir / "load_given_file_does_not_exist";
    options_test_buf[0] = '\0';
    Options options;
    options_init(&options);

    EXPECT_EQ(kFileNotFound, options_load(&options, filename.string().c_str(), &write_line_to_buf));
    EXPECT_STREQ("", options_test_buf);

    expect_options_have_defaults(&options);
}

TEST_F(OptionsTest, Load_GivenDirectory) {
    std::filesystem::path filename = test_dir;
    options_test_buf[0] = '\0';
    Options options;
    options_init(&options);

    EXPECT_EQ(kIsADirectory, options_load(&options, filename.string().c_str(), &write_line_to_buf));
    EXPECT_STREQ("", options_test_buf);

    expect_options_have_defaults(&options);
}

TEST_F(OptionsTest, EncodeString) {
    char encoded[STRINGSIZE];

    EXPECT_EQ(kOk, options_encode_string("Hello World", encoded));
    EXPECT_STREQ("Hello World", encoded);

    EXPECT_EQ(kOk, options_encode_string("\\", encoded));
    EXPECT_STREQ("\\\\", encoded);

    EXPECT_EQ(kOk, options_encode_string("\"", encoded));
    EXPECT_STREQ("\\\"", encoded);

    EXPECT_EQ(kOk, options_encode_string("\r", encoded));
    EXPECT_STREQ("\\r", encoded);

    EXPECT_EQ(kOk, options_encode_string("\n", encoded));
    EXPECT_STREQ("\\n", encoded);

    EXPECT_EQ(kOk, options_encode_string("\x01", encoded));
    EXPECT_STREQ("\\001", encoded);

    EXPECT_EQ(kOk, options_encode_string("\x1f", encoded));
    EXPECT_STREQ("\\037", encoded);

    EXPECT_EQ(kOk, options_encode_string("\x20", encoded));
    EXPECT_STREQ(" ", encoded);

    EXPECT_EQ(kOk, options_encode_string("\x7E", encoded));
    EXPECT_STREQ("~", encoded);

    EXPECT_EQ(kOk, options_encode_string("\x7F", encoded));
    EXPECT_STREQ("\\177", encoded);

    // Unencoded string is STRINGSIZE.
    {
        char encoded[STRINGSIZE] = { 0 };
        char unencoded[STRINGSIZE] = { 0 };
        memset(unencoded, '*', STRINGSIZE - 1);

        EXPECT_EQ(kOk, options_encode_string(unencoded, encoded));
        char expected[STRINGSIZE] = { 0 };
        memset(expected, '*', STRINGSIZE - 1);
        EXPECT_STREQ(expected, encoded);
    }
}

TEST_F(OptionsTest, EncodeString_GivenEncodedStringTooLong) {
    // Unencoded string is longer that STRINGSIZE.
    {
        char encoded[STRINGSIZE] = { 0 };
        char unencoded[STRINGSIZE + 1] = { 0 };
        memset(unencoded, '*', STRINGSIZE);

        EXPECT_EQ(kStringTooLong, options_encode_string(unencoded, encoded));
        char expected[STRINGSIZE] = { 0 };
        memset(expected, '*', STRINGSIZE - 1);
        EXPECT_STREQ(expected, encoded);
    }

    // Unencoded string is STRINGSIZE
    // but contains 1 character that will encode to 2 characters.
    char replace_with_2[] = { '\\', '\"', '\r', '\n', '\0' };
    for (char *p = replace_with_2; *p  != '\0'; ++p) {
        char encoded[STRINGSIZE] = { 0 };
        char unencoded[STRINGSIZE] = { 0 };
        memset(unencoded, '*', STRINGSIZE - 2);
        unencoded[STRINGSIZE - 2] = *p;

        EXPECT_EQ(kStringTooLong, options_encode_string(unencoded, encoded));
        char expected[STRINGSIZE] = { 0 };
        memset(expected, '*', STRINGSIZE - 2);
        EXPECT_STREQ(expected, encoded);
    }

    // Unencoded string is 3 characters shorter than STRINGSIZE,
    // but contains 1 character that will encode to 4 characters.
    char replace_with_4[] = { '\x01', '\x1F', '\x7F', '\xFF', '\0' };
    for (char *p = replace_with_4; *p  != '\0'; ++p) {
        char encoded[STRINGSIZE] = { 0 };
        char unencoded[STRINGSIZE] = { 0 };
        memset(unencoded, '*', STRINGSIZE - 4);
        unencoded[STRINGSIZE - 4] = *p;

        EXPECT_EQ(kStringTooLong, options_encode_string(unencoded, encoded));
        char expected[STRINGSIZE] = { 0 };
        memset(expected, '*', STRINGSIZE - 4);
        EXPECT_STREQ(expected, encoded);
    }
}

TEST_F(OptionsTest, DecodeString) {
    char decoded[STRINGSIZE];

    EXPECT_EQ(kOk, options_decode_string("Hello World", decoded));
    EXPECT_STREQ("Hello World", decoded);

    EXPECT_EQ(kOk, options_decode_string("\\\\", decoded));
    EXPECT_STREQ("\\", decoded);

    EXPECT_EQ(kOk, options_decode_string("\\\"", decoded));
    EXPECT_STREQ("\"", decoded);

    EXPECT_EQ(kOk, options_decode_string("\\r", decoded));
    EXPECT_STREQ("\r", decoded);

    EXPECT_EQ(kOk, options_decode_string("\\n", decoded));
    EXPECT_STREQ("\n", decoded);

    EXPECT_EQ(kOk, options_decode_string("\\001", decoded));
    EXPECT_STREQ("\x01", decoded);

    EXPECT_EQ(kOk, options_decode_string("\\037", decoded));
    EXPECT_STREQ("\x1f", decoded);

    EXPECT_EQ(kOk, options_decode_string(" ", decoded));
    EXPECT_STREQ("\x20", decoded);

    EXPECT_EQ(kOk, options_decode_string("~", decoded));
    EXPECT_STREQ("\x7E", decoded);

    EXPECT_EQ(kOk, options_decode_string("\\177", decoded));
    EXPECT_STREQ("\x7F", decoded);

    // Encoded string is STRINGSIZE.
    {
        char encoded[STRINGSIZE] = { 0 };
        memset(encoded, '*', STRINGSIZE - 1);
        char decoded[STRINGSIZE] = { 0 };

        EXPECT_EQ(kOk, options_decode_string(encoded, decoded));
        char expected[STRINGSIZE] = { 0 };
        memset(expected, '*', STRINGSIZE - 1);
        EXPECT_STREQ(expected, decoded);
    }
}

TEST_F(OptionsTest, DecodeString_GivenDecodedStringTooLong) {
    // Encoded string is longer than STRINGSIZE.
    {
        char encoded[STRINGSIZE + 1] = { 0 };
        memset(encoded, '*', STRINGSIZE);
        char decoded[STRINGSIZE] = { 0 };

        EXPECT_EQ(kStringTooLong, options_decode_string(encoded, decoded));
        char expected[STRINGSIZE] = { 0 };
        memset(expected, '*', STRINGSIZE - 1);
        EXPECT_STREQ(expected, decoded);
    }

    // Encoded string is 1 character longer than STRINGSIZE,
    // but contains 2 characters that will decode to 1 character.
    {
        char encoded[STRINGSIZE + 1] = { 0 };
        memset(encoded, '*', STRINGSIZE - 1); // 0..253 = 254 stars
        encoded[STRINGSIZE - 2] = '\\';       // 254    = backslash
        encoded[STRINGSIZE - 1] = '\\';       // 255    = backslash
        char decoded[STRINGSIZE] = { 0 };

        EXPECT_EQ(kOk, options_decode_string(encoded, decoded));
        char expected[STRINGSIZE] = { 0 };
        memset(expected, '*', STRINGSIZE - 2); // 0..253 = 254 stars
        expected[STRINGSIZE - 2] = '\\';       // 254    = backslash
        EXPECT_STREQ(expected, decoded);
    }

    // Encoded string is 3 characters longer than STRINGSIZE,
    // but contains 4 characters that will decode to 1 character.
    {
        char encoded[STRINGSIZE + 4] = { 0 };
        memset(encoded, '*', STRINGSIZE - 1); // 0..253 = 254 stars
        encoded[STRINGSIZE - 2] = '\\';       // 254    = backslash
        encoded[STRINGSIZE - 1] = '0';        // 255    = backslash
        encoded[STRINGSIZE + 0] = '0';        // 256    = backslash
        encoded[STRINGSIZE + 1] = '1';        // 257    = backslash
        char decoded[STRINGSIZE] = { 0 };

        EXPECT_EQ(kOk, options_decode_string(encoded, decoded));
        char expected[STRINGSIZE] = { 0 };
        memset(expected, '*', STRINGSIZE - 2); // 0..253 = 254 stars
        expected[STRINGSIZE - 2] = '\001';     // 254    = 0x01
        EXPECT_STREQ(expected, decoded);
    }
}

TEST_F(OptionsTest, GetDefinition) {
    OptionsDefinition *lookup;
    for (const OptionsDefinition *def = options_definitions; def->name; ++def) {
        EXPECT_EQ(kOk, options_get_definition(def->name, &lookup));
        EXPECT_EQ(def, lookup);
    }

    EXPECT_EQ(kOk, options_get_definition("seaRCH paTH", &lookup));
    EXPECT_EQ(kOptionSearchPath, lookup->id);

    EXPECT_EQ(kUnknownOption, options_get_definition("unknown", &lookup));
}

TEST_F(OptionsTest, GetDisplayValue) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE];

    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionAngle, svalue));
    EXPECT_STREQ("Radians", svalue);

    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionAutoScale, svalue));
    EXPECT_STREQ("On", svalue);

    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionBase, svalue));
    EXPECT_STREQ("0", svalue);

    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionBreakKey, svalue));
    EXPECT_STREQ("3", svalue);

    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionListCase, svalue));
    EXPECT_STREQ("Title", svalue);

    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionCodePage, svalue));
    EXPECT_STREQ("None", svalue);

    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionConsole, svalue));
    EXPECT_STREQ("Serial", svalue);

    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionDefaultType, svalue));
    EXPECT_STREQ("Float", svalue);

    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionEditor, svalue));
    EXPECT_STREQ(EXPECTED_DEFAULT_EDITOR, svalue);

    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionExplicitType, svalue));
    EXPECT_STREQ("Off", svalue);

    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionF1, svalue));
    EXPECT_STREQ("FILES<crlf>", svalue);

    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionF5, svalue));
    EXPECT_STREQ("AUTOSAVE \"\"<left>", svalue);

    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionF11, svalue));
    EXPECT_STREQ("<unset>", svalue);

    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionSearchPath, svalue));
    EXPECT_STREQ("<unset>", svalue);

    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionSimulate, svalue));
    EXPECT_STREQ("MMB4L", svalue);

    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionTab, svalue));
    EXPECT_STREQ("4", svalue);

    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionZBoolean, svalue));
    EXPECT_STREQ("On", svalue);

    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionZFloat, svalue));
    EXPECT_STREQ("2.71828", svalue);

    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionZInteger, svalue));
    EXPECT_STREQ("1945", svalue);

    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionZString, svalue));
    EXPECT_STREQ("wombat", svalue);
}

TEST_F(OptionsTest, GetDisplayValue_GivenNonAscii) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE];

    strcpy(options.fn_keys[10], "foo\r\nbar");
    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionF11, svalue));
    EXPECT_STREQ("foo<crlf>bar", svalue);

    strcpy(options.fn_keys[10], "foo\rbar");
    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionF11, svalue));
    EXPECT_STREQ("foo<cr>bar", svalue);

    strcpy(options.fn_keys[10], "foo\nbar");
    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionF11, svalue));
    EXPECT_STREQ("foo<lf>bar", svalue);

    strcpy(options.fn_keys[10], "foo\x82 bar");
    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionF11, svalue));
    EXPECT_STREQ("foo<left> bar", svalue);

    strcpy(options.fn_keys[10], "  foo  bar  ");
    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionF11, svalue));
    EXPECT_STREQ("  foo  bar<20><20>", svalue);

    strcpy(options.fn_keys[10], "\x10 foo\xFD");
    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionF11, svalue));
    EXPECT_STREQ("<10> foo<fd>", svalue);
}

TEST_F(OptionsTest, GetDisplayValue_GivenTooLong) {
    Options options;
    options_init(&options);
    char in[OPTIONS_MAX_FN_KEY_LEN + 1];
    char out[STRINGSIZE];
    std::string expected;

    // A display value of STRINGSIZE - 1 characters is allowed.
    EXPECT_EQ(64, OPTIONS_MAX_FN_KEY_LEN);
    memset(in, '\r', 63); // '\r' char is expanded into 4 char string "<cr>"
    in[63] = 'a';
    in[64] = '\0';
    strcpy(options.fn_keys[10], in);

    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionF11, out));

    expected = "";
    for (int ii = 0; ii < 63; ++ii) expected += "<cr>";
    expected += "a";
    EXPECT_STREQ(expected.c_str(), out);
    EXPECT_EQ(253, strlen(out));

    // But display values longer than that will be truncated.
    memset(in, '\r', 63);
    in[63] = '\r'; // <-- This one extra '\r' char is the difference.
    in[64] = '\0';
    strcpy(options.fn_keys[10], in);

    EXPECT_EQ(kOk, options_get_display_value(&options, kOptionF11, out));

    expected = "";
    for (int ii = 0; ii < 63; ++ii) expected += "<cr>";
    EXPECT_STREQ(expected.c_str(), out);
    EXPECT_EQ(252, strlen(out));
}

TEST_F(OptionsTest, GetFloatValue_ForZFloat) {
    Options options;
    options_init(&options);
    MMFLOAT fvalue = 0.0;

    EXPECT_EQ(kOk, options_get_float_value(&options, kOptionZFloat, &fvalue));
    EXPECT_EQ(2.71828, fvalue);
}

TEST_F(OptionsTest, GetFloatValue_ForNonFloat) {
    Options options;
    options_init(&options);
    MMFLOAT fvalue = 0.0;

    EXPECT_EQ(kInternalFault, options_get_float_value(&options, kOptionZInteger, &fvalue));
    EXPECT_EQ(0.0, fvalue);
    EXPECT_EQ(kInternalFault, options_get_float_value(&options, kOptionZString, &fvalue));
    EXPECT_EQ(0.0, fvalue);
}

TEST_F(OptionsTest, GetIntegerValue_ForAudio) {
    Options options;
    options_init(&options);
    MMINTEGER ivalue = 0;

    options.audio = 0;
    EXPECT_EQ(kOk, options_get_integer_value(&options, kOptionAudio, &ivalue));
    EXPECT_EQ(0, ivalue);

    options.audio = 1;
    EXPECT_EQ(kOk, options_get_integer_value(&options, kOptionAudio, &ivalue));
    EXPECT_EQ(1, ivalue);
}

TEST_F(OptionsTest, GetIntegerValue_ForAutoScale) {
    Options options;
    options_init(&options);
    MMINTEGER ivalue = 0;

    options.auto_scale = 0;
    EXPECT_EQ(kOk, options_get_integer_value(&options, kOptionAutoScale, &ivalue));
    EXPECT_EQ(0, ivalue);

    options.auto_scale = 1;
    EXPECT_EQ(kOk, options_get_integer_value(&options, kOptionAutoScale, &ivalue));
    EXPECT_EQ(1, ivalue);
}

TEST_F(OptionsTest, GetIntegerValue_ForBase) {
    Options options;
    options_init(&options);
    MMINTEGER ivalue = 0;

    options.base = 0;
    EXPECT_EQ(kOk, options_get_integer_value(&options, kOptionBase, &ivalue));
    EXPECT_EQ(0, ivalue);

    options.base = 1;
    EXPECT_EQ(kOk, options_get_integer_value(&options, kOptionBase, &ivalue));
    EXPECT_EQ(1, ivalue);
}

TEST_F(OptionsTest, GetIntegerValue_ForBreakKey) {
    Options options;
    options_init(&options);
    MMINTEGER ivalue = 0;

    SDL_AtomicSet(&options.break_key, 3);
    EXPECT_EQ(kOk, options_get_integer_value(&options, kOptionBreakKey, &ivalue));
    EXPECT_EQ(3, ivalue);

    SDL_AtomicSet(&options.break_key, 4);
    EXPECT_EQ(kOk, options_get_integer_value(&options, kOptionBreakKey, &ivalue));
    EXPECT_EQ(4, ivalue);
}

TEST_F(OptionsTest, GetIntegerValue_ForSyntaxHighlight) {
    Options options;
    options_init(&options);
    MMINTEGER ivalue = 0;

    options.syntax_highlight = false;
    EXPECT_EQ(kOk, options_get_integer_value(&options, kOptionSyntaxHighlight, &ivalue));
    EXPECT_EQ(0, ivalue);

    options.syntax_highlight = true;
    EXPECT_EQ(kOk, options_get_integer_value(&options, kOptionSyntaxHighlight, &ivalue));
    EXPECT_EQ(1, ivalue);
}

TEST_F(OptionsTest, GetIntegerValue_ForTab) {
    Options options;
    options_init(&options);
    MMINTEGER ivalue = 0;

    options.tab = 2;
    EXPECT_EQ(kOk, options_get_integer_value(&options, kOptionTab, &ivalue));
    EXPECT_EQ(2, ivalue);

    options.tab = 8;
    EXPECT_EQ(kOk, options_get_integer_value(&options, kOptionTab, &ivalue));
    EXPECT_EQ(8, ivalue);
}

TEST_F(OptionsTest, GetIntegerValue_ForZBoolean) {
    Options options;
    options_init(&options);
    MMINTEGER ivalue = 0;

    EXPECT_EQ(kOk, options_get_integer_value(&options, kOptionZBoolean, &ivalue));
    EXPECT_EQ(true, (bool) ivalue);
}

TEST_F(OptionsTest, GetIntegerValue_ForZInteger) {
    Options options;
    options_init(&options);
    MMINTEGER ivalue = 0;

    EXPECT_EQ(kOk, options_get_integer_value(&options, kOptionZInteger, &ivalue));
    EXPECT_EQ(1945, ivalue);
}

TEST_F(OptionsTest, GetIntegerValue_ForNonInteger) {
    Options options;
    options_init(&options);
    MMINTEGER ivalue = 0;

    EXPECT_EQ(kInternalFault, options_get_integer_value(&options, kOptionZFloat, &ivalue));
    EXPECT_EQ(0, ivalue);
    EXPECT_EQ(kInternalFault, options_get_integer_value(&options, kOptionZString, &ivalue));
    EXPECT_EQ(0, ivalue);
}

TEST_F(OptionsTest, GetStringValue_ForAngle) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE];

    options.angle = kRadians;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionAngle, svalue));
    EXPECT_STREQ("Radians", svalue);

    options.angle = kDegrees;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionAngle, svalue));
    EXPECT_STREQ("Degrees", svalue);
}

TEST_F(OptionsTest, GetStringValue_ForAudio) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE];

    options.audio = 0;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionAudio, svalue));
    EXPECT_STREQ("Off", svalue);

    options.audio = 1;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionAudio, svalue));
    EXPECT_STREQ("On", svalue);
}

TEST_F(OptionsTest, GetStringValue_ForAutoScale) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE];

    options.auto_scale = 0;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionAutoScale, svalue));
    EXPECT_STREQ("Off", svalue);

    options.auto_scale = 1;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionAutoScale, svalue));
    EXPECT_STREQ("On", svalue);
}

TEST_F(OptionsTest, GetStringValue_ForBase) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE] = { 0 };

    options.base = 0;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionBase, svalue));
    EXPECT_STREQ("0", svalue);

    options.base = 1;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionBase, svalue));
    EXPECT_STREQ("1", svalue);
}

TEST_F(OptionsTest, GetStringValue_ForBreakKey) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE] = { 0 };

    SDL_AtomicSet(&options.break_key, 3);
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionBreakKey, svalue));
    EXPECT_STREQ("3", svalue);

    SDL_AtomicSet(&options.break_key, 4);
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionBreakKey, svalue));
    EXPECT_STREQ("4", svalue);
}

TEST_F(OptionsTest, GetStringValue_ForCodePage) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE];

    for (const NameOrdinalPair *entry = codepage_data_to_ordinal_map; entry->name; ++entry) {
        options.codepage = entry->name;
        EXPECT_EQ(kOk, options_get_string_value(&options, kOptionCodePage, svalue));
        EXPECT_STREQ(codepage_name_to_ordinal_map[entry->ordinal].name, svalue);
    }

    char tmp[] = "foo";
    options.codepage = tmp; // Invalid value.
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionCodePage, svalue));
    EXPECT_STREQ("???", svalue);
}

TEST_F(OptionsTest, GetStringValue_ForConsole) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE];

    options.console = kBoth;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionConsole, svalue));
    EXPECT_STREQ("Both", svalue);

    options.console = kScreen;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionConsole, svalue));
    EXPECT_STREQ("Screen", svalue);

    options.console = kSerial;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionConsole, svalue));
    EXPECT_STREQ("Serial", svalue);
}

TEST_F(OptionsTest, GetStringValue_ForDefaultType) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE];

    options.default_type = 0x00; // T_NOTYPE;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionDefaultType, svalue));
    EXPECT_STREQ("None", svalue);

    options.default_type = 0x01; // T_NBR
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionDefaultType, svalue));
    EXPECT_STREQ("Float", svalue);

    options.default_type = 0x02; // T_STR;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionDefaultType, svalue));
    EXPECT_STREQ("String", svalue);

    options.default_type = 0x04; // T_INT
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionDefaultType, svalue));
    EXPECT_STREQ("Integer", svalue);
}

TEST_F(OptionsTest, GetStringValue_ForEditor) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE];

    for (OptionsEditor *editor = options_editors; editor->name; ++editor) {
        strcpy(options.editor, editor->name);
        EXPECT_EQ(kOk, options_get_string_value(&options, kOptionEditor, svalue));
        EXPECT_STREQ(editor->name, svalue);
    }

    strcpy(options.editor, "myeditor ${file}:${line}");
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionEditor, svalue));
    EXPECT_STREQ("myeditor ${file}:${line}", svalue);

    strcpy(options.editor, "");
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionEditor, svalue));
    EXPECT_STREQ("", svalue);
}

TEST_F(OptionsTest, GetStringValue_ForExplicitType) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE];

    options.explicit_type = 0;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionExplicitType, svalue));
    EXPECT_STREQ("Off", svalue);

    options.explicit_type = 1;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionExplicitType, svalue));
    EXPECT_STREQ("On", svalue);
}

TEST_F(OptionsTest, GetStringValue_ForFunctionKeys) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE] = { 0 };

    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionF1, svalue));
    EXPECT_STREQ("FILES\r\n", svalue);

    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionF2, svalue));
    EXPECT_STREQ("RUN\r\n", svalue);

    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionF3, svalue));
    EXPECT_STREQ("LIST\r\n", svalue);

    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionF4, svalue));
    EXPECT_STREQ("EDIT\r\n", svalue);

    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionF5, svalue));
    EXPECT_STREQ("AUTOSAVE \"\"\202", svalue);

    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionF6, svalue));
    EXPECT_STREQ("XMODEM RECEIVE \"\"\202", svalue);

    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionF7, svalue));
    EXPECT_STREQ("XMODEM SEND \"\"\202", svalue);

    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionF8, svalue));
    EXPECT_STREQ("EDIT \"\"\202", svalue);

    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionF9, svalue));
    EXPECT_STREQ("LIST \"\"\202", svalue);

    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionF10, svalue));
    EXPECT_STREQ("RUN \"\"\202", svalue);

    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionF11, svalue));
    EXPECT_STREQ("", svalue);

    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionF12, svalue));
    EXPECT_STREQ("", svalue);
}

TEST_F(OptionsTest, GetStringValue_ForListCase) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE];

    options.list_case = kTitle;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionListCase, svalue));
    EXPECT_STREQ("Title", svalue);

    options.list_case = kLower;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionListCase, svalue));
    EXPECT_STREQ("Lower", svalue);

    options.list_case = kUpper;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionListCase, svalue));
    EXPECT_STREQ("Upper", svalue);
}

TEST_F(OptionsTest, GetStringValue_ForLog) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE];

    options.log = kLoggerLevelNone;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionLog, svalue));
    EXPECT_STREQ("None", svalue);

    options.log = kLoggerLevelDebug;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionLog, svalue));
    EXPECT_STREQ("Debug", svalue);

    options.log = kLoggerLevelInfo;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionLog, svalue));
    EXPECT_STREQ("Info", svalue);

    options.log = kLoggerLevelWarning;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionLog, svalue));
    EXPECT_STREQ("Warning", svalue);

    options.log = kLoggerLevelError;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionLog, svalue));
    EXPECT_STREQ("Error", svalue);
}

TEST_F(OptionsTest, GetStringValue_ForSearchPath) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE];

    strcpy(options.search_path, "");
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionSearchPath, svalue));
    EXPECT_STREQ("", svalue);

    strcpy(options.search_path, (home + "/foo").c_str());
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionSearchPath, svalue));
    EXPECT_STREQ((home + "/foo").c_str(), svalue);
}

TEST_F(OptionsTest, GetStringValue_ForSimulate) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE];

    options.simulate = kSimulateMmb4l;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionSimulate, svalue));
    EXPECT_STREQ("MMB4L", svalue);

    options.simulate = kSimulateMmb4w;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionSimulate, svalue));
    EXPECT_STREQ("MMBasic for Windows", svalue);

    options.simulate = kSimulateCmm2;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionSimulate, svalue));
    EXPECT_STREQ("Colour Maximite 2", svalue);

    options.simulate = kSimulatePicocalc;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionSimulate, svalue));
    EXPECT_STREQ("PicoCalc", svalue);

    options.simulate = kSimulatePicomiteVga;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionSimulate, svalue));
    EXPECT_STREQ("PicoMiteVGA", svalue);

    options.simulate = kSimulateGamemite;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionSimulate, svalue));
    EXPECT_STREQ("Game*Mite", svalue);
}

TEST_F(OptionsTest, GetStringValue_ForSyntaxHighlight) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE];

    options.syntax_highlight = false;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionSyntaxHighlight, svalue));
    EXPECT_STREQ("Off", svalue);

    options.syntax_highlight = true;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionSyntaxHighlight, svalue));
    EXPECT_STREQ("On", svalue);
}

TEST_F(OptionsTest, GetStringValue_ForTab) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE] = { 0 };

    options.tab = 2;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionTab, svalue));
    EXPECT_STREQ("2", svalue);

    options.tab = 8;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionTab, svalue));
    EXPECT_STREQ("8", svalue);
}

TEST_F(OptionsTest, GetStringValue_ForZBoolean) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE] = { 0 };

    options.zboolean = true;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionZBoolean, svalue));
    EXPECT_STREQ("On", svalue);

    options.zboolean = false;
    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionZBoolean, svalue));
    EXPECT_STREQ("Off", svalue);
}

TEST_F(OptionsTest, GetStringValue_ForZFloat) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE] = { 0 };

    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionZFloat, svalue));
    EXPECT_STREQ("2.71828", svalue);
}

TEST_F(OptionsTest, GetStringValue_ForZInteger) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE] = { 0 };

    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionZInteger, svalue));
    EXPECT_STREQ("1945", svalue);
}

TEST_F(OptionsTest, GetStringValue_ForZString) {
    Options options;
    options_init(&options);
    char svalue[STRINGSIZE] = { 0 };

    EXPECT_EQ(kOk, options_get_string_value(&options, kOptionZString, svalue));
    EXPECT_STREQ("wombat", svalue);
}

TEST_F(OptionsTest, SetFloatValue_ForZFloat) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_float_value(&options, kOptionZFloat, 1.2345));
    EXPECT_EQ(1.2345, options.zfloat);
}

TEST_F(OptionsTest, SetFloatValue_ForNonFloat) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kInternalFault, options_set_float_value(&options, kOptionZInteger, 1.2345));
    EXPECT_EQ(kInternalFault, options_set_float_value(&options, kOptionZString, 1.2345));
}

TEST_F(OptionsTest, SetIntegerValue_ForAudio) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_integer_value(&options, kOptionAudio, 0));
    EXPECT_EQ(0, options.audio);

    EXPECT_EQ(kOk, options_set_integer_value(&options, kOptionAudio, 1));
    EXPECT_EQ(1, options.audio);

    EXPECT_EQ(kInvalidValue, options_set_integer_value(&options, kOptionAudio, 2));
}

TEST_F(OptionsTest, SetIntegerValue_ForAutoScale) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_integer_value(&options, kOptionAutoScale, 0));
    EXPECT_EQ(0, options.auto_scale);

    EXPECT_EQ(kOk, options_set_integer_value(&options, kOptionAutoScale, 1));
    EXPECT_EQ(1, options.auto_scale);

    EXPECT_EQ(kInvalidValue, options_set_integer_value(&options, kOptionAutoScale, 2));
}

TEST_F(OptionsTest, SetIntegerValue_ForBase) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_integer_value(&options, kOptionBase, 0));
    EXPECT_EQ(0, options.base);

    EXPECT_EQ(kOk, options_set_integer_value(&options, kOptionBase, 1));
    EXPECT_EQ(1, options.base);

    EXPECT_EQ(kInvalidValue, options_set_integer_value(&options, kOptionBase, 2));
}

TEST_F(OptionsTest, SetIntegerValue_ForBreakKey) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_integer_value(&options, kOptionBreakKey, 5));
    EXPECT_EQ(5, SDL_AtomicGet(&options.break_key));

    EXPECT_EQ(kInvalidValue, options_set_integer_value(&options, kOptionBreakKey, 0));
    EXPECT_EQ(kInvalidValue, options_set_integer_value(&options, kOptionBreakKey, 256));
}

TEST_F(OptionsTest, SetIntegerValue_ForSyntaxHighlight) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_integer_value(&options, kOptionSyntaxHighlight, 0));
    EXPECT_EQ(false, options.syntax_highlight);

    EXPECT_EQ(kOk, options_set_integer_value(&options, kOptionSyntaxHighlight, 1));
    EXPECT_EQ(true, options.syntax_highlight);

    EXPECT_EQ(kInvalidValue, options_set_integer_value(&options, kOptionSyntaxHighlight, 2));
}

TEST_F(OptionsTest, SetIntegerValue_ForTab) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_integer_value(&options, kOptionTab, 2));
    EXPECT_EQ(2, options.tab);

    EXPECT_EQ(kOk, options_set_integer_value(&options, kOptionTab, 8));
    EXPECT_EQ(8, options.tab);

    EXPECT_EQ(kInvalidValue, options_set_integer_value(&options, kOptionTab, 3));
}

TEST_F(OptionsTest, SetIntegerValue_ForZBoolean) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_integer_value(&options, kOptionZBoolean, 0));
    EXPECT_EQ(false, options.zboolean);

    EXPECT_EQ(kOk, options_set_integer_value(&options, kOptionZBoolean, 1));
    EXPECT_EQ(true, options.zboolean);

    EXPECT_EQ(kInvalidValue, options_set_integer_value(&options, kOptionZBoolean, 2));
}


TEST_F(OptionsTest, SetIntegerValue_ForZInteger) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_integer_value(&options, kOptionZInteger, 43));
    EXPECT_EQ(43, options.zinteger);
}

TEST_F(OptionsTest, SetIntegerValue_ForNonInteger) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kInternalFault, options_set_integer_value(&options, kOptionZFloat, 42));
    EXPECT_EQ(kInternalFault, options_set_integer_value(&options, kOptionZString, 42));
}

TEST_F(OptionsTest, SetStringValue_ForAngle) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionAngle, "Radians"));
    EXPECT_EQ(kRadians, options.angle);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionAngle, "Degrees"));
    EXPECT_EQ(kDegrees, options.angle);

    // Test case-insensitivity.
    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionAngle, "RADians"));
    EXPECT_EQ(kRadians, options.angle);

    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionAngle, "wombat"));
}

TEST_F(OptionsTest, SetStringValue_ForAudio) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionAudio, "false"));
    EXPECT_EQ(false, options.audio);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionAudio, "true"));
    EXPECT_EQ(true, options.audio);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionAudio, "Off"));
    EXPECT_EQ(false, options.audio);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionAudio, "On"));
    EXPECT_EQ(true, options.audio);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionAudio, "0"));
    EXPECT_EQ(false, options.audio);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionAudio, "1"));
    EXPECT_EQ(true, options.audio);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionAudio, "FALSE"));
    EXPECT_EQ(false, options.audio);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionAudio, "ON"));
    EXPECT_EQ(true, options.audio);

    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionAudio, "2"));
    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionAudio, "wombat"));
}

TEST_F(OptionsTest, SetStringValue_ForAutoScale) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionAutoScale, "false"));
    EXPECT_EQ(false, options.auto_scale);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionAutoScale, "true"));
    EXPECT_EQ(true, options.auto_scale);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionAutoScale, "Off"));
    EXPECT_EQ(false, options.auto_scale);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionAutoScale, "On"));
    EXPECT_EQ(true, options.auto_scale);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionAutoScale, "0"));
    EXPECT_EQ(false, options.auto_scale);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionAutoScale, "1"));
    EXPECT_EQ(true, options.auto_scale);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionAutoScale, "FALSE"));
    EXPECT_EQ(false, options.auto_scale);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionAutoScale, "ON"));
    EXPECT_EQ(true, options.auto_scale);

    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionAutoScale, "2"));
    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionAutoScale, "wombat"));
}

TEST_F(OptionsTest, SetStringValue_ForBase) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionBase, "0"));
    EXPECT_EQ(0, options.base);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionBase, "1"));
    EXPECT_EQ(1, options.base);

    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionBase, "2"));
    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionBase, "wombat"));
}

TEST_F(OptionsTest, SetStringValue_ForBreakKey) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionBreakKey, "42"));
    EXPECT_EQ(42, SDL_AtomicGet(&options.break_key));

    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionBreakKey, "0"));
    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionBreakKey, "256"));
    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionBreakKey, "wombat"));
}

TEST_F(OptionsTest, SetStringValue_ForCodePage) {
    Options options;
    options_init(&options);

    for (const NameOrdinalPair *entry = codepage_name_to_ordinal_map; entry->name; ++entry) {
        EXPECT_EQ(kOk, options_set_string_value(&options, kOptionCodePage, entry->name));
        EXPECT_EQ(codepage_data_to_ordinal_map[entry->ordinal].name, options.codepage);
    }

    // Test case-insensitivity.
    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionCodePage, "mMb4L"));
    EXPECT_EQ(codepage_data_to_ordinal_map[kCodepageMMB4L].name, options.codepage);

    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionCodePage, "wombat"));
}

TEST_F(OptionsTest, SetStringValue_ForConsole) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionConsole, "Both"));
    EXPECT_EQ(kBoth, options.console);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionConsole, "Screen"));
    EXPECT_EQ(kScreen, options.console);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionConsole, "Serial"));
    EXPECT_EQ(kSerial, options.console);

    // Test case-insensitivity.
    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionConsole, "boTH"));
    EXPECT_EQ(kBoth, options.console);

    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionConsole, "wombat"));
}

TEST_F(OptionsTest, SetStringValue_ForDefaultType) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionDefaultType, "None"));
    EXPECT_EQ(0x00, options.default_type);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionDefaultType, "Float"));
    EXPECT_EQ(0x01, options.default_type);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionDefaultType, "String"));
    EXPECT_EQ(0x02, options.default_type);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionDefaultType, "Integer"));
    EXPECT_EQ(0x04, options.default_type);

    // Test case-insensitivity.
    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionDefaultType, "STRing"));
    EXPECT_EQ(0x02, options.default_type);

    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionDefaultType, "wombat"));
}

TEST_F(OptionsTest, SetStringValue_ForEditor) {
    Options options;
    options_init(&options);

    // Test standard editors.
    for (OptionsEditor *editor = options_editors; editor->name; ++editor) {
        EXPECT_EQ(kOk, options_set_string_value(&options, kOptionEditor, editor->name));
        EXPECT_STREQ(editor->name, options.editor);
    }

    // Test custom editor.
    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionEditor, "myeditor ${file}:${line}"));
    EXPECT_STREQ("myeditor ${file}:${line}", options.editor);

    // Test case-insensitivity.
    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionEditor, "vsCODE"));
    EXPECT_STREQ("VSCode", options.editor);

    // Empty string.
    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionEditor, ""));

    // String at the size limit.
    char svalue[STRINGSIZE + 1] = { 0 };
    memset(svalue, '*', STRINGSIZE - 1);
    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionEditor, svalue));
    EXPECT_STREQ(svalue, options.editor);

    // String just beyond the size limit.
    memset(svalue, '*', STRINGSIZE);
    EXPECT_EQ(kStringTooLong, options_set_string_value(&options, kOptionEditor, svalue));
}

TEST_F(OptionsTest, SetStringValue_ForExplicitType) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionExplicitType, "0"));
    EXPECT_EQ(false, options.explicit_type);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionExplicitType, "1"));
    EXPECT_EQ(true, options.explicit_type);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionExplicitType, "false"));
    EXPECT_EQ(false, options.explicit_type);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionExplicitType, "true"));
    EXPECT_EQ(true, options.explicit_type);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionExplicitType, "Off"));
    EXPECT_EQ(false, options.explicit_type);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionExplicitType, "On"));
    EXPECT_EQ(true, options.explicit_type);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionExplicitType, "OFF"));
    EXPECT_EQ(false, options.explicit_type);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionExplicitType, "TRUE"));
    EXPECT_EQ(true, options.explicit_type);

    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionExplicitType, "wombat"));
}

TEST_F(OptionsTest, SetStringValue_ForFunctionKeys) {
    Options options;
    options_init(&options);

    for (int f = 1; f <= 12; ++f) {
        EXPECT_EQ(kOk, options_set_string_value(&options, (OptionsId) (kOptionF1 + f - 1), "wombat"));
        EXPECT_STREQ("wombat", options.fn_keys[f - 1]);
    }

    // Empty string.
    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionF1, ""));
    EXPECT_STREQ("", options.fn_keys[0]);

    // String at the size limit.
    char svalue[OPTIONS_MAX_FN_KEY_LEN + 2] = { 0 };
    memset(svalue, '*', OPTIONS_MAX_FN_KEY_LEN);
    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionF1, svalue));
    EXPECT_STREQ(svalue, options.fn_keys[0]);

    // String just beyond the size limit.
    memset(svalue, '*', OPTIONS_MAX_FN_KEY_LEN + 1);
    EXPECT_EQ(kStringTooLong, options_set_string_value(&options, kOptionF1, svalue));
}

TEST_F(OptionsTest, SetStringValue_ForListCase) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionListCase, "Title"));
    EXPECT_EQ(kTitle, options.list_case);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionListCase, "Lower"));
    EXPECT_EQ(kLower, options.list_case);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionListCase, "Upper"));
    EXPECT_EQ(kUpper, options.list_case);

    // Test case-insensitivity.
    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionListCase, "LOWer"));
    EXPECT_EQ(kLower, options.list_case);

    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionListCase, "wombat"));
}

TEST_F(OptionsTest, SetStringValue_ForLog) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionLog, "None"));
    EXPECT_EQ(kLoggerLevelNone, options.log);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionLog, "Debug"));
    EXPECT_EQ(kLoggerLevelDebug, options.log);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionLog, "Info"));
    EXPECT_EQ(kLoggerLevelInfo, options.log);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionLog, "Warning"));
    EXPECT_EQ(kLoggerLevelWarning, options.log);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionLog, "Error"));
    EXPECT_EQ(kLoggerLevelError, options.log);

    // Test case-insensitivity.
    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionLog, "dEBUg"));
    EXPECT_EQ(kLoggerLevelDebug, options.log);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionLog, "warnING"));
    EXPECT_EQ(kLoggerLevelWarning, options.log);

    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionLog, "Trace"));
}

TEST_F(OptionsTest, SetStringValue_ForSearchPath) {
    Options options;
    options_init(&options);

    // Empty path.
    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionSearchPath, ""));
    EXPECT_STREQ("", options.search_path);

    // Path to a directory that exists.
    // Note: this will set the SEARCH PATH property to the canonical path
    // corresponding to the value supplied.
    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionSearchPath, test_dir.string().c_str()));
    char expected[PATH_MAX] = { '\0' };
    ASSERT_EQ(kOk, file_normalize_separators(test_dir.string().c_str(), expected, sizeof(expected)));
    EXPECT_STREQ(expected, options.search_path);

    // Path to a file that exists.
    std::filesystem::path existing_file = test_dir / "file.txt";
    ASSERT_EQ(kOk, file_mkfile(existing_file.string().c_str(), ""));
    EXPECT_EQ(
            kNotADirectory,
            options_set_string_value(&options, kOptionSearchPath, existing_file.string().c_str()));

    // Path that does not exist.
    std::filesystem::path non_existing_file = test_dir / "does_not_exist";
    EXPECT_EQ(
            kFileNotFound,
            options_set_string_value(&options, kOptionSearchPath, non_existing_file.string().c_str()));

    // Path that is too long.
    char svalue[STRINGSIZE + 1] = { 0 };
    svalue[0] = '/';
    memset(svalue + 1, 'a', STRINGSIZE - 1);
    EXPECT_EQ(
            kFilenameTooLong,
            options_set_string_value(&options, kOptionSearchPath, svalue));
}

TEST_F(OptionsTest, SetStringValue_ForSimulate) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionSimulate, "MMB4L"));
    EXPECT_EQ(kSimulateMmb4l, options.simulate);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionSimulate, "MMBasic for Windows"));
    EXPECT_EQ(kSimulateMmb4w, options.simulate);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionSimulate, "MMB4W"));
    EXPECT_EQ(kSimulateMmb4w, options.simulate);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionSimulate, "Colour Maximite 2"));
    EXPECT_EQ(kSimulateCmm2, options.simulate);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionSimulate, "CMM2"));
    EXPECT_EQ(kSimulateCmm2, options.simulate);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionSimulate, "PicoCalc"));
    EXPECT_EQ(kSimulatePicocalc, options.simulate);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionSimulate, "PicoMiteVGA"));
    EXPECT_EQ(kSimulatePicomiteVga, options.simulate);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionSimulate, "Game*Mite"));
    EXPECT_EQ(kSimulateGamemite, options.simulate);

    // Test case-insensitivity.
    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionSimulate, "COLOUR maximite 2"));
    EXPECT_EQ(kSimulateCmm2, options.simulate);

    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionSimulate, "wombat"));
}

TEST_F(OptionsTest, SetStringValue_ForSyntaxHighlight) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionSyntaxHighlight, "false"));
    EXPECT_EQ(false, options.syntax_highlight);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionSyntaxHighlight, "true"));
    EXPECT_EQ(true, options.syntax_highlight);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionSyntaxHighlight, "Off"));
    EXPECT_EQ(false, options.syntax_highlight);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionSyntaxHighlight, "On"));
    EXPECT_EQ(true, options.syntax_highlight);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionSyntaxHighlight, "0"));
    EXPECT_EQ(false, options.syntax_highlight);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionSyntaxHighlight, "1"));
    EXPECT_EQ(true, options.syntax_highlight);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionSyntaxHighlight, "FALSE"));
    EXPECT_EQ(false, options.syntax_highlight);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionSyntaxHighlight, "ON"));
    EXPECT_EQ(true, options.syntax_highlight);

    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionSyntaxHighlight, "2"));
    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionSyntaxHighlight, "wombat"));
}


TEST_F(OptionsTest, SetStringValue_ForTab) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionTab, "2"));
    EXPECT_EQ(2, options.tab);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionTab, "4"));
    EXPECT_EQ(4, options.tab);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionTab, "8"));
    EXPECT_EQ(8, options.tab);

    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionTab, "3"));
    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionTab, "wombat"));
}

TEST_F(OptionsTest, SetStringValue_ForZBoolean) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionZBoolean, "false"));
    EXPECT_EQ(false, options.zboolean);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionZBoolean, "true"));
    EXPECT_EQ(true, options.zboolean);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionZBoolean, "Off"));
    EXPECT_EQ(false, options.zboolean);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionZBoolean, "On"));
    EXPECT_EQ(true, options.zboolean);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionZBoolean, "0"));
    EXPECT_EQ(false, options.zboolean);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionZBoolean, "1"));
    EXPECT_EQ(true, options.zboolean);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionZBoolean, "FALSE"));
    EXPECT_EQ(false, options.zboolean);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionZBoolean, "ON"));
    EXPECT_EQ(true, options.zboolean);

    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionZBoolean, "2"));
    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionZBoolean, "wombat"));
}

TEST_F(OptionsTest, SetStringValue_ForZFloat) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionZFloat, "1.234"));
    EXPECT_EQ(1.234, options.zfloat);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionZFloat, "-1.51e17"));
    EXPECT_EQ(-1.51e17, options.zfloat);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionZFloat, "42"));
    EXPECT_EQ(42.0, options.zfloat);

    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionZFloat, "true"));
    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionZFloat, "wombat"));
}

TEST_F(OptionsTest, SetStringValue_ForZInteger) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionZInteger, "99"));
    EXPECT_EQ(99, options.zinteger);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionZInteger, "-123456"));
    EXPECT_EQ(-123456, options.zinteger);

    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionZInteger, "1.234"));
    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionZInteger, "true"));
    EXPECT_EQ(kInvalidValue, options_set_string_value(&options, kOptionZInteger, "wombat"));
}

TEST_F(OptionsTest, SetStringValue_ForZString) {
    Options options;
    options_init(&options);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionZString, ""));
    EXPECT_STREQ("", options.zstring);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionZString, "wombat"));
    EXPECT_STREQ("wombat", options.zstring);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionZString, "\"foo\""));
    EXPECT_STREQ("\"foo\"", options.zstring);

    EXPECT_EQ(kOk, options_set_string_value(&options, kOptionZString, "\r\n"));
    EXPECT_STREQ("\r\n", options.zstring);
}
