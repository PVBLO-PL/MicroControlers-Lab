import numpy as np
from scipy.signal import butter, sosfreqz, sosfilt
import matplotlib.pyplot as plt

fs = 200.0   # 1 / 0.005 s
fc = 10.0    # częstotliwość odcięcia [Hz]
order = 2    # rząd filtru Butterwortha (parzysty: 2, 4, 6...)

# Projektowanie filtru w postaci sekcji drugiego rzędu (SOS)
sos = butter(order, fc, btype='low', fs=fs, output='sos')

# Konwersja do formatu CMSIS-DSP: [b0, b1, b2, -a1, -a2] dla każdej sekcji
cmsis_coeffs = []
for section in sos:
    b0, b1, b2, a0, a1, a2 = section
    cmsis_coeffs.extend([b0, b1, b2, -a1, -a2])

print(f"#define IIR_NUM_STAGES {sos.shape[0]}")
print("float32_t iir_coeffs[5 * IIR_NUM_STAGES] = {")
print("    " + ", ".join(f"{c:.8f}f" for c in cmsis_coeffs))
print("};")

# Weryfikacja odpowiedzi skokowej i charakterystyki częstotliwościowej
t = np.arange(0, 0.5, 1/fs)
step = np.ones_like(t)
y_step = sosfilt(sos, step)

plt.figure(figsize=(8, 4))
plt.plot(t, step, '--', label='Wejście (skok)')
plt.plot(t, y_step, label='Wyjście IIR (Butterworth N=2, fc=10 Hz)')
plt.grid(True)
plt.legend()
plt.xlabel('Czas [s]')
plt.show()