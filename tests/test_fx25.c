// Reed-Solomon: repairs up to half of the check bytes, and says so when there are more wrong ones.
#include "fx25.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    static const int sizes[] = {239, 128, 64, 32, 223, 191}, checks[] = {16, 32, 64};
    int failures = 0, modes = 0;
    srand(1);
    for (int c = 0; c < 3; c++) for (int s = 0; s < 6; s++) {
        const fx25_mode_t *m = fx25_choose(sizes[s], checks[c]);
        if (!m || m->data != sizes[s]) continue;
        modes++;
        int bad = 0, missed = 0, size = m->data + m->check;
        if (fx25_match(m->tag) != m || fx25_match(m->tag ^ 0x8100000000180081) != m) bad++;
        for (int n = 0; n < 300; n++) {
            uint8_t good[255], block[255];
            for (int i = 0; i < m->data; i++) good[i] = rand();
            fx25_encode(m, good);
            int errors = n % (m->check / 2 + 1), at[255];
            memcpy(block, good, 255);
            for (int i = 0; i < size; i++) at[i] = i;
            for (int i = 0; i < errors; i++) {
                int j = i + rand() % (size - i), t = at[i];
                at[i] = at[j], at[j] = t;
                block[at[i]] ^= 1 + rand() % 255;
            }
            if (fx25_correct(m, block) != errors || memcmp(block, good, size)) bad++;
            for (int i = 0; i < size; i++) block[i] = rand();
            if (fx25_correct(m, block) >= 0) missed++;
        }
        printf("%s %d+%d: %d wrong, %d of 300 random blocks accepted\n", bad || missed > 3 ? "FAIL" : "ok  ", m->data, m->check, bad, missed);
        failures += bad || missed > 3;
    }
    if (modes != 11) printf("FAIL %d modes\n", modes), failures++;
    return failures != 0;
}
