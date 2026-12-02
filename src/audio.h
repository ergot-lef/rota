/*
 * Rota — musique et bruitages générés en direct (aucun fichier son).
 * Un fil audio synthétise une musique d'angoisse dont le tempo et la densité
 * suivent la panique et la riposte, plus des effets ponctuels.
 */
#pragma once
#include <psp2/audioout.h>
#include <psp2/kernel/threadmgr.h>
#include <math.h>
#include <string.h>

#define AU_FREQ 48000
#define AU_GRAIN 512
#define AU_PI 3.14159265f

/* --- État partagé avec le jeu (écrit par le jeu, lu par le fil audio) --- */
static volatile float au_panique;   /* 0..1 */
static volatile float au_danger;    /* 0..1 : avancement de la riposte */
static volatile int au_mode;        /* 0 menu, 1 jeu, 2 fin */
static volatile float au_battement; /* phase du battement (0..1), lue par le jeu pour synchroniser l'image */

enum { SFX_BULLE, SFX_ACHAT, SFX_PALIER, SFX_ALARME, SFX_CASCADE, SFX_MUTATION, SFX_NB };
static volatile int au_sfx_demande[SFX_NB];

static void son(int s) { au_sfx_demande[s]++; }

/* --- Synthèse --- */
typedef struct { float phase, freq, amp, decay, freq_fin, glisse; int forme; } Voix;
#define NB_VOIX 24
static Voix voix[NB_VOIX];
static int sfx_vus[SFX_NB];
static unsigned int bruit = 22222;

static float osc(Voix *v) {
    float p = v->phase, s;
    switch (v->forme) {
        case 0: s = sinf(2 * AU_PI * p); break;                       /* sinus */
        case 1: s = p < 0.5f ? 0.6f : -0.6f; break;                   /* carré */
        case 2: s = (2 * p - 1) * 0.7f; break;                        /* scie */
        default: bruit = bruit * 1664525u + 1013904223u; s = ((bruit >> 9) / 8388608.0f - 1) * 0.6f; break;
    }
    return s;
}
static void note(float freq, float amp, float duree, int forme, float freq_fin) {
    int best = 0; float bmin = 1e9f;
    for (int i = 0; i < NB_VOIX; i++) if (voix[i].amp < bmin) { bmin = voix[i].amp; best = i; }
    Voix *v = &voix[best];
    v->phase = 0; v->freq = freq; v->amp = amp; v->forme = forme;
    v->decay = expf(-6.9f / (duree * AU_FREQ));           /* -60 dB sur la durée */
    v->freq_fin = freq_fin > 0 ? freq_fin : freq;
    v->glisse = powf(v->freq_fin / freq, 1.0f / (duree * AU_FREQ));
}

/* La mineur : A, F, D, E — notes de basse (Hz) */
static const float BASSES[4] = {55.0f, 43.65f, 36.71f, 41.20f};
static const float ARP[4][4] = {
    {220.0f, 261.6f, 329.6f, 440.0f},
    {174.6f, 220.0f, 261.6f, 349.2f},
    {146.8f, 174.6f, 220.0f, 293.7f},
    {164.8f, 207.7f, 246.9f, 329.6f},
};

static int fil_audio(SceSize args, void *argp) {
    (void)args; (void)argp;
    static int16_t buf[2][AU_GRAIN * 2];
    int port = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM, AU_GRAIN, AU_FREQ, SCE_AUDIO_OUT_MODE_STEREO);
    if (port < 0) return 0;
    int vol[2] = {SCE_AUDIO_OUT_MAX_VOL, SCE_AUDIO_OUT_MAX_VOL};
    sceAudioOutSetVolume(port, SCE_AUDIO_VOLUME_FLAG_L_CH | SCE_AUDIO_VOLUME_FLAG_R_CH, vol);
    double t = 0, pas_t = 0; int pas = 0, b = 0;
    float drone_ph[3] = {0, 0, 0}, lfo = 0, coeur = 0, coeur_ph = 0;
    for (;;) {
        float p = au_panique, d = au_danger; int mode = au_mode;
        float intensite = fmaxf(p, d);
        float bpm = mode == 1 ? 70 + 80 * intensite : 60;
        double duree_pas = 60.0 / bpm / 4;   /* double-croche */
        /* bruitages demandés par le jeu */
        for (int s = 0; s < SFX_NB; s++) while (sfx_vus[s] != au_sfx_demande[s]) {
            sfx_vus[s]++;
            switch (s) {
                case SFX_BULLE: note(880, 0.25f, 0.12f, 0, 1500); break;
                case SFX_ACHAT: note(660, 0.15f, 0.06f, 1, 0); break;
                case SFX_MUTATION: note(220, 0.3f, 0.5f, 2, 440); note(330, 0.2f, 0.5f, 0, 660); break;
                case SFX_PALIER: note(523, 0.2f, 0.15f, 1, 0); note(659, 0.2f, 0.25f, 1, 0); note(784, 0.2f, 0.35f, 1, 0); note(1046, 0.2f, 0.5f, 1, 0); break;
                case SFX_ALARME: note(400, 0.3f, 0.9f, 2, 950); note(410, 0.25f, 0.9f, 2, 960); break;
                case SFX_CASCADE: note(70, 0.6f, 1.6f, 0, 30); note(140, 0.3f, 1.2f, 3, 0); break;
            }
        }
        int16_t *out = buf[b];
        for (int i = 0; i < AU_GRAIN; i++) {
            /* séquenceur */
            pas_t += 1.0 / AU_FREQ;
            if (pas_t >= duree_pas) {
                pas_t -= duree_pas; pas++;
                int mesure = (pas / 16) % 4, dans = pas % 16;
                if (mode == 1) {
                    if (dans % 4 == 0) note(BASSES[mesure] * (dans == 8 ? 2 : 1), 0.32f, 0.35f, 2, 0);
                    if (intensite > 0.08f) {
                        float f = ARP[mesure][(dans * 3) % 4] * (dans % 8 < 4 ? 1 : 2);
                        if (d > 0.85f && dans % 4 == 3) f *= 1.4142f;            /* triton : malaise */
                        note(f, 0.05f + 0.10f * intensite, 0.09f, 1, 0);
                    }
                    if (d > 0.4f && (dans == 0 || dans == 8)) coeur = 1, coeur_ph = 0; /* battement de cœur */
                    if (d > 0.7f && dans % 2 == 0) note(9000, 0.04f + 0.06f * d, 0.02f, 3, 0);  /* tic-tac */
                    if (p > 0.5f && dans == 12) note(BASSES[mesure] * 4, 0.12f, 0.25f, 2, BASSES[mesure] * 3.8f);
                } else if (mode == 0 && dans % 8 == 0) {
                    note(ARP[mesure][(pas / 8) % 4], 0.07f, 0.6f, 0, 0);
                }
                au_battement = (float)(pas % 8) / 8.0f;
            }
            /* drone d'angoisse (quinte grave + battements lents) */
            lfo += 0.15f / AU_FREQ; if (lfo > 1) lfo -= 1;
            float dr = 0, fr[3] = {55.0f, 82.4f, 55.4f + d * 3};
            for (int k = 0; k < 3; k++) { drone_ph[k] += fr[k] / AU_FREQ; if (drone_ph[k] > 1) drone_ph[k] -= 1; dr += sinf(2 * AU_PI * drone_ph[k]); }
            float s = dr * (0.06f + 0.05f * intensite) * (0.7f + 0.3f * sinf(2 * AU_PI * lfo));
            /* cœur : "boum-boum" grave */
            if (coeur > 0.001f) {
                coeur_ph += (48.0f + 30 * coeur) / AU_FREQ;
                s += sinf(2 * AU_PI * coeur_ph) * coeur * 0.55f * d;
                coeur *= 0.99965f;
            }
            for (int v = 0; v < NB_VOIX; v++) if (voix[v].amp > 0.0005f) {
                Voix *V = &voix[v];
                s += osc(V) * V->amp;
                V->phase += V->freq / AU_FREQ; if (V->phase >= 1) V->phase -= 1;
                V->freq *= V->glisse; V->amp *= V->decay;
            }
            s = s / (1 + fabsf(s));                         /* écrêtage doux */
            int16_t e = (int16_t)(s * 30000);
            out[i * 2] = e; out[i * 2 + 1] = e;
            t += 1.0 / AU_FREQ;
        }
        sceAudioOutOutput(port, out);
        b ^= 1;
    }
    return 0;
}

static void audio_demarrer(void) {
    SceUID th = sceKernelCreateThread("rota_audio", fil_audio, 0x10000100, 0x10000, 0, 0, NULL);
    if (th >= 0) sceKernelStartThread(th, 0, NULL);
}
