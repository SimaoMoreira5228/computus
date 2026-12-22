#define CPS_ERROR_MAX 160u

typedef struct {
    uint32_t line;
    char message[CPS_ERROR_MAX];
} CpsAsmError;

#define CPS_LINE_MAX 256u
#define CPS_WORD_MAX 24u
#define CPS_MAX_TOKENS 12u
#define CPS_LABEL_UNSET 0xFFFFu

typedef struct {
    char text[CPS_WORD_MAX];
    bool sentence_end;
} Token;

typedef struct {
    uint16_t instruction;
    uint16_t label;
    uint32_t line;
} Fixup;

struct _View Assembler {
    CpsProgram *program;
    CpsAsmError *error;
    uint16_t label_target[CPS_ROMAN_MAX + 1];
    uint32_t label_line[CPS_ROMAN_MAX + 1];
    Fixup fixups[CPS_MAX_CODE];
    uint16_t fixup_count;
    uint32_t line;
};
typedef struct Assembler Assembler;

static bool fail_text_at(Assembler *asm_state, uint32_t line, const char *__counted_by(len) text, size_t len) {
    asm_state->error->line = line;

    size_t cap = sizeof(asm_state->error->message);
    size_t copy = len;

    if (copy >= cap) {
        copy = cap - 1;
    }

    for (size_t i = 0; i < copy; i++) {
        asm_state->error->message[i] = text[i];
    }

    asm_state->error->message[copy] = '\0';
    return false;
}

static bool fail(Assembler *asm_state, const char *__null_terminated message) {
    char local[CPS_ERROR_MAX];
    size_t len = 0;
    const char *p = message;

    while (*p != '\0' && len + 1 < sizeof(local)) {
        local[len] = *p;
        len++;
        p++;
    }

    return fail_text_at(asm_state, asm_state->line, local, len);
}

static bool fail_word(Assembler *asm_state, const char *__null_terminated prefix, const char *__counted_by(len) word,
                      size_t len) {
    char clean[CPS_WORD_MAX];
    char message[CPS_ERROR_MAX];
    size_t copy = len;

    if (copy >= sizeof(clean)) {
        copy = sizeof(clean) - 1;
    }

    for (size_t i = 0; i < copy; i++) {
        clean[i] = word[i];
    }

    clean[copy] = '\0';
    snprintf(message, sizeof(message), "%s: %s", prefix, clean);
    return fail_text_at(asm_state, asm_state->line, message, strlen(message));
}

static bool fail_expected(Assembler *asm_state, const char *__null_terminated expected) {
    char message[CPS_ERROR_MAX];

    snprintf(message, sizeof(message), "malformed instruction; expected: %s", expected);
    return fail_text_at(asm_state, asm_state->line, message, strlen(message));
}

static bool token_is(const Token *token, const char *__null_terminated word) {
    return strcmp(token->text, word) == 0;
}

static bool tokenize(Assembler *asm_state, const char *__counted_by(len) line, size_t len,
                     Token *__counted_by(CPS_MAX_TOKENS) tokens, size_t *token_count) {
    size_t count = 0;
    size_t i = 0;

    while (i < len) {
        char c = line[i];

        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            i++;
            continue;
        }

        if (c == '#') {
            break;
        }

        size_t start = i;

        while (i < len) {
            c = line[i];

            if (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '#') {
                break;
            }

            i++;
        }

        size_t end = i;
        bool sentence_end = false;

        while (end > start && (line[end - 1] == ',' || line[end - 1] == '.')) {
            if (line[end - 1] == '.') {
                sentence_end = true;
            }

            end--;
        }

        size_t word_len = end - start;

        if (word_len == 0) {
            continue;
        }

        if (word_len >= CPS_WORD_MAX) {
            return fail(asm_state, "a word on this line is too long");
        }

        if (count >= CPS_MAX_TOKENS) {
            return fail(asm_state, "too many words on this line");
        }

        Token *token = &tokens[count];

        for (size_t k = 0; k < word_len; k++) {
            char ch = line[start + k];

            if (ch >= 'a' && ch <= 'z') {
                ch = (char)(ch - 'a' + 'A');
            }

            token->text[k] = ch;
        }

        token->text[word_len] = '\0';
        token->sentence_end = sentence_end;
        count++;
    }

    *token_count = count;
    return true;
}

static bool parse_operand(Assembler *asm_state, const Token *token, CpsOperand *operand) {
    size_t len = strlen(token->text);

    if (token->text[0] >= '0' && token->text[0] <= '9') {
        uint32_t number = 0;

        if (!cps_value_parse(token->text, len, &number)) {
            return fail_word(asm_state, "not a number the abacus can hold", token->text, strlen(token->text));
        }

        operand->is_hole = false;
        operand->hole = CPS_NO_HOLE;
        operand->number = number;
        return true;
    }

    uint16_t hole = 0;

    if (!cps_hole_parse(token->text, len, &hole)) {
        return fail_word(asm_state, "no such hole", token->text, strlen(token->text));
    }

    operand->is_hole = true;
    operand->hole = hole;
    operand->number = 0;
    return true;
}

static bool parse_hole(Assembler *asm_state, const Token *token, uint16_t *hole) {
    if (!cps_hole_parse(token->text, strlen(token->text), hole)) {
        return fail_word(asm_state, "no such hole", token->text, strlen(token->text));
    }

    return true;
}

static bool parse_jump_tail(Assembler *asm_state, const Token *__counted_by(count) tokens, size_t count, size_t at,
                            uint16_t *label) {
    if (at + 3 > count || !token_is(&tokens[at], "RETURN") || !token_is(&tokens[at + 1], "TO")) {
        return fail_expected(asm_state, "return to line <label>");
    }

    size_t label_at = at + 2;

    if (label_at + 1 < count && token_is(&tokens[label_at], "LINE")) {
        label_at++;
    }

    if (label_at + 1 != count) {
        return fail_expected(asm_state, "return to line <label>");
    }

    if (!cps_roman_parse(tokens[label_at].text, strlen(tokens[label_at].text), label)) {
        return fail_word(asm_state, "unknown label", tokens[label_at].text, strlen(tokens[label_at].text));
    }

    return true;
}

static bool add_fixup(Assembler *asm_state, uint16_t instruction, uint16_t label) {
    if (asm_state->fixup_count >= CPS_MAX_CODE) {
        return fail(asm_state, "too many jumps in the book");
    }

    Fixup *fixup = &asm_state->fixups[asm_state->fixup_count];

    fixup->instruction = instruction;
    fixup->label = label;
    fixup->line = asm_state->line;
    asm_state->fixup_count++;
    return true;
}

static bool parse_instruction(Assembler *asm_state, uint16_t index, const Token *__counted_by(count) tokens,
                              size_t count, CpsInstr *instr) {
    if (token_is(&tokens[0], "WRITE")) {
        if (count != 5 || !token_is(&tokens[2], "IN") || !token_is(&tokens[3], "HOLE")) {
            return fail_expected(asm_state, "Write <value> in hole <hole>.");
        }

        instr->op = CPS_OP_SET;
        if (!parse_operand(asm_state, &tokens[1], &instr->operand)) {
            return false;
        }

        return parse_hole(asm_state, &tokens[4], &instr->hole);
    }

    if (token_is(&tokens[0], "ADD")) {
        if (count != 4 || !token_is(&tokens[2], "TO")) {
            return fail_expected(asm_state, "Add <value> to <hole>.");
        }

        instr->op = CPS_OP_ADD;
        if (!parse_operand(asm_state, &tokens[1], &instr->operand)) {
            return false;
        }

        return parse_hole(asm_state, &tokens[3], &instr->hole);
    }

    if (token_is(&tokens[0], "TAKE")) {
        if (count != 4 || !token_is(&tokens[2], "FROM")) {
            return fail_expected(asm_state, "Take <value> from <hole>.");
        }

        instr->op = CPS_OP_TAKE;
        if (!parse_operand(asm_state, &tokens[1], &instr->operand)) {
            return false;
        }

        return parse_hole(asm_state, &tokens[3], &instr->hole);
    }

    if (token_is(&tokens[0], "MULTIPLY") || token_is(&tokens[0], "DIVIDE") || token_is(&tokens[0], "MODULO")) {
        if (count != 4 || !token_is(&tokens[2], "BY")) {
            return fail_expected(asm_state, "<Multiply|Divide|Modulo> <hole> by <value>.");
        }

        if (token_is(&tokens[0], "MULTIPLY")) {
            instr->op = CPS_OP_MULTIPLY;
        } else if (token_is(&tokens[0], "DIVIDE")) {
            instr->op = CPS_OP_DIVIDE;
        } else {
            instr->op = CPS_OP_MODULO;
        }

        if (!parse_hole(asm_state, &tokens[1], &instr->hole)) {
            return false;
        }

        return parse_operand(asm_state, &tokens[3], &instr->operand);
    }

    if (token_is(&tokens[0], "PRINT")) {
        if (count != 2) {
            return fail_expected(asm_state, "Print <value>.");
        }

        instr->op = CPS_OP_PRINT;
        return parse_operand(asm_state, &tokens[1], &instr->operand);
    }

    if (token_is(&tokens[0], "READ")) {
        if (count != 2) {
            return fail_expected(asm_state, "Read <hole>.");
        }

        instr->op = CPS_OP_READ;
        return parse_hole(asm_state, &tokens[1], &instr->hole);
    }

    if (token_is(&tokens[0], "RETURN")) {
        uint16_t label = 0;

        if (!parse_jump_tail(asm_state, tokens, count, 0, &label)) {
            return false;
        }

        instr->op = CPS_OP_JUMP;
        return add_fixup(asm_state, index, label);
    }

    if (token_is(&tokens[0], "RING")) {
        if (count != 3 || !token_is(&tokens[1], "THE") || !token_is(&tokens[2], "BELL")) {
            return fail_expected(asm_state, "Ring the bell.");
        }

        instr->op = CPS_OP_HALT;
        return true;
    }

    if (token_is(&tokens[0], "IF")) {
        if (count < 4) {
            return fail_expected(asm_state, "If <hole> is empty, return to line <label>.");
        }

        if (!parse_hole(asm_state, &tokens[1], &instr->hole)) {
            return false;
        }

        uint16_t label = 0;

        if (token_is(&tokens[2], "EQUALS")) {
            if (count < 5) {
                return fail_expected(asm_state, "If <hole> equals <value>, return to line <label>.");
            }

            if (!parse_operand(asm_state, &tokens[3], &instr->operand)) {
                return false;
            }

            instr->op = CPS_OP_JUMP_EQUAL;

            if (!parse_jump_tail(asm_state, tokens, count, 4, &label)) {
                return false;
            }

            return add_fixup(asm_state, index, label);
        }

        if (!token_is(&tokens[2], "IS")) {
            return fail_expected(asm_state, "If <hole> is empty, return to line <label>.");
        }

        if (token_is(&tokens[3], "EMPTY")) {
            instr->op = CPS_OP_JUMP_ZERO;

            if (!parse_jump_tail(asm_state, tokens, count, 4, &label)) {
                return false;
            }
        } else if (token_is(&tokens[3], "NOT")) {
            if (count < 5) {
                return fail_expected(asm_state, "If <hole> is not empty, return to line <label>.");
            }

            if (token_is(&tokens[4], "EMPTY")) {
                instr->op = CPS_OP_JUMP_NONZERO;

                if (!parse_jump_tail(asm_state, tokens, count, 5, &label)) {
                    return false;
                }
            } else if (token_is(&tokens[4], "EQUAL")) {
                if (count < 7 || !token_is(&tokens[5], "TO")) {
                    return fail_expected(asm_state, "If <hole> is not equal to <value>, return to line <label>.");
                }

                if (!parse_operand(asm_state, &tokens[6], &instr->operand)) {
                    return false;
                }

                instr->op = CPS_OP_JUMP_NOT_EQUAL;

                if (!parse_jump_tail(asm_state, tokens, count, 7, &label)) {
                    return false;
                }
            } else {
                return fail_expected(asm_state, "If <hole> is not empty, return to line <label>.");
            }
        } else if (token_is(&tokens[3], "EQUAL")) {
            if (count < 7 || !token_is(&tokens[4], "TO")) {
                return fail_expected(asm_state, "If <hole> is equal to <value>, return to line <label>.");
            }

            if (!parse_operand(asm_state, &tokens[5], &instr->operand)) {
                return false;
            }

            instr->op = CPS_OP_JUMP_EQUAL;

            if (!parse_jump_tail(asm_state, tokens, count, 6, &label)) {
                return false;
            }
        } else if (token_is(&tokens[3], "LESS")) {
            if (count < 6 || !token_is(&tokens[4], "THAN")) {
                return fail_expected(asm_state, "If <hole> is less than <value>, return to line <label>.");
            }

            if (!parse_operand(asm_state, &tokens[5], &instr->operand)) {
                return false;
            }

            instr->op = CPS_OP_JUMP_LESS;

            if (!parse_jump_tail(asm_state, tokens, count, 6, &label)) {
                return false;
            }
        } else if (token_is(&tokens[3], "GREATER")) {
            if (count < 6 || !token_is(&tokens[4], "THAN")) {
                return fail_expected(asm_state, "If <hole> is greater than <value>, return to line <label>.");
            }

            if (!parse_operand(asm_state, &tokens[5], &instr->operand)) {
                return false;
            }

            instr->op = CPS_OP_JUMP_GREATER;

            if (!parse_jump_tail(asm_state, tokens, count, 6, &label)) {
                return false;
            }
        } else {
            return fail_expected(asm_state, "If <hole> is empty, return to line <label>.");
        }

        return add_fixup(asm_state, index, label);
    }

    return fail_word(asm_state, "unknown instruction", tokens[0].text, strlen(tokens[0].text));
}

static bool parse_line(Assembler *asm_state, const char *__counted_by(len) line, size_t len) {
    Token tokens[CPS_MAX_TOKENS];
    size_t count = 0;

    if (!tokenize(asm_state, line, len, tokens, &count)) {
        return false;
    }

    if (count == 0) {
        return true;
    }

    size_t start = 0;
    uint16_t label = 0;

    if (tokens[0].sentence_end && cps_roman_parse(tokens[0].text, strlen(tokens[0].text), &label)) {
        if (asm_state->label_target[label] != CPS_LABEL_UNSET) {
            return fail_word(asm_state, "label is written twice", tokens[0].text, strlen(tokens[0].text));
        }

        asm_state->label_target[label] = asm_state->program->count;
        asm_state->label_line[label] = asm_state->line;
        start = 1;
    }

    if (start == count) {
        return true;
    }

    if (asm_state->program->count >= CPS_MAX_CODE) {
        return fail(asm_state, "the book is full; at most 2048 instructions");
    }

    uint16_t index = asm_state->program->count;
    CpsInstr instr;

    instr.op = CPS_OP_HALT;
    instr.hole = CPS_NO_HOLE;
    instr.operand.is_hole = false;
    instr.operand.hole = CPS_NO_HOLE;
    instr.operand.number = 0;
    instr.target = 0;
    instr.line = asm_state->line;

    if (!parse_instruction(asm_state, index, &tokens[start], count - start, &instr)) {
        return false;
    }

    asm_state->program->code[index] = instr;
    asm_state->program->count++;
    return true;
}

static bool resolve_fixups(Assembler *asm_state) {
    CpsProgram *program = asm_state->program;

    for (uint32_t label = 1; label <= CPS_ROMAN_MAX; label++) {
        if (asm_state->label_target[label] == program->count) {
            char text[16];
            char message[CPS_ERROR_MAX];

            cps_roman_format((uint16_t)label, text, sizeof(text));
            snprintf(message, sizeof(message), "label %s has no instruction after it", text);
            return fail_text_at(asm_state, asm_state->label_line[label], message, strlen(message));
        }
    }

    for (size_t i = 0; i < asm_state->fixup_count; i++) {
        const Fixup *fixup = &asm_state->fixups[i];
        uint16_t target = asm_state->label_target[fixup->label];

        if (target == CPS_LABEL_UNSET) {
            char text[16];
            char message[CPS_ERROR_MAX];

            cps_roman_format(fixup->label, text, sizeof(text));
            snprintf(message, sizeof(message), "no label %s in this book", text);
            return fail_text_at(asm_state, fixup->line, message, strlen(message));
        }

        program->code[fixup->instruction].target = target;
    }

    return true;
}

static bool cps_assemble(FILE *input, CpsProgram *program, CpsAsmError *error) {
    Assembler asm_state;

    asm_state.program = program;
    asm_state.error = error;
    asm_state.fixup_count = 0;
    asm_state.line = 0;
    memset(asm_state.label_target, 0xFF, sizeof(asm_state.label_target));
    program->count = 0;
    error->line = 0;
    error->message[0] = '\0';

    char line[CPS_LINE_MAX];

    while (fgets(line, (int)sizeof(line), input) != NULL) {
        asm_state.line++;
        size_t len = strlen(line);

        if (len == sizeof(line) - 1 && line[len - 1] != '\n' && !feof(input)) {
            int ch = fgetc(input);

            while (ch != '\n' && ch != EOF) {
                ch = fgetc(input);
            }

            return fail(&asm_state, "line is too long");
        }

        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[len - 1] = '\0';
            len--;
        }

        if (!parse_line(&asm_state, line, len)) {
            return false;
        }
    }

    if (ferror(input)) {
        return fail(&asm_state, "could not read the book");
    }

    if (!resolve_fixups(&asm_state)) {
        return false;
    }

    if (program->count == 0) {
        asm_state.line = 1;
        return fail(&asm_state, "the book has no instructions");
    }

    return true;
}
