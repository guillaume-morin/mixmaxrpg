#ifndef MMR_SIM_NUM_H
#define MMR_SIM_NUM_H

/* ============================================================================
 * sim/num.h -- number helpers for the economy: growth curves and display.
 * ========================================================================== */

#include "sim/types.h"

#include <stddef.h>

/**
 * Format a number for display, 3 significant digits:
 *   999 -> "999", 1234 -> "1.23K", 4.5e6 -> "4.50M", 1e40 -> "1.00e40".
 * Writes at most `size` bytes including the terminator.
 */
void num_format(char *out, size_t size, Num value);

/** base * growth^n. The canonical incremental cost / scaling curve. */
Num num_geometric(Num base, double growth, int n);

#endif
