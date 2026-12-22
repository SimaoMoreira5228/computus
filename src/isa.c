#define CPS_MAX_HOLES 256u
#define CPS_MAX_CODE 2048u
#define CPS_VALUE_MAX 999999999u
#define CPS_NO_HOLE 0xFFFFu

typedef enum {
    CPS_OP_SET,
    CPS_OP_ADD,
    CPS_OP_TAKE,
    CPS_OP_MULTIPLY,
    CPS_OP_DIVIDE,
    CPS_OP_MODULO,
    CPS_OP_JUMP,
    CPS_OP_JUMP_ZERO,
    CPS_OP_JUMP_NONZERO,
    CPS_OP_JUMP_EQUAL,
    CPS_OP_JUMP_NOT_EQUAL,
    CPS_OP_JUMP_LESS,
    CPS_OP_JUMP_GREATER,
    CPS_OP_PRINT,
    CPS_OP_READ,
    CPS_OP_HALT,
    CPS_OP_COUNT
} CpsOp;

typedef struct {
    bool is_hole;
    uint16_t hole;
    uint32_t number;
} CpsOperand;

typedef struct {
    CpsOp op;
    uint16_t hole;
    CpsOperand operand;
    uint16_t target;
    uint32_t line;
} CpsInstr;

typedef struct {
    CpsInstr code[CPS_MAX_CODE];
    uint16_t count;
} CpsProgram;

static bool cps_value_parse(const char *__counted_by(len) text, size_t len, uint32_t *value) {
    if (len == 0) {
        return false;
    }

    uint32_t number = 0;

    for (size_t i = 0; i < len; i++) {
        char c = text[i];

        if (c < '0' || c > '9') {
            return false;
        }

        uint32_t digit = (uint32_t)(c - '0');

        if (number > (CPS_VALUE_MAX - digit) / 10u) {
            return false;
        }

        number = number * 10u + digit;
    }

    *value = number;
    return true;
}

static bool cps_hole_parse(const char *__counted_by(len) text, size_t len, uint16_t *hole) {
    if (len == 0) {
        return false;
    }

    uint32_t index = 0;

    for (size_t i = 0; i < len; i++) {
        char c = text[i];

        if (c >= 'a' && c <= 'z') {
            c = (char)(c - 'a' + 'A');
        }

        if (c < 'A' || c > 'Z') {
            return false;
        }

        index = index * 26u + (uint32_t)(c - 'A' + 1);

        if (index > CPS_MAX_HOLES) {
            return false;
        }
    }

    *hole = (uint16_t)(index - 1u);
    return true;
}

static void cps_hole_format(uint16_t hole, char *__counted_by(cap) out, size_t cap) {
    if (cap == 0) {
        return;
    }

    char reversed[4];
    size_t count = 0;
    uint32_t number = (uint32_t)hole + 1u;

    while (number > 0 && count < sizeof(reversed)) {
        number--;
        reversed[count] = (char)('A' + (number % 26u));
        count++;
        number /= 26u;
    }

    size_t pos = 0;

    for (size_t i = count; i > 0 && pos + 1 < cap; i--) {
        out[pos] = reversed[i - 1];
        pos++;
    }

    out[pos] = '\0';
}
