#include "safec.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "computus.c"
#include "support.c"
#include "test_roman.c"
#include "test_isa.c"
#include "test_assembler.c"
#include "test_machine.c"
#include "test_scriptorium.c"
#include "test_easter.c"

int main(void) {
    TestState state = {0, 0};

    test_roman(&state);
    test_isa(&state);
    test_assembler(&state);
    test_machine(&state);
    test_scriptorium(&state);
    test_easter(&state);

    printf("%u checks, %u failures\n", state.checks, state.failures);
    return state.failures == 0 ? 0 : 1;
}
