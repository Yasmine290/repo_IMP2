import serial
import json
from datetime import datetime, UTC

SERIAL_PORT = "COM6"   # ⚠️ adapte selon ton port
BAUD_RATE = 9600

donnees = {
    "robot_id": "robot_1",
    "timestamp": datetime.now(UTC).isoformat(),
    "position": {"x": 50, "y": 50, "orientation_deg": 0},
    "mesures": []
}

ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
print(f"Lecture du port {SERIAL_PORT}...")

try:
    while True:
        ligne = ser.readline().decode(errors="ignore").strip()
        if ligne.startswith("{") and ligne.endswith("}"):
            try:
                m = json.loads(ligne)
                donnees["position"] = {
                    "x": m.get("x", 50),
                    "y": m.get("y", 50),
                    "orientation_deg": m.get("orientation_deg", 0)
                }
                mesure = {
                    "angle_deg": m.get("angle_deg", 0),
                    "distance_cm": m.get("distance_cm", 0),
                    "ultrason_cm": m.get("ultrason_cm", 0)
                }
                donnees["mesures"].append(mesure)
                print("Reçu :", m)
            except Exception as e:
                print("Erreur JSON :", ligne, e)

        # sauvegarde régulière
        if len(donnees["mesures"]) >= 20:
            with open("donnees_capteurs.json", "w") as f:
                json.dump(donnees, f, indent=2)
            print("✅ Données enregistrées.")
            donnees["mesures"].clear()

except KeyboardInterrupt:
    print("Arrêt manuel.")
    ser.close()
