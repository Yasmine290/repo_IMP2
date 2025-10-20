# ============================================
# BACKEND CARTOGRAPHIE AVEC FICHIER JSON
# Auteur : Yasmine Kagone
# ============================================
from flask_cors import CORS


from flask import Flask, jsonify
import json
import math
from threading import Lock

app = Flask(__name__)
CORS(app)
# --- PARAMÈTRES DE LA CARTE ---
CARTE_TAILLE = 100
RESOLUTION = 1.0
centre = CARTE_TAILLE // 2
carte = [[0 for _ in range(CARTE_TAILLE)] for _ in range(CARTE_TAILLE)]

lock = Lock()

# =====================================================
# FONCTION : charger les données depuis le fichier JSON
# =====================================================
def charger_donnees_json(nom_fichier):
    """Lit les données simulées d'un fichier JSON"""
    with open(nom_fichier, "r") as f:
        data = json.load(f)
    return data


# =====================================================
# FONCTION : mise à jour de la carte à partir des mesures
# =====================================================
def generer_carte_depuis_json(data):
    """Construit une carte à partir des mesures JSON"""
    global carte
    position = data["position"]
    x0, y0 = position["x"], position["y"]

    for mesure in data["mesures"]:
        angle = mesure["angle_deg"] + position["orientation_deg"]
        distance = mesure["distance_cm"]

        angle_rad = math.radians(angle)
        x = int(x0 + math.cos(angle_rad) * distance / RESOLUTION)
        y = int(y0 + math.sin(angle_rad) * distance / RESOLUTION)

        if 0 <= x < CARTE_TAILLE and 0 <= y < CARTE_TAILLE:
            with lock:
                carte[y][x] = 1  # obstacle détecté


# =====================================================
# ROUTE API : renvoyer la carte actuelle
# =====================================================
@app.route("/api/carte")
def obtenir_carte():
    """Renvoie la carte actuelle au format JSON"""
    with lock:
        return jsonify(carte)


# =====================================================
# ROUTE API : recharger le fichier JSON
# =====================================================
@app.route("/api/recharger")
def recharger_donnees():
    """Recharge les données JSON et met à jour la carte"""
    data = charger_donnees_json("donnees_capteurs.json")
    generer_carte_depuis_json(data)
    return jsonify({"message": "Carte mise à jour avec les nouvelles données"})


# =====================================================
# POINT D’ENTRÉE
# =====================================================
if __name__ == "__main__":
    print("Lecture du fichier JSON initial...")
    data = charger_donnees_json("donnees_capteurs.json")
    generer_carte_depuis_json(data)

    print("Serveur de cartographie démarré sur http://127.0.0.1:5000")
    app.run(debug=True)
