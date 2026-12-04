import serial, time, json, re
for attempt in range(3):
    try:
        s = serial.Serial("COM10", 115200, timeout=1.0)
        break
    except Exception as e:
        print("retry", e); time.sleep(2)
time.sleep(2.5)
def run(c, wait=2.2):
    s.reset_input_buffer(); s.write((c+"\r\n").encode())
    b=b""; t=time.time()
    while time.time()-t < wait: b += s.read(16384)
    return b.decode(errors="replace")
print("INFO:", run("info",2.0)[:160])
def menu():
    o = run("optionsJSON", 2.2)
    m = re.search(r'\{.*\}', o, re.S)
    return json.loads(m.group(0)) if m else None
run("nav esc",2.0); run("nav esc",2.0)
j=menu(); print("root", j["menu_title"] if j else None)
if j:
    run("options 1", 3.5)
    j2=menu(); print("BLE:", [o["label"] for o in (j2 or {}).get("options",[])])
s.close()
