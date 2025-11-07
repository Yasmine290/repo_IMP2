import serial, time

ser = serial.Serial("COM4", 57600, timeout=0.5)  # mets ton port ici
time.sleep(1)
while True:
    ser.write(b'a')
    print("[TX] a envoyé")
    time.sleep(1)
