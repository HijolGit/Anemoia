<p align="center"><img src="assets/logo.png" width="128" alt="Anemoia"></p>

# Anemoia

Un firmware génératif et léger pour le **M-VAVE FM-1** : quatre pistes, une gamme commune, des moteurs sonores
légers (SUB soustractif, CHIP), et une interface pensée pour ne jamais faire peur. Dans l'esprit de Tessera, en plus
léger : un budget de voix fixe, pour ne jamais craquer.

**Statut : en développement, pas encore testé sur le FM-1.**

## Ce qu'il fait aujourd'hui

- 4 pistes de pas (16 pas, chacune sa longueur et sa division), une gamme et une tonique communes
- les pas tombent à l'échantillon près ; un pool de 8 voix partagé, vol de voix déterministe
- **SUB** : sinus, triangle, carré, dent de scie, pulse (polyBLEP), sous-octave, bruit ; **CHIP** : un triangle à 1, 2,
  4 ou 8 bits ; pour les deux : un filtre 2 pôles LP / BP / HP et deux ADSR (ampli, filtre)
- l'écran à la SLOOP : les quatre knobs en haut, l'image de la page dessous ; une palette de crépuscule ;
  HOME deux fois : le coucher de soleil, ses arbres dans un vent qui suit le tempo

## Les commandes

| | |
| --- | --- |
| PLAY | lance / arrête |
| SELECT | la piste (T1..T4) |
| ALGO | le moteur de la piste : SUB ou CHIP |
| HOME | les pas (KNOB 1 tempo, 2 gamme, 3 tonique) ; encore : le coucher de soleil |
| SEQ | les pas en édition : les 16 touches blanches |
| EDIT | 1 : OSC (KNOB 1 l'onde) ; 2 : FILTER (type, coupure, résonance, enveloppe) |
| ENV | 1 : l'ADSR de l'ampli ; 2 : celle du filtre |
| touches | jouent la piste sélectionnée (accords aussi) |

## Construire, tester

Le firmware se construit sur GitHub (Actions → *release* → *Run workflow*) : le `.fwsc` est dans les artefacts.
En local (Linux), le simulateur : `sh tests/run_host.sh tests/scripts/anemoia_scene.txt` → `build/host/` (le son en
WAV, l'écran en PNG). Les tests : `sh tests/run_tests.sh`.

## Crédits

Anemoia est bâti sur [Dinghy](https://github.com/zvenson/dinghy) (zvenson), lui-même sur Felucca (Leo Kuroshita,
Hügelton Instruments) et SLOOP (isod89) : la plateforme (mises à jour, USB, MIDI, écran, stockage) est la leur
([docs/DINGHY.md](docs/DINGHY.md)). L'écran suit la disposition de SLOOP ; les générateurs à venir s'inspirent de
[Tessera](https://github.com/Rastapopolix/tessera) (Rastapopolix). GPL-3.0-only.
