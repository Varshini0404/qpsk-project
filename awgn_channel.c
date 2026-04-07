/* awgn_channel.c
   Reads tx_waveform.txt
   Adds AWGN noise for multiple SNR values
   Writes rx_SNR_X.txt files
*/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

double randn() {
    // Box-Muller transform for Gaussian noise
    double u1 = (rand() + 1.0) / (RAND_MAX + 1.0);
    double u2 = (rand() + 1.0) / (RAND_MAX + 1.0);
    return sqrt(-2.0 * log(u1)) * cos(2 * M_PI * u2);
}

int main() {
    srand(time(NULL));

    FILE *fin = fopen("tx_waveform.txt", "r");
    if (!fin) {
        printf("ERROR: Cannot open tx_waveform.txt\n");
        return 1;
    }

    char line[200];
    long num_samples = 0;

    // First count the samples
    while (fgets(line, sizeof(line), fin)) {
        if (line[0] == '#') continue;
        num_samples++;
    }

    rewind(fin);

    double *I = malloc(num_samples * sizeof(double));
    double *Q = malloc(num_samples * sizeof(double));

    long idx = 0;

    // Read waveform
    while (fgets(line, sizeof(line), fin)) {
        if (line[0] == '#') continue;
        long k;
        double i, q;
        sscanf(line, "%ld %lf %lf", &k, &i, &q);

        I[idx] = i;
        Q[idx] = q;
        idx++;
    }
    fclose(fin);

    printf("Loaded %ld transmit samples.\n", num_samples);

    // SNR values (in dB)
    int SNR_list[] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20};
    int count = sizeof(SNR_list)/sizeof(SNR_list[0]);

    // Average power of signal (for noise scaling)
    double Pavg = 0.0;
    for (long n = 0; n < num_samples; n++) {
        Pavg += I[n]*I[n] + Q[n]*Q[n];
    }
    Pavg /= num_samples;

    printf("Average signal power = %lf\n", Pavg);

    for (int s = 0; s < count; s++) {
        int snr_db = SNR_list[s];
        double snr_linear = pow(10.0, snr_db / 10.0);

        // noise variance
        double N0 = Pavg / snr_linear;
        double sigma = sqrt(N0 / 2);

        char fname[100];
        sprintf(fname, "rx_SNR_%d.txt", snr_db);

        FILE *fout = fopen(fname, "w");
        fprintf(fout, "# idx  I  Q (SNR=%d dB)\n", snr_db);

        for (long n = 0; n < num_samples; n++) {
            double ni = sigma * randn();
            double nq = sigma * randn();
            fprintf(fout, "%ld %.10f %.10f\n", n, I[n] + ni, Q[n] + nq);
        }
        fclose(fout);

        printf("Generated %s\n", fname);
    }

    free(I);
    free(Q);

    printf("AWGN generation complete.\n");
    return 0;
}

