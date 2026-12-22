typedef struct {
    unsigned checks;
    unsigned failures;
} TestState;

static void test_expect(TestState *state, bool ok, const char *__null_terminated what _Noescape, int line) {
    state->checks++;

    if (!ok) {
        state->failures++;
        fprintf(stderr, "FAIL line %d: %s\n", line, what);
    }
}

#define TEST_CHECK(state, condition) test_expect((state), (condition), #condition, __LINE__)

static void test_expect_u64(TestState *state, uint64_t actual, uint64_t expected, int line) {
    state->checks++;

    if (actual != expected) {
        state->failures++;
        fprintf(stderr, "FAIL line %d: expected %llu, got %llu\n", line, (unsigned long long)expected,
                (unsigned long long)actual);
    }
}

#define TEST_U64(state, actual, expected) test_expect_u64((state), (uint64_t)(actual), (uint64_t)(expected), __LINE__)

static void test_expect_text(TestState *state, const char *__null_terminated actual _Noescape,
                             const char *__null_terminated expected _Noescape, int line) {
    state->checks++;

    if (strcmp(actual, expected) != 0) {
        state->failures++;
        fprintf(stderr, "FAIL line %d: expected \"%s\", got \"%s\"\n", line, expected, actual);
    }
}

#define TEST_TEXT(state, actual, expected) test_expect_text((state), (actual), (expected), __LINE__)

static bool assemble_source(TestState *state, const char *__null_terminated source, CpsProgram *program,
                            CpsAsmError *error) {
    FILE *__single _Owned input = tmpfile();

    if (input == NULL) {
        test_expect(state, false, "tmpfile failed", __LINE__);
        error->line = 0;
        error->message[0] = '\0';
        return false;
    }

    fputs(source, input);
    rewind(input);

    bool ok = cps_assemble(input, program, error);

    fclose(input);
    return ok;
}

static bool assemble_ok(TestState *state, const char *__null_terminated source, CpsProgram *program, int line) {
    CpsAsmError error;
    bool ok = assemble_source(state, source, program, &error);

    if (!ok) {
        state->failures++;
        fprintf(stderr, "FAIL line %d: assembly failed at %u: %s\n", line, error.line, error.message);
    }

    state->checks++;
    return ok;
}

#define ASSEMBLE_OK(state, source, program) assemble_ok((state), (source), (program), __LINE__)

static bool assemble_buffer(TestState *state, const char *__counted_by(len) text, size_t len, CpsProgram *program,
                            CpsAsmError *error) {
    FILE *__single _Owned input = tmpfile();

    if (input == NULL) {
        test_expect(state, false, "tmpfile failed", __LINE__);
        error->line = 0;
        error->message[0] = '\0';
        return false;
    }

    fwrite(text, 1, len, input);
    rewind(input);

    bool ok = cps_assemble(input, program, error);

    fclose(input);
    return ok;
}

static bool text_contains(const char *__counted_by(len) haystack, size_t len,
                          const char *__null_terminated needle _Noescape) {
    if (*needle == '\0') {
        return true;
    }

    for (size_t i = 0; i < len; i++) {
        size_t j = 0;
        const char *b = needle;

        while (i + j < len && *b != '\0' && haystack[i + j] == *b) {
            j++;
            b++;
        }

        if (*b == '\0') {
            return true;
        }
    }

    return false;
}

static size_t read_stream(FILE *stream, char *__counted_by(cap) out, size_t cap) {
    rewind(stream);

    size_t len = fread(out, 1, cap - 1, stream);

    out[len] = '\0';
    return len;
}

static bool run_machine_program(TestState *state, const CpsProgram *program, const char *__null_terminated input_text,
                                CpsMachine *machine, char *__counted_by(cap) output, size_t cap, int line) {
    FILE *__single _Owned input = tmpfile();
    FILE *__single _Owned out = tmpfile();

    if (input == NULL || out == NULL) {
        if (input != NULL) {
            fclose(input);
        }

        if (out != NULL) {
            fclose(out);
        }

        test_expect(state, false, "tmpfile failed", line);

        if (cap > 0) {
            output[0] = '\0';
        }

        return false;
    }

    fputs(input_text, input);
    rewind(input);
    cps_machine_init(machine);

    while (!machine->halted && machine->fault == CPS_FAULT_NONE) {
        cps_machine_step(machine, program, input, out);
    }

    read_stream(out, output, cap);
    fclose(input);
    fclose(out);
    return true;
}

static bool run_machine_source(TestState *state, const char *__null_terminated source,
                               const char *__null_terminated input_text, CpsProgram *program, CpsMachine *machine,
                               char *__counted_by(cap) output, size_t cap, int line) {
    if (!assemble_ok(state, source, program, line)) {
        if (cap > 0) {
            output[0] = '\0';
        }

        return false;
    }

    return run_machine_program(state, program, input_text, machine, output, cap, line);
}

static bool run_sim_program(TestState *state, const CpsProgram *program, const char *__null_terminated input_text,
                            const CpsSimConfig *config, CpsMachine *machine, CpsSimStats *stats,
                            char *__counted_by(out_cap) output, size_t out_cap,
                            char *__counted_by(trace_cap) trace_text, size_t trace_cap, CpsFault *fault, int line) {
    FILE *__single _Owned input = tmpfile();
    FILE *__single _Owned out = tmpfile();
    FILE *__single _Owned trace = tmpfile();

    if (input == NULL || out == NULL || trace == NULL) {
        if (input != NULL) {
            fclose(input);
        }

        if (out != NULL) {
            fclose(out);
        }

        if (trace != NULL) {
            fclose(trace);
        }

        test_expect(state, false, "tmpfile failed", line);
        *fault = CPS_FAULT_NONE;
        return false;
    }

    fputs(input_text, input);
    rewind(input);

    *fault = cps_scriptorium_run(machine, program, input, out, config, stats, trace);
    read_stream(out, output, out_cap);
    read_stream(trace, trace_text, trace_cap);
    fclose(input);
    fclose(out);
    fclose(trace);
    return true;
}

static bool run_sim_source(TestState *state, const char *__null_terminated source,
                           const char *__null_terminated input_text, const CpsSimConfig *config, CpsProgram *program,
                           CpsMachine *machine, CpsSimStats *stats, char *__counted_by(out_cap) output, size_t out_cap,
                           char *__counted_by(trace_cap) trace_text, size_t trace_cap, CpsFault *fault, int line) {
    if (!assemble_ok(state, source, program, line)) {
        *fault = CPS_FAULT_NONE;
        return false;
    }

    return run_sim_program(state, program, input_text, config, machine, stats, output, out_cap, trace_text, trace_cap,
                           fault, line);
}
