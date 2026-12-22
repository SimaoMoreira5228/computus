#include "safec.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "computus.c"

static void print_usage(FILE *out) {
    fputs("usage: abbot <command> [arguments]\n"
          "\n"
          "commands:\n"
          "  run <book.cps> [options]   follow the book and ring the bell\n"
          "  check <book.cps>           check the book without running it\n"
          "  book <book.cps>            print the canonical rulebook\n"
          "  version                    print the version\n"
          "  help                       print this help\n"
          "\n"
          "run options:\n"
          "  --seed <n>             lots drawn for slips (default 1500)\n"
          "  --error-rate <n>       slips per 10,000 written results (default 5)\n"
          "  --think <seconds>      time to work out one instruction (default 20)\n"
          "  --walk <seconds>       time to walk to the wall per hole touched (default 5)\n"
          "  --prayer <seconds>     time between prayer bells, 0 disables (default 10800)\n"
          "  --max-steps <n>        give up after this many instructions (default 10000000)\n"
          "  --trace                write every executed instruction to stderr\n"
          "  --stats                write the runtime summary to stderr\n"
          "\n"
          "Programs read numbers from stdin with `Read <hole>.`, one per line.\n",
          out);
}

static bool parse_u64(const char *__null_terminated text, uint64_t *number) {
    if (*text == '\0') {
        return false;
    }

    uint64_t value = 0;

    for (const char *p = text; *p != '\0'; p++) {
        if (*p < '0' || *p > '9') {
            return false;
        }

        uint64_t digit = (uint64_t)(*p - '0');

        if (value > (UINT64_MAX - digit) / 10u) {
            return false;
        }

        value = value * 10u + digit;
    }

    *number = value;
    return true;
}

static bool option_number(const char *__null_terminated option, const char *__null_terminated text, uint64_t limit,
                          uint64_t *number) {
    uint64_t value = 0;

    if (!parse_u64(text, &value) || value > limit) {
        fprintf(stderr, "abbot: %s needs a number from 0 to %llu, got: %s\n", option, (unsigned long long)limit, text);
        return false;
    }

    *number = value;
    return true;
}

static bool apply_option(CpsSimConfig *config, const char *__null_terminated option,
                         const char *__null_terminated text) {
    uint64_t number = 0;

    if (strcmp(option, "--seed") == 0) {
        if (!option_number(option, text, UINT64_MAX, &number)) {
            return false;
        }

        config->seed = number;
        return true;
    }

    if (strcmp(option, "--max-steps") == 0) {
        if (!option_number(option, text, UINT64_MAX, &number)) {
            return false;
        }

        config->max_steps = number;
        return true;
    }

    if (strcmp(option, "--error-rate") == 0) {
        if (!option_number(option, text, 10000u, &number)) {
            return false;
        }

        config->error_rate = (uint32_t)number;
        return true;
    }

    if (strcmp(option, "--think") == 0) {
        if (!option_number(option, text, UINT32_MAX, &number)) {
            return false;
        }

        config->think_seconds = (uint32_t)number;
        return true;
    }

    if (strcmp(option, "--walk") == 0) {
        if (!option_number(option, text, UINT32_MAX, &number)) {
            return false;
        }

        config->walk_seconds = (uint32_t)number;
        return true;
    }

    if (strcmp(option, "--prayer") == 0) {
        if (!option_number(option, text, UINT32_MAX, &number)) {
            return false;
        }

        config->prayer_period = (uint32_t)number;
        return true;
    }

    fprintf(stderr, "abbot: unknown option: %s\n", option);
    return false;
}

static bool load_program(const char *__null_terminated path, CpsProgram *program) {
    FILE *__single _Owned input = fopen(path, "r");

    if (input == NULL) {
        fprintf(stderr, "abbot: ");
        perror(path);
        return false;
    }

    CpsAsmError error;
    bool ok = cps_assemble(input, program, &error);

    fclose(input);

    if (!ok) {
        fprintf(stderr, "%s:%u: %s\n", path, error.line, error.message);
        return false;
    }

    return true;
}

static void print_unit(FILE *out, uint64_t value, const char *__null_terminated singular,
                       const char *__null_terminated plural) {
    if (value == 1) {
        fprintf(out, "%llu %s", (unsigned long long)value, singular);
        return;
    }

    fprintf(out, "%llu %s", (unsigned long long)value, plural);
}

static void print_duration(FILE *out, uint64_t seconds) {
    uint64_t days = seconds / 86400u;
    uint64_t hours = (seconds % 86400u) / 3600u;
    uint64_t minutes = (seconds % 3600u) / 60u;
    uint64_t secs = seconds % 60u;
    bool printed = false;

    if (days > 0) {
        print_unit(out, days, "day", "days");
        printed = true;
    }

    if (hours > 0) {
        if (printed) {
            fputs(", ", out);
        }

        print_unit(out, hours, "hour", "hours");
        printed = true;
    }

    if (minutes > 0) {
        if (printed) {
            fputs(", ", out);
        }

        print_unit(out, minutes, "minute", "minutes");
        printed = true;
    }

    if (secs > 0 || !printed) {
        if (printed) {
            fputs(", ", out);
        }

        print_unit(out, secs, "second", "seconds");
    }
}

static void print_stats(const CpsSimStats *stats) {
    fputs("runtime: ", stderr);
    print_duration(stderr, stats->seconds);
    fprintf(stderr, " (%llu instructions, %u prayers, %u slips caught, %u slipped unseen)\n",
            (unsigned long long)stats->steps, stats->prayers, stats->caught, stats->slipped);
    fprintf(stderr, "fatigue: %u%%\n", stats->fatigue);
}

static void report_heresy(const CpsProgram *program, const CpsMachine *machine) {
    CpsFault fault = machine->fault;

    if (fault == CPS_FAULT_NONE) {
        return;
    }

    if (machine->pc < program->count) {
        char label[16];
        const CpsInstr *instr = &program->code[machine->pc];

        cps_roman_format((uint16_t)(machine->pc + 1u), label, sizeof(label));
        fprintf(stderr, "HERESY at line %s (source line %u): %s\n", label, instr->line, cps_fault_message(fault));
        return;
    }

    fprintf(stderr, "HERESY: %s\n", cps_fault_message(fault));
}

static int command_check(const char *__null_terminated path) {
    CpsProgram program;

    if (!load_program(path, &program)) {
        return 1;
    }

    return 0;
}

static int command_book(const char *__null_terminated path) {
    CpsProgram program;

    if (!load_program(path, &program)) {
        return 1;
    }

    cps_render_rulebook(stdout, &program);
    return 0;
}

static int command_run(const char *__null_terminated path, const CpsSimConfig *config, bool print_runtime) {
    CpsProgram program;

    if (!load_program(path, &program)) {
        return 1;
    }

    CpsMachine machine;
    CpsSimStats stats;
    CpsFault fault = cps_scriptorium_run(&machine, &program, stdin, stdout, config, &stats, stderr);

    if (fault != CPS_FAULT_NONE) {
        report_heresy(&program, &machine);
    }

    if (print_runtime) {
        print_stats(&stats);
    }

    if (stats.slipped == 1) {
        fputs("abbot: 1 slip went unnoticed; the answer is suspect\n", stderr);
    } else if (stats.slipped > 1) {
        fprintf(stderr, "abbot: %u slips went unnoticed; the answer is suspect\n", stats.slipped);
    }

    return fault == CPS_FAULT_NONE ? 0 : 1;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        print_usage(stderr);
        return 2;
    }

    if (strcmp(argv[1], "help") == 0 || strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        print_usage(stdout);
        return 0;
    }

    if (strcmp(argv[1], "version") == 0 || strcmp(argv[1], "--version") == 0) {
        puts("abbot 0.1.0");
        return 0;
    }

    if (strcmp(argv[1], "check") == 0) {
        if (argc != 3) {
            print_usage(stderr);
            return 2;
        }

        return command_check(argv[2]);
    }

    if (strcmp(argv[1], "book") == 0) {
        if (argc != 3) {
            print_usage(stderr);
            return 2;
        }

        return command_book(argv[2]);
    }

    if (strcmp(argv[1], "run") == 0) {
        CpsSimConfig config;
        cps_sim_default_config(&config);

        bool print_runtime = false;
        const char *__null_terminated path = NULL;

        for (int i = 2; i < argc; i++) {
            const char *__null_terminated arg = argv[i];

            if (strcmp(arg, "--trace") == 0) {
                config.trace = true;
                continue;
            }

            if (strcmp(arg, "--stats") == 0) {
                print_runtime = true;
                continue;
            }

            if (strncmp(arg, "--", 2) == 0) {
                if (i + 1 >= argc) {
                    fprintf(stderr, "abbot: option %s needs a value\n", arg);
                    return 2;
                }

                i++;

                if (!apply_option(&config, arg, argv[i])) {
                    return 2;
                }

                continue;
            }

            if (path == NULL) {
                path = arg;
                continue;
            }

            fprintf(stderr, "abbot: unexpected argument: %s\n", arg);
            return 2;
        }

        if (path == NULL) {
            print_usage(stderr);
            return 2;
        }

        return command_run(path, &config, print_runtime);
    }

    fprintf(stderr, "abbot: unknown command: %s\n", argv[1]);
    print_usage(stderr);
    return 2;
}
