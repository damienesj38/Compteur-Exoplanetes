#!/usr/bin/env python3
"""Prépare docs/data.json, le fichier que lit l'écran du compteur d'exoplanètes.

Lancé toutes les heures par GitHub Actions. Uniquement la bibliothèque standard.

Sources :
  - exoplanet.eu (compteur de l'Observatoire de Paris), avec la page d'accueil en secours
  - Launch Library 2 (The Space Devs) pour les prochains lancements et les stations habitées
  - NOAA SWPC pour l'indice géomagnétique Kp (aurores)
  - le flux RSS public de la chaîne YouTube indiquée dans config/reglages.json
  - le service TAP d'exoplanet.eu pour les dernières planètes ajoutées au catalogue,
    avec le NASA Exoplanet Archive en secours
  - JPL Horizons pour les distances du chiffre du jour

Si une source tombe, la dernière valeur connue est conservée et l'erreur est
listée dans "alertes" : le script ne fait pas échouer la tâche pour autant.
"""

from __future__ import annotations

import datetime as dt
import hashlib
import html
import json
import re
import sys
import time
import urllib.parse
import urllib.request
from pathlib import Path
from zoneinfo import ZoneInfo

RACINE = Path(__file__).resolve().parent.parent
CONFIG = RACINE / "config"
ETAT = RACINE / "data" / "etat.json"
SORTIE = RACINE / "docs" / "data.json"

URL_COMPTEUR = "https://exoplanet.eu/scholar_api/counter/simple/"
URL_ACCUEIL = "https://exoplanet.eu/home/"
URL_LANCEMENTS = "https://ll.thespacedevs.com/2.2.0/launch/upcoming/?limit=12"
URL_HORIZONS = "https://ssd.jpl.nasa.gov/api/horizons.api"
URL_STATIONS = "https://ll.thespacedevs.com/2.3.0/space_stations/?status__ids=1&mode=detailed"
URL_EXPEDITIONS = "https://ll.thespacedevs.com/2.3.0/expeditions/?is_active=true&mode=detailed&limit=10"
# Adresse officielle du service TAP d'exoplanet.eu : en http (le serveur ne répond pas en https)
URL_TAP_EXO = "http://voparis-tap-planeto.obspm.fr/tap/sync"
REQ_TAP_EXO = "SELECT TOP 60 * FROM exoplanet.epn_core ORDER BY creation_date DESC"
URL_TAP_NASA = "https://exoplanetarchive.ipac.caltech.edu/TAP/sync"
REQ_TAP_NASA = ("select top 20 pl_name,hostname,discoverymethod,disc_year,pl_bmassj,pl_radj,pl_orbper,sy_dist,"
                "disc_pubdate from pscomppars where disc_pubdate is not null order by disc_pubdate desc, pl_name")
URL_FLUX_YOUTUBE = "https://www.youtube.com/feeds/videos.xml?channel_id={}"
# Le flux de la chaîne ne donne que les 15 dernières mises en ligne, Shorts compris. La playlist
# automatique « UULF… » (identifiant de chaîne avec UULF à la place de UC) ne contient que les
# vidéos longues : on la lit en priorité.
URL_FLUX_VIDEOS_LONGUES = "https://www.youtube.com/feeds/videos.xml?playlist_id=UULF{}"
URL_KP = "https://services.swpc.noaa.gov/products/noaa-planetary-k-index-forecast.json"

UA = "compteur-exoplanetes/1.0 (projet perso, ecran ESP32)"
UA_KM = 149_597_870.7
C_KM_S = 299_792.458

MOIS_FR = {
    "janvier": 1, "février": 2, "fevrier": 2, "mars": 3, "avril": 4, "mai": 5, "juin": 6,
    "juillet": 7, "août": 8, "aout": 8, "septembre": 9, "octobre": 10, "novembre": 11,
    "décembre": 12, "decembre": 12,
}
MOIS_EN = {m: i for i, m in enumerate(
    ["jan", "feb", "mar", "apr", "may", "jun", "jul", "aug", "sep", "oct", "nov", "dec"], start=1)}

STATUTS_FR = {
    "Go": "Feu vert", "TBD": "Date à confirmer", "TBC": "À confirmer",
    "Hold": "Suspendu", "In Flight": "En vol", "Success": "Réussi",
    "Failure": "Échec", "Partial Failure": "Échec partiel",
}
STATUTS_TERMINES = {"Success", "Failure", "Partial Failure"}

MISSIONS_FR = {
    "unknown payload": "Charge non communiquée",
    "unknown": "Mission non communiquée",
}

TYPES_MISSION_FR = {
    "communications": "Télécommunications", "earth science": "Observation de la Terre",
    "resupply": "Ravitaillement", "human exploration": "Vol habité", "tourism": "Tourisme spatial",
    "government/top secret": "Mission gouvernementale", "navigation": "Navigation",
    "test flight": "Vol d'essai", "planetary science": "Exploration planétaire",
    "astrophysics": "Astrophysique", "heliophysics": "Étude du Soleil", "technology": "Technologie",
    "dedicated rideshare": "Vol partagé", "robotic exploration": "Exploration robotique",
    "space science": "Science spatiale", "lunar exploration": "Exploration lunaire",
    "suborbital": "Vol suborbital", "unknown": "",
}
ORBITES_FR = {
    "low earth orbit": "Orbite basse", "sun-synchronous orbit": "Orbite héliosynchrone",
    "geostationary transfer orbit": "Transfert géostationnaire", "geostationary orbit": "Orbite géostationnaire",
    "geosynchronous orbit": "Orbite géosynchrone", "medium earth orbit": "Orbite moyenne",
    "polar orbit": "Orbite polaire", "suborbital": "Suborbital", "lunar orbit": "Orbite lunaire",
    "heliocentric n/a": "Orbite autour du Soleil", "highly elliptical orbit": "Orbite très elliptique",
    "elliptical orbit": "Orbite elliptique", "low lunar orbit": "Orbite lunaire basse",
    "mars orbit": "Orbite martienne", "lagrange point": "Point de Lagrange",
    "very low earth orbit": "Orbite très basse", "transatmospheric orbit": "Orbite transatmosphérique",
}
STATIONS_COURTES = [("international space station", "ISS"), ("tiangong", "Tiangong")]

ROLES_FR = {
    "commander": "Commandant", "flight engineer": "Ingénieur de vol", "operator": "Opérateur",
    "pilot": "Pilote", "mission specialist": "Spécialiste de mission",
    "payload specialist": "Spécialiste charge utile", "spaceflight participant": "Passager",
    "tourist": "Passager",
}
AGENCES_COURTES = {
    "RFSA": "Roscosmos", "CNSA": "CMSA (Chine)", "NASA": "NASA", "ESA": "ESA", "JAXA": "JAXA",
    "CSA": "ASC (Canada)", "ISRO": "ISRO (Inde)",
}

METHODES_FR = [
    ("transit timing", "variations de transit"), ("ttv", "variations de transit"),
    ("transit", "transit"), ("primary", "transit"), ("radial", "vitesses radiales"),
    ("imaging", "imagerie directe"), ("microlensing", "microlentille"), ("astrometry", "astrométrie"),
    ("pulsar", "chronométrage de pulsar"), ("timing", "chronométrage"), ("kinematic", "cinématique"),
    ("disk", "cinématique du disque"), ("orbital brightness", "modulation de luminosité"),
    ("eclipse timing", "variations d'éclipses"),
]
MJ_EN_MT = 317.83   # masse de Jupiter en masses terrestres
RJ_EN_RT = 11.209   # rayon équatorial de Jupiter en rayons terrestres
PC_EN_AL = 3.26156

LIEUX_COURTS = [
    ("guiana", "Kourou"), ("kourou", "Kourou"),
    ("cape canaveral", "Cap Canaveral"), ("kennedy", "Cap Canaveral"),
    ("vandenberg", "Vandenberg"), ("starbase", "Starbase"), ("boca chica", "Starbase"),
    ("baikonur", "Baïkonour"), ("plesetsk", "Plessetsk"), ("vostochny", "Vostotchny"),
    ("jiuquan", "Jiuquan"), ("wenchang", "Wenchang"), ("xichang", "Xichang"),
    ("taiyuan", "Taiyuan"), ("tanegashima", "Tanegashima"),
    ("satish dhawan", "Sriharikota"), ("sriharikota", "Sriharikota"),
    ("mahia", "Mahia (N.-Z.)"), ("wallops", "Wallops"), ("kodiak", "Kodiak"),
    ("andøya", "Andøya"), ("andoya", "Andøya"), ("esrange", "Esrange"),
]


# --------------------------------------------------------------------------- réseau

def telecharger(url: str, essais: int = 3, delai: float = 5.0) -> str:
    """GET avec quelques nouvelles tentatives. Remplaçable dans les tests."""
    derniere = None
    for i in range(essais):
        try:
            req = urllib.request.Request(url, headers={"User-Agent": UA})
            with urllib.request.urlopen(req, timeout=40) as rep:
                return rep.read().decode("utf-8", errors="replace")
        except Exception as e:  # noqa: BLE001
            derniere = e
            if i < essais - 1:
                time.sleep(delai * (i + 1))
    raise RuntimeError(f"{url} : {derniere}")


# --------------------------------------------------------------------------- utilitaires

def html_en_texte(source: str) -> str:
    source = re.sub(r"(?is)<(script|style)\b.*?</\1>", " ", source)
    source = re.sub(r"(?s)<[^>]+>", "\n", source)
    source = html.unescape(source)
    return re.sub(r"[ \t  ]+", " ", source)


def entier_depuis(texte: str) -> int:
    return int(re.sub(r"[^\d]", "", texte))


def nombre_fr(x: float, decimales: int = 0) -> str:
    s = f"{x:,.{decimales}f}"
    return s.replace(",", " ").replace(".", ",")


def evenements_a_venir(liste: list, jour: str, nombre: int = 16) -> list:
    """Prochains événements du ciel (config/evenements.json), à partir du jour donné (AAAA-MM-JJ)."""
    garde = ("date", "heure", "nuit", "type", "titre", "detail")
    a_venir = [{k: e[k] for k in garde if k in e} for e in liste
               if isinstance(e, dict) and e.get("date", "") >= jour and e.get("titre")]
    a_venir.sort(key=lambda e: (e["date"], e.get("heure", "")))
    return a_venir[:nombre]


def charger_json(chemin: Path, defaut):
    try:
        return json.loads(chemin.read_text(encoding="utf-8"))
    except FileNotFoundError:
        return defaut


def ecrire_json(chemin: Path, contenu) -> None:
    chemin.parent.mkdir(parents=True, exist_ok=True)
    chemin.write_text(json.dumps(contenu, ensure_ascii=False, indent=1) + "\n", encoding="utf-8")


# --------------------------------------------------------------------------- compteur

def analyser_compteur(source: str) -> tuple[int, str | None]:
    """Page de l'API scholar : '... Objets extrasolaires confirmés ... 8540 ... dernière modification : 21 novembre 2026'."""
    texte = html_en_texte(source)
    bas = texte.lower()
    pos = bas.find("confirm")
    if pos < 0:
        raise ValueError("libellé 'confirmés' introuvable")

    def candidats(debut: int, fin: int) -> list[int]:
        trouves = []
        for m in re.finditer(r"\d{1,3}(?:[ .,]\d{3})+|\d{4,6}", texte[debut:fin]):
            avant = bas[max(0, debut + m.start() - 14):debut + m.start()]
            if any(mois in avant for mois in MOIS_FR) or any(mois in avant for mois in MOIS_EN):
                continue  # une année dans une date, pas le compteur
            trouves.append(entier_depuis(m.group(0)))
        return trouves

    apres = candidats(pos, len(texte))
    avant = candidats(0, pos)
    if apres:
        total = apres[0]
    elif avant:
        total = avant[-1]
    else:
        raise ValueError("nombre introuvable autour du libellé")
    date = None
    d = re.search(r"(?:derni[eè]re modification|last modified)\s*:?\s*(\d{1,2})\s+([a-zéû]+)\s+(\d{4})", bas)
    if d and d.group(2) in MOIS_FR:
        date = dt.date(int(d.group(3)), MOIS_FR[d.group(2)], int(d.group(1))).isoformat()
    return total, date


def analyser_accueil(source: str) -> tuple[int, str | None]:
    """Page d'accueil : 'Last update: Nov. 21, 2026 currently 8540 extrasolar objects.'"""
    texte = html_en_texte(source)
    m = re.search(r"currently\s+([\d][\d ,.]*?)\s+extrasolar objects", texte, re.I)
    if not m:
        raise ValueError("'currently N extrasolar objects' introuvable")
    total = entier_depuis(m.group(1))
    date = None
    d = re.search(r"Last update:\s*([A-Za-z]+)\.?\s+(\d{1,2}),\s*(\d{4})", texte)
    if d and d.group(1)[:3].lower() in MOIS_EN:
        date = dt.date(int(d.group(3)), MOIS_EN[d.group(1)[:3].lower()], int(d.group(2))).isoformat()
    return total, date


def lire_compteur(alertes: list[str], ancien: int | None = None) -> tuple[int, str | None, str] | None:
    for url, analyse, nom in ((URL_COMPTEUR, analyser_compteur, "compteur"),
                              (URL_ACCUEIL, analyser_accueil, "accueil")):
        try:
            total, date = analyse(telecharger(url))
            if not 1_000 <= total <= 200_000:
                raise ValueError(f"valeur aberrante {total}")
            if ancien and abs(total - ancien) > 0.2 * ancien:
                raise ValueError(f"saut suspect {ancien} -> {total}")
            return total, date, nom
        except Exception as e:  # noqa: BLE001
            alertes.append(f"exoplanet.eu ({nom}) : {e}")
    return None


def variation_sur(historique: dict[str, int], aujourd_hui: dt.date, jours: int, total: int) -> int | None:
    limite = (aujourd_hui - dt.timedelta(days=jours)).isoformat()
    anciennes = [d for d in historique if d <= limite]
    if not anciennes:
        return None
    return total - historique[max(anciennes)]


# --------------------------------------------------------------------------- lancements

def lieu_court(nom_lieu: str) -> str:
    bas = nom_lieu.lower()
    for cle, court in LIEUX_COURTS:
        if cle in bas:
            return court
    return nom_lieu.split(",")[0].strip()


# Pays du site de lancement (code ISO à 3 lettres de Launch Library 2) -> code à 2 lettres pour
# le drapeau. Kourou est en Guyane, donc sous drapeau français.
PAYS_2 = {
    "USA": "US", "RUS": "RU", "KAZ": "KZ", "CHN": "CN", "GUF": "FR", "FRA": "FR", "JPN": "JP", "IND": "IN",
    "NZL": "NZ", "KOR": "KR", "PRK": "KP", "IRN": "IR", "ISR": "IL", "GBR": "GB", "NOR": "NO", "SWE": "SE",
    "AUS": "AU", "BRA": "BR", "DEU": "DE", "ITA": "IT", "ESP": "ES", "CAN": "CA", "MHL": "MH",
}


def analyser_lancements(source: str, maintenant: dt.datetime, nombre: int, filtre: list[str]) -> list[dict]:
    resultats = json.loads(source).get("results") or []
    sortie = []
    for r in resultats:
        statut = (r.get("status") or {}).get("abbrev") or ""
        net = r.get("net")
        if not net or statut in STATUTS_TERMINES:
            continue
        quand = dt.datetime.fromisoformat(net.replace("Z", "+00:00"))
        if quand < maintenant - dt.timedelta(minutes=30):
            continue
        operateur = (r.get("launch_service_provider") or {}).get("name") or ""
        if filtre and not any(f.lower() in operateur.lower() for f in filtre):
            continue
        config = (r.get("rocket") or {}).get("configuration") or {}
        pad = r.get("pad") or {}
        lieu = (pad.get("location") or {}).get("name") or ""
        m = r.get("mission") or {}
        mission = m.get("name") or (r.get("name") or "").split("|")[-1].strip()
        type_m = (m.get("type") or "").strip()
        orbite = ((m.get("orbit") or {}).get("name") or "").strip()
        description = re.sub(r"\s+", " ", m.get("description") or "").strip()
        if len(description) > 320:
            description = description[:317].rsplit(" ", 1)[0] + "…"
        mission = MISSIONS_FR.get(mission.strip().lower(), mission)
        sortie.append({
            "nom": r.get("name") or "",
            "fusee": config.get("name") or "",
            "fusee_complete": config.get("full_name") or "",
            "mission": mission,
            "operateur": operateur,
            "net": quand.astimezone(dt.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
            "statut": statut,
            "statut_fr": STATUTS_FR.get(statut, statut),
            "pas_de_tir": pad.get("name") or "",
            "lieu": lieu,
            "lieu_court": lieu_court(lieu) if lieu else "",
            "pays": (pad.get("location") or {}).get("country_code") or "",
            "pays2": PAYS_2.get(((pad.get("location") or {}).get("country_code") or "").upper(), ""),
            "type_mission": TYPES_MISSION_FR.get(type_m.lower(), type_m),
            "orbite": ORBITES_FR.get(orbite.lower(), orbite),
            "description_en": description,
        })
        if len(sortie) >= nombre:
            break
    return sortie


# --------------------------------------------------------------------------- stations et Kp

def nom_station(nom: str) -> str:
    bas = nom.lower()
    for cle, court in STATIONS_COURTES:
        if cle in bas:
            return court
    return nom


def analyser_stations(source: str) -> dict:
    """Équipage à bord des stations actives (Launch Library 2)."""
    stations = []
    for r in json.loads(source).get("results") or []:
        n = r.get("onboard_crew")
        if isinstance(n, int) and n > 0:
            stations.append({"nom": nom_station(r.get("name") or ""), "equipage": n})
    stations.sort(key=lambda s: -s["equipage"])
    return {"total": sum(s["equipage"] for s in stations), "stations": stations}


def analyser_equipages(source: str, maintenant: dt.datetime) -> dict:
    """Équipages des expéditions en cours (Launch Library 2), regroupés par station."""
    stations: dict[str, dict] = {}
    for exp in json.loads(source).get("results") or []:
        st = exp.get("spacestation") or {}
        nom = nom_station(st.get("name") or "")
        if not nom:
            continue
        bloc = stations.setdefault(nom, {"nom": nom, "astronautes": []})
        deja = {a["nom"] for a in bloc["astronautes"]}
        for membre in exp.get("crew") or []:
            a = membre.get("astronaut") or {}
            if not a.get("name") or a["name"] in deja:
                continue
            nat = a.get("nationality")
            if isinstance(nat, list):
                nat = nat[0] if nat else {}
            pays = (nat or {}).get("alpha_2_code") or ""
            agence = ((a.get("agency") or {}).get("abbrev") or "").strip()
            role = ((membre.get("role") or {}).get("role") or "").strip()
            depuis = a.get("last_flight") or exp.get("start") or ""
            jours = None
            try:
                d = dt.datetime.fromisoformat(depuis.replace("Z", "+00:00"))
                jours = max(0, (maintenant - d).days)
                depuis = d.strftime("%Y-%m-%d")
            except ValueError:
                depuis = ""
            bloc["astronautes"].append({
                "nom": a["name"], "pays": pays.upper()[:2], "agence": AGENCES_COURTES.get(agence, agence),
                "role": ROLES_FR.get(role.lower(), role), "depuis": depuis, "jours": jours,
            })
            deja.add(a["name"])
    liste = [s | {"equipage": len(s["astronautes"])} for s in stations.values() if s["astronautes"]]
    if not liste:
        raise ValueError("aucun équipage")
    for s in liste:
        # commandant(s) d'abord, puis les plus anciens à bord
        s["astronautes"].sort(key=lambda a: (a["role"] != "Commandant", -(a["jours"] or 0)))
    liste.sort(key=lambda s: -s["equipage"])
    return {"total": sum(s["equipage"] for s in liste), "stations": liste}


def corriger_equipages(espace: dict, corrections: dict, jour: dt.date) -> dict:
    """Corrections manuelles (config/reglages.json, rubrique « espace ») : Launch Library 2 met parfois
    un jour ou plus à enregistrer un retour sur Terre. Chaque correction expire à sa date « jusqu_au »."""
    retirer = set()
    for c in corrections.get("retirer", []):
        try:
            fin = dt.date.fromisoformat(c.get("jusqu_au", "1970-01-01"))
        except ValueError:
            continue
        if jour <= fin and c.get("nom"):
            retirer.add(c["nom"].strip().lower())
    if not retirer or not espace.get("stations"):
        return espace
    stations = []
    for st in espace["stations"]:
        if "astronautes" not in st:  # comptage simple, sans noms : rien à corriger
            stations.append(st)
            continue
        gardes = [a for a in st["astronautes"] if a["nom"].strip().lower() not in retirer]
        if gardes:
            stations.append(st | {"astronautes": gardes, "equipage": len(gardes)})
    return espace | {"stations": stations, "total": sum(s["equipage"] for s in stations), "corrige": True}


# --------------------------------------------------------------------------- Exoplanètes récentes

def tableau_tap(source: str) -> list[dict]:
    """Lit une réponse TAP en JSON (plusieurs variantes) ou en CSV avec en-tête."""
    source = source.strip()
    if source.startswith("{"):
        j = json.loads(source)
        cols = j.get("columns") or j.get("metadata") or []
        noms = [c["name"] if isinstance(c, dict) else str(c) for c in cols]
        return [dict(zip(noms, ligne)) for ligne in j.get("data") or []]
    if source.startswith("["):
        return [l for l in json.loads(source) if isinstance(l, dict)]
    import csv, io  # noqa: E401
    return list(csv.DictReader(io.StringIO(source)))


def nombre(v) -> float | None:
    try:
        x = float(v)
    except (TypeError, ValueError):
        return None
    return x if x == x and x > 0 else None  # écarte NaN, zéro et négatifs


def methode_fr(m: str) -> str:
    bas = (m or "").lower()
    for cle, fr in METHODES_FR:
        if cle in bas:
            return fr
    return m or ""


def type_exo(masse_mj: float | None, rayon_rj: float | None, periode: float | None) -> str:
    """Famille de planète pour l'illustration de l'écran, d'après le rayon (ou à défaut la masse)."""
    if rayon_rj:
        r = rayon_rj * RJ_EN_RT
        famille = ("terre" if r < 1.25 else "super_terre" if r < 2 else "mini_neptune" if r < 4 else
                   "neptune" if r < 8 else "geante")
    elif masse_mj:
        m = masse_mj * MJ_EN_MT
        famille = "terre" if m < 2 else "super_terre" if m < 10 else "neptune" if m < 50 else "geante"
    else:
        return "inconnu"
    if periode and periode < 1 and famille in ("terre", "super_terre"):
        return "brulante"      # rocheuse collée à son étoile : surface probablement en fusion
    if periode and periode < 10 and famille == "geante":
        return "jupiter_chaud"
    return famille


def decrire_exo(masse_mj: float | None, rayon_rj: float | None, periode: float | None) -> str:
    """Phrase courte en français, à partir des seuls paramètres du catalogue."""
    if rayon_rj:
        r = rayon_rj * RJ_EN_RT
        nature = ("planète de la taille de la Terre" if r < 1.25 else "super-Terre" if r < 2 else
                  "mini-Neptune" if r < 4 else "planète de type Neptune" if r < 8 else "géante gazeuse")
        taille = f"{nombre_fr(r, 1)} fois le rayon de la Terre" if r < 8 else f"{nombre_fr(rayon_rj, 1 if rayon_rj >= 1 else 2)} fois le rayon de Jupiter"
    elif masse_mj:
        m = masse_mj * MJ_EN_MT
        nature = ("planète de masse terrestre" if m < 2 else "super-Terre" if m < 10 else
                  "planète de type Neptune" if m < 50 else "géante gazeuse")
        taille = f"{nombre_fr(m, 1)} fois la masse de la Terre" if m < 50 else f"{nombre_fr(masse_mj, 1 if masse_mj >= 1 else 2)} fois la masse de Jupiter"
    else:
        nature, taille = "planète", ""
    famille = type_exo(masse_mj, rayon_rj, periode)
    if famille == "jupiter_chaud":
        nature = "Jupiter chaud, géante gazeuse"
    elif famille == "brulante":
        nature = nature.replace("planète de", "planète brûlante de") if nature.startswith("planète") else nature + " brûlante"
    phrase = nature[0].upper() + nature[1:] + (f" ({taille})" if taille else "")
    if periode:
        if periode < 2:
            phrase += f", fait le tour de son étoile en {nombre_fr(periode * 24, 0)} heures"
        elif periode < 1000:
            jours = nombre_fr(periode, 1 if periode < 10 else 0)
            phrase += f", fait le tour de son étoile en {jours[:-2] if jours.endswith(',0') else jours} jours"
        else:
            phrase += f", fait le tour de son étoile en {nombre_fr(periode / 365.25, 0)} ans"
    return phrase + "."


def fiche_exo(nom, etoile, methode, annee, masse_mj, rayon_rj, periode, dist_pc, ajoutee) -> dict:
    masse_mj, rayon_rj, periode, dist_pc = nombre(masse_mj), nombre(rayon_rj), nombre(periode), nombre(dist_pc)
    try:
        annee = int(float(annee))
    except (TypeError, ValueError):
        annee = None
    return {
        "nom": str(nom).strip(), "etoile": str(etoile or "").strip(), "methode": methode_fr(str(methode or "")),
        "annee": annee, "masse_mj": round(masse_mj, 4) if masse_mj else None,
        "rayon_rj": round(rayon_rj, 4) if rayon_rj else None, "periode_j": round(periode, 3) if periode else None,
        "distance_al": round(dist_pc * PC_EN_AL) if dist_pc else None, "ajoutee": str(ajoutee or "")[:10],
        "description": decrire_exo(masse_mj, rayon_rj, periode),
        "type": type_exo(masse_mj, rayon_rj, periode),
    }


def analyser_exo_eu(source: str, nombre_max: int = 10) -> list[dict]:
    """Dernières planètes ajoutées au catalogue exoplanet.eu (table exoplanet.epn_core)."""
    sortie = []
    for l in tableau_tap(source):
        statut = str(l.get("planet_status") or "Confirmed").lower()
        if "confirm" not in statut:
            continue
        nom = l.get("target_name") or l.get("granule_uid")
        if not nom:
            continue
        sortie.append(fiche_exo(nom, l.get("star_name"), l.get("detection_type"), l.get("discovered"),
                                l.get("mass") or l.get("mass_sin_i"), l.get("radius"), l.get("period"),
                                l.get("star_distance"), l.get("creation_date")))
        if len(sortie) >= nombre_max:
            break
    if not sortie:
        raise ValueError("aucune planète lue")
    return sortie


def analyser_exo_nasa(source: str, nombre_max: int = 10) -> list[dict]:
    sortie = [fiche_exo(l.get("pl_name"), l.get("hostname"), l.get("discoverymethod"), l.get("disc_year"),
                        l.get("pl_bmassj"), l.get("pl_radj"), l.get("pl_orbper"), l.get("sy_dist"),
                        l.get("disc_pubdate")) for l in tableau_tap(source) if l.get("pl_name")]
    if not sortie:
        raise ValueError("aucune planète lue")
    return sortie[:nombre_max]


def lire_exo_recentes(alertes: list[str]) -> tuple[list[dict], str] | None:
    essais = [
        (URL_TAP_EXO, {"REQUEST": "doQuery", "LANG": "ADQL", "FORMAT": "json", "QUERY": REQ_TAP_EXO},
         analyser_exo_eu, "exoplanet.eu"),
        (URL_TAP_EXO, {"REQUEST": "doQuery", "LANG": "ADQL", "RESPONSEFORMAT": "text/csv;header=present",
                       "QUERY": REQ_TAP_EXO}, analyser_exo_eu, "exoplanet.eu"),
        (URL_TAP_NASA, {"query": REQ_TAP_NASA, "format": "json"}, analyser_exo_nasa, "NASA Exoplanet Archive"),
    ]
    for url, params, analyse, nom in essais:
        try:
            return analyse(telecharger(f"{url}?{urllib.parse.urlencode(params)}")), nom
        except Exception as e:  # noqa: BLE001
            alertes.append(f"Exoplanètes récentes ({nom}) : {e}")
    return None


# --------------------------------------------------------------------------- YouTube

def id_chaine_youtube(chaine: str, etat: dict) -> str:
    """Accepte un identifiant « UC… », une adresse de chaîne ou un pseudo « @… »."""
    chaine = (chaine or "").strip()
    m = re.search(r"(UC[\w-]{22})", chaine)
    if m:
        return m.group(1)
    if not chaine:
        raise ValueError("aucune chaîne indiquée")
    cache = etat.get("youtube_id") or {}
    if cache.get("pour") == chaine:
        return cache["id"]
    url = chaine if chaine.startswith("http") else "https://www.youtube.com/" + (chaine if chaine.startswith("@") else "@" + chaine)
    page = telecharger(url)
    m = (re.search(r'<link rel="canonical" href="https://www\.youtube\.com/channel/(UC[\w-]{22})"', page)
         or re.search(r'"(?:channelId|externalId)":"(UC[\w-]{22})"', page))
    if not m:
        raise ValueError("identifiant de chaîne introuvable")
    etat["youtube_id"] = {"pour": chaine, "id": m.group(1)}
    return m.group(1)


def page_videos(chaine: str, cid: str) -> str:
    """Lien du QR code : la page « Vidéos » de la chaîne."""
    chaine = chaine.strip().rstrip("/")
    if chaine.startswith("@"):
        chaine = "https://www.youtube.com/" + chaine
    if not chaine.startswith("http"):
        chaine = "https://www.youtube.com/channel/" + cid
    for fin in ("/videos", "/featured", "/streams", "/shorts"):
        if chaine.endswith(fin):
            chaine = chaine[: -len(fin)]
    return chaine + "/videos"


MINIATURES = RACINE / "docs" / "miniatures"
MINIATURE_L, MINIATURE_H = 182, 102  # taille exacte affichée par l'écran


def telecharger_binaire(url: str) -> bytes:
    req = urllib.request.Request(url, headers={"User-Agent": UA})
    with urllib.request.urlopen(req, timeout=40) as rep:
        return rep.read()


def preparer_miniatures(videos: list[dict], alertes: list[str]) -> None:
    """Réduit les miniatures YouTube à la taille de l'écran, en JPEG classique (non progressif),
    le seul format que sait décoder l'écran. Sans Pillow, l'écran se rabat sur i.ytimg.com."""
    try:
        from PIL import Image  # noqa: PLC0415
    except ImportError:
        alertes.append("YouTube : Pillow absent, miniatures non préparées")
        return
    import io  # noqa: PLC0415
    MINIATURES.mkdir(parents=True, exist_ok=True)
    gardees = set()
    for v in videos:
        nom = f"{v['id']}.jpg"
        chemin = MINIATURES / nom
        try:
            if not chemin.exists():
                brut = telecharger_binaire(f"https://i.ytimg.com/vi/{v['id']}/mqdefault.jpg")
                im = Image.open(io.BytesIO(brut)).convert("RGB")
                im = im.resize((MINIATURE_L, MINIATURE_H), Image.LANCZOS)
                im.save(chemin, "JPEG", quality=85, progressive=False, optimize=True)
            v["miniature"] = f"miniatures/{nom}"
            gardees.add(nom)
        except Exception as e:  # noqa: BLE001
            alertes.append(f"Miniature {v['id']} : {e}")
    for f in MINIATURES.glob("*.jpg"):
        if f.name not in gardees:
            f.unlink()


def analyser_flux_youtube(source: str, nombre: int = 8, avec_shorts: bool = False) -> dict:
    import xml.etree.ElementTree as ET
    ns = {"a": "http://www.w3.org/2005/Atom", "yt": "http://www.youtube.com/xml/schemas/2015",
          "media": "http://search.yahoo.com/mrss/"}
    racine = ET.fromstring(source)
    videos = []
    for e in racine.findall("a:entry", ns):
        vid = e.findtext("yt:videoId", default="", namespaces=ns)
        lien = (e.find("a:link", ns).get("href") if e.find("a:link", ns) is not None else "") or ""
        if not vid or ("/shorts/" in lien and not avec_shorts):
            continue
        stats = e.find("media:group/media:community/media:statistics", ns)
        vues = None
        if stats is not None and (stats.get("views") or "").isdigit():
            vues = int(stats.get("views"))
        videos.append({"id": vid, "titre": html.unescape(e.findtext("a:title", default="", namespaces=ns)).strip(),
                       "date": e.findtext("a:published", default="", namespaces=ns)[:10], "vues": vues,
                       "court": "/shorts/" in lien})
        if len(videos) >= nombre:
            break
    auteur = racine.find("a:author", ns)
    return {"chaine": auteur.findtext("a:name", default="", namespaces=ns) if auteur is not None else "",
            "url": auteur.findtext("a:uri", default="", namespaces=ns) if auteur is not None else "",
            "videos": videos}


def analyser_kp(source: str, maintenant: dt.datetime) -> dict:
    """Indice Kp (NOAA) : dernière valeur mesurée ou estimée, et maximum prévu sur 24 h."""
    lignes = json.loads(source)
    if lignes and isinstance(lignes[0], list):  # ancien format : tableau de tableaux avec en-tête
        tete = lignes[0]
        lignes = [dict(zip(tete, l)) for l in lignes[1:]]
    points = []
    for l in lignes:
        try:
            t = dt.datetime.fromisoformat(str(l["time_tag"]).replace("Z", "")).replace(tzinfo=dt.timezone.utc)
            points.append((t, float(l["kp"]), str(l.get("observed", ""))))
        except (KeyError, ValueError, TypeError):
            continue
    passes = [p for p in points if p[0] <= maintenant]
    futurs = [p for p in points if maintenant < p[0] + dt.timedelta(hours=3) <= maintenant + dt.timedelta(hours=27)]
    if not passes:
        raise ValueError("aucune valeur de Kp")
    actuel = passes[-1]
    return {
        "actuel": round(actuel[1], 2),
        "le": actuel[0].strftime("%Y-%m-%dT%H:%M:%SZ"),
        "max_24h": round(max([p[1] for p in futurs] or [actuel[1]]), 2),
    }


# --------------------------------------------------------------------------- Horizons

def horizons_distance_ua(cible: str, verif: str, jour: dt.date) -> float:
    params = {
        "format": "json", "COMMAND": f"'{cible}'", "OBJ_DATA": "'NO'", "MAKE_EPHEM": "'YES'",
        "EPHEM_TYPE": "'OBSERVER'", "CENTER": "'500@399'",
        "START_TIME": f"'{jour.isoformat()}'", "STOP_TIME": f"'{(jour + dt.timedelta(days=1)).isoformat()}'",
        "STEP_SIZE": "'1 d'", "QUANTITIES": "'20'", "CSV_FORMAT": "'YES'",
    }
    rep = json.loads(telecharger(f"{URL_HORIZONS}?{urllib.parse.urlencode(params)}"))
    return analyser_horizons(rep.get("result") or "", verif)


def analyser_horizons(resultat: str, verif: str) -> float:
    nom = re.search(r"Target body name:\s*([^\n{]+)", resultat)
    if not nom or verif.lower() not in nom.group(1).lower():
        raise ValueError(f"cible inattendue : {nom.group(1).strip() if nom else '?'}")
    bloc = re.search(r"\$\$SOE\s*(.*?)\s*\$\$EOE", resultat, re.S)
    if not bloc:
        raise ValueError("pas d'éphéméride (ligne $$SOE absente)")
    champs = [c.strip() for c in bloc.group(1).splitlines()[0].split(",")]
    nombres = [float(c) for c in champs[1:] if re.fullmatch(r"-?\d+(\.\d+)?(E[-+]?\d+)?", c, re.I)]
    if len(nombres) < 2:
        raise ValueError("colonnes delta/deldot introuvables")
    return nombres[0]


def formater_distance(km: float) -> tuple[str, str]:
    if km >= 1e9:
        return nombre_fr(km / 1e9, 1), "milliards de km"
    if km >= 1e6:
        v = km / 1e6
        return nombre_fr(v, 1 if v < 100 else 0), "millions de km"
    return nombre_fr(round(km, -2)), "km"


def formater_duree(secondes: float) -> tuple[str, str, str]:
    s = int(round(secondes))
    if s < 3600:
        m, s = divmod(s, 60)
        return f"{m}:{s:02d}", "min s", f"{m} min {s:02d} s"
    h, reste = divmod(s, 3600)
    m = reste // 60
    return f"{h}:{m:02d}", "h min", f"{h} h {m:02d} min"


# --------------------------------------------------------------------------- chiffre du jour

def calculer_chiffre(item: dict, jour: dt.date, total_exo: int | None) -> dict:
    t = item["type"]
    if t in ("distance", "temps_lumiere"):
        km = horizons_distance_ua(item["cible"], item["verif"], jour) * UA_KM
        if t == "distance":
            valeur, unite = formater_distance(km)
            texte = item["texte"].format(valeur=valeur, unite=unite)
        else:
            valeur, unite, duree = formater_duree(km / C_KM_S)
            texte = item["texte"].format(texte_duree=duree)
    elif t in ("jours_depuis", "jours_avant"):
        ref = dt.date.fromisoformat(item["date"])
        n = (jour - ref).days if t == "jours_depuis" else (ref - jour).days
        if n <= 0:
            raise ValueError("date dépassée")
        valeur, unite = nombre_fr(n), "jours"
        texte = item["texte"].format(valeur=valeur, annees=int(n // 365.25))
    elif t == "moyenne_exo":
        if not total_exo:
            raise ValueError("compteur indisponible")
        mois = (jour - dt.date.fromisoformat(item["depuis"])).days / 30.4375
        valeur, unite = nombre_fr(total_exo / mois, 0), "par mois"
        texte = item["texte"].format(valeur=valeur)
    elif t == "fixe":
        valeur, unite, texte = item["valeur"], item.get("unite", ""), item["texte"]
    else:
        raise ValueError(f"type inconnu {t}")
    return {"date": jour.isoformat(), "id": item["id"], "valeur": valeur, "unite": unite,
            "legende": item["legende"], "texte": texte, "explication": item.get("explication", "")}


def ordre_candidats(items: list[dict], vus: dict[str, str], jour: dt.date,
                    ecart: int, prioritaires: list[str]) -> list[dict]:
    def valide(it):
        return not (it["type"] == "jours_avant" and dt.date.fromisoformat(it["date"]) <= jour)

    def eligible(it):
        d = vus.get(it["id"])
        return d is None or (jour - dt.date.fromisoformat(d)).days >= ecart

    def cle(it):
        d = vus.get(it["id"])
        prio = prioritaires.index(it["id"]) if it["id"] in prioritaires else 999
        hachage = hashlib.sha1(it["id"].encode()).hexdigest()
        return (d is not None, d or "", prio, hachage)

    valides = [it for it in items if valide(it)]
    eligibles = sorted((it for it in valides if eligible(it)), key=cle)
    if eligibles:
        return eligibles
    return sorted(valides, key=cle)  # réserve trop petite : le plus ancien d'abord


def choisir_chiffre(etat: dict, items: list[dict], jour: dt.date, reglages: dict,
                    total_exo: int | None, alertes: list[str]) -> dict | None:
    courant = etat.get("chiffre_courant")
    if courant and courant.get("date") == jour.isoformat():
        return courant
    vus = etat.setdefault("chiffres_vus", {})
    for item in ordre_candidats(items, vus, jour, reglages["ecart_minimum_jours"],
                                reglages.get("commencer_par", [])):
        try:
            chiffre = calculer_chiffre(item, jour, total_exo)
        except Exception as e:  # noqa: BLE001
            alertes.append(f"chiffre du jour {item['id']} : {e}")
            continue
        vus[item["id"]] = jour.isoformat()
        etat["chiffre_courant"] = chiffre
        return chiffre
    return courant


# --------------------------------------------------------------------------- programme principal

def main() -> int:
    reglages = charger_json(CONFIG / "reglages.json", {})
    items = charger_json(CONFIG / "chiffres.json", {}).get("chiffres", [])
    etat = charger_json(ETAT, {})
    precedent = charger_json(SORTIE, {})
    alertes: list[str] = []

    fuseau = ZoneInfo(reglages.get("fuseau", "Europe/Paris"))
    maintenant = dt.datetime.now(dt.timezone.utc)
    jour = maintenant.astimezone(fuseau).date()

    # 1. Compteur
    compteur = lire_compteur(alertes, etat.get("dernier_total"))
    historique: dict[str, int] = etat.setdefault("historique", {})
    if compteur:
        total, date_catalogue, source = compteur
        ancien = etat.get("dernier_total")
        if ancien is not None and total != ancien:
            etat["derniere_variation"] = {
                "le": maintenant.strftime("%Y-%m-%dT%H:%M:%SZ"), "de": ancien, "a": total, "nombre": total - ancien}
        etat["dernier_total"] = total
        etat["date_catalogue"] = date_catalogue or etat.get("date_catalogue")
        etat["source_compteur"] = source
        historique[jour.isoformat()] = total
        for d in sorted(historique)[:-400]:
            del historique[d]
    total = etat.get("dernier_total")

    exo = {
        "total": total,
        "libelle": reglages.get("compteur", {}).get("libelle", "Objets extrasolaires confirmés"),
        "maj_catalogue": etat.get("date_catalogue"),
        "source": "exoplanet.eu (Observatoire de Paris)",
        "nouvelles_24h": variation_sur(historique, jour, 1, total) if total else None,
        "nouvelles_7j": variation_sur(historique, jour, 7, total) if total else None,
        "nouvelles_30j": variation_sur(historique, jour, 30, total) if total else None,
        "derniere_variation": etat.get("derniere_variation"),
        "historique_30j": [{"date": d, "total": historique[d]} for d in sorted(historique)[-30:]],
    }

    # 2. Lancements
    reg_l = reglages.get("lancements", {})
    try:
        lancements = analyser_lancements(telecharger(URL_LANCEMENTS), maintenant,
                                         reg_l.get("nombre", 5), reg_l.get("operateurs_filtre", []))
        etat["lancements_cache"] = lancements
    except Exception as e:  # noqa: BLE001
        alertes.append(f"Launch Library 2 : {e}")
        lancements = [l for l in etat.get("lancements_cache", [])
                      if dt.datetime.fromisoformat(l["net"].replace("Z", "+00:00")) > maintenant]

    # 3. Humains dans l'espace et indice Kp (on garde la dernière valeur connue en cas d'échec)
    le = maintenant.strftime("%Y-%m-%dT%H:%M:%SZ")
    try:
        etat["espace"] = analyser_equipages(telecharger(URL_EXPEDITIONS), maintenant) | {"le": le}
    except Exception as e:  # noqa: BLE001
        alertes.append(f"Équipages : {e}")
        try:  # secours : simple comptage par station
            etat["espace"] = analyser_stations(telecharger(URL_STATIONS)) | {"le": le}
        except Exception as e2:  # noqa: BLE001
            alertes.append(f"Stations spatiales : {e2}")
    try:
        etat["kp"] = analyser_kp(telecharger(URL_KP), maintenant)
    except Exception as e:  # noqa: BLE001
        alertes.append(f"Indice Kp : {e}")

    # 4. Dernières exoplanètes ajoutées au catalogue (toutes les 6 heures suffisent)
    dernier = etat.get("exo_recentes_le")
    if not dernier or maintenant - dt.datetime.fromisoformat(dernier.replace("Z", "+00:00")) > dt.timedelta(hours=6) \
            or not etat.get("exo_recentes") or etat.get("exo_recentes_source") != "exoplanet.eu":
        r = lire_exo_recentes(alertes)
        if r:
            etat["exo_recentes"], etat["exo_recentes_source"] = r
            etat["exo_recentes_le"] = le

    # 5. Vidéos YouTube de la chaîne (toutes les 3 heures)
    reg_yt = reglages.get("youtube", {})
    if reg_yt.get("chaine"):
        dernier = etat.get("youtube_le")
        videos_yt = (etat.get("youtube") or {}).get("videos", [])
        sans_miniature = any("miniature" not in v for v in videos_yt) or len(videos_yt) < reg_yt.get("nombre", 9)
        if not dernier or sans_miniature or \
                maintenant - dt.datetime.fromisoformat(dernier.replace("Z", "+00:00")) > dt.timedelta(hours=3):
            try:
                cid = id_chaine_youtube(reg_yt["chaine"], etat)
                nombre, shorts = reg_yt.get("nombre", 9), reg_yt.get("avec_shorts", False)
                yt = None
                if not shorts:
                    try:
                        yt = analyser_flux_youtube(telecharger(URL_FLUX_VIDEOS_LONGUES.format(cid[2:])), nombre, False)
                        if not yt["videos"]:
                            yt = None
                    except Exception as e:  # noqa: BLE001
                        alertes.append(f"YouTube (vidéos longues) : {e}")
                if yt is None:
                    yt = analyser_flux_youtube(telecharger(URL_FLUX_YOUTUBE.format(cid)), nombre, shorts)
                etat["youtube"] = yt
                etat["youtube"]["page"] = page_videos(reg_yt["chaine"], cid)
                preparer_miniatures(etat["youtube"]["videos"], alertes)
                etat["youtube_le"] = le
            except Exception as e:  # noqa: BLE001
                alertes.append(f"YouTube : {e}")

    # 6. Chiffre du jour
    chiffre = choisir_chiffre(etat, items, jour, reglages.get("chiffre_du_jour", {"ecart_minimum_jours": 40}),
                              total, alertes)

    donnees = {
        "version_format": 1,
        "genere_le": maintenant.strftime("%Y-%m-%dT%H:%M:%SZ"),
        "exoplanetes": exo,
        "chiffre_du_jour": chiffre,
        "lancements": lancements,
        "espace": corriger_equipages(etat.get("espace") or {}, reglages.get("espace", {}), jour) or None,
        "kp": etat.get("kp"),
        "youtube": etat.get("youtube"),
        "exo_recentes": {"source": etat.get("exo_recentes_source"), "liste": etat.get("exo_recentes") or []},
        "evenements": evenements_a_venir(charger_json(CONFIG / "evenements.json", {}).get("evenements", []), jour.isoformat()),
        "firmware": reglages.get("firmware", {"version": "0.0.0", "url": ""}),
        "alertes": alertes,
    }

    ecrire_json(ETAT, etat)
    sans_date = lambda d: {k: v for k, v in d.items() if k != "genere_le"}  # noqa: E731
    if sans_date(donnees) != sans_date(precedent):
        ecrire_json(SORTIE, donnees)
        print("data.json mis à jour")
    else:
        print("Aucun changement")
    for a in alertes:
        print(f"::warning::{a}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
