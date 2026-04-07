/* matched_filter_all_snr.c
   Applies SRRC matched filter to all rx_SNR_*.txt files,
   downsamples by M and saves recovered symbols to
   rx_symbols_SNR_<dB>.txt with columns:
   idx  b0  b1  I_rec  Q_rec

   Usage: build & run inside the same folder that contains:
     - tx_symbols.txt
     - rx_SNR_0.txt, rx_SNR_2.txt, ... rx_SNR_20.txt

   Parameters must match transmitter:
     #define M 8
     #define L 8
     #define ROLL_OFF 0.35
*/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

#define M 8
#define L 8
#define ROLL_OFF 0.35

/* Generate SRRC coefficients (same as transmitter) */
void generate_srrc(double *h, int N) {
    int mid = N / 2;
    double alpha = ROLL_OFF;

    for (int n = 0; n < N; n++) {
        double t = (n - mid) / (double)M;

        if (fabs(t) < 1e-10) {
            h[n] = (1.0 + alpha * (4.0 / M_PI - 1.0));
        }
        else if (fabs(fabs(4 * alpha * t) - 1.0) < 1e-8) {
            double a = (1 + 2.0 / M_PI) * sin(M_PI / (4 * alpha));
            double b = (1 - 2.0 / M_PI) * cos(M_PI / (4 * alpha));
            h[n] = alpha / sqrt(2.0) * (a + b);
        }
        else {
            double num = sin(M_PI * t * (1 - alpha)) +
                         4 * alpha * t * cos(M_PI * t * (1 + alpha));
            double den = M_PI * t * (1 - (16 * alpha * alpha * t * t));
            h[n] = num / den;
        }
    }
}

long count_noncomment_lines(const char *fname) {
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
    /* 1) Read tx_symbols.txt to get original bits and symbol count */
    FILE *ftx = fopen("tx_symbols.txt", "r");
    if (!ftx) {
        printf("ERROR: Cannot open tx_symbols.txt - make sure it exists\n");
        return 1;
    }

    long num_symbols = count_noncomment_lines("tx_symbols.txt");
    if (num_symbols <= 0) {
        printf("ERROR: tx_symbols.txt seems empty or missing data\n");
        fclose(ftx);
        return 1;
    }

    int *orig_b0 = malloc(num_symbols * sizeof(int));
    int *orig_b1 = malloc(num_symbols * sizeof(int));
    if (!orig_b0 || !orig_b1) {
        printf("ERROR: memory alloc failed\n");
        return 1;
    }

    rewind(ftx);
    char line[256];
    long sidx = 0;
    while (fgets(line, sizeof(line), ftx)) {
        if (line[0] == '#') continue;
        long k; int b0, b1; double i, q;
        if (sscanf(line, "%ld %d %d %lf %lf", &k, &b0, &b1, &i, &q) >= 3) {
            orig_b0[sidx] = b0;
            orig_b1[sidx] = b1;
            sidx++;
        }
    }
    fclose(ftx);

    printf("Read tx_symbols.txt: %ld symbols.\n", num_symbols);

    /* SRRC filter params */
    int N = 2 * L * M + 1;
    double *h = malloc(N * sizeof(double));
    if (!h) { printf("ERROR: h alloc\n"); return 1; }
    generate_srrc(h, N);
    printf("SRRC filter generated: %d taps\n", N);

    /* SNR list (must match AWGN generation) */
    int SNR_list[] = {0,2,4,6,8,10,12,14,16,18,20};
    int SNR_count = sizeof(SNR_list)/sizeof(SNR_list[0]);

    /* For each SNR file, perform matched filtering and downsample */
    for (int si = 0; si < SNR_count; si++) {
        int snr_db = SNR_list[si];
        char inname[128], outname[128];
        sprintf(inname, "rx_SNR_%d.txt", snr_db);
        sprintf(outname, "rx_symbols_SNR_%d.txt", snr_db);

        long num_rx_samples = count_noncomment_lines(inname);
        if (num_rx_samples <= 0) {
            printf("WARNING: %s missing or empty — skipping\n", inname);
            continue;
        }

        double *rxI = malloc(num_rx_samples * sizeof(double));
        double *rxQ = malloc(num_rx_samples * sizeof(double));
        if (!rxI || !rxQ) { printf("ERROR: alloc rx arrays\n"); return 1; }

        FILE *fin = fopen(inname, "r");
        if (!fin) { printf("ERROR opening %s\n", inname); free(rxI); free(rxQ); continue; }

        long ridx = 0;
        while (fgets(line, sizeof(line), fin)) {
            if (line[0] == '#') continue;
            long k; double i, q;
            if (sscanf(line, "%ld %lf %lf", &k, &i, &q) >= 3) {
                rxI[ridx] = i;
                rxQ[ridx] = q;
                ridx++;
            }
        }
        fclose(fin);

        printf("Processing %s : %ld samples\n", inname, num_rx_samples);

        /* Convolution: rx * h  (matched filter) */
        long conv_len = num_rx_samples + N - 1;
        double *yI = calloc(conv_len, sizeof(double));
        double *yQ = calloc(conv_len, sizeof(double));
        if (!yI || !yQ) { printf("ERROR: alloc y arrays\n"); free(rxI); free(rxQ); return 1; }

        for (long n = 0; n < conv_len; n++) {
            long kmin = (n >= N-1) ? n - (N - 1) : 0;
            long kmax = (n < num_rx_samples - 1) ? n : num_rx_samples - 1;
            /* direct convolution (safe, clear) */
            for (long k = kmin; k <= kmax; k++) {
                long h_idx = n - k;
                if (h_idx >= 0 && h_idx < N) {
                    yI[n] += rxI[k] * h[h_idx];
                    yQ[n] += rxQ[k] * h[h_idx];
                }
            }
        }

        /* Total system delay:
           Transmit SRRC (delay_tx) = (N-1)/2
           Matched SRRC (delay_rx) = (N-1)/2
           Total delay (samples) = (N-1)
           We choose sampling points starting at delay = (N-1)
           i.e., symbol k is at sample index: delay + k*M
        */
        long total_delay = N - 1;

        /* Number of symbols recoverable:
           Make sure we don't read beyond y length.
           max_k such that (total_delay + k*M) < conv_len
        */
        long max_k = (conv_len - 1 - total_delay) / M + 1;
        if (max_k > num_symbols) max_k = num_symbols; // safety: do not exceed original symbol count

        FILE *fout = fopen(outname, "w");
        if (!fout) { printf("ERROR opening %s for write\n", outname); free(rxI); free(rxQ); free(yI); free(yQ); continue; }
        fprintf(fout, "# idx b0 b1 I_rec Q_rec (SNR=%d dB)\n", snr_db);

        for (long ksym = 0; ksym < max_k; ksym++) {
            long samp_idx = total_delay + ksym * M;
            if (samp_idx < 0 || samp_idx >= conv_len) continue;
            double Irec = yI[samp_idx];
            double Qrec = yQ[samp_idx];
            int b0 = orig_b0[ksym];
            int b1 = orig_b1[ksym];
            fprintf(fout, "%ld %d %d %.10f %.10f\n", ksym, b0, b1, Irec, Qrec);
        }

        fclose(fout);
        printf("Wrote %s (symbols=%ld)\n", outname, max_k);

        free(rxI); free(rxQ);
        free(yI); free(yQ);
    }

    free(h);
    free(orig_b0);
    free(orig_b1);

    printf("Matched filtering and downsampling completed for all SNRs.\n");
    return 0;
}

