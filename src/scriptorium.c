#define CPS_SIM_DEFAULT_SEED 1500ull
#define CPS_SIM_DEFAULT_THINK_SECONDS 20u
#define CPS_SIM_DEFAULT_WALK_SECONDS 5u
#define CPS_SIM_DEFAULT_ERROR_RATE 5u
#define CPS_SIM_DEFAULT_PRAYER_PERIOD 10800u
#define CPS_SIM_DEFAULT_MAX_STEPS 10000000ull
#define CPS_SIM_RETRY_SECONDS 30u
#define CPS_SIM_PRAYER_DURATION 600u
#define CPS_SIM_MAX_FATIGUE 100u
#define CPS_SIM_FATIGUE_PER_STEP 1u

typedef struct {
    uint64_t seed;
    uint32_t think_seconds;
    uint32_t walk_seconds;
    uint32_t error_rate;
    uint32_t prayer_period;
    uint64_t max_steps;
    bool trace;
} CpsSimConfig;

typedef struct {
    uint64_t steps;
    uint64_t seconds;
    uint32_t caught;
    uint32_t slipped;
    uint32_t prayers;
    uint32_t fatigue;
} CpsSimStats;

static void cps_sim_default_config(CpsSimConfig *config) {
    config->seed = CPS_SIM_DEFAULT_SEED;
    config->think_seconds = CPS_SIM_DEFAULT_THINK_SECONDS;
    config->walk_seconds = CPS_SIM_DEFAULT_WALK_SECONDS;
    config->error_rate = CPS_SIM_DEFAULT_ERROR_RATE;
    config->prayer_period = CPS_SIM_DEFAULT_PRAYER_PERIOD;
    config->max_steps = CPS_SIM_DEFAULT_MAX_STEPS;
    config->trace = false;
}

static uint64_t next_random(uint64_t *state) {
    *state += 0x9E3779B97F4A7C15ull;

    uint64_t z = *state;

    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}

static bool writes_result(CpsOp op) {
    switch (op) {
    case CPS_OP_SET:
    case CPS_OP_ADD:
    case CPS_OP_TAKE:
    case CPS_OP_MULTIPLY:
    case CPS_OP_DIVIDE:
    case CPS_OP_MODULO:
    case CPS_OP_READ:
        return true;
    default:
        return false;
    }
}

static uint32_t hole_touches(const CpsInstr *instr) {
    switch (instr->op) {
    case CPS_OP_SET:
        return instr->operand.is_hole ? 2u : 1u;
    case CPS_OP_ADD:
    case CPS_OP_TAKE:
    case CPS_OP_MULTIPLY:
    case CPS_OP_DIVIDE:
    case CPS_OP_MODULO:
        return instr->operand.is_hole ? 3u : 2u;
    case CPS_OP_JUMP_ZERO:
    case CPS_OP_JUMP_NONZERO:
        return 1u;
    case CPS_OP_JUMP_EQUAL:
    case CPS_OP_JUMP_NOT_EQUAL:
    case CPS_OP_JUMP_LESS:
    case CPS_OP_JUMP_GREATER:
        return instr->operand.is_hole ? 2u : 1u;
    case CPS_OP_PRINT:
        return instr->operand.is_hole ? 1u : 0u;
    case CPS_OP_READ:
        return 1u;
    case CPS_OP_JUMP:
    case CPS_OP_HALT:
    case CPS_OP_COUNT:
        return 0u;
    }

    return 0u;
}

static CpsFault cps_scriptorium_run(CpsMachine *machine, const CpsProgram *program, FILE *input, FILE *output,
                                    const CpsSimConfig *config, CpsSimStats *stats, FILE *trace) {
    cps_machine_init(machine);
    memset(stats, 0, sizeof(*stats));

    uint64_t rng = config->seed;
    uint64_t next_prayer = config->prayer_period;

    while (!machine->halted && machine->fault == CPS_FAULT_NONE && stats->steps < config->max_steps) {
        uint16_t pc = machine->pc;
        const CpsInstr *instr = &program->code[pc];
        bool slipped = false;
        bool caught = false;

        if (config->trace) {
            cps_render_numbered(trace, pc, instr);
            fputc('\n', trace);
        }

        cps_machine_step(machine, program, input, output);

        if (machine->fault != CPS_FAULT_NONE) {
            break;
        }

        if (writes_result(instr->op)) {
            uint64_t chance = (uint64_t)config->error_rate * (100u + stats->fatigue) / 100u;

            if (chance > 10000u) {
                chance = 10000u;
            }

            if (chance > 0 && next_random(&rng) % 10000u < chance) {
                uint32_t slip_size = (uint32_t)(next_random(&rng) % 9u) + 1u;

                slipped = true;
                caught = slip_size != 9u;

                if (caught) {
                    stats->caught++;
                } else {
                    stats->slipped++;
                }
            }
        }

        uint64_t cost =
            (uint64_t)config->think_seconds + (uint64_t)hole_touches(instr) * (uint64_t)config->walk_seconds;

        if (caught) {
            cost += CPS_SIM_RETRY_SECONDS;
        }

        stats->seconds += cost;
        stats->steps++;

        uint32_t fatigue_gain = CPS_SIM_FATIGUE_PER_STEP + (caught ? 1u : 0u);

        stats->fatigue += fatigue_gain;

        if (stats->fatigue > CPS_SIM_MAX_FATIGUE) {
            stats->fatigue = CPS_SIM_MAX_FATIGUE;
        }

        if (slipped && !caught) {
            uint32_t value = machine->holes[instr->hole];

            if (value <= CPS_VALUE_MAX - 9u) {
                value += 9u;
            } else {
                value -= 9u;
            }

            machine->holes[instr->hole] = value;
        }

        if (config->prayer_period > 0 && stats->seconds >= next_prayer) {
            stats->seconds += CPS_SIM_PRAYER_DURATION;
            stats->prayers++;
            stats->fatigue /= 2u;
            next_prayer = (stats->seconds / config->prayer_period + 1u) * config->prayer_period;
        }
    }

    if (machine->fault == CPS_FAULT_NONE && !machine->halted && stats->steps >= config->max_steps) {
        machine->fault = CPS_FAULT_STEP_LIMIT;
    }

    return machine->fault;
}
