import serial
import serial.tools.list_ports
import pyttsx3
import threading
import queue
import time

def find_esp32_port():
    ports = list(serial.tools.list_ports.comports())
    for p in ports:
        if "CP210" in p.description or "CH340" in p.description or "USB" in p.description:
            return p.device
    if ports: return ports[0].device
    return None

SERIAL_PORT = find_esp32_port() or "COM9"
BAUD_RATE = 115200

engine = pyttsx3.init()
engine.setProperty('rate', 170)
speech_queue = queue.Queue()

def tts_worker():
    while True:
        text = speech_queue.get()
        if text is None: break
        try:
            engine.say(text)
            engine.runAndWait()
        except Exception as e:
            print(f"TTS Error: {e}")
        speech_queue.task_done()

threading.Thread(target=tts_worker, daemon=True).start()

def speak(text):
    print(f"\n🤖 [Aero-Guardian Voice]: {text}\n")
    speech_queue.put(text)

print(f"🔌 Connecting to Aero-Guardian Plane on {SERIAL_PORT}...")

try:
    ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
    time.sleep(2)
    print("✅ Connected!")
except Exception as e:
    print(f"❌ Connection error: {e}")
    exit()

speak("Aero Guardian system online. Monitoring flight telemetry.")

last_status = None

while True:
    try:
        if ser.in_waiting > 0:
            raw_line = ser.readline().decode('utf-8', errors='ignore').strip()
            
            if raw_line.startswith("TELEMETRY:"):
                parts = raw_line.replace("TELEMETRY:", "").split(',')
                
                if len(parts) >= 7:
                    angle, real_x, real_y, gps_x, gps_y, trust, status = (
                        float(parts[0]), float(parts[1]), float(parts[2]),
                        float(parts[3]), float(parts[4]), parts[5], parts[6].strip()
                    )
                    
                    # Clean console output
                    out = f"📍 Angle: {angle:4.1f}° | Real: ({real_x:5.1f}, {real_y:5.1f})m | Injected GPS: ({gps_x:5.1f}, {gps_y:5.1f})m | Trust: {trust:>3}% | Status: {status}"
                    print(out.ljust(115), end='\r')
                    
                    # Voice Trigger
                    if "SPOOFING" in status and last_status != "SPOOFING_DETECTED":
                        last_status = "SPOOFING_DETECTED"
                        speak(f"Warning Captain Hamza! Cyber Attack Detected! GPS position jumped to X {gps_x:.1f}, Y {gps_y:.1f}. Trust level zero percent!")
                    elif "SAFE" in status and last_status == "SPOOFING_DETECTED":
                        last_status = "SAFE"
                        speak("GPS Signal verified and secure. Normal operations restored.")

    except KeyboardInterrupt:
        break
    except Exception:
        time.sleep(0.1)

ser.close()