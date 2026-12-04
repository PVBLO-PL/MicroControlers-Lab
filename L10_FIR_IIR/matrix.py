import numpy as np
from scipy.signal import cont2discrete, dlsim
import matplotlib.pyplot as plt

# Parametry z zadania 1
k = 1.0
xi = 0.1
fn = 5.0
wn = 2 * np.pi * fn
dt = 0.005  # 5 ms

# Ciągła przestrzeń stanów
A = np.array([[0.0, 1.0],
              [-wn**2, -2 * xi * wn]])
B = np.array([[0.0],
              [k * wn**2]])
C = np.array([[1.0, 0.0]])
D = np.array([[0.0]])

# Dyskretyzacja ZOH
Ad, Bd, Cd, Dd, _ = cont2discrete((A, B, C, D), dt, method='zoh')

print(f"float32_t Ad_data[4] = {{{Ad[0,0]:.7f}f, {Ad[0,1]:.7f}f, {Ad[1,0]:.7f}f, {Ad[1,1]:.7f}f}};")
print(f"float32_t Bd_data[2] = {{{Bd[0,0]:.7f}f, {Bd[1,0]:.7f}f}};")
print(f"float32_t Cd_data[2] = {{{Cd[0,0]:.7f}f, {Cd[0,1]:.7f}f}};")
print(f"float32_t Dd_data[1] = {{{Dd[0,0]:.7f}f}};")

# Weryfikacja symulacyjna (zmiana wejścia co 2 s = 400 próbek)
t = np.arange(0, 6.0, dt)
u = np.where((t % 4.0) < 2.0, 1.0, 0.0)
_, y, _ = dlsim((Ad, Bd, Cd, Dd, dt), u)

plt.plot(t, u, label='LTI_input')
plt.plot(t, y, label='LTI_output')
plt.grid(True)
plt.legend()
plt.xlabel('Czas [s]')
plt.show()