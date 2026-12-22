typedef enum {
    CPS_FAULT_NONE,
    CPS_FAULT_OVERFLOW,
    CPS_FAULT_UNDERFLOW,
    CPS_FAULT_DIVIDE_BY_ZERO,
    CPS_FAULT_INPUT,
    CPS_FAULT_OUTPUT,
    CPS_FAULT_FELL_OFF,
    CPS_FAULT_STEP_LIMIT
} CpsFault;

typedef struct {
    uint32_t holes[CPS_MAX_HOLES];
    uint16_t pc;
    bool halted;
    CpsFault fault;
} CpsMachine;

static void cps_machine_init(CpsMachine *machine) {
    memset(machine, 0, sizeof(*machine));
}

static uint32_t machine_operand(const CpsMachine *machine, const CpsOperand *operand) {
    if (operand->is_hole) {
        return machine->holes[operand->hole];
    }

    return operand->number;
}

static bool is_space(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static bool read_number(FILE *input, uint32_t *number) {
    char line[64];

    if (fgets(line, (int)sizeof(line), input) == NULL) {
        return false;
    }

    size_t len = strlen(line);
    size_t begin = 0;
    size_t end = len;

    while (begin < end && is_space(line[begin])) {
        begin++;
    }

    while (end > begin && is_space(line[end - 1])) {
        end--;
    }

    if (begin == end) {
        return false;
    }

    uint64_t value = 0;

    for (size_t i = begin; i < end; i++) {
        char c = line[i];

        if (c < '0' || c > '9') {
            return false;
        }

        value = value * 10u + (uint64_t)(c - '0');

        if (value > CPS_VALUE_MAX) {
            return false;
        }
    }

    *number = (uint32_t)value;
    return true;
}

static void cps_machine_step(CpsMachine *machine, const CpsProgram *program, FILE *input, FILE *output) {
    if (machine->halted || machine->fault != CPS_FAULT_NONE) {
        return;
    }

    if (machine->pc >= program->count) {
        machine->fault = CPS_FAULT_FELL_OFF;
        return;
    }

    const CpsInstr *instr = &program->code[machine->pc];
    uint32_t current = 0;

    if (instr->hole != CPS_NO_HOLE) {
        current = machine->holes[instr->hole];
    }

    uint32_t operand = machine_operand(machine, &instr->operand);

    switch (instr->op) {
    case CPS_OP_SET:
        machine->holes[instr->hole] = operand;
        machine->pc++;
        return;
    case CPS_OP_ADD:
        if (current > CPS_VALUE_MAX - operand) {
            machine->fault = CPS_FAULT_OVERFLOW;
            return;
        }
        machine->holes[instr->hole] = current + operand;
        machine->pc++;
        return;
    case CPS_OP_TAKE:
        if (current < operand) {
            machine->fault = CPS_FAULT_UNDERFLOW;
            return;
        }
        machine->holes[instr->hole] = current - operand;
        machine->pc++;
        return;
    case CPS_OP_MULTIPLY: {
        uint64_t product = (uint64_t)current * (uint64_t)operand;

        if (product > CPS_VALUE_MAX) {
            machine->fault = CPS_FAULT_OVERFLOW;
            return;
        }

        machine->holes[instr->hole] = (uint32_t)product;
        machine->pc++;
        return;
    }
    case CPS_OP_DIVIDE:
        if (operand == 0) {
            machine->fault = CPS_FAULT_DIVIDE_BY_ZERO;
            return;
        }
        machine->holes[instr->hole] = current / operand;
        machine->pc++;
        return;
    case CPS_OP_MODULO:
        if (operand == 0) {
            machine->fault = CPS_FAULT_DIVIDE_BY_ZERO;
            return;
        }
        machine->holes[instr->hole] = current % operand;
        machine->pc++;
        return;
    case CPS_OP_JUMP:
        machine->pc = instr->target;
        return;
    case CPS_OP_JUMP_ZERO:
        if (current == 0) {
            machine->pc = instr->target;
        } else {
            machine->pc++;
        }
        return;
    case CPS_OP_JUMP_NONZERO:
        if (current != 0) {
            machine->pc = instr->target;
        } else {
            machine->pc++;
        }
        return;
    case CPS_OP_JUMP_EQUAL:
        if (current == operand) {
            machine->pc = instr->target;
        } else {
            machine->pc++;
        }
        return;
    case CPS_OP_JUMP_NOT_EQUAL:
        if (current != operand) {
            machine->pc = instr->target;
        } else {
            machine->pc++;
        }
        return;
    case CPS_OP_JUMP_LESS:
        if (current < operand) {
            machine->pc = instr->target;
        } else {
            machine->pc++;
        }
        return;
    case CPS_OP_JUMP_GREATER:
        if (current > operand) {
            machine->pc = instr->target;
        } else {
            machine->pc++;
        }
        return;
    case CPS_OP_PRINT:
        if (fprintf(output, "%u\n", operand) < 0) {
            machine->fault = CPS_FAULT_OUTPUT;
            return;
        }
        machine->pc++;
        return;
    case CPS_OP_READ: {
        uint32_t number = 0;

        if (!read_number(input, &number)) {
            machine->fault = CPS_FAULT_INPUT;
            return;
        }

        machine->holes[instr->hole] = number;
        machine->pc++;
        return;
    }
    case CPS_OP_HALT:
        machine->halted = true;
        return;
    case CPS_OP_COUNT:
        return;
    }
}

static const char *_Static cps_fault_message(CpsFault fault) {
    switch (fault) {
    case CPS_FAULT_NONE:
        return "";
    case CPS_FAULT_OVERFLOW:
        return "Brother Anselmo's abacus ran out of beads.";
    case CPS_FAULT_UNDERFLOW:
        return "Brother Anselmo tried to take more from the hole than it held.";
    case CPS_FAULT_DIVIDE_BY_ZERO:
        return "Brother Anselmo divided by nothing.";
    case CPS_FAULT_INPUT:
        return "Brother Anselmo could not read a number from the script.";
    case CPS_FAULT_OUTPUT:
        return "Brother Anselmo's ink ran out.";
    case CPS_FAULT_FELL_OFF:
        return "Brother Anselmo reached the end of the book without ringing the bell.";
    case CPS_FAULT_STEP_LIMIT:
        return "Brother Anselmo is still counting; the book may never end.";
    }

    return "Brother Anselmo is confused.";
}
