// Données affichées par l'écran. Aucune dépendance Arduino : ce fichier est aussi
// compilé sur ordinateur pour générer des captures des pages (tools/simulateur).
#pragma once

#include <cstdint>
#include <ctime>
#include <string>

constexpr int NB_LANCEMENTS = 5;
constexpr int NB_HEURES = 48;
constexpr int NB_ASTRO = 24;
constexpr int VALEUR_ABSENTE = -99999;

struct Lancement {
    std::string fusee;
    std::string fuseeComplete;
    std::string mission;
    std::string operateur;
    std::string lieu;      // lieu court (ex. « Kourou »)
    std::string pasDeTir;
    std::string pays;      // pays du site de lancement, code ISO à 2 lettres (drapeau)
    std::string statut;    // en français
    std::string typeMission;  // en français
    std::string orbite;       // en français
    std::string descriptionEn;  // description de l'agence, en anglais
    time_t net = 0;        // heure UTC
};

struct Astronaute {
    std::string nom;
    std::string pays;      // code ISO à 2 lettres (« FR »)
    std::string agence;
    std::string role;      // en français
    int jours = -1;        // jours passés dans l'espace depuis le lancement
};

constexpr int NB_ASTRONAUTES = 12;
constexpr int NB_EXO_RECENTES = 10;

struct ExoRecente {
    std::string nom, etoile, methode, description, ajoutee;
    std::string type;      // famille pour l'illustration (voir planeteType)
    int annee = 0;
    int distanceAl = -1;   // années-lumière
};

constexpr int NB_VIDEOS = 9;

struct Video {
    std::string id, titre, date;  // date AAAA-MM-JJ
    std::string miniature;        // chemin sur GitHub Pages (JPEG 182 × 102 préparé par le script)
    int vues = -1;
};

constexpr int NB_EVENEMENTS = 16;

// Événement du ciel (config/evenements.json du dépôt), date et heure de Paris
struct Evenement {
    std::string date;      // AAAA-MM-JJ
    std::string heure;     // HH:MM, vide si sans heure
    std::string type;      // eclipse, meteores, planete, conjonction, saison
    std::string titre, detail;
    bool nuit = false;     // nuit d'observation qui commence ce jour-là
};

struct Station {
    std::string nom;
    int equipage = 0;
    Astronaute astronautes[NB_ASTRONAUTES];
    int nbAstronautes = 0;
};

// Contenu de data.json (dépôt GitHub du compteur).
struct DonneesCompteur {
    bool ok = false;
    int total = VALEUR_ABSENTE;
    std::string libelle = "Objets extrasolaires confirmés";
    std::string majCatalogue;          // AAAA-MM-JJ
    int nouvelles24h = VALEUR_ABSENTE;
    std::string chiffreValeur;         // format afficheur, ex. « 25,9 »
    std::string chiffreUnite;          // ex. « milliards de km »
    std::string chiffreLegende;        // ex. « Voyager 1 · distance »
    std::string chiffreTexte;          // phrase complète
    std::string chiffreExplication;    // quelques phrases de contexte
    ExoRecente exoRecentes[NB_EXO_RECENTES];
    int nbExoRecentes = 0;
    std::string exoSource;
    std::string chaineYoutube, urlChaine;  // urlChaine : page des vidéos (lien du QR code)
    Video videos[NB_VIDEOS];
    int nbVideos = 0;
    Lancement lancements[NB_LANCEMENTS];
    int nbLancements = 0;
    Evenement evenements[NB_EVENEMENTS];
    int nbEvenements = 0;
    int espaceTotal = VALEUR_ABSENTE;   // humains dans l'espace (stations habitées)
    Station stations[3];
    int nbStations = 0;
    float kp = -1;                      // indice Kp actuel (NOAA), -1 si inconnu
    float kpMax24 = -1;                 // maximum prévu sur 24 h
    std::string firmwareVersion;
    std::string firmwareUrl;
    time_t recuLe = 0;
};

struct Heure {
    time_t t = 0;          // UTC
    float temp = 0;        // °C
    int nuages = 0;        // %
    int code = 0;          // code météo OMM
    float pluie = 0;       // mm
    float vent = 0;        // km/h
    int ventDir = 0;       // degrés, d'où vient le vent
    bool jour = false;
};

// Prévisions Météo-France (via Open-Meteo) + seeing et transparence (7Timer!).
struct Meteo {
    bool ok = false;
    int n = 0;
    Heure h[NB_HEURES];
    int decalageUtc = 3600;            // secondes, fourni par Open-Meteo (heure d'été comprise)
    time_t recuLe = 0;

    bool astroOk = false;
    time_t astroInit = 0;              // UTC
    int nAstro = 0;
    int astroHeure[NB_ASTRO] = {};     // heures après astroInit
    int seeing[NB_ASTRO] = {};         // 1 (excellent) à 8 (mauvais)
    int transparence[NB_ASTRO] = {};   // 1 (excellente) à 8 (très faible)
};

struct Reglages {
    std::string ville = "Paris";
    double lat = 48.86;
    double lon = 2.35;
};

// État de l'interface.
// Réglages choisis sur l'écran (page Réglages), gardés en mémoire.
struct PrefsUtilisateur {
    int lumJour = 100;         // %
    int lumNuit = 35;          // %, 0 = écran éteint la nuit
    int nuitDebut = 22;        // heure locale
    int nuitFin = 7;           // heure locale ; égale au début = pas de mode nuit
    bool alerte = true;        // alerte « nouvelle exoplanète »
    int affichage = 0;         // réglage du signal vidéo (voir ecran.cpp)
    bool logo = true;          // logo Escale sous les étoiles sur l'accueil
    bool rotation = false;     // écran retourné de 180° (câble à droite)
    int ecran = 0;             // 0 : les écrans défilent ; 1 à NB_PAGES : écran fixe (page ecran - 1)
};

struct EtatEcran {
    int page = 0;              // 0 accueil, 1 compteur, 2 météo, 3 Lune, 4 événements
    bool reglages = false;     // page Réglages ouverte
    int vue = 0;               // fiche ouverte depuis l'accueil (0 aucune, voir fiches.h)
    bool logo = true;          // logo Escale sous les étoiles sur l'accueil
    bool alerte = false;       // page 2 en mode « nouvelle exoplanète »
    bool clignote = false;     // phase du clignotement de l'alerte
    bool wifiOk = false;
};
