static void test_roman_parse(TestState *state) {
    uint16_t value = 0;

    TEST_CHECK(state, cps_roman_parse("I", 1, &value) && value == 1);
    TEST_CHECK(state, cps_roman_parse("IV", 2, &value) && value == 4);
    TEST_CHECK(state, cps_roman_parse("IX", 2, &value) && value == 9);
    TEST_CHECK(state, cps_roman_parse("XL", 2, &value) && value == 40);
    TEST_CHECK(state, cps_roman_parse("MCMXCIV", 7, &value) && value == 1994);
    TEST_CHECK(state, cps_roman_parse("MMMCMXCIX", 9, &value) && value == 3999);
    TEST_CHECK(state, cps_roman_parse("xiv", 3, &value) && value == 14);

    TEST_CHECK(state, !cps_roman_parse("", 0, &value));
    TEST_CHECK(state, !cps_roman_parse("IIII", 4, &value));
    TEST_CHECK(state, !cps_roman_parse("VX", 2, &value));
    TEST_CHECK(state, !cps_roman_parse("IC", 2, &value));
    TEST_CHECK(state, !cps_roman_parse("MMMM", 4, &value));
    TEST_CHECK(state, !cps_roman_parse("ABC", 3, &value));
    TEST_CHECK(state, !cps_roman_parse("XII ", 4, &value));
}

static void test_roman_format(TestState *state) {
    char text[16];

    cps_roman_format(1, text, sizeof(text));
    TEST_TEXT(state, text, "I");

    cps_roman_format(4, text, sizeof(text));
    TEST_TEXT(state, text, "IV");

    cps_roman_format(14, text, sizeof(text));
    TEST_TEXT(state, text, "XIV");

    cps_roman_format(2026, text, sizeof(text));
    TEST_TEXT(state, text, "MMXXVI");

    cps_roman_format(3999, text, sizeof(text));
    TEST_TEXT(state, text, "MMMCMXCIX");

    cps_roman_format(0, text, sizeof(text));
    TEST_TEXT(state, text, "");

    char tiny[3];

    cps_roman_format(2026, tiny, sizeof(tiny));
    TEST_TEXT(state, tiny, "MM");
}

static void test_roman_round_trip(TestState *state) {
    bool all_ok = true;

    for (uint16_t number = 1; number <= CPS_ROMAN_MAX; number++) {
        char text[16];
        uint16_t parsed = 0;

        cps_roman_format(number, text, sizeof(text));

        if (!cps_roman_parse(text, strlen(text), &parsed) || parsed != number) {
            all_ok = false;
            break;
        }
    }

    TEST_CHECK(state, all_ok);
}

static void test_roman(TestState *state) {
    test_roman_parse(state);
    test_roman_format(state);
    test_roman_round_trip(state);
}
