import json
import threading
import time
from datetime import datetime
import serial

PORT = "COM6"
BAUDRATE = 115200

# (value, time[s])
PWM_SEQUENCE = [
    (0.0, 2.0),
    (30.0, 3.0),
    (60.0, 3.0),
    (30.0, 3.0),
]
NUM_CYCLES = 0       # 0 = infinite loop; 3 = end after 3 cycles etc.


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

    samples = []
    state = {"current_pwm": PWM_SEQUENCE[0][0]}

    with serial.Serial(PORT, BAUDRATE, timeout=0.1) as ser:
        ser.reset_input_buffer()
        ser.readline()  # Odrzuć ewentualną pierwszą urwaną linię

        start_time = time.monotonic()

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

        def send_pwm(pwm: float, cycle_num: int):
            cmd = format_pwm_command(pwm)
            ser.write(cmd.encode("utf-8"))
            with lock:
                state["current_pwm"] = pwm
            t_pc = time.monotonic() - start_time
            print(f"[{t_pc:.3f}s] Cykl {cycle_num} | Wysłano: {cmd.strip()}")

        rx_thread = threading.Thread(target=rx_worker, daemon=True)
        rx_thread.start()

        print(f"Połączono z {PORT} ({BAUDRATE} bps). Start sekwencji cyklicznej (Ctrl+C aby zapisać i wyjść).")

        cycle = 0
        next_switch = start_time
        try:
            while NUM_CYCLES == 0 or cycle < NUM_CYCLES:
                cycle += 1
                for pwm_val, duration in PWM_SEQUENCE:
                    send_pwm(pwm_val, cycle)
                    next_switch += duration
                    remaining = next_switch - time.monotonic()
                    if remaining > 0:
                        time.sleep(remaining)
        except KeyboardInterrupt:
            print("\nKończenie pomiaru...")
        finally:
            stop_event.set()
            rx_thread.join(timeout=1.0)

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