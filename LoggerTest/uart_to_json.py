import json
from datetime import datetime
import serial

PORT = "COM6"
BAUDRATE = 115200

def save_uart_json():
    with serial.Serial(PORT, BAUDRATE, timeout=1) as ser:
        print(f"Listening on {PORT} ({BAUDRATE} bps)... Ctrl+C to end.")
        buffer = []
        recording = False

        try:
            while True:
                raw_line = ser.readline()
                if not raw_line:
                    continue

                line = raw_line.decode("utf-8", errors="ignore").strip()
                print(line)

                if line == "[":
                    buffer = [line]
                    recording = True
                elif recording:
                    buffer.append(line)
                    if line == "]":
                        payload = "\n".join(buffer)
                        recording = False
                        buffer = []

                        try:
                            data = json.loads(payload)
                        except json.JSONDecodeError as e:
                            print(f"JSON syntac error: {e}")
                            continue

                        filename = f"log_{datetime.now().strftime('%Y%m%d_%H%M%S')}.json"
                        with open(filename, "w", encoding="utf-8") as f:
                            json.dump(data, f, indent=2, ensure_ascii=False)
                        print(f"Saved to: {filename}")
        except KeyboardInterrupt:
            print("\nZatrzymano nasłuchiwanie.")

if __name__ == "__main__":
    save_uart_json()