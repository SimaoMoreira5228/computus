static void test_machine_arithmetic(TestState *state) {
    CpsProgram program;
    CpsMachine machine;
    char output[64];

    if (!run_machine_source(state,
                            "Write 7 in hole A.\n"
                            "Add 5 to A.\n"
                            "Take 3 from A.\n"
                            "Multiply A by 4.\n"
                            "Divide A by 5.\n"
                            "Modulo A by 4.\n"
                            "Write A in hole B.\n"
                            "Add B to A.\n"
                            "Print A.\n"
                            "Print 99.\n"
                            "Ring the bell.\n",
                            "", &program, &machine, output, sizeof(output), __LINE__)) {
        return;
    }

    TEST_CHECK(state, machine.halted);
    TEST_CHECK(state, machine.fault == CPS_FAULT_NONE);
    TEST_U64(state, machine.holes[0], 6);
    TEST_U64(state, machine.holes[1], 3);
    TEST_TEXT(state, output, "6\n99\n");
}

static void test_machine_conditions(TestState *state) {
    CpsProgram program;
    CpsMachine machine;
    char output[64];

    if (!run_machine_source(state,
                            "I. Write 5 in hole A.\n"
                            "II. Write 5 in hole B.\n"
                            "III. If A is not equal to B, return to line XV.\n"
                            "IV. Write 1 in hole C.\n"
                            "V. If A is less than B, return to line XV.\n"
                            "VI. Write 2 in hole C.\n"
                            "VII. If A is less than 6, return to line IX.\n"
                            "VIII. Write 100 in hole C.\n"
                            "IX. If A is greater than 4, return to line XI.\n"
                            "X. Write 100 in hole C.\n"
                            "XI. If A is greater than B, return to line XV.\n"
                            "XII. Add 4 to C.\n"
                            "XIII. If A is not equal to 5, return to line XV.\n"
                            "XIV. Add 10 to C.\n"
                            "XV. Print C.\n"
                            "XVI. Ring the bell.\n",
                            "", &program, &machine, output, sizeof(output), __LINE__)) {
        return;
    }

    TEST_CHECK(state, machine.halted);
    TEST_CHECK(state, machine.fault == CPS_FAULT_NONE);
    TEST_U64(state, machine.holes[2], 16);
    TEST_TEXT(state, output, "16\n");

    if (!run_machine_source(state,
                            "I. Write 0 in hole A.\n"
                            "II. If A is empty, return to line VI.\n"
                            "III. Write 1 in hole C.\n"
                            "IV. If A is not empty, return to line VI.\n"
                            "V. Write 2 in hole C.\n"
                            "VI. Print C.\n"
                            "VII. Ring the bell.\n",
                            "", &program, &machine, output, sizeof(output), __LINE__)) {
        return;
    }

    TEST_CHECK(state, machine.halted);
    TEST_TEXT(state, output, "0\n");
}

static void test_machine_faults(TestState *state) {
    CpsProgram program;
    CpsMachine machine;
    char output[64];

    if (run_machine_source(state, "Write 999999990 in hole A.\nAdd 10 to A.\nRing the bell.\n", "", &program, &machine,
                           output, sizeof(output), __LINE__)) {
        TEST_CHECK(state, machine.fault == CPS_FAULT_OVERFLOW);
        TEST_CHECK(state, !machine.halted && machine.pc == 1);
        TEST_U64(state, machine.holes[0], 999999990);
    }

    if (run_machine_source(state, "Write 100000 in hole A.\nMultiply A by 100000.\nRing the bell.\n", "", &program,
                           &machine, output, sizeof(output), __LINE__)) {
        TEST_CHECK(state, machine.fault == CPS_FAULT_OVERFLOW);
        TEST_CHECK(state, machine.pc == 1);
    }

    if (run_machine_source(state, "Write 2 in hole A.\nTake 3 from A.\nRing the bell.\n", "", &program, &machine,
                           output, sizeof(output), __LINE__)) {
        TEST_CHECK(state, machine.fault == CPS_FAULT_UNDERFLOW);
        TEST_U64(state, machine.holes[0], 2);
    }

    if (run_machine_source(state, "Write 5 in hole A.\nDivide A by 0.\nRing the bell.\n", "", &program, &machine,
                           output, sizeof(output), __LINE__)) {
        TEST_CHECK(state, machine.fault == CPS_FAULT_DIVIDE_BY_ZERO);
        TEST_CHECK(state, machine.pc == 1);
    }

    if (run_machine_source(state, "Write 5 in hole A.\nWrite 0 in hole B.\nModulo A by B.\nRing the bell.\n", "",
                           &program, &machine, output, sizeof(output), __LINE__)) {
        TEST_CHECK(state, machine.fault == CPS_FAULT_DIVIDE_BY_ZERO);
        TEST_CHECK(state, machine.pc == 2);
    }

    if (run_machine_source(state, "Write 1 in hole A.\n", "", &program, &machine, output, sizeof(output), __LINE__)) {
        TEST_CHECK(state, machine.fault == CPS_FAULT_FELL_OFF);
        TEST_CHECK(state, !machine.halted && machine.pc == program.count);
        cps_machine_step(&machine, &program, stdin, stdout);
        TEST_CHECK(state, machine.fault == CPS_FAULT_FELL_OFF);
    }

    if (run_machine_source(state, "Write 1 in hole A.\nRing the bell.\n", "", &program, &machine, output,
                           sizeof(output), __LINE__)) {
        TEST_CHECK(state, machine.halted);
        cps_machine_step(&machine, &program, stdin, stdout);
        TEST_CHECK(state, machine.halted && machine.fault == CPS_FAULT_NONE);
    }
}

static void test_machine_read(TestState *state) {
    CpsProgram program;
    CpsMachine machine;
    char output[64];

    if (run_machine_source(state, "Read A.\nPrint A.\nRing the bell.\n", "  42  \n", &program, &machine, output,
                           sizeof(output), __LINE__)) {
        TEST_CHECK(state, machine.halted);
        TEST_U64(state, machine.holes[0], 42);
        TEST_TEXT(state, output, "42\n");
    }

    if (run_machine_source(state, "Read A.\nPrint A.\nRing the bell.\n", "777", &program, &machine, output,
                           sizeof(output), __LINE__)) {
        TEST_CHECK(state, machine.halted);
        TEST_U64(state, machine.holes[0], 777);
    }

    if (run_machine_source(state, "Read A.\nPrint A.\nRing the bell.\n", "", &program, &machine, output, sizeof(output),
                           __LINE__)) {
        TEST_CHECK(state, machine.fault == CPS_FAULT_INPUT);
        TEST_CHECK(state, machine.pc == 0);
    }

    if (run_machine_source(state, "Read A.\nPrint A.\nRing the bell.\n", "abc\n", &program, &machine, output,
                           sizeof(output), __LINE__)) {
        TEST_CHECK(state, machine.fault == CPS_FAULT_INPUT);
    }

    if (run_machine_source(state, "Read A.\nPrint A.\nRing the bell.\n", "1000000000\n", &program, &machine, output,
                           sizeof(output), __LINE__)) {
        TEST_CHECK(state, machine.fault == CPS_FAULT_INPUT);
    }

    if (run_machine_source(state, "Read A.\nRead B.\nPrint A.\nPrint B.\nRing the bell.\n", "12\n34\n", &program,
                           &machine, output, sizeof(output), __LINE__)) {
        TEST_CHECK(state, machine.halted);
        TEST_TEXT(state, output, "12\n34\n");
    }
}

static void test_machine_messages(TestState *state) {
    TEST_CHECK(state, strlen(cps_fault_message(CPS_FAULT_DIVIDE_BY_ZERO)) > 0);
    TEST_CHECK(state, strlen(cps_fault_message(CPS_FAULT_OVERFLOW)) > 0);
    TEST_CHECK(state, strlen(cps_fault_message(CPS_FAULT_UNDERFLOW)) > 0);
    TEST_CHECK(state, strlen(cps_fault_message(CPS_FAULT_FELL_OFF)) > 0);
    TEST_CHECK(state, strlen(cps_fault_message(CPS_FAULT_STEP_LIMIT)) > 0);
}

static void test_machine(TestState *state) {
    test_machine_arithmetic(state);
    test_machine_conditions(state);
    test_machine_faults(state);
    test_machine_read(state);
    test_machine_messages(state);
}
