#define SUM_BOOK                                                                                                       \
    "I.    Write 0 in hole A.\n"                                                                                       \
    "II.   Write 10 in hole B.\n"                                                                                      \
    "III.  Add B to A.\n"                                                                                              \
    "IV.   Take 1 from B.\n"                                                                                           \
    "V.    If B is not empty, return to line III.\n"                                                                   \
    "VI.   Print A.\n"                                                                                                 \
    "VII.  Ring the bell.\n"

static void test_scriptorium_defaults(TestState *state) {
    CpsSimConfig config;

    cps_sim_default_config(&config);

    TEST_U64(state, config.seed, 1500);
    TEST_U64(state, config.think_seconds, 20);
    TEST_U64(state, config.walk_seconds, 5);
    TEST_U64(state, config.error_rate, 5);
    TEST_U64(state, config.prayer_period, 10800);
    TEST_U64(state, config.max_steps, 10000000);
    TEST_CHECK(state, !config.trace);
}

static void test_scriptorium_sum(TestState *state) {
    CpsSimConfig config;
    cps_sim_default_config(&config);
    config.error_rate = 0;

    CpsProgram program;
    CpsMachine machine;
    CpsSimStats stats;
    CpsFault fault;
    char output[64];
    char trace[64];

    if (!run_sim_source(state, SUM_BOOK, "", &config, &program, &machine, &stats, output, sizeof(output), trace,
                        sizeof(trace), &fault, __LINE__)) {
        return;
    }

    TEST_CHECK(state, fault == CPS_FAULT_NONE);
    TEST_CHECK(state, machine.halted);
    TEST_TEXT(state, output, "55\n");
    TEST_TEXT(state, trace, "");
    TEST_U64(state, stats.steps, 34);
    TEST_U64(state, stats.seconds, 995);
    TEST_U64(state, stats.prayers, 0);
    TEST_U64(state, stats.caught, 0);
    TEST_U64(state, stats.slipped, 0);
    TEST_U64(state, stats.fatigue, 34);
}

static void test_scriptorium_prayer(TestState *state) {
    CpsSimConfig config;
    cps_sim_default_config(&config);
    config.think_seconds = 20;
    config.walk_seconds = 0;
    config.error_rate = 0;
    config.prayer_period = 30;

    CpsProgram program;
    CpsMachine machine;
    CpsSimStats stats;
    CpsFault fault;
    char output[32];
    char trace[128];

    if (!run_sim_source(state,
                        "Write 1 in hole A.\n"
                        "Add 1 to A.\n"
                        "Add 1 to A.\n"
                        "Ring the bell.\n",
                        "", &config, &program, &machine, &stats, output, sizeof(output), trace, sizeof(trace), &fault,
                        __LINE__)) {
        return;
    }

    TEST_CHECK(state, fault == CPS_FAULT_NONE);
    TEST_U64(state, stats.steps, 4);
    TEST_U64(state, stats.prayers, 2);
    TEST_U64(state, stats.seconds, 1280);
    TEST_U64(state, stats.fatigue, 2);
    TEST_U64(state, machine.holes[0], 3);
    TEST_TEXT(state, output, "");
}

static void test_scriptorium_slips(TestState *state) {
    CpsSimConfig config;
    cps_sim_default_config(&config);
    config.think_seconds = 0;
    config.walk_seconds = 0;
    config.prayer_period = 0;
    config.error_rate = 10000;

    uint64_t rng = config.seed;

    (void)next_random(&rng);
    uint32_t first_slip = (uint32_t)(next_random(&rng) % 9u) + 1u;

    CpsProgram program;
    CpsMachine machine;
    CpsSimStats stats;
    CpsFault fault;
    char output[32];
    char trace[64];

    if (!run_sim_source(state, "Write 5 in hole A.\nPrint A.\nRing the bell.\n", "", &config, &program, &machine,
                        &stats, output, sizeof(output), trace, sizeof(trace), &fault, __LINE__)) {
        return;
    }

    TEST_CHECK(state, fault == CPS_FAULT_NONE);
    TEST_U64(state, stats.steps, 3);

    if (first_slip == 9u) {
        TEST_U64(state, stats.slipped, 1);
        TEST_U64(state, stats.caught, 0);
        TEST_U64(state, machine.holes[0], 14);
        TEST_TEXT(state, output, "14\n");
    } else {
        TEST_U64(state, stats.caught, 1);
        TEST_U64(state, stats.slipped, 0);
        TEST_U64(state, machine.holes[0], 5);
        TEST_TEXT(state, output, "5\n");
        TEST_U64(state, stats.seconds, 30);
    }

    uint64_t slip_seed = 0;
    bool found = false;

    for (uint64_t seed = 0; seed < 1000; seed++) {
        uint64_t state_rng = seed;

        (void)next_random(&state_rng);

        if (next_random(&state_rng) % 9u == 8u) {
            slip_seed = seed;
            found = true;
            break;
        }
    }

    TEST_CHECK(state, found);

    if (found) {
        config.seed = slip_seed;

        if (run_sim_source(state, "Write 5 in hole A.\nPrint A.\nRing the bell.\n", "", &config, &program, &machine,
                           &stats, output, sizeof(output), trace, sizeof(trace), &fault, __LINE__)) {
            TEST_U64(state, stats.slipped, 1);
            TEST_U64(state, stats.caught, 0);
            TEST_TEXT(state, output, "14\n");
        }
    }

    config.seed = 1500;
    config.error_rate = 0;

    if (run_sim_source(state, "Write 5 in hole A.\nPrint A.\nRing the bell.\n", "", &config, &program, &machine, &stats,
                       output, sizeof(output), trace, sizeof(trace), &fault, __LINE__)) {
        TEST_U64(state, stats.slipped, 0);
        TEST_U64(state, stats.caught, 0);
        TEST_TEXT(state, output, "5\n");
    }
}

static void test_scriptorium_determinism(TestState *state) {
    CpsSimConfig config;
    cps_sim_default_config(&config);
    config.error_rate = 10000;

    CpsProgram program;
    CpsMachine machine;
    CpsSimStats first;
    CpsSimStats second;
    CpsFault fault;
    char output_first[32];
    char output_second[32];
    char trace[64];

    if (!run_sim_source(state, SUM_BOOK, "", &config, &program, &machine, &first, output_first, sizeof(output_first),
                        trace, sizeof(trace), &fault, __LINE__)) {
        return;
    }

    if (!run_sim_source(state, SUM_BOOK, "", &config, &program, &machine, &second, output_second, sizeof(output_second),
                        trace, sizeof(trace), &fault, __LINE__)) {
        return;
    }

    TEST_CHECK(state, first.steps == second.steps && first.seconds == second.seconds && first.caught == second.caught &&
                          first.slipped == second.slipped && first.prayers == second.prayers &&
                          first.fatigue == second.fatigue);
    TEST_TEXT(state, output_first, output_second);
}

static void test_scriptorium_limits(TestState *state) {
    CpsSimConfig config;
    cps_sim_default_config(&config);
    config.think_seconds = 0;
    config.walk_seconds = 0;
    config.error_rate = 0;
    config.prayer_period = 0;
    config.max_steps = 5;

    CpsProgram program;
    CpsMachine machine;
    CpsSimStats stats;
    CpsFault fault;
    char output[32];
    char trace[64];

    if (!run_sim_source(state, "I. Return to line I.\n", "", &config, &program, &machine, &stats, output,
                        sizeof(output), trace, sizeof(trace), &fault, __LINE__)) {
        return;
    }

    TEST_CHECK(state, fault == CPS_FAULT_STEP_LIMIT);
    TEST_U64(state, stats.steps, 5);
    TEST_CHECK(state, machine.pc == 0 && !machine.halted);

    config.max_steps = 100;
    config.think_seconds = 20;
    config.walk_seconds = 5;

    if (!run_sim_source(state, "Write 0 in hole A.\nDivide A by A.\nRing the bell.\n", "", &config, &program, &machine,
                        &stats, output, sizeof(output), trace, sizeof(trace), &fault, __LINE__)) {
        return;
    }

    TEST_CHECK(state, fault == CPS_FAULT_DIVIDE_BY_ZERO);
    TEST_U64(state, stats.steps, 1);
    TEST_CHECK(state, machine.pc == 1);

    config.error_rate = 10000;

    if (!run_sim_source(state, "Write 5 in hole A.\nDivide A by 0.\nRing the bell.\n", "", &config, &program, &machine,
                        &stats, output, sizeof(output), trace, sizeof(trace), &fault, __LINE__)) {
        return;
    }

    TEST_CHECK(state, fault == CPS_FAULT_DIVIDE_BY_ZERO);
    TEST_U64(state, stats.steps, 1);
    TEST_U64(state, stats.caught + stats.slipped, 1);
}

static void test_scriptorium_trace(TestState *state) {
    CpsSimConfig config;
    cps_sim_default_config(&config);
    config.error_rate = 0;
    config.trace = true;

    CpsProgram program;
    CpsMachine machine;
    CpsSimStats stats;
    CpsFault fault;
    char output[32];
    char trace[256];

    if (!run_sim_source(state,
                        "I. Write 0 in hole A.\n"
                        "II. Print A.\n"
                        "III. Ring the bell.\n",
                        "", &config, &program, &machine, &stats, output, sizeof(output), trace, sizeof(trace), &fault,
                        __LINE__)) {
        return;
    }

    TEST_CHECK(state, fault == CPS_FAULT_NONE);
    TEST_TEXT(state, trace, "I. Write 0 in hole A.\nII. Print A.\nIII. Ring the bell.\n");
}

static void test_scriptorium(TestState *state) {
    test_scriptorium_defaults(state);
    test_scriptorium_sum(state);
    test_scriptorium_prayer(state);
    test_scriptorium_slips(state);
    test_scriptorium_determinism(state);
    test_scriptorium_limits(state);
    test_scriptorium_trace(state);
}
