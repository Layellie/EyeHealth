import math, struct, wave, os

RATE = 44100

def tone(freq, dur, vol, start):
    n = int(RATE * dur)
    for i in range(n):
        t = i / RATE
        env = math.exp(-4.5 * t)
        yield start + i, vol * env * math.sin(2 * math.pi * freq * t)

out = os.path.join(os.path.dirname(__file__), "..", "resources", "sounds", "chime.wav")
os.makedirs(os.path.dirname(out), exist_ok=True)
buf = [0.0] * int(RATE * 0.55)
for idx, v in tone(880.0, 0.45, 0.55, 0):
    buf[idx] += v
for idx, v in tone(1318.5, 0.40, 0.40, int(RATE * 0.12)):
    if idx < len(buf):
        buf[idx] += v
with wave.open(out, "wb") as w:
    w.setnchannels(1)
    w.setsampwidth(2)
    w.setframerate(RATE)
    w.writeframes(b"".join(struct.pack("<h", max(-32767, min(32767, int(s * 32767)))) for s in buf))
print("wrote", out)
