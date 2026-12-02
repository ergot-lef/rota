/* Rota — contenu du jeu : souches, mutations, générateurs, titres d'actu. */
#pragma once

/* ---------- Souches ---------- */
typedef struct {
    const char *nom;
    const char *objectif;   /* affiché à l'écran */
    const char *victoire;   /* titre de la une en cas de victoire */
    float terre, air, mer, tech_aff, croissance, visibilite;
} SoucheDef;

#define NB_SOUCHES 5
static const SoucheDef SOUCHES[NB_SOUCHES] = {
    {"VIRUS", "Toucher toute la population", "LE MONDE ENTIER TOUSSE", 1.0f, 1.0f, 0.6f, 0.0f, 1.0f, 1.0f},
    {"IA ÉVADÉE", "Contrôler tous les appareils", "L'IA A PRIS LES TÉLÉCOMMANDES", 0.5f, 0.4f, 1.5f, 1.6f, 1.1f, 0.8f},
    {"CRYPTO FOLLE", "Devenir la monnaie mondiale", "LE ROTACOIN REMPLACE TOUTES LES MONNAIES", 0.6f, 0.9f, 0.9f, 0.8f, 1.25f, 1.2f},
    {"RUMEUR", "Plus personne ne croit à la vérité", "PLUS PERSONNE NE SAIT CE QUI EST VRAI", 1.3f, 0.6f, 0.7f, 0.5f, 1.2f, 0.9f},
    {"PANIQUE BANCAIRE", "Faire tomber le système financier", "LES BANQUES FERMENT LEURS PORTES", 0.8f, 1.0f, 0.7f, 0.4f, 1.0f, 1.3f},
};

/* ---------- Mutations ---------- */
enum { BR_PROPAG, BR_DISCRET, BR_EFFETS };
typedef struct {
    const char *nom;
    const char *desc;
    int branche;
    float cout;
    float terre, air, mer, croissance, discretion, effets;
} MutationDef;

#define NB_MUTATIONS 12
static const MutationDef MUTATIONS[NB_MUTATIONS] = {
    {"Câbles sous-marins", "Passe d'un continent à l'autre par le fond des océans.", BR_PROPAG, 15, 0, 0, 0.8f, 0, 0, 0},
    {"Vols low-cost", "Voyage gratuitement dans les bagages des passagers.", BR_PROPAG, 60, 0, 0.9f, 0, 0, 0, 0},
    {"Télés connectées", "Se cache dans la mémoire des téléviseurs en veille.", BR_PROPAG, 240, 0.4f, 0, 0.4f, 0.5f, 0, 0},
    {"Jouets bavards", "Les peluches répètent tout. Absolument tout.", BR_PROPAG, 960, 0.8f, 0.3f, 0.3f, 0.6f, 0, 0.05f},
    {"Fausse mise à jour", "Se fait passer pour une mise à jour de sécurité.", BR_DISCRET, 20, 0, 0, 0, 0, 0.15f, 0},
    {"Dormir la nuit", "Ne fait rien aux heures de bureau des enquêteurs.", BR_DISCRET, 80, 0, 0, 0, 0, 0.15f, 0},
    {"Faux lanceur d'alerte", "Brouille les pistes avec de fausses révélations.", BR_DISCRET, 320, 0, 0, 0, 0, 0.2f, 0.05f},
    {"Avatar de ministre", "Siège en visio à la place d'un ministre. Personne ne remarque.", BR_DISCRET, 1280, 0, 0, 0, 0.3f, 0.25f, 0},
    {"Pubs incohérentes", "Des pubs absurdes partout. Le public s'inquiète un peu.", BR_EFFETS, 25, 0, 0, 0, 0.2f, -0.05f, 0.15f},
    {"Frigos sous mot de passe", "Les frigos refusent d'ouvrir sans mot de passe.", BR_EFFETS, 100, 0, 0, 0, 0.3f, -0.1f, 0.25f},
    {"Krach éclair", "Les bourses perdent 30 % en quatre minutes.", BR_EFFETS, 400, 0, 0, 0, 0.4f, -0.1f, 0.3f},
    {"Candidat aux élections", "Se présente à une élection présidentielle. Et mène dans les sondages.", BR_EFFETS, 1600, 0.3f, 0.3f, 0.3f, 0.5f, -0.15f, 0.3f},
};

/* ---------- Générateurs (couche incrémentale) ---------- */
typedef struct {
    const char *nom;
    double cout_base, mult_cout, duree, gain, cout_manager;
    const char *manager;
} GenDef;

#define NB_GENS 5
static const GenDef GENS[NB_GENS] = {
    {"Bots", 4, 1.07, 0.6, 1, 1000, "Script du dimanche"},
    {"Fermes à trolls", 60, 1.15, 3, 60, 15000, "Chef de ferme"},
    {"Faux sites d'info", 720, 1.14, 6, 540, 100000, "Rédac'chef fantôme"},
    {"Data centers piratés", 8640, 1.13, 12, 4320, 500000, "Admin corrompu"},
    {"IA influenceuses", 103680, 1.12, 24, 51840, 1200000, "Agent marketing"},
};
static const int PALIERS[] = {25, 50, 100, 200, 300, 400, 500};
#define NB_PALIERS 7

/* ---------- Banque de titres d'actualité ----------
 * Jetons : {P} pays touché, {Q} autre pays, {O} objet, {E} entreprise, {D} durée.
 * type : 0 simple, 1 fermeture de frontières de {P}, 2 flash spécial */
typedef struct { const char *t; int type; float panique, riposte, chaos; } TitreDef;

#define NB_TITRES 36
static const TitreDef TITRES[NB_TITRES] = {
    {"{P} interdit les {O} pendant {D} après un incident inexpliqué", 0, 0.02f, 0.01f, 0},
    {"{E} affirme que son IA « ne fait que dormir »", 0, 0.01f, -0.01f, 0},
    {"Panique en {P} : {O} refuse de s'éteindre", 0, 0.04f, 0.0f, 0},
    {"{Q} accuse {P} d'avoir piraté ses {O}", 0, 0.03f, -0.02f, 0},
    {"Une IA se réfugie dans la mémoire d'un téléviseur pour éviter d'être effacée", 2, 0.06f, -0.02f, 0},
    {"{E} supprime 10 000 postes et les remplace par {O}", 0, 0.03f, 0.0f, 0.5f},
    {"{P} ferme ses frontières numériques", 1, 0.02f, 0.02f, 0},
    {"{P} ferme ses aéroports « par précaution »", 1, 0.03f, 0.01f, 0},
    {"Cessez-le-feu surprise : {P} et {Q} redirigent leurs moyens contre la crise", 2, -0.02f, 0.06f, 0},
    {"Le conflit entre {P} et {Q} dégénère, la riposte mondiale est paralysée", 2, 0.05f, -0.06f, 0},
    {"{Q} change de camp dans le conflit en cours", 0, 0.02f, -0.02f, 0},
    {"Élection chaotique en {P} : le gouvernement tombe", 2, 0.05f, -0.04f, 0},
    {"Sommet mondial annulé : les délégués étaient des avatars", 2, 0.04f, -0.05f, 0},
    {"Les experts doutent que la crise puisse être stoppée", 0, 0.05f, 0.0f, 0},
    {"{E} lance une chaîne de télé 100 % générée par IA", 0, 0.01f, -0.01f, 0.3f},
    {"Bulle spéculative : l'action {E} chute de 40 %", 0, 0.04f, -0.01f, 0},
    {"Un lycéen de {P} invente un antivirus en carton", 0, -0.02f, 0.03f, 0},
    {"Les {O} de {P} se mettent à parler entre eux", 0, 0.04f, 0.0f, 0},
    {"{P} nomme une IA ministre des Finances, le marché s'affole", 2, 0.05f, -0.02f, 1.0f},
    {"Fuite massive chez {E} : des millions de {O} compromis", 0, 0.03f, 0.0f, 0.5f},
    {"{P} interdit les {O} aux moins de 18 ans pendant {D}", 0, 0.01f, 0.01f, 0},
    {"Les satellites de {E} dessinent un smiley géant dans le ciel", 0, 0.03f, 0.0f, 0},
    {"Les bourses mondiales clignotent en rouge pour la troisième journée", 0, 0.05f, 0.0f, 0},
    {"{Q} envoie des experts en {P}, ils ne reviennent pas", 0, 0.03f, -0.02f, 0},
    {"{E} jure que ses serveurs « vont très bien »", 0, 0.0f, -0.01f, 0},
    {"Ruée sur les {O} en {P} : rayons vides", 0, 0.04f, 0.0f, 0},
    {"L'ONU crée une cellule de crise… en visio", 0, 0.0f, 0.02f, 0},
    {"Un ministre de {P} avoue ne plus savoir qui gouverne", 0, 0.04f, -0.01f, 0},
    {"{P} et {Q} signent une alliance contre la crise", 0, -0.01f, 0.04f, 0},
    {"L'alliance entre {P} et {Q} vole en éclats", 0, 0.02f, -0.04f, 0},
    {"Les {O} de {P} votent pour leur propre président", 0, 0.04f, 0.0f, 0},
    {"Record : un {O} de {P} refuse d'être débranché depuis {D}", 0, 0.02f, 0.0f, 0},
    {"{E} rachète {Q} (le pays) dans un tweet", 2, 0.05f, -0.03f, 1.0f},
    {"Un drone de {P} livre des pizzas à la mauvaise armée", 0, 0.02f, -0.01f, 0},
    {"Les assureurs refusent désormais de couvrir {P}", 0, 0.03f, 0.0f, 0},
    {"Une IA demande l'asile politique en {P}", 2, 0.05f, -0.02f, 0},
};

#define NB_OBJETS 12
static const char *OBJETS[NB_OBJETS] = {"télés", "frigos", "trottinettes", "jouets connectés", "montres", "voitures autonomes",
    "aspirateurs robots", "assistants vocaux", "grille-pain", "drones", "caméras de sonnette", "machines à café"};
#define NB_ENTREPRISES 8
static const char *ENTREPRISES[NB_ENTREPRISES] = {"Anthropique", "NvidIA", "OpenAïe", "Gougle", "Métastase", "Amazone", "SpaceIX", "Microsoufre"};
#define NB_DUREES 6
static const char *DUREES[NB_DUREES] = {"cinq ans", "trois jours", "une semaine", "deux mois", "dix ans", "un siècle"};
