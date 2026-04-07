/* qpsk_gen.c
   Generates random bits and maps to QPSK symbols (Gray mapping).
   Outputs tx_symbols.txt with: idx bit0 bit1 I Q
   Compile: gcc -O2 -lm -o qpsk_gen qpsk_gen.c
   Run:     ./qpsk_gen [num_symbols] [seed]
   Example: ./qpsk_gen 10000 12345
*/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

int main(int argc, char *argv[]) {
    long num_symbols = 10000;
    unsigned int seed = (unsigned int)time(NULL);

    if (argc >= 2) num_symbols = atol(argv[1]);
    if (argc >= 3) seed = (unsigned int)atoi(argv[2]);

    srand(seed);

    FILE *f = fopen("tx_symbols.txt", "w");
    if (!f) {
        perror("fopen");
        return 1;
    }

    fprintf(f, "# idx bit0 bit1 I Q\n");

    double norm = 1.0 / sqrt(2.0); // normalize constellation to unit energy

    for (long i = 0; i < num_symbols; ++i) {
        int b0 = rand() & 1; // MSB
        int b1 = rand() & 1; // LSB

        double I = 0.0, Q = 0.0;

        /* Gray mapping:
           bits (b0 b1) -> symbol
           00 -> ( +1, +1 )
           01 -> ( -1, +1 )
           11 -> ( -1, -1 )
           10 -> ( +1, -1 )
        */
        if (b0 == 0 && b1 == 0) { I = +1.0; Q = +1.0; }
        else if (b0 == 0 && b1 == 1) { I = -1.0; Q = +1.0; }
        else if (b0 == 1 && b1 == 1) { I = -1.0; Q = -1.0; }
        else /*(1,0)*/                { I = +1.0; Q = -1.0; }

        I *= norm;
        Q *= norm;

        fprintf(f, "%ld %d %d %.10f %.10f\n", i, b0, b1, I, Q);
    }

    fclose(f);
    printf("Generated %ld QPSK symbols -> tx_symbols.txt (seed=%u)\n", num_symbols, seed);
    return 0;
}
