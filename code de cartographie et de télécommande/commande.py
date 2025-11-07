import serial
import time
import threading
import json
import tkinter as tk

# ==========================
# ⚙️ CONFIGURATION
# ==========================
PORT = "COM4"        # ⚠️ adapte selon ton port XBee
BAUD = 57600
INTERVAL = 0.1       # envoi des commandes toutes les 100 ms
FICHIER_JSON = "donnees_robot.json"

# ==========================
# 📡 Connexion série
# ==========================
ser = serial.Serial(PORT, BAUD, timeout=0.2)
time.sleep(1)
print(f"✅ Connecté à {PORT} ({BAUD} bauds)")

# ==========================
# 🔄 Variables globales
# ==========================
commande_active = None
running = True
donnees = []  # liste de trames JSON

# ==========================
# 🧠 Thread d'envoi des commandes
# ==========================
def boucle_envoi():
    """Envoie en continu la commande active tant qu'elle est maintenue."""
    global commande_active
    while running:
        if commande_active:
            try:
                ser.write(commande_active.encode("ascii"))
                print(f"[TX] {commande_active}")
            except Exception as e:
                print("⚠️ Erreur d'envoi:", e)
        time.sleep(INTERVAL)

# ==========================
# 📥 Thread de réception et enregistrement JSON
# ==========================
def boucle_reception():
    """Lit les trames JSON envoyées par le robot et les enregistre."""
    global donnees
    while running:
        try:
            ligne = ser.readline().decode(errors="ignore").strip()
            if ligne.startswith("{") and ligne.endswith("}"):
                try:
                    data = json.loads(ligne)
                    donnees.append(data)
                    print("📡 Reçu:", data)

                    # Écriture immédiate dans le fichier JSON
                    with open(FICHIER_JSON, "w") as f:
                        json.dump(donnees, f, indent=2)

                except json.JSONDecodeError:
                    pass
        except Exception as e:
            print("⚠️ Erreur réception:", e)
            time.sleep(0.5)

# ==========================
# 🕹️ Interface Tkinter
# ==========================
root = tk.Tk()
root.title("Télécommande Robot + Enregistrement")
root.geometry("420x400")
root.configure(bg="#1e1e1e")

def set_cmd(cmd):
    global commande_active
    commande_active = cmd

def stop_cmd():
    global commande_active
    commande_active = None
    try:
        ser.write(b's')
        print("[TX] s (stop)")
    except:
        pass

frame = tk.Frame(root, bg="#1e1e1e")
frame.pack(expand=True)

def make_btn(txt, cmd, row, col, color="#3b8b57"):
    tk.Button(frame, text=txt, command=cmd, width=8, height=2,
              bg=color, fg="white", font=("Arial",16,"bold")).grid(row=row, column=col, padx=10, pady=10)

make_btn("↑", lambda: set_cmd("a"), 0, 1)
make_btn("←", lambda: set_cmd("g"), 1, 0)
make_btn("STOP", stop_cmd, 1, 1, color="#b22222")
make_btn("→", lambda: set_cmd("d"), 1, 2)
make_btn("↓", lambda: set_cmd("r"), 2, 1)

tk.Label(root, text="↑ Avancer   ↓ Reculer\n← Gauche   → Droite\nEspace = Stop",
         bg="#1e1e1e", fg="#ccc", font=("Arial", 12)).pack(pady=20)

# Clavier
def key_press(e):
    k = e.keysym.lower()
    if   k == "up": set_cmd("a")
    elif k == "down": set_cmd("r")
    elif k == "left": set_cmd("g")
    elif k == "right": set_cmd("d")
    elif k == "space": stop_cmd()

def key_release(e):
    if e.keysym.lower() in ("up","down","left","right"):
        stop_cmd()

root.bind("<KeyPress>", key_press)
root.bind("<KeyRelease>", key_release)

# ==========================
# 🚪 Fermeture propre
# ==========================
def on_close():
    global running
    running = False
    stop_cmd()
    ser.close()
    with open(FICHIER_JSON, "w") as f:
        json.dump(donnees, f, indent=2)
    print("\n💾 Données sauvegardées dans", FICHIER_JSON)
    root.destroy()

root.protocol("WM_DELETE_WINDOW", on_close)

# ==========================
# 🧵 Threads
# ==========================
threading.Thread(target=boucle_envoi, daemon=True).start()
threading.Thread(target=boucle_reception, daemon=True).start()

root.mainloop()
