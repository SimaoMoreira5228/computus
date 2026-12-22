static bool load_example(TestState *state, const char *__null_terminated path, CpsProgram *program, int line) {
    FILE *__single _Owned input = fopen(path, "r");

    if (input == NULL) {
        state->failures++;
        state->checks++;
        fprintf(stderr, "FAIL line %d: could not open %s\n", line, path);
        return false;
    }

    CpsAsmError error;
    bool ok = cps_assemble(input, program, &error);

    fclose(input);

    if (!ok) {
        state->failures++;
        fprintf(stderr, "FAIL line %d: %s did not assemble at %u: %s\n", line, path, error.line, error.message);
    }

    state->checks++;
    return ok;
}

static void test_easter_sum_example(TestState *state) {
    CpsProgram program;
    CpsMachine machine;
    char output[64];

    if (!load_example(state, "examples/sum.cps", &program, __LINE__)) {
        return;
    }

    if (!run_machine_program(state, &program, "", &machine, output, sizeof(output), __LINE__)) {
        return;
    }

    TEST_CHECK(state, machine.halted && machine.fault == CPS_FAULT_NONE);
    TEST_TEXT(state, output, "55\n");
}

static void check_easter_year(TestState *state, const CpsProgram *program, uint32_t year,
                              const char *__null_terminated expected, int line) {
    char input[16];
    char output[32];
    CpsMachine machine;

    snprintf(input, sizeof(input), "%u\n", year);

    if (!run_machine_program(state, program, input, &machine, output, sizeof(output), line)) {
        return;
    }

    if (!machine.halted || machine.fault != CPS_FAULT_NONE) {
        state->failures++;
        state->checks++;
        fprintf(stderr, "FAIL line %d: year %u faulted with %d\n", line, year, (int)machine.fault);
        return;
    }

    test_expect_text(state, output, expected, line);
}

static void test_easter_example(TestState *state) {
    CpsProgram program;

    if (!load_example(state, "examples/easter.cps", &program, __LINE__)) {
        return;
    }

    check_easter_year(state, &program, 1583, "4\n10\n", __LINE__);
    check_easter_year(state, &program, 1818, "3\n22\n", __LINE__);
    check_easter_year(state, &program, 1943, "4\n25\n", __LINE__);
    check_easter_year(state, &program, 2000, "4\n23\n", __LINE__);
    check_easter_year(state, &program, 2024, "3\n31\n", __LINE__);
    check_easter_year(state, &program, 2025, "4\n20\n", __LINE__);
    check_easter_year(state, &program, 2026, "4\n5\n", __LINE__);
    check_easter_year(state, &program, 2038, "4\n25\n", __LINE__);
    check_easter_year(state, &program, 2285, "3\n22\n", __LINE__);
    check_easter_year(state, &program, 9999, "3\n28\n", __LINE__);
}

static void test_easter(TestState *state) {
    test_easter_sum_example(state);
    test_easter_example(state);
}
