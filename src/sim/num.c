/* sim/num.c -- see num.h. */

#include "sim/num.h"

#include <math.h>
#include <stdio.h>

static const char *const SUFFIXES[] = {
    "", "K", "M", "B", "T", "Qa", "Qi", "Sx", "Sp", "Oc", "No", "Dc",
};
#define SUFFIX_COUNT ((int)(sizeof(SUFFIXES) / sizeof(SUFFIXES[0])))

void num_format(char *out, size_t size, Num value) {
    if (size == 0) return;
    if (!isfinite(value)) {
        snprintf(out, size, "inf");
        return;
    }
    const char *sign = value < 0 ? "-" : "";
    double v = fabs(value);

    if (v < 1000.0) {
        snprintf(out, size, "%s%.0f", sign, floor(v));
        return;
    }

    int exp3 = (int)floor(log10(v) / 3.0);
    if (exp3 < SUFFIX_COUNT) {
        double mant = v / pow(10.0, exp3 * 3);
        /* Guard against 999.996 rounding up to "1000.00K". */
        if (mant >= 999.995) {
            mant /= 1000.0;
            exp3++;
        }
        if (exp3 < SUFFIX_COUNT) {
            const int decimals = mant < 10.0 ? 2 : (mant < 100.0 ? 1 : 0);
            snprintf(out, size, "%s%.*f%s", sign, decimals, mant, SUFFIXES[exp3]);
            return;
        }
    }

    int e = (int)floor(log10(v));
    double mant = v / pow(10.0, e);
    if (mant >= 9.995) {
        mant /= 10.0;
        e++;
    }
    snprintf(out, size, "%s%.2fe%d", sign, mant, e);
}

Num num_geometric(Num base, double growth, int n) {
    return base * pow(growth, (double)n);
}
