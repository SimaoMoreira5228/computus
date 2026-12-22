static void render_hole(FILE *out, uint16_t hole) {
    char text[8];

    cps_hole_format(hole, text, sizeof(text));
    fputs(text, out);
}

static void render_operand(FILE *out, const CpsOperand *operand) {
    if (operand->is_hole) {
        render_hole(out, operand->hole);
    } else {
        fprintf(out, "%u", operand->number);
    }
}

static void render_label(FILE *out, uint16_t target) {
    char text[16];

    cps_roman_format((uint16_t)(target + 1u), text, sizeof(text));
    fputs(text, out);
}

static void render_conditional(FILE *out, const CpsInstr *instr, const char *__null_terminated condition) {
    fputs("If ", out);
    render_hole(out, instr->hole);
    fputs(condition, out);

    if (instr->op != CPS_OP_JUMP_ZERO && instr->op != CPS_OP_JUMP_NONZERO) {
        fputc(' ', out);
        render_operand(out, &instr->operand);
    }

    fputs(", return to line ", out);
    render_label(out, instr->target);
    fputc('.', out);
}

static void cps_render_instruction(FILE *out, const CpsInstr *instr) {
    switch (instr->op) {
    case CPS_OP_SET:
        fputs("Write ", out);
        render_operand(out, &instr->operand);
        fputs(" in hole ", out);
        render_hole(out, instr->hole);
        fputc('.', out);
        break;
    case CPS_OP_ADD:
        fputs("Add ", out);
        render_operand(out, &instr->operand);
        fputs(" to ", out);
        render_hole(out, instr->hole);
        fputc('.', out);
        break;
    case CPS_OP_TAKE:
        fputs("Take ", out);
        render_operand(out, &instr->operand);
        fputs(" from ", out);
        render_hole(out, instr->hole);
        fputc('.', out);
        break;
    case CPS_OP_MULTIPLY:
        fputs("Multiply ", out);
        render_hole(out, instr->hole);
        fputs(" by ", out);
        render_operand(out, &instr->operand);
        fputc('.', out);
        break;
    case CPS_OP_DIVIDE:
        fputs("Divide ", out);
        render_hole(out, instr->hole);
        fputs(" by ", out);
        render_operand(out, &instr->operand);
        fputc('.', out);
        break;
    case CPS_OP_MODULO:
        fputs("Modulo ", out);
        render_hole(out, instr->hole);
        fputs(" by ", out);
        render_operand(out, &instr->operand);
        fputc('.', out);
        break;
    case CPS_OP_JUMP:
        fputs("Return to line ", out);
        render_label(out, instr->target);
        fputc('.', out);
        break;
    case CPS_OP_JUMP_ZERO:
        render_conditional(out, instr, " is empty");
        break;
    case CPS_OP_JUMP_NONZERO:
        render_conditional(out, instr, " is not empty");
        break;
    case CPS_OP_JUMP_EQUAL:
        render_conditional(out, instr, " equals");
        break;
    case CPS_OP_JUMP_NOT_EQUAL:
        render_conditional(out, instr, " is not equal to");
        break;
    case CPS_OP_JUMP_LESS:
        render_conditional(out, instr, " is less than");
        break;
    case CPS_OP_JUMP_GREATER:
        render_conditional(out, instr, " is greater than");
        break;
    case CPS_OP_PRINT:
        fputs("Print ", out);
        render_operand(out, &instr->operand);
        fputc('.', out);
        break;
    case CPS_OP_READ:
        fputs("Read ", out);
        render_hole(out, instr->hole);
        fputc('.', out);
        break;
    case CPS_OP_HALT:
        fputs("Ring the bell.", out);
        break;
    case CPS_OP_COUNT:
        break;
    }
}

static void cps_render_numbered(FILE *out, uint16_t index, const CpsInstr *instr) {
    char label[16];

    cps_roman_format((uint16_t)(index + 1u), label, sizeof(label));
    fprintf(out, "%s. ", label);
    cps_render_instruction(out, instr);
}

static void cps_render_rulebook(FILE *out, const CpsProgram *program) {
    for (uint16_t i = 0; i < program->count; i++) {
        cps_render_numbered(out, i, &program->code[i]);
        fputc('\n', out);
    }
}
