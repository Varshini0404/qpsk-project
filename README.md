# 📡 QPSK Modulation & BER Analysis Project

## 📌 Overview

This project implements **Quadrature Phase Shift Keying (QPSK)** modulation and analyzes system performance using **Bit Error Rate (BER)** under different Signal-to-Noise Ratio (SNR) conditions.

---

## ⚙️ Features

* QPSK signal generation
* AWGN channel simulation
* BER calculation for different SNR values
* Matched filter implementation
* Performance analysis using generated data

---

## 📂 Project Structure

* `main.c` → Main implementation file
* `ber_calculation.c` → BER computation logic
* `matched_filter_all_src.c` → Matched filter implementation
* `tx_pulse_shaping.c` → Transmitter pulse shaping
* `tx_symbols.txt` → Transmitted symbols
* `rx_symbols_SNR_*.txt` → Received symbols for different SNR values
* `rx_SNR_*.txt` → Received signal data
* `ber.csv` → BER results

---

## 🧠 Concepts Used

* Digital Communication
* QPSK Modulation
* Additive White Gaussian Noise (AWGN)
* Signal Processing
* Bit Error Rate (BER)

---

## 🚀 How to Run

1. Compile the code:

   ```bash
   gcc main.c -o qpsk
   ```

2. Run the program:

   ```bash
   ./qpsk
   ```

3. Check output files for BER and received signals.

---

## 📊 Output

* BER values stored in `ber.csv`
* Received signals for multiple SNR levels
* Performance comparison across noise conditions

---

## 🎯 Applications

* Wireless communication systems
* Digital modulation studies
* MATLAB/Python simulation extension
* GATE & academic projects

---

## 👩‍💻 Author

Varshini Endrakanti
B.Tech ECE

---

## ⭐ Future Improvements

* Add GUI or MATLAB visualization
* Implement higher-order modulation (16-QAM)
* Real-time plotting of BER vs SNR
