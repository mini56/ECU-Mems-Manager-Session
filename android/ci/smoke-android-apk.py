#!/usr/bin/env python3
"""Black-box smoke test for the new APK. No ECU or serial commands."""
import pathlib
import re
import subprocess
import struct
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
    # ActivityManager can report a completed launch while another Android
    # window is still in front. Wait for the real app's accessibility tree,
    # never dismiss or ignore unexpected dialogs (including app crashes).
    for attempt in range(5):
        nodes=ui("startup-ready-"+str(attempt))
        title=find(nodes,["ECU MEMS Manager"])
        if title is not None and title.get("package")==PACKAGE:
            return
        time.sleep(1)
    capture("startup-blocked")
    visible=[(n.get("package"),n.get("text")) for n in nodes if n.get("text")]
    raise AssertionError("Application non visible après lancement : "+repr(visible))

def screen_size():
    png=call("adb","exec-out","screencap","-p")
    assert png[:8]==b"\x89PNG\r\n\x1a\n", "Capture PNG invalide"
    return struct.unpack(">II",png[16:24])

def workspace_swipe(nodes, down=True):
    # Screencap can be scaled by the emulator/runner; input coordinates are
    # those of the accessibility tree. Target only the actual page viewport,
    # never the fixed connection strip or the scrollable left navigation.
    toggle=nav_entry(nodes,["Collapse menu","Réduire le menu","Expand menu","Développer le menu"])
    if toggle is None:return False
    menu_right=int(re.findall(r"\d+",toggle.get("bounds",""))[2])
    candidates=[]
    for n in nodes:
        if n.get("package")==PACKAGE and n.get("class")=="android.widget.ScrollView" and n.get("scrollable")=="true":
            bounds=list(map(int,re.findall(r"\d+",n.get("bounds",""))))
            if len(bounds)==4:
                l,t,r,bt=bounds
                if l>=menu_right and r-l>=80 and bt-t>=80:
                    candidates.append(bounds)
    if not candidates:return False
    l,t,r,bt=max(candidates,key=lambda b:(b[2]-b[0])*(b[3]-b[1]))
    x=l+(r-l)*3//4
    y1=t+(bt-t)*5//6;y2=t+(bt-t)//6
    if not down:y1,y2=y2,y1
    adb("shell","input","swipe",str(x),str(y1),str(x),str(y2),"450")
    time.sleep(0.5)
    return True

def workspace_find(names, name, partial=False):
    last_signature=None
    for attempt in range(24):
        nodes=ui(name+"-"+str(attempt))
        node=find(nodes,names,partial)
        if node is not None:return node
        signature=[(n.get("text"),n.get("content-desc"),n.get("bounds")) for n in nodes]
        if signature==last_signature:break
        last_signature=signature
        if not workspace_swipe(nodes):break
    return None

def nav_entry(nodes,names):
    for n in nodes:
        if n.get("clickable")=="true" and n.get("content-desc") in names:
            bounds=list(map(int,re.findall(r"\d+",n.get("bounds",""))))
            if len(bounds)==4 and bounds[2]>bounds[0] and bounds[3]-bounds[1]>=42:
                return n
    return None

def nav_swipe(nodes,down):
    # The collapsed icon strip is much narrower than the expanded menu.
    # Derive the swipe from the actual leftmost scrollable viewport.
    candidates=[]
    for n in nodes:
        if n.get("class")=="android.widget.ScrollView" and n.get("scrollable")=="true":
            b=list(map(int,re.findall(r"\d+",n.get("bounds",""))))
            if len(b)==4 and b[3]-b[1]>100:candidates.append(b)
    if not candidates:return False
    l,t,r,b=min(candidates,key=lambda x:x[0])
    toggle=nav_entry(nodes,["Collapse menu","Réduire le menu","Expand menu","Développer le menu"])
    if toggle is None:return False
    tl,tt,tr,tb=map(int,re.findall(r"\d+",toggle.get("bounds","")))
    if not (l<=tl<tr<=r):return False
    y1=t+(b-t)*3//4;y2=t+(b-t)//4
    if not down:y1,y2=y2,y1
    adb("shell","input","swipe",str((l+r)//2),str(y1),str((l+r)//2),str(y2),"500")
    time.sleep(0.35)
    return True

def nav_signature(nodes):
    return [(n.get("content-desc"),n.get("bounds")) for n in nodes
            if n.get("clickable")=="true" and n.get("content-desc")]

def navigation_find(names,name):
    nodes=ui(name+"-0")
    for direction in (True,False):
        for attempt in range(18):
            entry=nav_entry(nodes,names)
            if entry is not None:return entry
            signature=nav_signature(nodes)
            if not nav_swipe(nodes,direction):break
            nodes=ui(name+"-"+str(int(direction))+"-"+str(attempt))
            if nav_signature(nodes)==signature:break
    return nav_entry(nodes,names)

def desktop_heading(nodes,title):
    toggle=nav_entry(nodes,["Collapse menu","Réduire le menu","Expand menu","Développer le menu"])
    if toggle is None:return None
    right=int(re.findall(r"\d+",toggle.get("bounds"))[2])
    return find([n for n in nodes if n.get("class")=="android.widget.TextView"
                 and int(re.findall(r"\d+",n.get("bounds","[0,0][0,0]"))[0])>=right],[title])

DESKTOP_EN=["Overview","Injection","Settings","Actuators","Errors","Automatic diagnostics",
            "Analysis","All measurements","Workshop tests","All data","Interactive mode",
            "USB cable test","Other control units","Connection tests"]
DESKTOP_FR=["Aperçu","Injection","Réglages","Actionneurs","Erreurs","Diagnostic automatique",
            "Analyse","Toutes les mesures","Tests atelier","Toutes les données","mode interactif",
            "Test câble USB","Autres calculateurs","Tests de connexion"]

def scan_nav_order(expected,name):
    nodes=ui(name+"-0")
    # Return to the top without depending on the current scroll offset.
    for i in range(18):
        if nav_entry(nodes,[expected[0]]) is not None:break
        sig=nav_signature(nodes)
        if not nav_swipe(nodes,False):break
        nodes=ui(name+"-top-"+str(i))
        if nav_signature(nodes)==sig:break
    seen=[]
    for attempt in range(24):
        visible=[]
        for title in expected:
            item=nav_entry(nodes,[title])
            if item is not None:
                b=list(map(int,re.findall(r"\d+",item.get("bounds",""))))
                visible.append((b[1],title))
        for _,title in sorted(visible):
            if title not in seen:seen.append(title)
        if len(seen)==len(expected):break
        sig=nav_signature(nodes)
        if not nav_swipe(nodes,True):break
        nodes=ui(name+"-down-"+str(attempt))
        if nav_signature(nodes)==sig:break
    return seen

def verify_desktop_navigation():
    start()
    nodes=ui("15-desktop-expanded")
    collapse=nav_entry(nodes,["Collapse menu","Réduire le menu"])
    check(collapse is not None,"Commande de réduction du menu latéral accessible")
    expected=DESKTOP_FR if nav_entry(nodes,["Réduire le menu"]) is not None else DESKTOP_EN
    # Scan for both hidden titles: filtering them out would not catch a regression.
    hidden_database_title="Base de données" if expected is DESKTOP_FR else "Database"
    scanned_titles=expected[:6]+["IA MEMS"]+expected[6:10]+[hidden_database_title]+expected[10:]
    check(scan_nav_order(scanned_titles,"15-menu-order")==expected,
          "Les 14 pages visibles suivent l’ordre Windows ; IA MEMS et Base de données sont masquées")
    # Open every distinct page, checking its real heading and selection state.
    for i,title in enumerate(expected):
        item=navigation_find([title],"16-nav-"+str(i))
        click(item)
        nodes=ui("16-page-"+str(i))
        active=nav_entry(nodes,[title])
        check(active is not None and active.get("selected")=="true","Entrée active : "+title)
        heading=desktop_heading(nodes,title)
        check(heading is not None,"Page distincte affichée : "+title)
        global_connect=find(nodes,["Connect","Connecter"])
        global_disconnect=find(nodes,["Disconnect","Déconnecter"])
        check(global_connect is not None and global_disconnect is not None,
              "Bandeau Connecter/Déconnecter visible : "+title)
        if i in (0,1,4,7,8,11,12):capture("16-page-"+str(i))
    # Restart at Overview, then validate icon-only navigation, not just hiding text.
    start();nodes=ui("17-expanded")
    expanded=nav_entry(nodes,[expected[0]])
    check(expanded is not None,"Entrée Aperçu dans le menu développé")
    expanded_width=int(re.findall(r"\d+",expanded.get("bounds"))[2])-int(re.findall(r"\d+",expanded.get("bounds"))[0])
    capture("17-expanded")
    click(nav_entry(nodes,["Collapse menu","Réduire le menu"]))
    nodes=ui("18-collapsed")
    check(nav_entry(nodes,["Expand menu","Développer le menu"]) is not None,"Menu rétracté avec commande de réouverture")
    compact=nav_entry(nodes,[expected[0]])
    check(compact is not None,"Icône Aperçu accessible en mode réduit")
    compact_width=int(re.findall(r"\d+",compact.get("bounds"))[2])-int(re.findall(r"\d+",compact.get("bounds"))[0])
    check(compact_width<expanded_width*0.6,"Menu compact réellement réduit en largeur")
    capture("18-collapsed")
    check(scan_nav_order(scanned_titles,"18-icon-order")==expected,
          "Les 14 icônes visibles gardent leur ordre en mode réduit ; IA MEMS et Base de données restent masquées")
    click(navigation_find([expected[4]],"18-icon-errors"))
    nodes=ui("19-icon-errors")
    check(desktop_heading(nodes,expected[4]) is not None,
          "Ouverture de la page Erreurs par son icône seule")
    check(find(nodes,["DTC 0 : --"]) is not None,"DTC préservé sur sa page dédiée")
    click(navigation_find([expected[12]],"19-icon-other"))
    nodes=ui("19-icon-other-page")
    check(find(nodes,["Lucas 5AS"]) is not None,"Accès 5AS par menu rétracté")
    click(nav_entry(nodes,["Expand menu","Développer le menu"]))
    nodes=ui("20-expanded-again")
    check(nav_entry(nodes,["Collapse menu","Réduire le menu"]) is not None,"Menu développé de nouveau")
    capture("20-expanded-again")

def dialog_swipe(nodes, down):
    # Use the actual list bounds, not fixed portrait coordinates.
    lists=[n for n in nodes if n.get("scrollable")=="true" and n.get("class") in ("android.widget.ListView","android.widget.ScrollView")]
    for n in lists:
        bounds=list(map(int,re.findall(r"\d+",n.get("bounds",""))))
        if len(bounds)!=4: continue
        l,t,r,b=bounds
        if b-t<100 or r-l<100: continue
        y1=t+(b-t)*3//4; y2=t+(b-t)//4
        if not down: y1,y2=y2,y1
        adb("shell","input","swipe",str((l+r)//2),str(y1),str((l+r)//2),str(y2),"400")
        time.sleep(0.5)
        return True
    return False

def dialog_options(expected, selected, name):
    # Every family must remain discoverable, even if a small dialog needs scrolling.
    # Record all choices and return only the selected entry as currently displayed.
    nodes=ui(name+"-0")
    seen=set()
    for attempt in range(5):
        seen.update(x for x in expected if find(nodes,[x]) is not None)
        if len(seen)==len(expected): break
        if not dialog_swipe(nodes,True): break
        nodes=ui(name+"-down-"+str(attempt))
    if len(seen)<len(expected):
        for attempt in range(5):
            if not dialog_swipe(nodes,False): break
            nodes=ui(name+"-up-"+str(attempt))
            seen.update(x for x in expected if find(nodes,[x]) is not None)
            if len(seen)==len(expected): break
    for option in expected:
        check(option in seen,"Famille visible : "+option)
    for down in (False,True):
        for attempt in range(5):
            choice=find(nodes,[selected])
            if choice is not None: return choice
            if not dialog_swipe(nodes,down): break
            nodes=ui(name+"-select-"+str(int(down))+"-"+str(attempt))
    return find(nodes,[selected])

def option_control(names,name):
    nodes=ui(name+"-0")
    for direction in (True,False):
        for attempt in range(8):
            node=find(nodes,names)
            if node is not None:return node
            if not dialog_swipe(nodes,direction):break
            nodes=ui(name+"-"+str(int(direction))+"-"+str(attempt))
    return find(nodes,names)

def verify_options():
    start()
    click(control(["Options"],"21-options-button"))
    alarm_names=["Enable audible alarm for a new ECU fault","Activer l’alarme sonore en cas de nouveau défaut ECU"]
    alarm=option_control(alarm_names,"21-alarm-initial")
    check(alarm is not None and alarm.get("checked")=="true","Alarme sonore activée par défaut")
    click(alarm)
    click(control(["OK"],"21-confirm"))
    start()
    click(control(["Options"],"22-options-button"))
    alarm=option_control(alarm_names,"22-alarm-saved")
    check(alarm is not None and alarm.get("checked")=="false","Alarme désactivée et mémorisée après redémarrage")
    click(alarm)
    click(control(["Cancel","Annuler","CANCEL","ANNULER"],"22-cancel"))
    click(control(["Options"],"23-options-button"))
    alarm=option_control(alarm_names,"23-alarm-unchanged")
    check(alarm is not None and alarm.get("checked")=="false","Annuler ne modifie pas la préférence d’alarme")
    click(control(["Defaults","Valeurs par défaut","DEFAULTS","VALEURS PAR DÉFAUT"],"23-reset"))
    alarm=option_control(alarm_names,"23-alarm-default")
    check(alarm is not None and alarm.get("checked")=="true","Valeurs par défaut rétablit l’alarme")
    click(control(["OK"],"23-confirm"))
    start()
    check(control(["MEMS 1.9 — K-Line"],"24-default-ecu") is not None,"Calculateur par défaut MEMS 1.9 au démarrage")
    click(control(["Options"],"24-options-button"))
    ecu=option_control(["MEMS 1.9"],"24-default-choice")
    click(ecu)
    click(control(["MEMS 2J"],"24-select-2j"))
    click(control(["OK"],"24-confirm"))
    start()
    check(control(["MEMS 2J — K-Line"],"24-restart-2j") is not None,"Calculateur par défaut 2J mémorisé sans connexion automatique")
    click(control(["Options"],"25-options-button"))
    click(control(["Defaults","Valeurs par défaut","DEFAULTS","VALEURS PAR DÉFAUT"],"25-reset"))
    click(control(["OK"],"25-confirm"))
    start()
    check(control(["MEMS 1.9 — K-Line"],"25-restored") is not None,"Valeur par défaut MEMS 1.9 restaurée")
    capture("25-options-restored")

def overview_gauge_node(nodes):
    return next((n for n in nodes if n.get("content-desc","").startswith(("Engine instruments","Instruments moteur"))),None)

def verify_overview_gauges():
    start()
    nodes=ui("26-dashboard-start")
    collapse=nav_entry(nodes,["Collapse menu","Réduire le menu"])
    click(collapse)
    for i in range(10):
        nodes=ui("26-gauges-"+str(i))
        gauge=overview_gauge_node(nodes)
        if gauge is not None:break
        if not workspace_swipe(nodes):break
    check(gauge is not None,"Ensemble des cadrans Windows accessible depuis Aperçu")
    desc=gauge.get("content-desc","")
    labels=[("Engine speed","Régime"),("Coolant","Liquide moteur"),("MAP pressure","Pression MAP"),
            ("Throttle","Papillon"),("Battery","Batterie"),("Lambda correction","Correction lambda"),
            ("Lambda","Lambda"),("Dwell","Dwell"),("Air temperature","Température air"),
            ("Stepper position","Position pas à pas"),("Ignition advance","Avance allumage"),
            ("System status","État système")]
    check(all(any(label+" :" in desc for label in pair) for pair in labels),
          "Les 11 cadrans et la carte système du PC sont présents")
    check(desc.count("Not received")+desc.count("Non reçu")==11,
          "Hors connexion : aucune mesure inventée dans les cadrans")
    check("Disconnected" in desc or "Déconnecté" in desc,"Carte système déconnectée")
    check("Needles parked" in desc or "Aiguilles au repos" in desc,
          "Hors connexion : aiguilles visibles en position de repos, distinctes des mesures")
    capture("26-gauges")
    # Scroll the actual page to expose the remaining rows of the responsive grid.
    for i in range(1,4):
        nodes=ui("26-gauges-scroll-"+str(i))
        if not workspace_swipe(nodes):break
        capture("26-gauges-row-"+str(i))

def verify_simulation():
    start()
    button=control(["Simulation"],"27-sim-button")
    check(button is not None and button.get("enabled")=="true",
          "Simulation disponible sans dispositif USB")
    click(button)
    notices=["SIMULATION — no ECU connected","SIMULATION — aucun ECU connecté"]
    statuses=["Connected (simulation)","Connecté (simulation)"]
    for i in range(6):
        nodes=ui("27-sim-connected-"+str(i))
        if find(nodes,statuses) is not None:break
        time.sleep(1)
    check(find(nodes,statuses) is not None,"Connexion simulée établie")
    check(find(nodes,notices) is not None,"Bandeau permanent de simulation explicite")
    check(find(nodes,["Connect","Connecter"]).get("enabled")=="false",
          "Connexion matérielle interdite en simulation")
    check(find(nodes,["Refresh USB ports","Actualiser les ports USB"]).get("enabled")=="false",
          "Actualisation USB désactivée en simulation")
    check(find(nodes,["Disconnect","Déconnecter"]).get("enabled")=="true",
          "Déconnexion de la simulation accessible")
    collapse=nav_entry(nodes,["Collapse menu","Réduire le menu"])
    if collapse is not None:click(collapse)
    gauge=None
    for i in range(12):
        nodes=ui("27-sim-gauges-"+str(i))
        gauge=overview_gauge_node(nodes)
        if gauge is not None:break
        if not workspace_swipe(nodes):break
    check(gauge is not None,"Cadrans accessibles pendant simulation")
    desc=gauge.get("content-desc","")
    check(any(notice in desc for notice in notices),"Données des cadrans étiquetées simulation")
    check("Not received" not in desc and "Non reçu" not in desc,"11 mesures fictives affichées")
    rpm=re.search(r"(?:Engine speed|Régime) : ([0-9.,]+)",desc)
    check(rpm is not None and float(rpm.group(1).replace(",","."))>0,"Régime fictif moteur en marche")
    changed=False
    for i in range(5):
        time.sleep(1.7)
        current=overview_gauge_node(ui("27-sim-moving-"+str(i)))
        reading=re.search(r"(?:Engine speed|Régime) : ([0-9.,]+)",current.get("content-desc","")) if current is not None else None
        if reading and reading.group(1)!=rpm.group(1):changed=True;break
    check(changed,"Aiguilles et régime de simulation évolutifs")
    capture("27-sim-gauges")
    click(navigation_find(["Errors","Erreurs"],"28-sim-errors"))
    nodes=ui("28-sim-errors")
    check(find(nodes,notices) is not None,"Bandeau simulation maintenu sur Erreurs")
    check(workspace_find(["DTC 0 : No simulated fault","DTC 0 : Aucun défaut simulé"],"28-sim-dtc") is not None,
          "DTC fictif clairement distingué d’un défaut réel")
    capture("28-sim-errors")
    click(control(["Disconnect","Déconnecter"],"29-sim-stop"))
    nodes=ui("29-sim-stopped")
    check(find(nodes,notices) is None and find(nodes,["Disconnected","Déconnecté"]) is not None,
          "Déconnexion arrête la simulation et efface le bandeau")
    check(find(nodes,["Disconnect","Déconnecter"]).get("enabled")=="false",
          "Contrôles revenus à l’état déconnecté")
    click(find(nodes,["Simulation"]))
    time.sleep(2)
    click(control(["Simulation"],"29-sim-toggle-off"))
    nodes=ui("29-sim-off")
    check(find(nodes,notices) is None,"Deuxième pression sur Simulation arrête la démonstration")
    click(navigation_find(["Analysis","Analyse"],"29-sim-analysis"))
    click(workspace_find(["Analyse a recorded session","Analyser une session enregistrée"],"29-sim-sessions"))
    check(control(["No saved sessions","Aucune session enregistrée"],"29-sim-no-archive") is not None,
          "Aucune session de diagnostic créée par la simulation")

def main():
    adb("shell","settings","put","system","accelerometer_rotation","0")
    adb("shell","settings","put","system","user_rotation","0")
    start()
    w,h=screen_size()
    check(w>h,"Mode paysage imposé même avec rotation système portrait")
    nodes = ui("01-start")
    check(find(nodes, ["ECU MEMS Manager"]) is not None, "Application visible après installation")
    check(find(nodes, ["Disconnected", "Déconnecté"]) is not None, "Etat initial déconnecté")
    check(find(nodes, ["No USB serial adapter detected", "Aucun adaptateur série USB détecté"]) is not None, "Absence adaptateur signalée")
    connection = find(nodes, ["Connect", "Connecter"])
    check(connection is not None and connection.get("enabled")=="false", "Connexion visible et interdite sans adaptateur")
    disconnection = find(nodes, ["Disconnect", "Déconnecter"])
    check(disconnection is not None and disconnection.get("enabled")=="false", "Déconnexion visible et inactive hors connexion")
    check(find(nodes, ["Refresh USB ports", "Actualiser les ports USB"]) is not None, "Actualisation USB visible sans défilement")
    # On a non-French emulator, verify that the newly localised UI is actually English.
    if find(nodes, ["Android help"]) is not None:
        check(find(nodes, ["Disconnected"]) is not None, "État localisé en anglais")
        check(find(nodes, ["No USB serial adapter detected"]) is not None, "Message USB localisé en anglais")
    capture("01-start")

    click(find(nodes, ["Refresh USB ports", "Actualiser les ports USB"]))
    nodes = ui("02-refresh")
    check(find(nodes, ["No USB serial adapter detected", "Aucun adaptateur série USB détecté"]) is not None, "Actualisation USB sans périphérique")
    connection = find(nodes, ["Connect", "Connecter"])
    check(connection is not None and connection.get("enabled")=="false", "Connexion toujours inactive")

    families = ["MEMS 1.9 — K-Line", "MEMS 1.3 / 1.6 — ROSCO direct", "MEMS 2J — K-Line", "MEMS 3 — K-Line"]
    active = families[0]
    for i, selected in enumerate(families[1:]+families[:1], 1):
        click(control([active]))
        # Preserve a screenshot before accessibility inspection, including on failure.
        capture("03-family-list-"+str(i))
        choice = dialog_options(families,selected,"03-family-list-"+str(i))
        click(choice)
        shown = ui("03-family-"+str(i))
        check(find(shown, [selected]) is not None, "Famille sélectionnée : "+selected)
        connection = find(shown, ["Connect", "Connecter"])
        check(connection is not None and connection.get("enabled")=="false", "Pas de connexion automatique : "+selected)
        active = selected

    click(control(["Android help", "Aide Android"]))
    help_nodes = ui("04-help-index")
    check(find(help_nodes, ["Android help — offline", "Aide Android — hors ligne"]) is not None, "Aide disponible hors ligne")
    click(find(help_nodes, ["USB connection and ECU selection", "Connexion USB et choix du calculateur"]))
    detail=ui("05-help-usb")
    check(find(detail, ["Use a USB OTG phone or tablet", "Utiliser un téléphone/tablette compatible USB hôte"], partial=True) is not None,
          "Fiche USB lisible")
    capture("05-help-usb")
    adb("shell", "input", "keyevent", "4")
    time.sleep(0.6)
    # Relaunch from a fresh screen before testing the section shortcuts.
    start()
    click(navigation_find(["Other control units","Autres calculateurs"],"06-nav"))
    aux=ui("06-aux")
    check(find(aux, ["Lucas 5AS"]) is not None, "Navigation 5AS")
    # The Windows column order must remain visible simultaneously in landscape.
    column_names = (["Airbag / SRS — RC5"], ["Immobiliser", "Antidémarrage"], ["Key programming", "Programmation des clés"])
    cols = [find(aux, names) for names in column_names]
    check(all(col is not None for col in cols), "Les trois colonnes Autres calculateurs sont visibles")
    col_bounds = [list(map(int, re.findall(r"\d+", col.get("bounds", "")))) for col in cols]
    check(all(len(box)==4 for box in col_bounds) and col_bounds[0][0]<col_bounds[1][0]<col_bounds[2][0], "Ordre Windows SRS / 5AS / clés")
    # Each column must have a usable scroll area, even on the smallest API 24 screen.
    for left,_,right,_ in col_bounds:
        x=(left+right)//2
        heights=[]
        for node in aux:
            if node.get("class")!="android.widget.ScrollView":continue
            l,t,r,b=map(int,re.findall(r"\d+",node.get("bounds","")))
            if l<=x<r and r-l<=right-left+40:heights.append(b-t)
        check(bool(heights) and max(heights)>=80,"Zone de défilement utile pour chaque colonne")
    # Each column has its own vertical viewport; target its actual bounds.
    def column_find(names, column, tag):
        x=(col_bounds[column][0]+col_bounds[column][2])//2
        for attempt in range(15):
            nodes=ui(tag+"-"+str(attempt))
            found=find(nodes,names)
            if found is not None:return found
            for node in nodes:
                if node.get("class")!="android.widget.ScrollView" or node.get("scrollable")!="true":continue
                l,t,r,b=map(int,re.findall(r"\d+",node.get("bounds","")))
                if l<=x<r and r-l<=col_bounds[column][2]-col_bounds[column][0]+40:
                    adb("shell","input","swipe",str(x),str(t+(b-t)*4//5),str(x),str(t+(b-t)//5),"450")
                    time.sleep(0.5)
                    break
            else:break
        return None
    check(column_find(["PLIP 1"],2,"06-plip-table") is not None, "Tableau PLIP accessible hors connexion")
    check(find(aux, ["Disconnected", "Déconnecté"]) is not None, "Bloc auxiliaire déconnecté")
    heading=find(aux, ["Other control units", "Autres calculateurs"])
    check(heading is not None, "Titre de section 5AS visible")
    # The test config uses density 360 (2.25 px/dp); the status bar is at least 24 dp.
    box=list(map(int,re.findall(r"\d+",heading.get("bounds",""))))
    check(len(box)==4 and box[1]>=54, "Titre 5AS sous la barre système")
    check(column_find(["Horn", "Avertisseur sonore"],1,"06-aux-output") is not None, "Libellé de sortie 5AS traduit")
    capture("06-aux")

    start()
    click(navigation_find(["Analysis","Analyse"],"07-nav"))
    nodes=ui("07-sessions")
    check(find(nodes, ["Recorded sessions", "Sessions enregistrées"]) is not None, "Navigation sessions")
    click(workspace_find(["Analyse a recorded session", "Analyser une session enregistrée"],"07-session-button"))
    nodes=ui("08-empty-sessions")
    check(find(nodes, ["No saved sessions", "Aucune session enregistrée"]) is not None, "Gestion d'une liste de sessions vide")
    capture("08-empty-sessions")

    adb("shell", "input", "keyevent", "3")
    result = adb("shell", "am", "start", "-W", "-n", PACKAGE + "/.MainActivity")
    check("Status: ok" in result, "Retour de l'arrière-plan")
    time.sleep(1)
    check(any(n.get("package")==PACKAGE for n in ui("09-resume")), "Ecran disponible après retour")
    errors=adb("logcat", "-d", "-b", "crash")
    (OUT / "crash-buffer.txt").write_text(errors, encoding="utf-8")
    check(PACKAGE not in errors, "Aucun crash du processus dans le journal Android")
    # Both appearances must be reachable and persist across relaunch.
    start()
    dark=["Theme: Dark","Thème : sombre"]
    light=["Theme: Light","Thème : clair"]
    check(control(dark,"10-dark") is not None, "Thème sombre initial")
    capture("10-dark")
    click(control(dark))
    for attempt in range(5):
        if control(light,"11-light") is not None: break
        time.sleep(1)
    check(control(light) is not None, "Bascule vers le thème clair")
    capture("11-light")
    start()
    check(control(light,"12-light-restart") is not None, "Thème clair mémorisé")
    click(control(light))
    for attempt in range(5):
        if control(dark,"13-dark-restored") is not None: break
        time.sleep(1)
    check(control(dark) is not None, "Retour au thème sombre")
    capture("13-dark-restored")
    start()
    check(control(dark) is not None, "Thème sombre mémorisé")
    # About is present in the fixed header and reports the installed APK version.
    version=re.search(r"versionName=([^\s]+)",adb("shell","dumpsys","package",PACKAGE))
    check(version is not None,"Version de l'APK installée identifiable")
    click(control(["About","À propos"]))
    about=ui("14-about")
    check(find(about,["About ECU Mems Manager","À propos de ECU Mems Manager"]) is not None,"À propos accessible")
    check(find(about,[version.group(1)],partial=True) is not None,"Version réelle affichée dans À propos")
    check(find(about,["Claude Lespagnol"],partial=True) is not None,"Crédit développement conservé")
    capture("14-about")
    adb("shell","input","keyevent","4")
    time.sleep(0.7)
    w,h=screen_size()
    check(w>h,"Paysage conservé après changement des deux thèmes")
    verify_desktop_navigation()
    verify_options()
    verify_overview_gauges()
    verify_simulation()
    print("SMOKE_ANDROID_APK_OK", flush=True)

try:
    main()
finally:
    (OUT / "checks.txt").write_text("\n".join(RESULTS)+"\n", encoding="utf-8")
