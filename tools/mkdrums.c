/* mkdrums out.lfp name manifest.txt   (a pack of one-shot hits from raw 16 kHz mono s16le files)
 * manifest line: path lo hi root flags voices choke name...   (name may contain spaces, 11 chars max; start it with tune=CENTS for a fine tune) */
#include <stdio.h>
#include "../core/lofi_pack.h"
int main(int c, char **v)
{
    if (c < 4) return 1; FILE *m = fopen(v[3], "r"); if (!m) { perror(v[3]); return 2; }
    static lfp_input_t in[32]; static char names[32][16]; unsigned n = 0; char line[512];
    while (n < 32 && fgets(line, sizeof line, m)) {
        char path[256], nm[64] = ""; unsigned lo, hi, root, fl, vo, ch;
        if (sscanf(line, "%255s %u %u %u %u %u %u %63[^\n]", path, &lo, &hi, &root, &fl, &vo, &ch, nm) < 7) continue;
        FILE *f = fopen(path, "rb"); if (!f) { perror(path); return 2; }
        fseek(f, 0, SEEK_END); unsigned fr = (unsigned)ftell(f) / 2; fseek(f, 0, SEEK_SET);
        int16_t *x = malloc(fr * 2 + 2); if (fread(x, 2, fr, f) != fr) return 2; fclose(f);
        int tune = 0; char *nmp = nm; if (!strncmp(nm, "tune=", 5)) { tune = atoi(nm + 5); nmp = nm + 5; while (*nmp && *nmp != ' ') nmp++; while (*nmp == ' ') nmp++; }      /* optional "tune=CENTS " before the name */
        snprintf(names[n], 12, "%s", nmp);
        in[n] = (lfp_input_t){ names[n], x, fr, 0, LFP_NO_LOOP, (uint8_t)lo, (uint8_t)hi, (uint8_t)root, (uint8_t)fl, (uint8_t)vo, (uint8_t)ch, 0, (int8_t)tune }; n++;
    }
    uint32_t bytes; uint8_t *img = lfp_build_ex(v[2], 0, 0, in, n, &bytes); if (!img) return 3;
    FILE *o = fopen(v[1], "wb"); fwrite(img, 1, bytes, o); fclose(o);
    printf("%s: %u slots, %u bytes\n", v[1], n, bytes); return 0;
}
