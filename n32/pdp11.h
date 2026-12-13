#ifndef N32_PDP11_H
#define N32_PDP11_H

#include <stdint.h>

enum {
    PDP_MEMORY_WORDS = 128 * 1024,
    RK_SECTOR_BYTES = 512,
    RK_SECTORS = 203 * 24
};

extern uint16_t memory[PDP_MEMORY_WORDS];
void pdp_run(void);

#endif
