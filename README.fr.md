# Rota

*[English version](README.md)*

Un jeu façon *Plague Inc.* version 2026 pour **PS Vita** (homebrew, vita2d). Tu es le chaos : une souche tirée au hasard (virus, IA évadée, crypto folle, rumeur, panique bancaire) se propage sur la vraie carte du monde. Le monde, lui, essaie de t'arrêter. Par-dessus, une couche incrémentale façon *AdVenture Capitalist* : des générateurs de chaos à barres qui défilent, des paliers, des managers et un prestige entre les parties.

> Prototype v0.1. Tous les événements et entreprises sont fictifs et parodiques.

## Contenu de la v0.1

- **Carte du monde réelle** : 173 pays, propagation par les frontières, les vols (avions animés) et les câbles sous-marins.
- **5 souches** tirées au hasard, avec une **cascade** possible (une seconde crise se greffe quand la panique monte).
- **Riposte mondiale** : détection, puis une jauge volontairement floue, puis un remède qui gagne en efficacité avec le temps.
- **12 mutations** réparties en trois branches : propagation, discrétion, effets.
- **5 générateurs de chaos** : on tape pour lancer les cycles, paliers à 25/50/100… (vitesse ×2), managers pour automatiser, achat ×1/×10/×100.
- **Actu générée** à partir de 36 modèles de titres à trous, avec bandeau défilant et « FLASH SPÉCIAL ».
- **Cartes coup de théâtre**, une tous les 30 jours.
- **Musique générée en direct** (aucun fichier son) : drone d'angoisse, basse et arpèges dont le tempo suit la panique, battement de cœur puis tic-tac quand la riposte approche, bruitages.
- **Montée de tension** : compte à rebours (peu fiable) de la riposte, alertes à 25/50/75/90 %, vignette rouge qui bat au rythme du cœur.
- **Prestige** : des héritages gagnés en fin de partie (+5 % de chaos chacun), et un réseau souterrain qui produit pendant l'absence du joueur (sauvegarde dans `ux0:data/rota/`).

## Commandes

| Action | Commande |
| --- | --- |
| Tout le jeu | Écran tactile |
| Changer d'onglet (Carte / Générateurs / Évolution) | L / R |
| Pause | START |
| Valider (titre, flash, fin) | Croix |

## Compiler

Il faut le [VitaSDK](https://vitasdk.org) avec vita2d (paquets vdpm).

```sh
export VITASDK=/usr/local/vitasdk
./build.sh            # produit build/rota.vpk
```

Sinon, pousse le dépôt sur GitHub : le workflow `.github/workflows/build.yml` compile le `.vpk` dans l'image Docker `vitasdk/vitasdk` et le met en artefact téléchargeable.

## Installer sur la Vita

La dernière version compilée est toujours disponible ici : [rota.vpk](https://github.com/ergot-lef/rota/releases/download/dev/rota.vpk).

Copie `rota.vpk` sur la console (VitaShell, FTP ou USB), puis installe-le depuis VitaShell.

## Régénérer la carte et les pays

```sh
cd tools && npm install
node genvita.mjs .                       # écrit map.svg et pays_data.h
mv pays_data.h ../src/
rsvg-convert map.svg -o ../assets/map.png
```

## Structure

- `src/main.c` : boucle de jeu, simulation, rendu, écrans
- `src/contenu.h` : souches, mutations, générateurs, banque de titres (c'est ici qu'on ajoute du contenu)
- `src/pays_data.h` : données générées (pays, points de la carte, voisins)
- `assets/` : carte pré-rendue 960×544 et police Inter (licence OFL, voir `font-OFL.txt`)

## Crédits

Données cartographiques : Natural Earth via [world-atlas](https://github.com/topojson/world-atlas). Police : [Inter](https://github.com/rsms/inter) (SIL OFL 1.1).
