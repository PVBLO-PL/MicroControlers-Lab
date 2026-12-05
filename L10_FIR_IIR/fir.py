import numpy as np
from scipy.signal import firwin, lfilter
import matplotlib.pyplot as plt

fs = 200.0
fc = 10.0
num_taps = 25  # rząd filtru = num_taps - 1 = 24

# Projektowanie filtru dolnoprzepustowego oknem Hamminga
b = firwin(num_taps, fc, fs=fs, pass_zero='lowpass')

# Odwrócenie kolejności współczynników dla CMSIS-DSP: {b[N-1], ..., b[0]}
b_cmsis = b[::-1]

print(f"#define FIR_NUM_TAPS {num_taps}")
print("float32_t fir_coeffs[FIR_NUM_TAPS] = {")
for i in range(0, num_taps, 5):
    row = ", ".join(f"{c:.8f}f" for c in b_cmsis[i:i+5])
    print("    " + row + ("," if i + 5 < num_taps else ""))
print("};")

# Weryfikacja odpowiedzi skokowej
t = np.arange(0, 0.5, 1/fs)
step = np.ones_like(t)
y_step = lfilter(b, 1.0, step)

plt.plot(t, step, '--', label='Wejście (skok)')
plt.plot(t, y_step, label='Wyjście FIR (N=25, fc=10 Hz)')
plt.grid(True)
plt.legend()
plt.xlabel('Czas [s]')
plt.show()