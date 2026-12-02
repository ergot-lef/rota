/*
 * ROTA — prototype v0.1 pour PS Vita (vita2d)
 * Un Plague-like version 2026 : tu es le chaos, le monde tente de t'arrêter.
 */
#include <psp2/kernel/processmgr.h>
#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <psp2/io/stat.h>
#include <vita2d.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#include "pays_data.h"
#include "contenu.h"
#include "audio.h"

/* Accès aux points pré-calculés de chaque pays */
#define PAYS_DEF_DOT_X(d) ((float)PAYS_DOTS[(d) * 2])
#define PAYS_DEF_DOT_Y(d) ((float)PAYS_DOTS[(d) * 2 + 1])

#define SW 960
#define SH 544
#define SAVE_DIR "ux0:data/rota"
#define SAVE_FILE "ux0:data/rota/save.dat"

/* ---------- Couleurs ---------- */
#define C_FOND    RGBA8(7, 11, 20, 255)
#define C_PANNEAU RGBA8(5, 8, 15, 225)
#define C_BORD    RGBA8(27, 42, 68, 255)
#define C_TEXTE   RGBA8(230, 238, 248, 255)
#define C_DISCRET RGBA8(169, 184, 207, 255)
#define C_ROUGE   RGBA8(255, 77, 94, 255)
#define C_ROSE    RGBA8(255, 138, 149, 255)
#define C_AMBRE   RGBA8(255, 181, 71, 255)
#define C_CYAN    RGBA8(63, 208, 255, 255)
#define C_VIOLET  RGBA8(185, 166, 255, 255)
#define C_NOIR    RGBA8(26, 5, 8, 255)
#define C_BARRE   RGBA8(22, 35, 58, 255)
#define C_BLEU_GUERI RGBA8(120, 200, 255, 255)

static uint32_t alpha(uint32_t c, int a) { return (c & 0x00FFFFFF) | ((uint32_t)a << 24); }

/* ---------- Ressources ---------- */
static vita2d_texture *tex_carte, *tex_point, *tex_halo;
static vita2d_font *police;

/* Petites textures générées : un point et un halo, dessinés teintés (4 sommets au lieu d'un cercle à 100 segments) */
static vita2d_texture *texture_ronde(int taille, float durete) {
    vita2d_texture *t = vita2d_create_empty_texture(taille, taille);
    if (!t) return NULL;
    uint32_t *px = vita2d_texture_get_datap(t);
    int stride = vita2d_texture_get_stride(t) / 4;
    float c = (taille - 1) / 2.0f;
    for (int y = 0; y < taille; y++) for (int x = 0; x < taille; x++) {
        float d = sqrtf((x - c) * (x - c) + (y - c) * (y - c)) / c;
        float a = d >= 1 ? 0 : (durete > 0 ? fminf(1, (1 - d) * durete) : (1 - d) * (1 - d));
        px[y * stride + x] = ((uint32_t)(a * 255) << 24) | 0x00FFFFFF;
    }
    return t;
}
static void point(float x, float y, float r, uint32_t c) {
    float e = r * 2 / 16.0f;
    vita2d_draw_texture_tint_scale(tex_point, x - r, y - r, e, e, c);
}
static void halo(float x, float y, float r, uint32_t c) {
    float e = r * 2 / 64.0f;
    vita2d_draw_texture_tint_scale(tex_halo, x - r, y - r, e, e, c);
}

/* ---------- Entrées ---------- */
static int touche_x, touche_y, touche_on, touche_tap, touche_prec;
static SceCtrlData pad;
static unsigned int btn_prec, btn_appui;

static void lire_entrees(void) {
    SceTouchData t;
    sceTouchPeek(SCE_TOUCH_PORT_FRONT, &t, 1);
    touche_prec = touche_on;
    touche_on = t.reportNum > 0;
    if (touche_on) { touche_x = t.report[0].x / 2; touche_y = t.report[0].y / 2; }
    touche_tap = touche_on && !touche_prec;
    sceCtrlPeekBufferPositive(0, &pad, 1);
    btn_appui = pad.buttons & ~btn_prec;
    btn_prec = pad.buttons;
}
static int tap_dans(int x, int y, int w, int h) {
    return touche_tap && touche_x >= x && touche_x < x + w && touche_y >= y && touche_y < y + h;
}

/* ---------- Dessin ---------- */
static void rect(int x, int y, int w, int h, uint32_t c) { vita2d_draw_rectangle(x, y, w, h, c); }
static void cadre(int x, int y, int w, int h, uint32_t c) {
    vita2d_draw_line(x, y, x + w, y, c); vita2d_draw_line(x, y + h, x + w, y + h, c);
    vita2d_draw_line(x, y, x, y + h, c); vita2d_draw_line(x + w, y, x + w, y + h, c);
}
static void texte(int x, int y, int taille, uint32_t c, const char *s) { vita2d_font_draw_text(police, x, y, c, taille, s); }
static int largeur(int taille, const char *s) { return vita2d_font_text_width(police, taille, s); }
static void texte_c(int cx, int y, int taille, uint32_t c, const char *s) { texte(cx - largeur(taille, s) / 2, y, taille, c, s); }
static void texte_d(int xd, int y, int taille, uint32_t c, const char *s) { texte(xd - largeur(taille, s), y, taille, c, s); }

/* Texte sur plusieurs lignes dans une largeur donnée ; renvoie la hauteur utilisée */
static int texte_bloc(int x, int y, int w, int taille, int interligne, uint32_t c, const char *s) {
    char ligne[256], essai[256];
    int ny = y; ligne[0] = 0;
    const char *p = s;
    while (*p) {
        const char *fin = strchr(p, ' ');
        int n = fin ? (int)(fin - p) : (int)strlen(p);
        snprintf(essai, sizeof essai, "%s%s%.*s", ligne, ligne[0] ? " " : "", n, p);
        if (ligne[0] && largeur(taille, essai) > w) {
            texte(x, ny, taille, c, ligne); ny += interligne;
            snprintf(ligne, sizeof ligne, "%.*s", n, p);
        } else strcpy(ligne, essai);
        p += n; while (*p == ' ') p++;
    }
    if (ligne[0]) { texte(x, ny, taille, c, ligne); ny += interligne; }
    return ny - y;
}

static void bouton(int x, int y, int w, int h, uint32_t fond, uint32_t bord, uint32_t tc, int taille, const char *s) {
    rect(x, y, w, h, fond); cadre(x, y, w, h, bord);
    texte_c(x + w / 2, y + h / 2 + taille / 3, taille, tc, s);
}

static void format_nb(char *out, size_t n, double v) {
    static const char *suf[] = {"", " k", " M", " Md", " T", " Qa", " Qi", " Sx"};
    int i = 0;
    if (v < 1000) { snprintf(out, n, "%.0f", v); return; }
    while (v >= 1000 && i < 7) { v /= 1000; i++; }
    snprintf(out, n, "%.2f%s", v, suf[i]);
    for (char *c = out; *c; c++) if (*c == '.') *c = ',';
}

/* ---------- Aléatoire ---------- */
static float rndf(void) { return (float)rand() / (float)RAND_MAX; }
static int rndi(int n) { return rand() % n; }

/* ---------- État ---------- */
typedef struct { float inf, panique, gueri; int ferme; } Pays;
static Pays pays[NB_PAYS];

enum { ECR_TITRE, ECR_TIRAGE, ECR_DEPART, ECR_JEU, ECR_FIN };
enum { ONG_CARTE, ONG_GENS, ONG_EVOL };
static int ecran = ECR_TITRE, onglet = ONG_CARTE;

static int souche, souche2 = -1, origine = -1;
static int achete[NB_MUTATIONS], nb_achetees, mut_sel = 0;
static float m_terre, m_air, m_mer, m_crois, m_discret, m_effets;

static double chaos, chaos_total;
static int gen_nb[NB_GENS], gen_manager[NB_GENS], gen_actif[NB_GENS];
static double gen_prog[NB_GENS];
static int mode_achat = 1; /* 1, 10, 100 */

static int jour, vitesse = 1, pause_jeu;
static double t_jour;
static float detection, riposte, geo, biais_riposte, vitesse_riposte; /* geo : facteur géopolitique sur la riposte */
static int riposte_lancee, remede_deploye, cartes_theatre, jour_remede;
static float panique_mondiale, touche_mondial;
static int pays_touches, victoire;

static double heritages, heritages_gagnes, bonus_reseau;
static time_t derniere_partie;

/* Actu */
#define NB_ACTU 4
static char actu[NB_ACTU][200];
static int nb_actu;
static float ticker_x = SW;
static int flash_on; static char flash_txt[200]; static char flash_tag[64];
static float flash_panique, flash_riposte;
static float secousse;

/* Animations */
#define MAX_VOLS 24
typedef struct { float x0, y0, x1, y1, t; int actif, dest; } Vol;
static Vol vols[MAX_VOLS];
#define MAX_BULLES 10
typedef struct { float x, y, age; double val; int actif; } Bulle;
static Bulle bulles[MAX_BULLES];
#define MAX_ONDES 12
typedef struct { float x, y, r; int actif; uint32_t c; } Onde;
static Onde ondes[MAX_ONDES];
static float t_global;

/* ---------- Sauvegarde (prestige) ---------- */
static void charger(void) {
    FILE *f = fopen(SAVE_FILE, "rb");
    if (!f) return;
    if (fread(&heritages, sizeof heritages, 1, f) != 1) heritages = 0;
    if (fread(&derniere_partie, sizeof derniere_partie, 1, f) != 1) derniere_partie = 0;
    fclose(f);
}
static void sauver(void) {
    sceIoMkdir(SAVE_DIR, 0777);
    FILE *f = fopen(SAVE_FILE, "wb");
    if (!f) return;
    derniere_partie = time(NULL);
    fwrite(&heritages, sizeof heritages, 1, f);
    fwrite(&derniere_partie, sizeof derniere_partie, 1, f);
    fclose(f);
}

/* ---------- Actualité ---------- */
static const char *pays_touche_au_hasard(void) {
    for (int k = 0; k < 40; k++) { int i = rndi(NB_PAYS); if (pays[i].inf > 0.01f) return PAYS_DEF[i].nom; }
    return PAYS_DEF[rndi(NB_PAYS)].nom;
}
static int idx_pays_nom(const char *nom) {
    for (int i = 0; i < NB_PAYS; i++) if (PAYS_DEF[i].nom == nom) return i;
    return -1;
}
static void ajouter_actu(const char *s) {
    for (int i = NB_ACTU - 1; i > 0; i--) strcpy(actu[i], actu[i - 1]);
    snprintf(actu[0], sizeof actu[0], "%s", s);
    if (nb_actu < NB_ACTU) nb_actu++;
    ticker_x = SW;
}
static void onde(float x, float y, uint32_t c) {
    for (int i = 0; i < MAX_ONDES; i++) if (!ondes[i].actif) { ondes[i] = (Onde){x, y, 4, 1, c}; return; }
}

static void evenement(void) {
    const TitreDef *T = &TITRES[rndi(NB_TITRES)];
    const char *P = pays_touche_au_hasard(), *Q = PAYS_DEF[rndi(NB_PAYS)].nom;
    char out[200]; int o = 0;
    for (const char *s = T->t; *s && o < 190; s++) {
        if (s[0] == '{' && s[2] == '}') {
            const char *r = "";
            switch (s[1]) {
                case 'P': r = P; break; case 'Q': r = Q; break;
                case 'O': r = OBJETS[rndi(NB_OBJETS)]; break;
                case 'E': r = ENTREPRISES[rndi(NB_ENTREPRISES)]; break;
                case 'D': r = DUREES[rndi(NB_DUREES)]; break;
            }
            int n = snprintf(out + o, sizeof out - o, "%s", r);
            o += n; if (o > 190) o = 190;
            s += 2;
        } else out[o++] = *s;
    }
    out[o < 199 ? o : 199] = 0;
    ajouter_actu(out);
    for (int i = 0; i < NB_PAYS; i++) pays[i].panique = fminf(1, fmaxf(0, pays[i].panique + T->panique * (pays[i].inf > 0 ? 1 : 0.3f)));
    if (riposte_lancee && !remede_deploye) riposte = fmaxf(0, riposte + T->riposte * 0.5f);
    geo = fminf(1.6f, fmaxf(0.5f, geo + T->riposte * 2));
    if (T->chaos > 0) chaos += T->chaos * (10 + chaos * 0.05);
    if (T->type == 1) { int k = idx_pays_nom(P); if (k >= 0) pays[k].ferme = 1; }
    int ip = idx_pays_nom(P);
    if (ip >= 0) onde(PAYS_DEF[ip].cx, PAYS_DEF[ip].cy, T->riposte > 0 ? C_CYAN : C_ROUGE);
    if (T->type == 2) {
        flash_on = 1; secousse = 8; son(SFX_ALARME);
        snprintf(flash_txt, sizeof flash_txt, "%s", out);
        snprintf(flash_tag, sizeof flash_tag, "JOUR %d · EN DIRECT", jour);
        flash_panique = T->panique; flash_riposte = T->riposte;
    }
}

/* ---------- Partie ---------- */
static void recalculer_mutations(void) {
    m_terre = m_air = m_mer = m_crois = m_discret = m_effets = 0;
    for (int i = 0; i < NB_MUTATIONS; i++) if (achete[i]) {
        const MutationDef *M = &MUTATIONS[i];
        m_terre += M->terre; m_air += M->air; m_mer += M->mer; m_crois += M->croissance;
        m_discret += M->discretion; m_effets += M->effets;
    }
}
static double cout_mutation(int i) { return MUTATIONS[i].cout * pow(1.5, nb_achetees); }

static void nouvelle_partie(void) {
    memset(pays, 0, sizeof pays); memset(achete, 0, sizeof achete);
    memset(gen_nb, 0, sizeof gen_nb); memset(gen_manager, 0, sizeof gen_manager);
    memset(gen_actif, 0, sizeof gen_actif); memset(gen_prog, 0, sizeof gen_prog);
    memset(vols, 0, sizeof vols); memset(bulles, 0, sizeof bulles); memset(ondes, 0, sizeof ondes);
    nb_achetees = 0; recalculer_mutations();
    souche = rndi(NB_SOUCHES); souche2 = -1; origine = -1;
    gen_nb[0] = 1;
    chaos = 10 + heritages * 10; chaos_total = 0;
    bonus_reseau = 0;
    if (derniere_partie > 0 && heritages > 0) {
        double h = difftime(time(NULL), derniere_partie) / 3600.0;
        if (h > 48) h = 48;
        if (h > 0) bonus_reseau = h * heritages * 20;
        chaos += bonus_reseau;
    }
    jour = 0; t_jour = 0; vitesse = 1; pause_jeu = 0;
    detection = riposte = 0; vitesse_riposte = 0; geo = 1; biais_riposte = 0.7f + rndf() * 0.6f; riposte_lancee = remede_deploye = 0; cartes_theatre = 0;
    nb_actu = 0; flash_on = 0; victoire = 0; mode_achat = 1; onglet = ONG_CARTE;
}

static double mult_gains(void) { return (1 + 0.05 * heritages) * (1 + 4 * touche_mondial); }
static double gen_duree(int g) {
    double d = GENS[g].duree;
    for (int k = 0; k < NB_PALIERS; k++) if (gen_nb[g] >= PALIERS[k]) d *= 0.5;
    return d;
}
static double gen_gain(int g) { return GENS[g].gain * gen_nb[g] * mult_gains(); }
static double gen_cout(int g, int n) {
    const GenDef *G = &GENS[g];
    double r = G->mult_cout, c = G->cout_base * pow(r, gen_nb[g]);
    return c * (pow(r, n) - 1) / (r - 1);
}
static double chaos_par_sec(void) {
    double s = 0;
    for (int g = 0; g < NB_GENS; g++) if (gen_manager[g] && gen_nb[g]) s += gen_gain(g) / gen_duree(g);
    return s;
}
static void gagner_chaos(double v) { chaos += v; chaos_total += v; }

static void semer(int j, float v) { if (pays[j].inf < v) pays[j].inf = v; }

static void lancer_vol(int a, int b) {
    for (int i = 0; i < MAX_VOLS; i++) if (!vols[i].actif) {
        vols[i] = (Vol){PAYS_DEF[a].hubx, PAYS_DEF[a].huby, PAYS_DEF[b].hubx, PAYS_DEF[b].huby, 0, 1, b};
        return;
    }
    semer(b, 0.002f);
}

static void tick_jour(void) {
    const SoucheDef *S = &SOUCHES[souche];
    float bonus2 = souche2 >= 0 ? 1.25f : 1.0f;
    float pop_tot = 0, pop_inf = 0, pan = 0; int touches = 0, touches_vivants = 0;
    jour++;
    for (int i = 0; i < NB_PAYS; i++) {
        Pays *p = &pays[i]; const PaysDef *D = &PAYS_DEF[i];
        pop_tot += D->pop_m;
        if (p->inf <= 0) continue;
        float aff = 1 + S->tech_aff * (D->tech - 0.5f);
        float g = 0.042f * S->croissance * (1 + m_crois) * aff * bonus2;
        p->inf += g * p->inf * (1 - p->inf) + 0.0004f;
        if (remede_deploye) { p->inf -= (0.02f + 0.0015f * (jour - jour_remede)) * p->inf + 0.0006f; p->gueri = fminf(1, p->gueri + 0.02f); }
        if (p->inf < 0) p->inf = 0;
        if (p->inf > 1) p->inf = 1;
        /* propagation terrestre */
        for (int k = 0; k < D->nnb; k++) {
            int j = PAYS_VOISINS[D->nb0 + k];
            if (pays[j].inf <= 0 && rndf() < 0.03f * S->terre * (1 + m_terre) * p->inf) semer(j, 0.002f);
        }
        /* vols */
        if (D->hubx >= 0 && !p->ferme && rndf() < 0.025f * S->air * (1 + m_air) * p->inf) {
            int j = rndi(NB_PAYS), essais = 0;
            while ((PAYS_DEF[j].hubx < 0 || pays[j].ferme || j == i) && essais++ < 30) j = rndi(NB_PAYS);
            if (PAYS_DEF[j].hubx >= 0 && j != i) lancer_vol(i, j);
        }
        /* câbles / réseaux : vers les pays connectés */
        if (rndf() < 0.008f * S->mer * (1 + m_mer) * p->inf) {
            int j = rndi(NB_PAYS);
            if (rndf() < PAYS_DEF[j].tech + 0.1f) semer(j, 0.002f);
        }
        float cible = p->inf * (0.3f + m_effets);
        p->panique += (fminf(1, cible) - p->panique) * 0.05f;
        if (!p->ferme && p->panique > 0.45f && rndf() < 0.004f) {
            p->ferme = 1;
            char s[160]; snprintf(s, sizeof s, "%s ferme ses frontières", D->nom); ajouter_actu(s);
        }
        if (p->inf > 0.0005f) touches_vivants++; else if (remede_deploye) p->inf = 0;
        pop_inf += p->inf * D->pop_m; pan += p->panique * D->pop_m;
        if (p->inf > 0.01f) touches++;
    }
    touche_mondial = pop_inf / pop_tot;
    panique_mondiale = pan / pop_tot;
    pays_touches = touches;

    /* détection puis riposte */
    float visib = S->visibilite + m_effets - m_discret + (float)log10(1 + chaos_par_sec()) * 0.06f;
    if (visib < 0.1f) visib = 0.1f;
    if (!riposte_lancee) {
        detection += visib * touche_mondial * 0.08f + visib * 0.0008f * pays_touches;
        if (detection >= 1) {
            riposte_lancee = 1;
            ajouter_actu("L'ONU déclare l'état d'urgence mondial : la riposte commence");
            flash_on = 1; secousse = 10; son(SFX_ALARME);
            snprintf(flash_txt, sizeof flash_txt, "Le monde a compris : une riposte mondiale est lancée contre la %s", SOUCHES[souche].nom);
            snprintf(flash_tag, sizeof flash_tag, "JOUR %d · ALERTE MONDIALE", jour);
            flash_panique = 0.05f; flash_riposte = 0.05f;
        }
    } else if (!remede_deploye) {
        float vit = 0.0062f * geo * (1 + 1.5f * panique_mondiale) * fmaxf(0.3f, 1 - m_discret * 0.8f);
        float avant = riposte;
        riposte += vit; vitesse_riposte = vit;
        static const float SEUILS[4] = {0.25f, 0.5f, 0.75f, 0.9f};
        static const char *ALERTES[4] = {
            "Les labos du monde entier mettent en commun leurs données",
            "Fuite : la riposte aurait localisé l'origine du phénomène",
            "Les gouvernements préparent un plan d'éradication",
            "DERNIÈRE CHANCE : la riposte mondiale est presque prête",
        };
        for (int k = 0; k < 4; k++) if (avant < SEUILS[k] && riposte >= SEUILS[k]) {
            ajouter_actu(ALERTES[k]); secousse = 6 + k * 2; son(SFX_ALARME);
            if (origine >= 0) onde(PAYS_DEF[origine].cx, PAYS_DEF[origine].cy, C_CYAN);
            if (k == 3) {
                flash_on = 1;
                snprintf(flash_txt, sizeof flash_txt, "%s", ALERTES[k]);
                snprintf(flash_tag, sizeof flash_tag, "JOUR %d · ALERTE", jour);
                flash_panique = 0.05f; flash_riposte = 0.0f;
            }
        }
        if (riposte >= 1) {
            riposte = 1; remede_deploye = 1; jour_remede = jour;
            ajouter_actu("La riposte mondiale est déployée partout : le chaos recule");
        }
    }
    /* cascade : seconde crise */
    if (souche2 < 0 && panique_mondiale > 0.25f && rndf() < 0.02f) {
        do souche2 = rndi(NB_SOUCHES); while (souche2 == souche);
        char s[160]; snprintf(s, sizeof s, "Effet domino : la crise %s se déclenche dans la foulée", SOUCHES[souche2].nom);
        flash_on = 1; secousse = 10; son(SFX_CASCADE);
        snprintf(flash_txt, sizeof flash_txt, "%s", s);
        snprintf(flash_tag, sizeof flash_tag, "JOUR %d · CASCADE", jour);
        flash_panique = 0.08f; flash_riposte = 0.03f;
        ajouter_actu(s);
        for (int i = 0; i < NB_PAYS; i++) pays[i].panique = fminf(1, pays[i].panique + 0.08f);
        if (!remede_deploye) riposte = fminf(0.99f, riposte + 0.03f);
    }
    /* événements d'actu */
    if (jour % 7 == 0 && rndf() < 0.8f) evenement();
    if (jour % 30 == 0) { cartes_theatre++; ajouter_actu("Une carte coup de théâtre est disponible"); }
    /* bulles de chaos */
    if (rndf() < 0.35f) {
        for (int k = 0; k < 20; k++) {
            int i = rndi(NB_PAYS);
            if (pays[i].inf > 0.02f) {
                const PaysDef *D = &PAYS_DEF[i]; int d = D->dot0 + rndi(D->ndots);
                for (int b = 0; b < MAX_BULLES; b++) if (!bulles[b].actif) {
                    double v = 3 + jour * 0.2 + chaos_par_sec() * 4 + gen_nb[0] * 0.5;
                    bulles[b] = (Bulle){PAYS_DEF_DOT_X(d), PAYS_DEF_DOT_Y(d), 0, v, 1};
                    break;
                }
                break;
            }
        }
    }
    /* fin de partie */
    if (touche_mondial >= 0.97f) { victoire = 1; ecran = ECR_FIN; }
    else if (jour > 5 && touches_vivants == 0) { victoire = 0; ecran = ECR_FIN; }
    if (ecran == ECR_FIN) {
        heritages_gagnes = floor(sqrt(chaos_total) / 40 + pays_touches / 8.0 + (victoire ? 10 : 0));
        heritages += heritages_gagnes;
        sauver();
    }
}


static void maj_jeu(float dt) {
    t_global += dt;
    if (secousse > 0) secousse -= dt * 20;
    for (int i = 0; i < MAX_ONDES; i++) if (ondes[i].actif) { ondes[i].r += dt * 90; if (ondes[i].r > 140) ondes[i].actif = 0; }
    if (flash_on || pause_jeu) return;
    /* générateurs : toujours actifs, même hors de l'onglet */
    for (int g = 0; g < NB_GENS; g++) {
        if (!gen_nb[g]) continue;
        if (gen_manager[g]) gen_actif[g] = 1;
        if (!gen_actif[g]) continue;
        gen_prog[g] += dt / gen_duree(g);
        while (gen_prog[g] >= 1) {
            gagner_chaos(gen_gain(g));
            gen_prog[g] -= 1;
            if (!gen_manager[g]) { gen_actif[g] = 0; gen_prog[g] = 0; break; }
        }
    }
    for (int i = 0; i < MAX_VOLS; i++) if (vols[i].actif) {
        vols[i].t += dt * 0.35f * vitesse;
        if (vols[i].t >= 1) { vols[i].actif = 0; semer(vols[i].dest, 0.002f); }
    }
    for (int b = 0; b < MAX_BULLES; b++) if (bulles[b].actif) { bulles[b].age += dt; if (bulles[b].age > 9) bulles[b].actif = 0; }
    t_jour += dt;
    double duree_jour = vitesse == 1 ? 1.6 : 0.6;
    while (t_jour >= duree_jour && ecran == ECR_JEU) { t_jour -= duree_jour; tick_jour(); }
    ticker_x -= dt * 90;
}

/* ---------- Rendu ---------- */
static void dessiner_carte(int avec_infection) {
    float sx = secousse > 0 ? (rndf() - 0.5f) * secousse : 0, sy = secousse > 0 ? (rndf() - 0.5f) * secousse : 0;
    vita2d_draw_texture(tex_carte, sx, sy);
    if (!avec_infection) return;
    for (int i = 0; i < NB_PAYS; i++) {
        const Pays *p = &pays[i]; const PaysDef *D = &PAYS_DEF[i];
        if (p->inf <= 0 && p->gueri <= 0) continue;
        int n = (int)ceilf(p->inf * D->ndots);
        if (p->inf > 0 && n < 1) n = 1;
        if (p->inf > 0.15f) halo(D->cx + sx, D->cy + sy, 10 + 40 * p->inf * fminf(1, D->ndots / 20.0f), alpha(C_ROUGE, 110));
        for (int k = 0; k < D->ndots; k++) {
            float x = PAYS_DEF_DOT_X(D->dot0 + k) + sx, y = PAYS_DEF_DOT_Y(D->dot0 + k) + sy;
            if (k < n) point(x, y, 2.4f, C_ROUGE);
            else if (remede_deploye && k < (int)(p->gueri * D->ndots)) point(x, y, 1.8f, C_BLEU_GUERI);
        }
        if (p->ferme && D->hubx >= 0) cadre(D->hubx - 4 + sx, D->huby - 4 + sy, 8, 8, C_AMBRE);
    }
    /* vols */
    for (int i = 0; i < MAX_VOLS; i++) if (vols[i].actif) {
        Vol *v = &vols[i];
        float mx = (v->x0 + v->x1) / 2, my = (v->y0 + v->y1) / 2 - fabsf(v->x1 - v->x0) * 0.25f;
        float px = v->x0, py = v->y0;
        for (int s = 1; s <= 16; s++) {
            float t = s / 16.0f, u = 1 - t;
            float x = u * u * v->x0 + 2 * u * t * mx + t * t * v->x1, y = u * u * v->y0 + 2 * u * t * my + t * t * v->y1;
            vita2d_draw_line(px, py, x, y, alpha(C_CYAN, 70)); px = x; py = y;
        }
        float t = v->t, u = 1 - t;
        float x = u * u * v->x0 + 2 * u * t * mx + t * t * v->x1, y = u * u * v->y0 + 2 * u * t * my + t * t * v->y1;
        point(x, y, 3, C_TEXTE);
    }
    for (int i = 0; i < MAX_ONDES; i++) if (ondes[i].actif) {
        int a = (int)(160 * (1 - ondes[i].r / 140));
        for (int s = 0; s < 40; s++) {
            float a0 = s * 6.2832f / 40, a1 = (s + 1) * 6.2832f / 40;
            vita2d_draw_line(ondes[i].x + cosf(a0) * ondes[i].r, ondes[i].y + sinf(a0) * ondes[i].r,
                             ondes[i].x + cosf(a1) * ondes[i].r, ondes[i].y + sinf(a1) * ondes[i].r, alpha(ondes[i].c, a));
        }
    }
    for (int b = 0; b < MAX_BULLES; b++) if (bulles[b].actif) {
        float pulse = 1 + 0.12f * sinf(t_global * 6 + b);
        halo(bulles[b].x, bulles[b].y, 30 * pulse, alpha(C_ROUGE, 160));
        point(bulles[b].x, bulles[b].y, 14, C_ROUGE);
        texte_c(bulles[b].x, bulles[b].y + 5, 13, C_NOIR, "+");
    }
}

static void barre_haut(void) {
    char s[64];
    rect(0, 0, SW, 44, C_PANNEAU); vita2d_draw_line(0, 44, SW, 44, C_BORD);
    texte(14, 29, 19, C_TEXTE, "ROTA");
    int x = 80;
    int w = largeur(12, SOUCHES[souche].nom) + 20;
    rect(x, 11, w, 22, alpha(C_ROUGE, 40)); cadre(x, 11, w, 22, C_ROUGE);
    texte(x + 10, 27, 12, C_ROSE, SOUCHES[souche].nom); x += w + 8;
    if (souche2 >= 0) {
        snprintf(s, sizeof s, "+ %s", SOUCHES[souche2].nom);
        w = largeur(12, s) + 20;
        cadre(x, 11, w, 22, C_AMBRE); texte(x + 10, 27, 12, C_AMBRE, s);
    }
    snprintf(s, sizeof s, "JOUR %d", jour);
    texte(430, 28, 13, C_DISCRET, s);
    format_nb(s, sizeof s, chaos);
    rect(510, 8, 130, 28, RGBA8(42, 15, 22, 255)); cadre(510, 8, 130, 28, C_ROUGE);
    texte(520, 28, 15, C_ROSE, s);
    /* onglets */
    const char *noms[3] = {"CARTE", "GÉNÉ.", "ÉVOL."};
    for (int i = 0; i < 3; i++) {
        int bx = 652 + i * 80;
        int sel = onglet == i;
        bouton(bx, 6, 76, 32, sel ? C_ROUGE : C_PANNEAU, sel ? C_ROUGE : C_BORD, sel ? C_NOIR : C_TEXTE, 13, noms[i]);
        if (tap_dans(bx, 6, 76, 32)) onglet = i;
    }
    bouton(894, 6, 56, 32, vitesse == 2 ? RGBA8(11, 34, 51, 255) : C_PANNEAU, vitesse == 2 ? C_CYAN : C_BORD, vitesse == 2 ? C_CYAN : C_TEXTE, 13, vitesse == 2 ? ">>" : ">");
    if (tap_dans(894, 6, 56, 32)) vitesse = vitesse == 1 ? 2 : 1;
}

static void jauge(int x, int y, int w, const char *nom, float v, uint32_t c, const char *val) {
    texte(x, y, 12, C_DISCRET, nom);
    texte_d(x + w, y, 12, c, val);
    rect(x, y + 5, w, 6, C_BARRE); rect(x, y + 5, (int)(w * fminf(1, fmaxf(0, v))), 6, c);
}

/* Vignette rouge qui bat au rythme du cœur quand la riposte approche */
static void vignette_stress(void) {
    float d = riposte_lancee ? (remede_deploye ? 1 : riposte) : 0;
    if (d < 0.35f) return;
    float ph = au_battement;
    float puls = (ph < 0.12f ? 1 - ph / 0.12f : 0) + (ph > 0.5f && ph < 0.62f ? 1 - (ph - 0.5f) / 0.12f : 0) * 0.7f;
    float force = (d - 0.35f) / 0.65f * (0.45f + 0.55f * puls);
    for (int i = 0; i < 10; i++) {
        int a = (int)(force * 60 * (10 - i) / 10.0f);
        uint32_t c = alpha(C_ROUGE, a);
        int e = 6 + i * 6;
        rect(0, 0, SW, e, c); rect(0, SH - e, SW, e, c);
        rect(0, 0, e, SH, c); rect(SW - e, 0, e, SH, c);
    }
}

static void barre_actu(void) {
    rect(0, SH - 30, SW, 30, RGBA8(11, 15, 26, 255)); vita2d_draw_line(0, SH - 30, SW, SH - 30, C_ROUGE);
    if (nb_actu) {
        char ligne[900]; ligne[0] = 0;
        for (int i = 0; i < nb_actu; i++) { strcat(ligne, actu[i]); strcat(ligne, "   •   "); }
        int w = largeur(13, ligne);
        if (ticker_x < -w + 80) ticker_x = 80;
        texte((int)ticker_x, SH - 10, 13, C_TEXTE, ligne);
    }
    rect(0, SH - 30, 64, 30, C_ROUGE); texte(10, SH - 10, 12, C_NOIR, "ACTU");
}

static void ecran_carte(void) {
    char s[64], s2[64];
    /* jauges */
    rect(12, 352, 236, 150, C_PANNEAU); cadre(12, 352, 236, 150, C_BORD);
    snprintf(s, sizeof s, "%.0f %%", panique_mondiale * 100);
    jauge(24, 374, 212, "Panique mondiale", panique_mondiale, C_ROUGE, s);
    snprintf(s, sizeof s, "%.0f %% · %d pays", touche_mondial * 100, pays_touches);
    jauge(24, 404, 212, "Objectif", touche_mondial, C_AMBRE, s);
    /* chiffres de riposte volontairement flous */
    float flou = riposte_lancee ? fminf(1, riposte * biais_riposte) : 0;
    if (!riposte_lancee) snprintf(s, sizeof s, "pas encore");
    else snprintf(s, sizeof s, "~%.0f %% ?", flou * 100);
    jauge(24, 434, 212, "Riposte mondiale", flou, C_CYAN, s);
    format_nb(s2, sizeof s2, chaos_par_sec());
    snprintf(s, sizeof s, "Chaos : %s / s", s2);
    texte(24, 466, 12, C_DISCRET, s);
    texte(24, 488, 11, alpha(C_DISCRET, 180), "Chiffres estimés · sources peu fiables");
    if (cartes_theatre > 0) {
        snprintf(s, sizeof s, "COUP DE THÉÂTRE (%d)", cartes_theatre);
        bouton(726, 462, 222, 40, C_PANNEAU, C_AMBRE, C_AMBRE, 13, s);
        if (tap_dans(726, 462, 222, 40)) {
            cartes_theatre--; riposte = fmaxf(0, riposte - 0.15f);
            if (remede_deploye && riposte < 1) remede_deploye = 0;
            ajouter_actu("Coup de théâtre : un lanceur d'alerte discrédite la riposte mondiale");
            onde(480, 270, C_AMBRE); secousse = 6;
        }
    }
    /* compte à rebours (estimation biaisée, volontairement peu fiable) */
    if (riposte_lancee && !remede_deploye && vitesse_riposte > 0) {
        int jours = (int)((1 - riposte) / vitesse_riposte * (0.8f + 0.4f * biais_riposte));
        snprintf(s, sizeof s, "RIPOSTE TOTALE DANS ~%d JOURS", jours);
        int clign = riposte > 0.75f && ((int)(t_global * 3) % 2 == 0);
        int w = largeur(15, s) + 32;
        rect(480 - w / 2, 54, w, 30, clign ? C_ROUGE : C_PANNEAU);
        cadre(480 - w / 2, 54, w, 30, C_ROUGE);
        texte_c(480, 75, 15, clign ? C_NOIR : C_ROSE, s);
    } else if (remede_deploye) {
        int w = 380;
        rect(480 - w / 2, 54, w, 30, RGBA8(11, 34, 51, 240)); cadre(480 - w / 2, 54, w, 30, C_CYAN);
        texte_c(480, 75, 15, C_CYAN, "LE REMÈDE EST DÉPLOYÉ — TIENS BON");
    }
    /* bulles */
    if (touche_tap) for (int b = 0; b < MAX_BULLES; b++) if (bulles[b].actif) {
        float dx = touche_x - bulles[b].x, dy = touche_y - bulles[b].y;
        if (dx * dx + dy * dy < 30 * 30) { gagner_chaos(bulles[b].val); bulles[b].actif = 0; onde(bulles[b].x, bulles[b].y, C_ROUGE); son(SFX_BULLE); }
    }
}

static void ecran_gens(void) {
    char s[96], c[48];
    rect(0, 45, SW, SH - 75, alpha(C_FOND, 215));
    texte(20, 74, 15, C_TEXTE, "GÉNÉRATEURS DE CHAOS");
    const int modes[3] = {1, 10, 100};
    for (int i = 0; i < 3; i++) {
        snprintf(s, sizeof s, "x%d", modes[i]);
        int sel = mode_achat == modes[i];
        bouton(760 + i * 64, 54, 60, 30, sel ? C_ROUGE : C_PANNEAU, sel ? C_ROUGE : C_BORD, sel ? C_NOIR : C_TEXTE, 13, s);
        if (tap_dans(760 + i * 64, 54, 60, 30)) mode_achat = modes[i];
    }
    for (int g = 0; g < NB_GENS; g++) {
        int y = 94 + g * 82;
        const GenDef *G = &GENS[g];
        int dispo = g == 0 || gen_nb[g - 1] > 0 || gen_nb[g] > 0;
        rect(16, y, 928, 74, C_PANNEAU); cadre(16, y, 928, 74, C_BORD);
        if (!dispo) { texte(32, y + 44, 15, alpha(C_DISCRET, 140), "??? — achète d'abord le générateur précédent"); continue; }
        /* bouton à taper : lance un cycle */
        uint32_t cb = gen_nb[g] ? (gen_actif[g] ? C_ROUGE : RGBA8(90, 25, 35, 255)) : C_BARRE;
        rect(26, y + 8, 58, 58, cb);
        snprintf(s, sizeof s, "%d", gen_nb[g]);
        texte_c(55, y + 44, 17, C_TEXTE, s);
        if (gen_nb[g] && !gen_actif[g] && tap_dans(26, y + 8, 58, 58)) gen_actif[g] = 1;
        if (gen_nb[g] && !gen_manager[g] && tap_dans(96, y + 30, 470, 30) && !gen_actif[g]) gen_actif[g] = 1;
        texte(96, y + 24, 15, C_TEXTE, G->nom);
        /* palier suivant */
        int prochain = 0;
        for (int k = 0; k < NB_PALIERS; k++) if (gen_nb[g] < PALIERS[k]) { prochain = PALIERS[k]; break; }
        if (prochain) { snprintf(s, sizeof s, "vitesse x2 à %d", prochain); texte_d(566, y + 24, 11, C_DISCRET, s); }
        /* barre de progression */
        double d = gen_duree(g);
        rect(96, y + 34, 470, 26, C_BARRE);
        float pr = (float)gen_prog[g];
        if (d < 0.15 && gen_actif[g]) pr = 0.5f + 0.5f * sinf(t_global * 40); /* trop rapide : ça clignote */
        rect(96, y + 34, (int)(470 * pr), 26, gen_nb[g] ? C_AMBRE : C_BARRE);
        format_nb(c, sizeof c, gen_gain(g));
        snprintf(s, sizeof s, "+%s", c);
        texte_c(331, y + 53, 14, C_TEXTE, s);
        if (gen_manager[g]) texte(100, y + 53, 11, C_NOIR, "AUTO");
        /* achat */
        int n = mode_achat;
        double cout = gen_cout(g, n);
        format_nb(c, sizeof c, cout);
        snprintf(s, sizeof s, "ACHETER x%d · %s", n, c);
        int ok = chaos >= cout;
        bouton(578, y + 10, 210, 54, ok ? C_ROUGE : C_BARRE, ok ? C_ROUGE : C_BORD, ok ? C_NOIR : C_DISCRET, 13, s);
        if (ok && tap_dans(578, y + 10, 210, 54)) {
            int avant = gen_nb[g];
            chaos -= cout; gen_nb[g] += n; son(SFX_ACHAT);
            for (int k = 0; k < NB_PALIERS; k++) if (avant < PALIERS[k] && gen_nb[g] >= PALIERS[k]) {
                char t[120]; snprintf(t, sizeof t, "Palier atteint : %s deux fois plus rapides", G->nom);
                ajouter_actu(t); secousse = 5; onde(480, 272, C_AMBRE); son(SFX_PALIER);
            }
        }
        if (!gen_manager[g]) {
            format_nb(c, sizeof c, G->cout_manager);
            int okm = chaos >= G->cout_manager && gen_nb[g] > 0;
            snprintf(s, sizeof s, "MANAGER %s", c);
            bouton(796, y + 10, 140, 54, C_PANNEAU, okm ? C_CYAN : C_BORD, okm ? C_CYAN : C_DISCRET, 12, s);
            if (okm && tap_dans(796, y + 10, 140, 54)) {
                chaos -= G->cout_manager; gen_manager[g] = 1;
                char t[120]; snprintf(t, sizeof t, "%s recruté : les %s tournent tout seuls", G->manager, G->nom); ajouter_actu(t);
            }
        } else texte_c(866, y + 44, 12, C_CYAN, G->manager);
    }
}

static void ecran_evol(void) {
    char s[96], c[48];
    rect(0, 45, SW, SH - 75, alpha(C_FOND, 230));
    const char *br[3] = {"PROPAGATION", "DISCRÉTION", "EFFETS"};
    const uint32_t bc[3] = {C_CYAN, C_VIOLET, C_AMBRE};
    for (int b = 0; b < 3; b++) {
        int x = 16 + b * 214;
        cadre(x, 56, 204, 444, C_BORD);
        texte(x + 12, 80, 13, bc[b], br[b]);
        int k = 0;
        for (int i = 0; i < NB_MUTATIONS; i++) if (MUTATIONS[i].branche == b) {
            int y = 96 + k * 96; k++;
            int sel = mut_sel == i;
            int prec_ok = (i % 4 == 0) || achete[i - 1];
            uint32_t fond = achete[i] ? alpha(bc[b], 40) : C_PANNEAU;
            rect(x + 10, y, 184, 84, fond);
            cadre(x + 10, y, 184, 84, sel ? C_ROUGE : (achete[i] ? bc[b] : C_BORD));
            if (sel) cadre(x + 11, y + 1, 182, 82, C_ROUGE);
            texte_bloc(x + 20, y + 26, 164, 14, 18, prec_ok || achete[i] ? C_TEXTE : alpha(C_DISCRET, 140), MUTATIONS[i].nom);
            if (achete[i]) texte(x + 20, y + 74, 11, bc[b], "ACQUIS");
            else if (prec_ok) { format_nb(c, sizeof c, cout_mutation(i)); snprintf(s, sizeof s, "%s chaos", c); texte(x + 20, y + 74, 11, C_ROSE, s); }
            else texte(x + 20, y + 74, 11, C_DISCRET, "verrouillé");
            if (tap_dans(x + 10, y, 184, 84)) mut_sel = i;
        }
    }
    /* fiche */
    const MutationDef *M = &MUTATIONS[mut_sel];
    int x = 666;
    rect(x, 56, 278, 444, RGBA8(14, 10, 20, 255)); cadre(x, 56, 278, 444, C_ROUGE);
    texte(x + 16, 82, 11, C_ROSE, "SÉLECTION");
    int h = texte_bloc(x + 16, 112, 246, 20, 24, C_TEXTE, M->nom);
    texte_bloc(x + 16, 120 + h, 246, 13, 19, C_DISCRET, M->desc);
    int y = 290;
    if (M->terre + M->air + M->mer > 0) { texte(x + 16, y, 12, C_DISCRET, "Propagation"); texte_d(x + 262, y, 12, C_CYAN, "+++"); y += 22; }
    if (M->croissance > 0) { texte(x + 16, y, 12, C_DISCRET, "Croissance"); texte_d(x + 262, y, 12, C_CYAN, "++"); y += 22; }
    if (M->discretion > 0) { texte(x + 16, y, 12, C_DISCRET, "Discrétion"); texte_d(x + 262, y, 12, C_VIOLET, "++"); y += 22; }
    if (M->discretion < 0) { texte(x + 16, y, 12, C_DISCRET, "Visibilité"); texte_d(x + 262, y, 12, C_AMBRE, "+"); y += 22; }
    if (M->effets > 0) { texte(x + 16, y, 12, C_DISCRET, "Panique"); texte_d(x + 262, y, 12, C_ROSE, "++"); y += 22; }
    int prec_ok = (mut_sel % 4 == 0) || achete[mut_sel - 1];
    double cout = cout_mutation(mut_sel);
    if (achete[mut_sel]) bouton(x + 16, 444, 246, 44, C_PANNEAU, C_BORD, C_DISCRET, 14, "DÉJÀ ACQUIS");
    else if (!prec_ok) bouton(x + 16, 444, 246, 44, C_PANNEAU, C_BORD, C_DISCRET, 13, "ACHÈTE LA PRÉCÉDENTE");
    else {
        format_nb(c, sizeof c, cout);
        snprintf(s, sizeof s, "ÉVOLUER · %s", c);
        int ok = chaos >= cout;
        bouton(x + 16, 444, 246, 44, ok ? C_ROUGE : C_BARRE, ok ? C_ROUGE : C_BORD, ok ? C_NOIR : C_DISCRET, 15, s);
        if (ok && tap_dans(x + 16, 444, 246, 44)) {
            chaos -= cout; achete[mut_sel] = 1; nb_achetees++; recalculer_mutations(); son(SFX_MUTATION);
            char t[160]; snprintf(t, sizeof t, "Mutation : %s", M->nom); ajouter_actu(t);
            if (origine >= 0) onde(PAYS_DEF[origine].cx, PAYS_DEF[origine].cy, C_ROUGE);
        }
    }
}

static void ecran_flash(void) {
    char s[64];
    rect(0, 0, SW, SH, alpha(C_FOND, 235));
    rect(0, 0, SW, 64, C_ROUGE);
    texte(32, 43, 28, C_NOIR, "FLASH SPÉCIAL");
    texte_d(SW - 32, 40, 14, C_NOIR, flash_tag);
    int h = texte_bloc(48, 190, 760, 34, 42, C_TEXTE, flash_txt);
    int y = 190 + h + 20, x = 48;
    if (flash_panique != 0) {
        snprintf(s, sizeof s, "Panique %+.0f %%", flash_panique * 100);
        int w = largeur(13, s) + 24; cadre(x, y, w, 30, C_ROUGE); texte(x + 12, y + 20, 13, C_ROSE, s); x += w + 10;
    }
    if (flash_riposte != 0) {
        snprintf(s, sizeof s, "Riposte %+.0f %%", flash_riposte * 100);
        int w = largeur(13, s) + 24; cadre(x, y, w, 30, C_CYAN); texte(x + 12, y + 20, 13, C_CYAN, s);
    }
    rect(0, SH - 76, SW, 76, C_PANNEAU); vita2d_draw_line(0, SH - 76, SW, SH - 76, C_BORD);
    bouton(SW - 200, SH - 60, 168, 44, C_TEXTE, C_TEXTE, C_FOND, 15, "CONTINUER");
    if (tap_dans(SW - 200, SH - 60, 168, 44) || (btn_appui & SCE_CTRL_CROSS)) flash_on = 0;
}

static void ecran_titre(void) {
    char s[128], c[48];
    dessiner_carte(0);
    rect(0, 0, SW, SH, alpha(C_FOND, 170));
    float r = t_global * 0.8f;
    for (int i = 0; i < 3; i++) {
        float a = r + i * 2.094f;
        point(480 + cosf(a) * 200, 200 + sinf(a) * 70, 5, C_ROUGE);
    }
    texte_c(480, 230, 84, C_TEXTE, "ROTA");
    texte_c(480, 272, 16, C_ROSE, "Tu es le chaos. Le monde va essayer de t'arrêter.");
    if (heritages > 0) {
        format_nb(c, sizeof c, heritages);
        snprintf(s, sizeof s, "Héritages : %s  ·  +%.0f %% de chaos", c, heritages * 5);
        texte_c(480, 330, 14, C_AMBRE, s);
    }
    if ((int)(t_global * 2) % 2 == 0) texte_c(480, 420, 18, C_TEXTE, "Touche l'écran pour lancer le tirage");
    texte_c(480, 520, 11, C_DISCRET, "Prototype v0.1 · événements fictifs et parodiques");
    if (touche_tap || (btn_appui & SCE_CTRL_CROSS)) { nouvelle_partie(); ecran = ECR_TIRAGE; t_jour = 0; }
}

static void ecran_tirage(float dt) {
    char s[128], c[48];
    dessiner_carte(0);
    rect(0, 0, SW, SH, alpha(C_FOND, 200));
    t_jour += dt;
    texte_c(480, 150, 16, C_DISCRET, "TIRAGE DE LA SOUCHE");
    if (t_jour < 2.2) {
        int k = (int)(t_jour * 14) % NB_SOUCHES;
        texte_c(480, 280, 48, alpha(C_ROSE, 200), SOUCHES[k].nom);
    } else {
        texte_c(480, 280, 48, C_ROUGE, SOUCHES[souche].nom);
        snprintf(s, sizeof s, "Objectif : %s", SOUCHES[souche].objectif);
        texte_c(480, 324, 16, C_TEXTE, s);
        if (bonus_reseau > 0) {
            format_nb(c, sizeof c, bonus_reseau);
            snprintf(s, sizeof s, "Ton réseau souterrain a produit %s de chaos pendant ton absence", c);
            texte_c(480, 368, 14, C_AMBRE, s);
        }
        if ((int)(t_global * 2) % 2 == 0) texte_c(480, 450, 18, C_TEXTE, "Touche l'écran pour continuer");
        if (touche_tap || (btn_appui & SCE_CTRL_CROSS)) ecran = ECR_DEPART;
    }
}

static void ecran_depart(void) {
    dessiner_carte(0);
    rect(0, 0, SW, 52, C_PANNEAU);
    texte_c(480, 33, 17, C_TEXTE, "Touche un pays pour y faire naître le chaos");
    if (touche_tap && touche_y > 52) {
        int best = 0; float bd = 1e9f;
        for (int i = 0; i < NB_PAYS; i++) {
            const PaysDef *D = &PAYS_DEF[i];
            for (int k = 0; k < D->ndots; k++) {
                float dx = PAYS_DEF_DOT_X(D->dot0 + k) - touche_x, dy = PAYS_DEF_DOT_Y(D->dot0 + k) - touche_y;
                if (dx * dx + dy * dy < bd) { bd = dx * dx + dy * dy; best = i; }
            }
        }
        origine = best; pays[best].inf = 0.01f;
        char s[160]; snprintf(s, sizeof s, "Jour 0 : un phénomène étrange est signalé en %s", PAYS_DEF[best].nom);
        ajouter_actu(s);
        onde(PAYS_DEF[best].cx, PAYS_DEF[best].cy, C_ROUGE);
        ecran = ECR_JEU; t_jour = 0;
    }
}

static void ecran_fin(void) {
    char s[160], c[48];
    dessiner_carte(1);
    rect(0, 0, SW, SH, alpha(C_FOND, 215));
    rect(120, 40, 720, 464, RGBA8(236, 230, 214, 255));
    texte_c(480, 86, 30, RGBA8(20, 20, 20, 255), "LE QUOTIDIEN DU CHAOS");
    vita2d_draw_line(150, 100, 810, 100, RGBA8(20, 20, 20, 255));
    snprintf(s, sizeof s, "Jour %d · édition spéciale", jour);
    texte_c(480, 122, 13, RGBA8(70, 70, 70, 255), s);
    const char *titre = victoire ? SOUCHES[souche].victoire : "LA RIPOSTE MONDIALE A EU RAISON DU CHAOS";
    texte_bloc(150, 176, 660, 30, 36, RGBA8(150, 20, 30, 255), titre);
    snprintf(s, sizeof s, "Pays touchés : %d   ·   Panique record : %.0f %%", pays_touches, panique_mondiale * 100);
    texte(150, 300, 15, RGBA8(30, 30, 30, 255), s);
    format_nb(c, sizeof c, chaos_total);
    snprintf(s, sizeof s, "Chaos produit : %s   ·   Mutations : %d", c, nb_achetees);
    texte(150, 328, 15, RGBA8(30, 30, 30, 255), s);
    if (nb_actu) { snprintf(s, sizeof s, "Dernière dépêche : %s", actu[0]); texte_bloc(150, 364, 660, 13, 18, RGBA8(70, 70, 70, 255), s); }
    format_nb(c, sizeof c, heritages_gagnes);
    snprintf(s, sizeof s, "+%s HÉRITAGES", c);
    texte_c(480, 428, 22, RGBA8(150, 20, 30, 255), s);
    bouton(380, 456, 200, 40, RGBA8(20, 20, 20, 255), RGBA8(20, 20, 20, 255), RGBA8(236, 230, 214, 255), 15, "REJOUER");
    if (tap_dans(380, 456, 200, 40) || (btn_appui & SCE_CTRL_CROSS)) ecran = ECR_TITRE;
}

int main(void) {
    vita2d_init_advanced(8 * 1024 * 1024);
    vita2d_set_clear_color(C_FOND);
    sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START);
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_DIGITAL);
    tex_carte = vita2d_load_PNG_file("app0:map.png");
    police = vita2d_load_font_file("app0:font.otf");
    tex_point = texture_ronde(16, 3.0f);
    tex_halo = texture_ronde(64, 0);
    audio_demarrer();
    srand((unsigned)time(NULL));
    charger();

    SceUInt64 avant = sceKernelGetProcessTimeWide();
    for (;;) {
        SceUInt64 maintenant = sceKernelGetProcessTimeWide();
        float dt = (float)(maintenant - avant) / 1000000.0f;
        if (dt > 0.1f) dt = 0.1f;
        avant = maintenant;
        lire_entrees();
        au_mode = ecran == ECR_JEU ? 1 : (ecran == ECR_FIN ? 2 : 0);
        au_panique = panique_mondiale;
        au_danger = riposte_lancee ? (remede_deploye ? 1.0f : riposte) : 0;

        vita2d_start_drawing();
        vita2d_clear_screen();
        switch (ecran) {
            case ECR_TITRE: t_global += dt; ecran_titre(); break;
            case ECR_TIRAGE: t_global += dt; ecran_tirage(dt); break;
            case ECR_DEPART: t_global += dt; ecran_depart(); break;
            case ECR_JEU:
                maj_jeu(dt);
                if (btn_appui & SCE_CTRL_LTRIGGER) onglet = (onglet + 2) % 3;
                if (btn_appui & SCE_CTRL_RTRIGGER) onglet = (onglet + 1) % 3;
                if (btn_appui & SCE_CTRL_START) pause_jeu = !pause_jeu;
                dessiner_carte(1);
                vignette_stress();
                if (flash_on) { ecran_flash(); break; }
                barre_haut();
                if (onglet == ONG_CARTE) ecran_carte();
                else if (onglet == ONG_GENS) ecran_gens();
                else ecran_evol();
                barre_actu();
                if (pause_jeu) { rect(380, 240, 200, 60, C_PANNEAU); cadre(380, 240, 200, 60, C_ROUGE); texte_c(480, 278, 20, C_TEXTE, "PAUSE"); }
                break;
            case ECR_FIN: t_global += dt; ecran_fin(); break;
        }
        vita2d_end_drawing();
        vita2d_swap_buffers();
    }
    vita2d_fini();
    vita2d_free_texture(tex_carte);
    vita2d_free_font(police);
    sceKernelExitProcess(0);
    return 0;
}
