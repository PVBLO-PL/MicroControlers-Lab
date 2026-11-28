import math

# Parametry sygnału zgodne z zadaniem 2 i 4
FS = 200.0          # Częstotliwość próbkowania [Hz] (okres Ts = 5 ms -> 200 Hz)
F_SIG = 1.0         # Częstotliwość sygnału sinusoidalnego [Hz]
AMPLITUDE = 1.0     # Amplituda [V]
OFFSET = 1.5        # Przesunięcie stałe (offset) [V]
V_REF = 3.3         # Napięcie odniesienia przetwornika DAC [V]
DAC_MAX = 4095      # Maksymalna wartość 12-bitowego rejestru (2^12 - 1)

NUM_SAMPLES = int(FS / F_SIG)  # 200 próbek na jeden pełny okres (1 s)

# Obliczenie próbek 12-bitowych
samples = []
for n in range(NUM_SAMPLES):
    t = n / FS
    voltage = OFFSET + AMPLITUDE * math.sin(2.0 * math.pi * F_SIG * t)
    # Ograniczenie do zakresu 0..V_REF i przeliczenie na rejestr 12-bitowy
    voltage = max(0.0, min(V_REF, voltage))
    dac_val = round((voltage / V_REF) * DAC_MAX)
    samples.append(dac_val)

# 1. Zapis surowych danych do pliku .txt
with open("sine_wave.txt", "w", encoding="utf-8") as f_txt:
    for val in samples:
        f_txt.write(f"{val}\n")

# 2. Zapis pliku nagłówkowego .h (makrodefinicja rozmiaru + deklaracja tablicy)
with open("sine_wave.h", "w", encoding="utf-8") as f_h:
    f_h.write("#ifndef SINE_WAVE_H\n")
    f_h.write("#define SINE_WAVE_H\n\n")
    f_h.write("#include <stdint.h>\n\n")
    f_h.write(f"#define SINE_WAVE_SAMPLES {NUM_SAMPLES}U\n\n")
    f_h.write("extern const uint16_t sine_wave[SINE_WAVE_SAMPLES];\n\n")
    f_h.write("#endif /* SINE_WAVE_H */\n")

# 3. Zapis pliku źródłowego .c (dołączenie nagłówka + definicja tablicy)
with open("sine_wave.c", "w", encoding="utf-8") as f_c:
    f_c.write('#include "sine_wave.h"\n\n')
    f_c.write("const uint16_t sine_wave[SINE_WAVE_SAMPLES] = {\n")
    # Formatowanie po 10 próbek w wierszu dla czytelności
    for i in range(0, NUM_SAMPLES, 10):
        row = ", ".join(f"{val:4d}" for val in samples[i:i + 10])
        comma = "," if (i + 10) < NUM_SAMPLES else ""
        f_c.write(f"    {row}{comma}\n")
    f_c.write("};\n")

print(f"Wygenerowano {NUM_SAMPLES} próbek do plików: sine_wave.h, sine_wave.c, sine_wave.txt")