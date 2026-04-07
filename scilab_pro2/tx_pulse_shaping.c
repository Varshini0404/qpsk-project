/* tx_pulse_shaping.c
   Reads QPSK symbols from tx_symbols.txt
   Upsamples by M=8
   Applies SRRC pulse-shaping FIR filter
   Writes tx_waveform.txt with: idx  I(t)  Q(t)
*/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define M 8             // upsampling factor
#define L 8             // filter spans L symbols on each side
#define ROLL_OFF 0.35   // roll-off factor

/* Generate SRRC coefficients */
void generate_srrc(double *h, int N) {
    int mid = N / 2;
    double alpha = ROLL_OFF;

    for (int n = 0; n < N; n++) {
        double t = (n - mid) / (double)M;

        if (fabs(t) < 1e-10) {
            // t = 0 case
            h[n] = (1.0 + alpha * (4.0 / M_PI - 1.0));
        }
        else if (fabs(fabs(4 * alpha * t) - 1.0) < 1e-8) {
            // t = ±1/(4α) case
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

int main() {
    FILE *fin = fopen("tx_symbols.txt", "r");
    if (!fin) {
        printf("ERROR: Cannot open tx_symbols.txt\n");
        return 1;
    }

    char line[200];
    long num_symbols = 0;

    // FIRST PASS: count symbols
    while (fgets(line, sizeof(line), fin)) {
        if (line[0] == '#') continue;
        num_symbols++;
    }

    printf("Number of QPSK symbols: %ld\n", num_symbols);

    rewind(fin);

    // Allocate memory for symbols
    double *I = malloc(num_symbols * sizeof(double));
    double *Q = malloc(num_symbols * sizeof(double));

    long idx = 0;

    // SECOND PASS: read symbols
    while (fgets(line, sizeof(line), fin)) {
        if (line[0] == '#') continue;

        long k;
        int b0, b1;
        double i, q;

        sscanf(line, "%ld %d %d %lf %lf", &k, &b0, &b1, &i, &q);
        I[idx] = i;
        Q[idx] = q;
        idx++;
    }
    fclose(fin);

    printf("Symbols read successfully.\n");

    // SRRC filter design
    int N = 2 * L * M + 1;
    double *h = malloc(N * sizeof(double));
    generate_srrc(h, N);

    printf("SRRC filter length = %d taps\n", N);

    // Upsampling
    long up_len = num_symbols * M;
    double *upI = calloc(up_len, sizeof(double));
    double *upQ = calloc(up_len, sizeof(double));

    for (long n = 0; n < num_symbols; n++) {
        upI[n * M] = I[n];
        upQ[n * M] = Q[n];
    }

    // Convolution (pulse shaping)
    long out_len = up_len + N - 1;
    double *txI = calloc(out_len, sizeof(double));
    double *txQ = calloc(out_len, sizeof(double));

    for (long n = 0; n < out_len; n++) {
        for (int k = 0; k < N; k++) {
            long u = n - k;
            if (u >= 0 && u < up_len) {
                txI[n] += upI[u] * h[k];
                txQ[n] += upQ[u] * h[k];
            }
        }
    }

    // Write output signal
    FILE *fout = fopen("tx_waveform.txt", "w");
    fprintf(fout, "# idx   I(t)    Q(t)\n");
    for (long n = 0; n < out_len; n++) {
        fprintf(fout, "%ld %.10f %.10f\n", n, txI[n], txQ[n]);
    }
    fclose(fout);

    printf("Pulse shaping completed → tx_waveform.txt generated.\n");

    // Free memory
    free(I); free(Q);
    free(upI); free(upQ);
    free(h);
    free(txI); free(txQ);

    return 0;
}
