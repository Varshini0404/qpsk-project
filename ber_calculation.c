/* ber_calculation.c
   Computes BER for all SNR values using recovered symbols.
   Reads:
      tx_symbols.txt
      rx_symbols_SNR_X.txt
   Writes:
      ber.csv   (SNR, BER)
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

long count_lines(const char *fname) {
    FILE *f = fopen(fname, "r");
    if (!f) return -1;
    char line[256];
    long cnt = 0;
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '#') continue;
        cnt++;
    }
    fclose(f);
    return cnt;
}

int main() {
    FILE *ftx = fopen("tx_symbols.txt", "r");
    if (!ftx) {
        printf("ERROR: Cannot open tx_symbols.txt\n");
        return 1;
    }

    long num_symbols = count_lines("tx_symbols.txt");
    if (num_symbols <= 0) {
        printf("ERROR: tx_symbols.txt seems empty\n");
        fclose(ftx);
        return 1;
    }

    int *orig_b0 = malloc(num_symbols * sizeof(int));
    int *orig_b1 = malloc(num_symbols * sizeof(int));

    if (!orig_b0 || !orig_b1) {
        printf("ERROR: memory alloc fail\n");
        return 1;
    }

    rewind(ftx);
    char line[256];
    long idx = 0;

    while (fgets(line, sizeof(line), ftx)) {
        if (line[0] == '#') continue;

        long k; int b0, b1; double i, q;
        sscanf(line, "%ld %d %d %lf %lf", &k, &b0, &b1, &i, &q);

        orig_b0[idx] = b0;
        orig_b1[idx] = b1;
        idx++;
    }
    fclose(ftx);

    printf("Loaded %ld original symbols.\n", num_symbols);

    int SNR_list[] = {0,2,4,6,8,10,12,14,16,18,20};
    int SNR_count = sizeof(SNR_list) / sizeof(SNR_list[0]);

    FILE *fout = fopen("ber.csv", "w");
    fprintf(fout, "SNR,BER\n");

    for (int si = 0; si < SNR_count; si++) {
        int snr_db = SNR_list[si];

        char fname[128];
        sprintf(fname, "rx_symbols_SNR_%d.txt", snr_db);

        long nrec = count_lines(fname);
        if (nrec <= 0) {
            printf("WARNING: missing %s\n", fname);
            continue;
        }

        FILE *fr = fopen(fname, "r");
        if (!fr) {
            printf("ERROR: Cannot open %s\n", fname);
            continue;
        }

        long total_bits = 0;
        long error_bits = 0;

        long ridx = 0;

        while (fgets(line, sizeof(line), fr)) {
            if (line[0] == '#') continue;

            long ksym;
            int b0o, b1o;
            double Irec, Qrec;

            sscanf(line, "%ld %d %d %lf %lf", &ksym, &b0o, &b1o, &Irec, &Qrec);

            int dem_b0, dem_b1;

            if (Irec >= 0 && Qrec >= 0) { dem_b0 = 0; dem_b1 = 0; }
            else if (Irec < 0 && Qrec >= 0) { dem_b0 = 0; dem_b1 = 1; }
            else if (Irec < 0 && Qrec < 0) { dem_b0 = 1; dem_b1 = 1; }
            else { dem_b0 = 1; dem_b1 = 0; }  // I >= 0, Q < 0

            if (dem_b0 != orig_b0[ridx]) error_bits++;
            if (dem_b1 != orig_b1[ridx]) error_bits++;

            total_bits += 2;
            ridx++;

            if (ridx >= num_symbols) break;
        }
        fclose(fr);

        double BER = (double)error_bits / (double)total_bits;

        printf("SNR=%d dB  BER=%.6f\n", snr_db, BER);
        fprintf(fout, "%d,%.6f\n", snr_db, BER);
    }

    fclose(fout);

    printf("BER results saved to ber.csv\n");

    free(orig_b0);
    free(orig_b1);

    return 0;
}

