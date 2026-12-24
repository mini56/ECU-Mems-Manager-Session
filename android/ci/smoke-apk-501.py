#!/usr/bin/env python3
"""Black-box smoke test for the published APK. No ECU or serial commands."""
import pathlib
import re
import subprocess
import sys
import time
import xml.etree.ElementTree as ET

OUT = pathlib.Path(sys.argv[1])
OUT.mkdir(parents=True, exist_ok=True)
PACKAGE = "fr.ecumems.manager"
RESULTS = []

def call(*args, timeout=40):
    return subprocess.check_output(args, timeout=timeout)

def adb(*args, timeout=40):
    return call("adb", *args, timeout=timeout).decode("utf-8", errors="replace")

def check(condition, message):
    if not condition:
        raise AssertionError(message)
    RESULTS.append(message)
    print("PASS:", message, flush=True)

def capture(name):
    (OUT / (name + ".png")).write_bytes(call("adb", "exec-out", "screencap", "-p"))

def ui(name="current"):
    for attempt in range(5):
        try:
            adb("shell", "uiautomator", "dump", "/sdcard/ecu-smoke.xml", timeout=30)
            raw = call("adb", "exec-out", "cat", "/sdcard/ecu-smoke.xml")
            root = ET.fromstring(raw)
            (OUT / (name + ".xml")).write_bytes(raw)
            return list(root.iter("node"))
        except (ET.ParseError, subprocess.SubprocessError):
            if attempt == 4:
                raise
            time.sleep(1)

def find(nodes, names, partial=False):
    for node in nodes:
        value = node.get("text", "")
        if any((n in value if partial else n == value) for n in names):
            box = list(map(int, re.findall(r"\d+", node.get("bounds", ""))))
            if len(box) == 4 and box[2] > box[0] and box[3] > box[1]:
                return node
    return None

def click(node):
    if node is None:
        raise AssertionError("Control absent")
    assert node.get("enabled") == "true", node.attrib
    l, t, r, b = map(int, re.findall(r"\d+", node.get("bounds", "")))
    adb("shell", "input", "tap", str((l+r)//2), str((t+b)//2))
    time.sleep(0.7)

def control(names, name="current", partial=False):
    return find(ui(name), names, partial)

def start():
    adb("shell", "am", "force-stop", PACKAGE)
    result = adb("shell", "am", "start", "-W", "-n", PACKAGE + "/.MainActivity")
    print(result, flush=True)
    assert "Status: ok" in result and "Error" not in result, result
    time.sleep(1.5)

def main():
    start()
    nodes = ui("01-start")
    check(find(nodes, ["ECU MEMS Manager"]) is not None, "Application visible après installation")
    check(find(nodes, ["Déconnecté"]) is not None, "Etat initial déconnecté")
    check(find(nodes, ["Aucun adaptateur série USB détecté"]) is not None, "Absence adaptateur signalée")
    connection = find(nodes, ["Connect", "Connecter"])
    check(connection is not None and connection.get("enabled")=="false", "Connexion interdite sans adaptateur")
    capture("01-start")

    click(find(nodes, ["Refresh USB ports", "Actualiser les ports USB"]))
    nodes = ui("02-refresh")
    check(find(nodes, ["Aucun adaptateur série USB détecté"]) is not None, "Actualisation USB sans périphérique")
    connection = find(nodes, ["Connect", "Connecter"])
    check(connection is not None and connection.get("enabled")=="false", "Connexion toujours inactive")

    families = ["MEMS 1.9 — K-Line", "MEMS 1.3 / 1.6 — ROSCO direct", "MEMS 2J — K-Line", "MEMS 3 — K-Line"]
    active = families[0]
    for i, selected in enumerate(families[1:], 1):
        click(control([active]))
        listed = ui("03-family-list-"+str(i))
        choice = find(listed, [selected])
        check(choice is not None, "Famille visible : "+selected)
        click(choice)
        shown = ui("03-family-"+str(i))
        check(find(shown, [selected]) is not None, "Famille sélectionnée : "+selected)
        connection = find(shown, ["Connect", "Connecter"])
        check(connection is not None and connection.get("enabled")=="false", "Pas de connexion automatique : "+selected)
        active = selected

    click(control(["Android help", "Aide Android"]))
    help_nodes = ui("04-help-index")
    check(find(help_nodes, ["Aide Android — hors ligne"]) is not None, "Aide disponible hors ligne")
    click(find(help_nodes, ["Connexion USB et choix du calculateur"]))
    detail=ui("05-help-usb")
    check(find(detail, ["Utiliser un téléphone/tablette compatible USB hôte"], partial=True) is not None,
          "Fiche USB lisible")
    capture("05-help-usb")
    adb("shell", "input", "keyevent", "4")
    time.sleep(0.6)
    # Relaunch from a fresh screen before testing the section shortcuts.
    start()
    click(control(["5AS / SRS"]))
    aux=ui("06-aux")
    check(find(aux, ["Lucas 5AS"]) is not None, "Navigation 5AS")
    check(find(aux, ["Déconnecté"]) is not None, "Bloc auxiliaire déconnecté")
    capture("06-aux")

    start()
    click(control(["Sessions"]))
    nodes=ui("07-sessions")
    check(find(nodes, ["Recorded sessions", "Sessions enregistrées"]) is not None, "Navigation sessions")
    click(find(nodes, ["Analyse a recorded session", "Analyser une session enregistrée"]))
    nodes=ui("08-empty-sessions")
    check(find(nodes, ["Aucune session enregistrée"]) is not None, "Gestion d'une liste de sessions vide")
    capture("08-empty-sessions")

    adb("shell", "input", "keyevent", "3")
    result = adb("shell", "am", "start", "-W", "-n", PACKAGE + "/.MainActivity")
    check("Status: ok" in result, "Retour de l'arrière-plan")
    time.sleep(1)
    check(any(n.get("package")==PACKAGE for n in ui("09-resume")), "Ecran disponible après retour")
    errors=adb("logcat", "-d", "-b", "crash")
    (OUT / "crash-buffer.txt").write_text(errors, encoding="utf-8")
    check(PACKAGE not in errors, "Aucun crash du processus dans le journal Android")
    print("SMOKE_APK_501_OK", flush=True)

try:
    main()
finally:
    (OUT / "checks.txt").write_text("\n".join(RESULTS)+"\n", encoding="utf-8")
