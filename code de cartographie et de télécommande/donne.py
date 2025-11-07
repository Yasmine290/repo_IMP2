import serial, json, time

PORT = "COM4"
BAUD = 57600
FICHIER = "donnees_robot.json"

ser = serial.Serial(PORT, BAUD, timeout=1)
donnees = []

print("📡 Lecture des trames JSON du robot...")

try:
    while True:
        ligne = ser.readline().decode(errors="ignore").strip()
        if ligne.startswith("{") and ligne.endswith("}"):
            try:
                data = json.loads(ligne)
                # Regrouper par position : x,y + angles
                x = data.get("x", 0)
                y = data.get("y", 0)
                angle = data.get("angle", 0)
                dist = data.get("distance_cm", 0)
                found = False
                for p in donnees:
                    if abs(p["x"] - x) < 0.01 and abs(p["y"] - y) < 0.01:
                        p["angles"].append({"angle": angle, "distance": dist})
                        found = True
                        break
                if not found:
                    donnees.append({"x": x, "y": y, "angles": [{"angle": angle, "distance": dist}]})
                with open(FICHIER, "w") as f:
                    json.dump(donnees, f, indent=2)
                print("💾", len(donnees), "positions enregistrées")
            except json.JSONDecodeError:
                pass
except KeyboardInterrupt:
    print("Arrêt de la collecte.")
    ser.close()
