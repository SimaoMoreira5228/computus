static void test_hole_parse(TestState *state) {
    uint16_t hole = 0;

    TEST_CHECK(state, cps_hole_parse("A", 1, &hole) && hole == 0);
    TEST_CHECK(state, cps_hole_parse("Z", 1, &hole) && hole == 25);
    TEST_CHECK(state, cps_hole_parse("AA", 2, &hole) && hole == 26);
    TEST_CHECK(state, cps_hole_parse("IV", 2, &hole) && hole == 255);
    TEST_CHECK(state, cps_hole_parse("c", 1, &hole) && hole == 2);
    TEST_CHECK(state, cps_hole_parse("dx", 2, &hole) && hole == 127);

    TEST_CHECK(state, !cps_hole_parse("", 0, &hole));
    TEST_CHECK(state, !cps_hole_parse("IW", 2, &hole));
    TEST_CHECK(state, !cps_hole_parse("ZZZ", 3, &hole));
    TEST_CHECK(state, !cps_hole_parse("A1", 2, &hole));
    TEST_CHECK(state, !cps_hole_parse("1", 1, &hole));
    TEST_CHECK(state, !cps_hole_parse("A-", 2, &hole));
}

static void test_hole_format(TestState *state) {
    char text[8];

    cps_hole_format(0, text, sizeof(text));
    TEST_TEXT(state, text, "A");

    cps_hole_format(25, text, sizeof(text));
    TEST_TEXT(state, text, "Z");

    cps_hole_format(26, text, sizeof(text));
    TEST_TEXT(state, text, "AA");

    cps_hole_format(255, text, sizeof(text));
    TEST_TEXT(state, text, "IV");

    char tiny[2];

    cps_hole_format(26, tiny, sizeof(tiny));
    TEST_TEXT(state, tiny, "A");

    bool all_ok = true;

    for (uint16_t hole = 0; hole < CPS_MAX_HOLES; hole++) {
        uint16_t parsed = 0;

        cps_hole_format(hole, text, sizeof(text));

        if (!cps_hole_parse(text, strlen(text), &parsed) || parsed != hole) {
            all_ok = false;
            break;
        }
    }

    TEST_CHECK(state, all_ok);
}

static void test_value_parse(TestState *state) {
    uint32_t value = 0;

    TEST_CHECK(state, cps_value_parse("0", 1, &value) && value == 0);
    TEST_CHECK(state, cps_value_parse("42", 2, &value) && value == 42);
    TEST_CHECK(state, cps_value_parse("00042", 5, &value) && value == 42);
    TEST_CHECK(state, cps_value_parse("999999999", 9, &value) && value == CPS_VALUE_MAX);

    TEST_CHECK(state, !cps_value_parse("", 0, &value));
    TEST_CHECK(state, !cps_value_parse("1000000000", 10, &value));
    TEST_CHECK(state, !cps_value_parse("12x", 3, &value));
    TEST_CHECK(state, !cps_value_parse("-1", 2, &value));
    TEST_CHECK(state, !cps_value_parse("999999999999999999999999", 24, &value));
}

static void test_isa(TestState *state) {
    test_hole_parse(state);
    test_hole_format(state);
    test_value_parse(state);
}
