"""Tests hors ligne : python3 -m unittest discover tests"""

import datetime as dt
import json
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "scripts"))
import update_data as u  # noqa: E402

FIX = Path(__file__).resolve().parent / "fixtures"


def lire(nom):
    return (FIX / nom).read_text(encoding="utf-8")


class Compteur(unittest.TestCase):
    def test_page_scholar(self):
        self.assertEqual(u.analyser_compteur(lire("compteur.html")), (8540, "2026-11-21"))

    def test_page_scholar_avec_espace_insecable(self):
        html = lire("compteur.html").replace("8540", "8&nbsp;540")
        self.assertEqual(u.analyser_compteur(html)[0], 8540)

    def test_nombre_avant_le_libelle(self):
        html = "<h2>8540</h2><h5>Objets extrasolaires confirmés</h5><p>dernière modification : 21 novembre 2026</p>"
        self.assertEqual(u.analyser_compteur(html), (8540, "2026-11-21"))

    def test_annee_jamais_prise_pour_le_compteur(self):
        html = "<h5>Objets extrasolaires confirmés</h5><p>dernière modification : 21 novembre 2026</p>"
        with self.assertRaises(ValueError):
            u.analyser_compteur(html)

    def test_page_accueil(self):
        self.assertEqual(u.analyser_accueil(lire("accueil.html")), (8540, "2026-11-21"))

    def test_variation(self):
        h = {"2026-11-10": 8500, "2026-11-15": 8526, "2026-11-21": 8538}
        jour = dt.date(2026, 11, 22)
        self.assertEqual(u.variation_sur(h, jour, 7, 8540), 14)
        self.assertEqual(u.variation_sur(h, jour, 1, 8540), 2)
        self.assertIsNone(u.variation_sur(h, jour, 30, 8540))


class Lancements(unittest.TestCase):
    def test_filtrage_et_champs(self):
        maintenant = dt.datetime(2026, 11, 22, 20, 8, tzinfo=dt.timezone.utc)
        l = u.analyser_lancements(lire("lancements.json"), maintenant, 5, [])
        self.assertEqual([x["mission"] for x in l], ["Amazon Leo (LE-04)", "Progress MS-36 (97P)", "USSF-266"])
        self.assertEqual(l[0]["fusee"], "Ariane 64")
        self.assertEqual(l[0]["lieu_court"], "Kourou")
        self.assertEqual(l[0]["statut_fr"], "Feu vert")
        self.assertEqual(l[1]["lieu_court"], "Baïkonour")
        self.assertEqual(l[2]["lieu_court"], "Vandenberg")

    def test_filtre_operateur(self):
        maintenant = dt.datetime(2026, 11, 22, 20, 8, tzinfo=dt.timezone.utc)
        l = u.analyser_lancements(lire("lancements.json"), maintenant, 5, ["spacex"])
        self.assertEqual([x["operateur"] for x in l], ["SpaceX"])


class Traductions(unittest.TestCase):
    def test_charge_inconnue(self):
        maintenant = dt.datetime(2026, 11, 22, 20, 8, tzinfo=dt.timezone.utc)
        donnees = json.loads(lire("lancements.json"))
        donnees["results"][1]["mission"]["name"] = "Unknown Payload"
        l = u.analyser_lancements(json.dumps(donnees), maintenant, 5, [])
        self.assertEqual(l[0]["mission"], "Charge non communiquée")


class Horizons(unittest.TestCase):
    def test_lecture(self):
        resultat = json.loads(lire("horizons_voyager1.json"))["result"]
        self.assertAlmostEqual(u.analyser_horizons(resultat, "voyager 1"), 173.185823726554)

    def test_mauvaise_cible_refusee(self):
        resultat = json.loads(lire("horizons_voyager1.json"))["result"]
        with self.assertRaises(ValueError):
            u.analyser_horizons(resultat, "voyager 2")

    def test_formats(self):
        km = 173.185823726554 * u.UA_KM
        self.assertEqual(u.formater_distance(km), ("25,9", "milliards de km"))
        self.assertEqual(u.formater_duree(km / u.C_KM_S)[0], "24:00")
        self.assertEqual(u.formater_distance(384_400), ("384 400", "km"))
        self.assertEqual(u.formater_distance(628_000_000), ("628", "millions de km"))
        self.assertEqual(u.formater_duree(0.9875 * u.UA_KM / u.C_KM_S), ("8:13", "min s", "8 min 13 s"))


class ChiffreDuJour(unittest.TestCase):
    def setUp(self):
        self.items = json.loads((u.CONFIG / "chiffres.json").read_text(encoding="utf-8"))["chiffres"]
        u.horizons_distance_ua = lambda cible, verif, jour: 5.2  # pas de réseau

    def test_reserve_suffisante(self):
        self.assertGreaterEqual(len(self.items), 41)
        self.assertEqual(len({i["id"] for i in self.items}), len(self.items))

    def test_rotation_sans_repetition_40_jours(self):
        etat, alertes = {}, []
        reglages = {"ecart_minimum_jours": 40, "commencer_par": ["voyager1_distance"]}
        vus = []
        jour = dt.date(2026, 11, 23)
        for i in range(400):
            c = u.choisir_chiffre(etat, self.items, jour + dt.timedelta(days=i), reglages, 8540, alertes)
            vus.append(c["id"])
        self.assertEqual(vus[0], "voyager1_distance")
        for i, ident in enumerate(vus):
            self.assertNotIn(ident, vus[max(0, i - 40):i], f"{ident} revient trop tôt (jour {i})")
        self.assertEqual(alertes, [])

    def test_meme_chiffre_toute_la_journee(self):
        etat, reglages = {}, {"ecart_minimum_jours": 40}
        jour = dt.date(2026, 11, 23)
        a = u.choisir_chiffre(etat, self.items, jour, reglages, 8540, [])
        b = u.choisir_chiffre(etat, self.items, jour, reglages, 8540, [])
        self.assertEqual(a, b)

    def test_tous_les_textes_se_formatent(self):
        for item in self.items:
            c = u.calculer_chiffre(item, dt.date(2026, 11, 23), 8540)
            self.assertNotIn("{", c["texte"], item["id"])
            self.assertLessEqual(len(c["legende"]), 56, item["id"])  # 2 lignes à l'écran

    def test_valeurs_affichables_en_segments(self):
        import re
        for item in self.items:
            c = u.calculer_chiffre(item, dt.date(2026, 11, 23), 8540)
            self.assertRegex(c["valeur"], r"^[0-9 ,.:+\-]+$", item["id"])
            self.assertLessEqual(len(c["valeur"]), 8, item["id"])

    def test_type_fixe(self):
        item = {"id": "x", "type": "fixe", "valeur": "8:20", "unite": "min:s",
                "legende": "Lumière du Soleil", "texte": "8 minutes et 20 secondes."}
        c = u.calculer_chiffre(item, dt.date(2026, 11, 23), None)
        self.assertEqual((c["valeur"], c["unite"], c["texte"]), ("8:20", "min:s", "8 minutes et 20 secondes."))


if __name__ == "__main__":
    unittest.main()


class StationsEtKp(unittest.TestCase):
    def test_stations(self):
        src = json.dumps({"results": [
            {"name": "International Space Station", "onboard_crew": 7},
            {"name": "Tiangong space station", "onboard_crew": 3},
            {"name": "Station vide", "onboard_crew": 0}]})
        e = u.analyser_stations(src)
        self.assertEqual(e["total"], 10)
        self.assertEqual([s["nom"] for s in e["stations"]], ["ISS", "Tiangong"])

    def test_kp(self):
        lignes = [{"time_tag": "2026-11-28T06:00:00", "kp": 2.33, "observed": "observed"},
                  {"time_tag": "2026-11-28T09:00:00", "kp": 3.0, "observed": "estimated"},
                  {"time_tag": "2026-11-28T12:00:00", "kp": 5.67, "observed": "predicted"},
                  {"time_tag": "2026-11-29T15:00:00", "kp": 8.0, "observed": "predicted"}]
        k = u.analyser_kp(json.dumps(lignes), dt.datetime(2026, 11, 28, 10, 0, tzinfo=dt.timezone.utc))
        self.assertEqual(k["actuel"], 3.0)
        self.assertEqual(k["max_24h"], 5.67)  # la valeur de 8 est au-delà de 24 h

    def test_kp_ancien_format(self):
        lignes = [["time_tag", "kp", "observed", "noaa_scale"], ["2026-11-28 06:00:00", "4.00", "observed", None]]
        k = u.analyser_kp(json.dumps(lignes), dt.datetime(2026, 11, 28, 10, 0, tzinfo=dt.timezone.utc))
        self.assertEqual(k["actuel"], 4.0)


class EquipagesEtExoplanetes(unittest.TestCase):
    def test_equipages(self):
        def membre(nom, pays, agence, role, vol):
            return {"role": {"role": role}, "astronaut": {"name": nom, "agency": {"abbrev": agence},
                    "nationality": [{"alpha_2_code": pays}], "last_flight": vol}}
        src = json.dumps({"results": [
            {"spacestation": {"name": "International Space Station"}, "start": "2026-07-26T07:02:00Z", "crew": [
                membre("Anil Menon", "US", "NASA", "Flight Engineer", "2026-07-14T14:47:43Z"),
                membre("Pyotr Dubrov", "RU", "RFSA", "Commander", "2026-07-14T14:47:43Z"),
                membre("Joshua Kutryk", "CA", "CSA", "Flight Engineer", "2026-10-01T15:10:06Z")]},
            {"spacestation": {"name": "Tiangong space station"}, "crew": [
                membre("Tang Hongbo", "CN", "CNSA", "Commander", "2026-11-25T00:18:52Z")]},
            {"spacestation": {"name": "Tiangong space station"}, "crew": [
                membre("Tang Hongbo", "CN", "CNSA", "Commander", "2026-11-25T00:18:52Z"),
                membre("Muhammad Zeeshan Ali", "PK", "SUPARCO", "Operator", "2026-11-25T00:18:52Z")]},
        ]})
        r = u.analyser_equipages(src, dt.datetime(2026, 11, 28, 12, tzinfo=dt.timezone.utc))
        self.assertEqual(r["total"], 5)
        iss = r["stations"][0]
        self.assertEqual(iss["nom"], "ISS")
        self.assertEqual(iss["astronautes"][0]["nom"], "Pyotr Dubrov")
        self.assertEqual(iss["astronautes"][0]["role"], "Commandant")
        self.assertEqual(iss["astronautes"][0]["agence"], "Roscosmos")
        self.assertEqual(iss["astronautes"][0]["jours"], 136)
        self.assertEqual(iss["astronautes"][-1]["nom"], "Joshua Kutryk")
        tg = r["stations"][1]
        self.assertEqual(tg["equipage"], 2)  # doublon fusionné
        self.assertEqual(tg["astronautes"][1]["pays"], "PK")

    def test_exo_json_dachs(self):
        src = json.dumps({"columns": [{"name": n} for n in
                          ("target_name", "star_name", "detection_type", "discovered", "mass", "radius",
                           "period", "star_distance", "creation_date", "planet_status")],
                          "data": [["TOI-1 b", "TOI-1", "Primary Transit", 2026, None, 0.15, 3.2, 40.0,
                                    "2026-11-20T10:00:00", "Confirmed"],
                                   ["X b", "X", "Imaging", 2026, 5.0, None, None, None, "2026-11-19", "Candidate"],
                                   ["HD 1 c", "HD 1", "Radial Velocity", "2025", 0.02, None, 1500, 10, "2026-11-18",
                                    "Confirmed"]]})
        l = u.analyser_exo_eu(src)
        self.assertEqual([p["nom"] for p in l], ["TOI-1 b", "HD 1 c"])
        self.assertEqual(l[0]["methode"], "transit")
        self.assertTrue(l[0]["description"].startswith("Super-Terre (1,7 fois le rayon de la Terre)"))
        self.assertIn("3,2 jours", l[0]["description"])
        self.assertEqual(l[0]["distance_al"], 130)
        self.assertEqual(l[0]["type"], "super_terre")
        self.assertTrue(l[1]["description"].startswith("Super-Terre (6,4 fois la masse de la Terre)"))
        self.assertIn("4 ans", l[1]["description"])

    def test_exo_csv_et_nasa(self):
        csv = "target_name,star_name,detection_type,mass,radius,period,star_distance,creation_date\n" \
              "K2-1 b,K2-1,Microlensing,2.1,,,,2026-11-01\n"
        l = u.analyser_exo_eu(csv)
        self.assertEqual(l[0]["methode"], "microlentille")
        self.assertTrue(l[0]["description"].startswith("Géante gazeuse (2,1 fois la masse de Jupiter)"))
        nasa = json.dumps([{"pl_name": "Kepler-1 b", "hostname": "Kepler-1", "discoverymethod": "Transit",
                            "disc_year": 2026, "pl_radj": 0.08, "pl_orbper": 0.5, "disc_pubdate": "2026-10"}])
        l = u.analyser_exo_nasa(nasa)
        self.assertIn("12 heures", l[0]["description"])
        self.assertEqual(l[0]["type"], "brulante")
        self.assertEqual(u.type_exo(1.0, 1.1, 3.0), "jupiter_chaud")
        self.assertTrue(u.decrire_exo(1.0, 1.1, 3.0).startswith("Jupiter chaud, géante gazeuse"))
        self.assertTrue(l[0]["description"].startswith("Planète brûlante de la taille de la Terre"))


class YouTube(unittest.TestCase):
    FLUX = """<?xml version="1.0" encoding="UTF-8"?>
<feed xmlns:yt="http://www.youtube.com/xml/schemas/2015" xmlns:media="http://search.yahoo.com/mrss/" xmlns="http://www.w3.org/2005/Atom">
 <title>Escale</title><author><name>Escale sous les étoiles</name><uri>https://www.youtube.com/channel/UCabcdefghijklmnopqrstuv</uri></author>
 <entry><yt:videoId>AAAAAAAAAAA</yt:videoId><title>Les m&#233;t&#233;orites</title>
  <link rel="alternate" href="https://www.youtube.com/watch?v=AAAAAAAAAAA"/><published>2026-11-20T18:00:00+00:00</published>
  <media:group><media:community><media:statistics views="1234"/></media:community></media:group></entry>
 <entry><yt:videoId>BBBBBBBBBBB</yt:videoId><title>Un court</title>
  <link rel="alternate" href="https://www.youtube.com/shorts/BBBBBBBBBBB"/><published>2026-11-19T18:00:00+00:00</published></entry>
</feed>"""

    def test_flux(self):
        r = u.analyser_flux_youtube(self.FLUX)
        self.assertEqual(r["chaine"], "Escale sous les étoiles")
        self.assertEqual(len(r["videos"]), 1)
        self.assertEqual(r["videos"][0]["titre"], "Les météorites")
        self.assertEqual(r["videos"][0]["vues"], 1234)
        self.assertEqual(r["videos"][0]["date"], "2026-11-20")
        self.assertEqual(len(u.analyser_flux_youtube(self.FLUX, avec_shorts=True)["videos"]), 2)

    def test_id_chaine(self):
        self.assertEqual(u.id_chaine_youtube("https://www.youtube.com/channel/UCabcdefghijklmnopqrstuv", {}),
                         "UCabcdefghijklmnopqrstuv")
        etat = {"youtube_id": {"pour": "@escale", "id": "UC1234567890123456789012"}}
        self.assertEqual(u.id_chaine_youtube("@escale", etat), "UC1234567890123456789012")

    def test_page_videos(self):
        self.assertEqual(u.page_videos("https://www.youtube.com/@Escalesouslesetoiles/videos", "UCx"),
                         "https://www.youtube.com/@Escalesouslesetoiles/videos")
        self.assertEqual(u.page_videos("@Escale", "UCx"), "https://www.youtube.com/@Escale/videos")

    def test_miniatures(self):
        try:
            from PIL import Image
        except ImportError:
            self.skipTest("Pillow absent")
        import io, tempfile
        tampon = io.BytesIO()
        Image.new("RGB", (320, 180), (200, 30, 30)).save(tampon, "JPEG", progressive=True)
        anciens = (u.MINIATURES, u.telecharger_binaire)
        with tempfile.TemporaryDirectory() as d:
            u.MINIATURES = Path(d)
            (Path(d) / "vieille.jpg").write_bytes(b"x")
            u.telecharger_binaire = lambda url: tampon.getvalue()
            try:
                videos = [{"id": "AAAAAAAAAAA"}]
                alertes = []
                u.preparer_miniatures(videos, alertes)
                self.assertEqual(alertes, [])
                self.assertEqual(videos[0]["miniature"], "miniatures/AAAAAAAAAAA.jpg")
                im = Image.open(Path(d) / "AAAAAAAAAAA.jpg")
                self.assertEqual(im.size, (182, 102))
                self.assertFalse(im.info.get("progressive") or im.info.get("progression"))
                self.assertFalse((Path(d) / "vieille.jpg").exists())
            finally:
                u.MINIATURES, u.telecharger_binaire = anciens


class PaysLancement(unittest.TestCase):
    def test_pays2(self):
        src = json.dumps({"results": [{"name": "Ariane 6 | X", "net": "2026-12-01T10:00:00Z", "status": {"abbrev": "Go"},
                                        "pad": {"name": "ELA-4", "location": {"name": "Guiana Space Centre, French Guiana",
                                                                              "country_code": "GUF"}}}]})
        l = u.analyser_lancements(src, dt.datetime(2026, 11, 28, tzinfo=dt.timezone.utc), 5, [])
        self.assertEqual(l[0]["pays2"], "FR")


class CorrectionsEquipages(unittest.TestCase):
    def test_retrait_et_expiration(self):
        esp = {"total": 4, "stations": [
            {"nom": "ISS", "equipage": 1, "astronautes": [{"nom": "A"}]},
            {"nom": "Tiangong", "equipage": 3, "astronautes": [{"nom": "Zhu"}, {"nom": "Zeeshan"}, {"nom": "Lai"}]}]}
        corr = {"retirer": [{"nom": "zeeshan", "jusqu_au": "2026-12-14"}, {"nom": "Lai", "jusqu_au": "2026-11-01"}]}
        r = u.corriger_equipages(esp, corr, dt.date(2026, 11, 30))
        self.assertEqual(r["total"], 3)
        self.assertEqual([a["nom"] for a in r["stations"][1]["astronautes"]], ["Zhu", "Lai"])
        self.assertEqual(u.corriger_equipages(esp, corr, dt.date(2026, 12, 20))["total"], 4)



class Evenements(unittest.TestCase):
    def test_a_venir(self):
        liste = [
            {"date": "2027-01-03", "titre": "B", "heure": "05:00", "source": "x"},
            {"date": "2026-12-01", "titre": "Passé"},
            {"date": "2027-01-03", "titre": "A"},
            {"date": "2027-02-01", "titre": ""},
        ]
        r = u.evenements_a_venir(liste, "2026-12-10")
        self.assertEqual([e["titre"] for e in r], ["A", "B"])
        self.assertNotIn("source", r[1])

    def test_fichier_valide(self):
        ev = json.loads((Path(__file__).resolve().parent.parent / "config" / "evenements.json").read_text(encoding="utf-8"))
        for e in ev["evenements"]:
            dt.date.fromisoformat(e["date"])
            self.assertIn(e["type"], ("eclipse", "meteores", "planete", "conjonction", "saison", "lune"))
            self.assertTrue(e["titre"] and e["detail"])
