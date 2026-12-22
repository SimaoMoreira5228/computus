static void test_assembler_sum(TestState *state) {
    CpsProgram program;

    if (!ASSEMBLE_OK(state,
                     "I.    Write 0 in hole A.\n"
                     "II.   Write 10 in hole B.\n"
                     "III.  Add B to A.\n"
                     "IV.   Take 1 from B.\n"
                     "V.    If B is not empty, return to line III.\n"
                     "VI.   Print A.\n"
                     "VII.  Ring the bell.\n",
                     &program)) {
        return;
    }

    TEST_U64(state, program.count, 7);
    TEST_CHECK(state, program.code[0].op == CPS_OP_SET && program.code[0].hole == 0 &&
                          !program.code[0].operand.is_hole && program.code[0].operand.number == 0 &&
                          program.code[0].line == 1);
    TEST_CHECK(state, program.code[1].op == CPS_OP_SET && program.code[1].hole == 1 &&
                          !program.code[1].operand.is_hole && program.code[1].operand.number == 10);
    TEST_CHECK(state, program.code[2].op == CPS_OP_ADD && program.code[2].hole == 0 &&
                          program.code[2].operand.is_hole && program.code[2].operand.hole == 1);
    TEST_CHECK(state, program.code[3].op == CPS_OP_TAKE && program.code[3].hole == 1 &&
                          !program.code[3].operand.is_hole && program.code[3].operand.number == 1);
    TEST_CHECK(state, program.code[4].op == CPS_OP_JUMP_NONZERO && program.code[4].hole == 1 &&
                          program.code[4].target == 2 && program.code[4].line == 5);
    TEST_CHECK(state, program.code[5].op == CPS_OP_PRINT && program.code[5].operand.is_hole &&
                          program.code[5].operand.hole == 0);
    TEST_CHECK(state, program.code[6].op == CPS_OP_HALT && program.code[6].hole == CPS_NO_HOLE);
}

static void test_assembler_forms(TestState *state) {
    CpsProgram program;

    if (!ASSEMBLE_OK(state,
                     "X. Write 0 in hole A.\n"
                     "II. Add 5 to A.\n"
                     "III. Take A from B.\n"
                     "IV. Multiply A by 3.\n"
                     "V. Divide A by 2.\n"
                     "VI. Modulo A by 3.\n"
                     "VII. Print 42.\n"
                     "VIII. Read B.\n"
                     "IX. Return to line X.\n"
                     "XI. If A is empty, return to II.\n"
                     "XII. If A is not empty, return to line III.\n"
                     "XIII. If A equals 7, return to line IV.\n"
                     "XIV. If A is equal to B, return to line V.\n"
                     "XV. If A is not equal to 9, return to line VI.\n"
                     "XVI. If A is less than B, return to line VII.\n"
                     "XVII. If A is greater than 10, return to line VIII.\n"
                     "XVIII. Ring the bell.\n",
                     &program)) {
        return;
    }

    TEST_U64(state, program.count, 17);
    TEST_CHECK(state, program.code[0].op == CPS_OP_SET && program.code[0].hole == 0);
    TEST_CHECK(state, program.code[1].op == CPS_OP_ADD && program.code[1].hole == 0 &&
                          !program.code[1].operand.is_hole && program.code[1].operand.number == 5);
    TEST_CHECK(state, program.code[2].op == CPS_OP_TAKE && program.code[2].hole == 1 &&
                          program.code[2].operand.is_hole && program.code[2].operand.hole == 0);
    TEST_CHECK(state, program.code[3].op == CPS_OP_MULTIPLY && program.code[3].hole == 0 &&
                          program.code[3].operand.number == 3);
    TEST_CHECK(state,
               program.code[4].op == CPS_OP_DIVIDE && program.code[4].hole == 0 && program.code[4].operand.number == 2);
    TEST_CHECK(state,
               program.code[5].op == CPS_OP_MODULO && program.code[5].hole == 0 && program.code[5].operand.number == 3);
    TEST_CHECK(state, program.code[6].op == CPS_OP_PRINT && !program.code[6].operand.is_hole &&
                          program.code[6].operand.number == 42);
    TEST_CHECK(state, program.code[7].op == CPS_OP_READ && program.code[7].hole == 1);
    TEST_CHECK(state, program.code[8].op == CPS_OP_JUMP && program.code[8].target == 0);
    TEST_CHECK(state,
               program.code[9].op == CPS_OP_JUMP_ZERO && program.code[9].hole == 0 && program.code[9].target == 1);
    TEST_CHECK(state, program.code[10].op == CPS_OP_JUMP_NONZERO && program.code[10].target == 2);
    TEST_CHECK(state, program.code[11].op == CPS_OP_JUMP_EQUAL && !program.code[11].operand.is_hole &&
                          program.code[11].operand.number == 7 && program.code[11].target == 3);
    TEST_CHECK(state, program.code[12].op == CPS_OP_JUMP_EQUAL && program.code[12].operand.is_hole &&
                          program.code[12].operand.hole == 1 && program.code[12].target == 4);
    TEST_CHECK(state, program.code[13].op == CPS_OP_JUMP_NOT_EQUAL && program.code[13].operand.number == 9 &&
                          program.code[13].target == 5);
    TEST_CHECK(state, program.code[14].op == CPS_OP_JUMP_LESS && program.code[14].operand.is_hole &&
                          program.code[14].operand.hole == 1 && program.code[14].target == 6);
    TEST_CHECK(state, program.code[15].op == CPS_OP_JUMP_GREATER && program.code[15].operand.number == 10 &&
                          program.code[15].target == 7);
    TEST_CHECK(state, program.code[16].op == CPS_OP_HALT);
}

static void test_assembler_labels(TestState *state) {
    CpsProgram program;

    if (!ASSEMBLE_OK(state,
                     "I.\n"
                     "Write 1 in hole A.\n"
                     "II.\n"
                     "III.\n"
                     "Print A.\n"
                     "Ring the bell.\n",
                     &program)) {
        return;
    }

    TEST_U64(state, program.count, 3);
    TEST_CHECK(state, program.code[0].op == CPS_OP_SET && program.code[0].line == 2);

    if (!ASSEMBLE_OK(state,
                     "I. Return to III.\n"
                     "II. Ring the bell.\n"
                     "III. Print 7.\n",
                     &program)) {
        return;
    }

    TEST_U64(state, program.count, 3);
    TEST_CHECK(state, program.code[0].op == CPS_OP_JUMP && program.code[0].target == 2);

    if (!ASSEMBLE_OK(state,
                     "  i.   write 5 in hole a.  # set a\n"
                     "\tprint A.\n"
                     "Ring the bell.\n",
                     &program)) {
        return;
    }

    TEST_U64(state, program.count, 3);
    TEST_CHECK(state, program.code[0].hole == 0 && program.code[0].operand.number == 5);
    TEST_CHECK(state, program.code[1].op == CPS_OP_PRINT && program.code[1].operand.hole == 0);
}

static void expect_assembly_error(TestState *state, const char *__null_terminated source, uint32_t line,
                                  const char *__null_terminated fragment, int test_line) {
    CpsProgram program;
    CpsAsmError error;
    bool ok = assemble_source(state, source, &program, &error);

    state->checks++;

    if (ok) {
        state->failures++;
        fprintf(stderr, "FAIL line %d: expected an assembly error\n", test_line);
        return;
    }

    if (error.line != line || !text_contains(error.message, strlen(error.message), fragment)) {
        state->failures++;
        fprintf(stderr, "FAIL line %d: expected line %u with \"%s\", got line %u with \"%s\"\n", test_line, line,
                fragment, error.line, error.message);
    }
}

#define CHECK_ASM_ERROR(state, source, line, fragment)                                                                 \
    expect_assembly_error((state), (source), (line), (fragment), __LINE__)

static void test_assembler_errors(TestState *state) {
    CHECK_ASM_ERROR(state, "Fly to the moon.\n", 1, "unknown instruction");
    CHECK_ASM_ERROR(state, "Write 1 in hole IW.\n", 1, "no such hole");
    CHECK_ASM_ERROR(state, "Write 1000000000 in hole A.\n", 1, "not a number the abacus can hold");
    CHECK_ASM_ERROR(state, "I. Ring the bell.\nI. Ring the bell.\n", 2, "written twice");
    CHECK_ASM_ERROR(state, "I. Ring the bell.\nII.\n", 2, "has no instruction");
    CHECK_ASM_ERROR(state, "I. Return to line V.\n", 1, "no label V");
    CHECK_ASM_ERROR(state, "# nothing\n\n", 1, "no instructions");
    CHECK_ASM_ERROR(state, "Add B A.\n", 1, "malformed instruction");
    CHECK_ASM_ERROR(state, "\n\nRing the bell.\nJump.\n", 4, "unknown instruction");
    CHECK_ASM_ERROR(state, "If A is empty, return to IX.\nI. Ring the bell.\n", 1, "no label IX");
    CHECK_ASM_ERROR(state, "Ring the bell now.\n", 1, "malformed instruction");
    CHECK_ASM_ERROR(state, "Write 1 in hole A. extra words here.\n", 1, "malformed instruction");
    CHECK_ASM_ERROR(state, "Add A to B to C to D to E to F to G to H to I to J to K to L to M.\n", 1, "too many words");
}

static void test_assembler_render_round_trip(TestState *state) {
    CpsProgram first;
    CpsProgram second;

    if (!ASSEMBLE_OK(state,
                     "I. Write 0 in hole A.\n"
                     "II. Write 10 in hole B.\n"
                     "III. Add B to A.\n"
                     "IV. Take 1 from B.\n"
                     "V. If B is not empty, return to line III.\n"
                     "VI. If A equals B, return to line I.\n"
                     "VII. If A is not equal to 3, return to line II.\n"
                     "VIII. If A is less than 50, return to line IV.\n"
                     "IX. If A is greater than 5, return to line V.\n"
                     "X. If A is empty, return to line VI.\n"
                     "XI. Read C.\n"
                     "XII. Print C.\n"
                     "XIII. Print 9.\n"
                     "XIV. Multiply C by 2.\n"
                     "XV. Divide C by 2.\n"
                     "XVI. Modulo C by 2.\n"
                     "XVII. Ring the bell.\n",
                     &first)) {
        return;
    }

    FILE *__single _Owned book = tmpfile();

    if (book == NULL) {
        TEST_CHECK(state, false);
        return;
    }

    cps_render_rulebook(book, &first);

    char text[4096];
    read_stream(book, text, sizeof(text));
    fclose(book);

    CpsAsmError error;
    bool ok = assemble_buffer(state, text, strlen(text), &second, &error);

    if (!ok) {
        state->failures++;
        fprintf(stderr, "FAIL: rendered rulebook did not assemble at %u: %s\n", error.line, error.message);
        return;
    }

    TEST_U64(state, second.count, first.count);

    if (second.count != first.count) {
        return;
    }

    for (uint16_t i = 0; i < first.count; i++) {
        const CpsInstr *a = &first.code[i];
        const CpsInstr *b = &second.code[i];

        TEST_CHECK(state, a->op == b->op && a->hole == b->hole && a->operand.is_hole == b->operand.is_hole &&
                              a->operand.hole == b->operand.hole && a->operand.number == b->operand.number &&
                              a->target == b->target && a->line == b->line);
    }
}

static void test_assembler(TestState *state) {
    test_assembler_sum(state);
    test_assembler_forms(state);
    test_assembler_labels(state);
    test_assembler_errors(state);
    test_assembler_render_round_trip(state);
}
