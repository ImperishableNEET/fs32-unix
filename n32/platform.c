#include "libn32.h"
#include "pdp11.h"
#include "platform.h"

enum { WORDS_PER_SECTOR = RK_SECTOR_BYTES / 2, OVERLAY_SECTORS = 3072 };
extern const uint16_t disk_rom[];
extern const uint32_t disk_bytes;

static uint16_t overlay_index[RK_SECTORS];
static uint16_t overlay[OVERLAY_SECTORS][WORDS_PER_SECTOR];
static unsigned overlay_count;

unsigned platform_disk(unsigned write, unsigned sector, unsigned word_address, unsigned count)
{
    if (sector >= RK_SECTORS || word_address >= 0760000 / 2)
        return 0;
    unsigned moved = 0;
    while (count && sector < RK_SECTORS && word_address < 0760000 / 2) {
        unsigned position = sector * WORDS_PER_SECTOR;
        unsigned in_rom = position < disk_bytes / 2;
        unsigned index = overlay_index[sector];
        if (write && !index) {
            if (overlay_count == OVERLAY_SECTORS)
                break;
            overlay_index[sector] = index = ++overlay_count;
            if (in_rom) {
                for (unsigned i = 0; i < WORDS_PER_SECTOR; i++)
                    overlay[index - 1][i] = disk_rom[position + i];
            }
        }
        unsigned chunk = count < WORDS_PER_SECTOR ? count : WORDS_PER_SECTOR;
        if (chunk > 0760000 / 2 - word_address)
            chunk = 0760000 / 2 - word_address;
        for (unsigned i = 0; i < chunk; i++) {
            if (write)
                overlay[index - 1][i] = memory[word_address + i];
            else if (index)
                memory[word_address + i] = overlay[index - 1][i];
            else
                memory[word_address + i] = in_rom ? disk_rom[position + i] : 0;
        }
        moved += chunk;
        count -= chunk;
        word_address += chunk;
        sector++;
    }
    return moved;
}

void platform_halt(void)
{
    static const char message[] = "\nPDP-11 halted\n";
    for (unsigned i = 0; message[i]; i++)
        terminal_put(message[i]);
    for (;;)
        platform_idle();
}

void n32_main(void)
{
    console_init();
    n32_enable_vblank();
    pdp_run();
}
