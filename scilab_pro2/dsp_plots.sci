clear;
clc;
disp("Running UPDATED dsp_plots.sci");

// ===============================
//      CONSTELLATION PLOT
// ===============================
data = fscanfMat("rx_symbols_SNR_10.txt");   // idx b0 b1 I Q

I = data(:,4);
Q = data(:,5);

figure();
scatter(I, Q);
xlabel("In-phase (I)");
ylabel("Quadrature (Q)");
title("Constellation Diagram (SNR = 10 dB)");


// ===============================
//          EYE DIAGRAM
// ===============================
tx = fscanfMat("tx_waveform.txt");    // idx I Q
Iwave = tx(:,2);

M = 8;               // samples per symbol
span = 800;          // number of symbols to display

eye_data = matrix(Iwave(1:span*M), M, span);

figure();
plot(eye_data);
title("Eye Diagram (Pulse-Shaped Waveform)");
xlabel("Sample Within Symbol");
ylabel("Amplitude");


// ===============================
//          BER vs SNR
// ===============================
ber = csvRead("ber.csv");

SNR = ber(:,1);
BER = ber(:,2);
BER(BER == 0) = %nan;   // avoid log(0) warning


figure();
plot(SNR, BER, "o-");
xlabel("SNR (dB)");
ylabel("BER");
title("BER vs SNR for QPSK");
gca().log_flags = "nln";  // log scale on Y-axis


// ===============================
//   TRANSMIT vs RECEIVED WAVEFORM
// ===============================
rx0 = fscanfMat("rx_SNR_0.txt");

Itx = tx(:,2);
Irx = rx0(:,2);

figure();
subplot(2,1,1);
plot(Itx(1:2000));
title("Transmit Waveform (I Component)");

subplot(2,1,2);
plot(Irx(1:2000));
title("Received Waveform at SNR = 0 dB");
