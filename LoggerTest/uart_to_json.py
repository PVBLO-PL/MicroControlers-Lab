import json
import threading
import time
from datetime import datetime
import serial
import math

PORT = "COM6"        # Sprawdź numer portu: python -m serial.tools.list_ports
BAUDRATE = 115200    # Zgodny z konfiguracją USART w CubeMX


def format_pwm_command(pwm: float) -> str:
    return f"PWM={pwm:g}\n"


def save_to_json(samples: list) -> str:
    filename = f"log_{datetime.now().strftime('%Y%m%d_%H%M%S')}.json"
    with open(filename, "w", encoding="utf-8") as f:
        json.dump(samples, f, indent=2, ensure_ascii=False)
    return filename


def main():
    lock = threading.Lock()
    stop_event = threading.Event()
    start_time = time.monotonic()

    samples = []
    # Wartość wpisywana do próbek odebranych przed pierwszą wysłaną komendą
    # (zmień na None, jeśli wolisz w pliku JSON wartość null)
    state = {"current_pwm": 0.0}

    with serial.Serial(PORT, BAUDRATE, timeout=0.1) as ser:
        ser.reset_input_buffer()
        ser.readline()

        def rx_worker():
            while not stop_event.is_set():
                try:
                    raw = ser.readline()
                except serial.SerialException:
                    break

                if not raw:
                    continue

                line = raw.decode("utf-8", errors="ignore").strip()
                if not line:
                    continue

                # Obsługuje format "stm_tick_ms,value" (oraz awaryjnie samo "value")
                parts = line.split(",")
                try:
                    if len(parts) == 2:
                        stm_tick = int(parts[0])
                        value = int(parts[1])
                    elif len(parts) == 1:
                        stm_tick = None
                        value = int(parts[0])
                    else:
                        continue
                except ValueError:
                    continue

                t_pc = round(time.monotonic() - start_time, 4)
                with lock:
                    samples.append({
                        "t_pc_s": t_pc,
                        "stm_tick_ms": stm_tick,
                        "value": value,
                        "pwm": state["current_pwm"],
                    })

        def send_pwm(pwm: float):
            cmd = format_pwm_command(pwm)
            ser.write(cmd.encode("utf-8"))
            with lock:
                state["current_pwm"] = pwm
            t_pc = time.monotonic() - start_time
            print(f"[{t_pc:.3f}s] Wysłano: {cmd.strip()}")

        rx_thread = threading.Thread(target=rx_worker, daemon=True)
        rx_thread.start()

        print(f"Połączono z {PORT} ({BAUDRATE} bps).")
        print("Wpisuj wartość PWM i zatwierdzaj Enterem. Wpisz 'q' lub Ctrl+C, aby zapisać JSON i wyjść.")

        try:
            while True:
                user_input = input("PWM> ").strip().replace(",", ".")
                if user_input.lower() == "q":
                    break
                if not user_input:
                    continue
                try:
                    pwm_val = float(user_input)
                    if not math.isfinite(pwm_val):
                        raise ValueError
                except ValueError:
                    print("Podaj liczbę (np. 50 lub 50.5) albo 'q'.")
                    continue

                send_pwm(pwm_val)

            # Wariant automatyczny (zastąp powyższą pętlę while True):
            # profile = [(0, 2.0), (40, 3.0), (80, 3.0), (0, 2.0)]  # (pwm, sekundy)
            # for pwm_val, duration in profile:
            #     send_pwm(pwm_val)
            #     time.sleep(duration)

        except (KeyboardInterrupt, EOFError):
            print("\nKończenie pomiaru...")
        finally:
            stop_event.set()
            rx_thread.join(timeout=1.0)

            # Zatrzymanie silników już po zakończeniu zapisywania próbek
            try:
                if ser.is_open:
                    ser.write(format_pwm_command(0).encode("utf-8"))
            except serial.SerialException:
                pass

            with lock:
                filename = save_to_json(samples)
                n_smp = len(samples)

            print(f"Zapisano {n_smp} próbek do pliku: {filename}")


if __name__ == "__main__":
    main()