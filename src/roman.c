#define CPS_ROMAN_MAX 3999u

static uint16_t roman_letter_value(char c) {
    switch (c) {
    case 'I':
        return 1;
    case 'V':
        return 5;
    case 'X':
        return 10;
    case 'L':
        return 50;
    case 'C':
        return 100;
    case 'D':
        return 500;
    case 'M':
        return 1000;
    default:
        return 0;
    }
}

static const struct {
    uint16_t value;
    const char *_Static symbol;
} ROMAN_TABLE[] = {
    {1000, "M"}, {900, "CM"}, {500, "D"}, {400, "CD"}, {100, "C"}, {90, "XC"}, {50, "L"},
    {40, "XL"},  {10, "X"},   {9, "IX"},  {5, "V"},    {4, "IV"},  {1, "I"},
};

static void cps_roman_format(uint16_t value, char *__counted_by(cap) out, size_t cap) {
    if (cap == 0) {
        return;
    }

    size_t pos = 0;
    uint32_t remaining = value;

    if (value > CPS_ROMAN_MAX) {
        remaining = 0;
    }

    for (size_t i = 0; i < sizeof(ROMAN_TABLE) / sizeof(ROMAN_TABLE[0]); i++) {
        while (remaining >= ROMAN_TABLE[i].value) {
            const char *symbol = ROMAN_TABLE[i].symbol;

            while (*symbol != '\0' && pos + 1 < cap) {
                out[pos] = *symbol;
                pos++;
                symbol++;
            }

            remaining -= ROMAN_TABLE[i].value;
        }
    }

    out[pos] = '\0';
}

static bool cps_roman_parse(const char *__counted_by(len) text, size_t len, uint16_t *value) {
    if (len == 0 || len > 15) {
        return false;
    }

    char upper[16];

    for (size_t i = 0; i < len; i++) {
        char c = text[i];

        if (c >= 'a' && c <= 'z') {
            c = (char)(c - 'a' + 'A');
        }

        if (roman_letter_value(c) == 0) {
            return false;
        }

        upper[i] = c;
    }

    upper[len] = '\0';

    int32_t total = 0;

    for (size_t i = 0; i < len; i++) {
        uint16_t current = roman_letter_value(upper[i]);
        uint16_t next = 0;

        if (i + 1 < len) {
            next = roman_letter_value(upper[i + 1]);
        }

        if (current < next) {
            total -= (int32_t)current;
        } else {
            total += (int32_t)current;
        }
    }

    if (total <= 0 || total > (int32_t)CPS_ROMAN_MAX) {
        return false;
    }

    char canonical[16];
    cps_roman_format((uint16_t)total, canonical, sizeof(canonical));

    if (strlen(canonical) != len || strcmp(canonical, upper) != 0) {
        return false;
    }

    *value = (uint16_t)total;
    return true;
}
