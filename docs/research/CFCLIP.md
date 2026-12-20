# R&D : un format de clip ClipForge plus léger (.cfclip)

Statut : intégré à l'appli. Chaque nouveau replay est rangé en `.cfclip` ; le réglage **Compression haute (AV1)** le réencode en AV1. Les clips déjà enregistrés ne changent pas.

## Dans l'appli

- **Sauvegarde** : le replay est d'abord écrit en MP4 par OBS, comme avant (la capture ne change pas). Une fois importé dans la bibliothèque, il est rangé en `.cfclip` en arrière-plan, puis le MP4 est supprimé, seulement après vérification (le `.cfclip` s'ouvre et a la même durée). La ligne de la bibliothèque garde ses favoris, tags, marqueurs et miniature.
- **Réglage « Compression haute (AV1) »** (Paramètres, désactivé par défaut) :
  - désactivé : la vidéo et le son sont gardés tels quels (copie sans perte, quasi instantanée ; seul le remplissage CBR disparaît) ;
  - activé : la vidéo est réencodée en AV1 (carte graphique si elle sait, sinon SVT-AV1 sur le processeur en priorité minimale avec la moitié des threads), le son en Opus. Si aucun encodeur AV1 ne marche avec le FFmpeg fourni, le clip est rangé sans réencodage et l'appli le signale une fois.
  - Un envoi Discord automatique en cours lit encore le MP4 : la compression attend qu'il soit fini.
- **Lecture** : l'éditeur et le diaporama lisent un `.cfclip` via une copie de sa vidéo en `.mkv` dans `%LOCALAPPDATA%` (cache `playback`, 1,5 Go au plus, les fichiers inutilisés depuis une heure partent en premier).
- **Miniatures, capture d'image, export de l'éditeur, réduction pour Discord, diaporama** : lisent le `.cfclip` directement (FFmpeg).
- **Partage** : clic droit sur un `.cfclip` > **Exporter en MP4** (H.264 + AAC, à côté du clip). « Envoyer sur Discord » passe par la copie MP4 compressée ; « Copier le fichier » refuse un `.cfclip`, que Discord ne lit pas.
- **Explorateur Windows** (version installée) : les `.cfclip` ont l'icône de ClipForge, un double-clic ouvre le clip dans l'éditeur (il rejoint la bibliothèque s'il n'y était pas), et le clic droit propose **Ouvrir avec ClipForge** et **Exporter en MP4 avec ClipForge**. Sous Windows 11, ce dernier est dans « Afficher plus d'options ». Si ClipForge tourne déjà, la demande lui est transmise. L'installateur écrit l'association pour l'utilisateur seulement et la retire à la désinstallation ; l'appli la réécrit au lancement, car une mise à jour depuis l'appli ne relance pas l'installateur. La version ZIP portable ne touche pas au registre.
- **Notification de sauvegarde** : elle annonce le nom du `.cfclip` que le clip va garder, pas le MP4 écrit d'abord par OBS.
- **FFmpeg fourni** : la recette `packaging/ffmpeg-mini` ajoute SVT-AV1, Opus et dav1d. Il faut reconstruire `.deps/ffmpeg-mini` pour que la compression haute marche dans la version livrée.

## La question

Les clips prennent de la place : un replay par défaut fait environ **120 Mo par minute** (H.264, 1080p60, débit constant de 16 Mbit/s). L'idée : un format à nous, que l'appli lit, qui prend moins de place, et qu'on exporte en MP4 quand on veut.

## Ce qui fait vraiment la taille

Le conteneur (MP4, MKV ou un format maison) pèse moins de 1 % du fichier. Presque tout est dans la **vidéo compressée**, et deux choix la rendent lourde aujourd'hui :

1. **Le débit constant (CBR).** Le replay dépense 16 Mbit/s même quand l'image ne bouge presque pas (menu, file d'attente, temps mort).
2. **Le codec H.264.** HEVC et surtout AV1 compressent nettement mieux à qualité égale.

Inventer un codec n'est pas réaliste. Le format maison sert donc d'**enveloppe** : il contient une vidéo AV1 (ou HEVC) en qualité constante, plus ce qu'un MP4 ne porte pas proprement.

## Le format .cfclip (version 1)

```
[en-tête, 64 octets] [vidéo : fichier Matroska AV1/HEVC + Opus] [informations : JSON]
```

| Octets | Contenu |
|---|---|
| 0 à 7 | signature `0x89 C F C L I P 0x1A` |
| 8 à 9 | version du format (1) |
| 10 à 11 | taille de l'en-tête (64) |
| 12 à 15 | options (bit 0 : empreinte SHA-256 de la vidéo présente) |
| 16 à 31 | position et taille de la vidéo |
| 32 à 43 | position et taille des informations |
| 44 à 47 | type de vidéo, `MKV ` |
| 60 à 63 | CRC-32 des octets 0 à 59 |

Les informations (JSON) gardent le jeu, la date, le clip d'origine (nom, taille, codec, résolution), l'encodeur utilisé, l'empreinte SHA-256 de la vidéo, et peuvent recevoir les coupes de l'éditeur. Elles se mettent à jour sans réécrire la vidéo.

Pourquoi une vidéo Matroska à l'intérieur : FFmpeg, FFprobe et le lecteur Qt savent déjà la lire. FFmpeg la lit directement dans le `.cfclip` avec `-f matroska -skip_initial_bytes 64`, et le lecteur de l'appli peut la lire via `PayloadDevice` (une vue de la vidéo seule pour `QMediaPlayer::setSourceDevice`). Aucun décodeur maison à maintenir.

Ce que le format apporte en plus d'un simple `.mkv` : la détection de fichier abîmé (CRC de l'en-tête, empreinte de la vidéo), les infos du clip au même endroit que la vidéo, et une version pour faire évoluer le format.

## Mesures

### Méthode

Aucun vrai clip n'était disponible pour ce travail. J'ai donc généré 4 scènes de jeu de 8 secondes en 1080p60, sans perte, puis je les ai encodées comme un replay ClipForge (H.264, CBR 16 Mbit/s, image clé toutes les 2 s, sans images B, comme `ObsReplay.cpp`). Chaque replay est ensuite réencodé, et comparé à la source sans perte (SSIM et PSNR, image par image) :

- **FPS** : tir à la première personne texturé, mouvements de souris brusques, HUD, flash de tir.
- **FPS + grain** : la même, avec un grain de film qui change à chaque image (cas difficile).
- **Open world** : vue de dessus qui défile et tourne vite sur une carte très détaillée (herbe, toits).
- **Menu** : écran de menu presque fixe avec de petites animations.

Script : `scripts/cfclip_bench.py` (voir plus bas pour le lancer sur de vrais clips). Machine de mesure : 4 cœurs Xeon à 2,1 GHz, FFmpeg 6.1, SVT-AV1 1.7, x265.

### Résultats (taille en % du replay d'origine, audio compris)

PSNR par rapport à la source sans perte ; le replay d'origine est la première ligne de chaque colonne.

| Candidat | FPS | FPS + grain | Open world | Menu |
|---|---|---|---|---|
| **Replay d'origine** (H.264 CBR) | 100 % · 49,8 dB | 100 % · 38,3 dB | 100 % · 37,9 dB | 100 % · 40,1 dB |
| Réempaquetage sans le remplissage CBR (sans perte) | 94,6 % · identique | 100 % | 100 % | 100 % |
| HEVC x265 `fast` CRF 22 | 26,6 % · 45,2 dB | 27,0 % · 37,9 dB | 58,0 % · 36,6 dB | 29,1 % · 38,7 dB |
| HEVC x265 `fast` CRF 26 | 16,5 % · 43,6 dB | 15,9 % · 37,5 dB | 28,4 % · 35,5 dB | 10,1 % · 37,2 dB |
| AV1 SVT `preset 8` CRF 30 | 27,0 % · 47,1 dB | 28,1 % · 38,0 dB | 64,2 % · 37,0 dB | 25,9 % · 39,5 dB |
| **AV1 SVT `preset 8` CRF 34** (défaut proposé) | **20,4 % · 46,2 dB** | **20,6 % · 37,9 dB** | **50,1 % · 36,8 dB** | **19,6 % · 39,4 dB** |
| AV1 SVT `preset 8` CRF 38 | 15,9 % · 45,4 dB | 15,3 % · 37,8 dB | 39,2 % · 36,5 dB | 14,2 % · 39,2 dB |
| AV1 SVT `preset 6` CRF 34 (plus lent) | 17,5 % · 46,9 dB | 18,2 % · 38,0 dB | 47,4 % · 37,3 dB | 20,6 % · 39,6 dB |

Points de qualité plus hauts, sur la scène la plus difficile (open world) : AV1 CRF 26 = 79 % de la taille pour 37,1 dB, AV1 CRF 22 = 97 % pour 37,3 dB. AV1 en 10 bits ne gagne que 0,07 dB à taille égale.

### Ce que ça veut dire

- **Le gain dépend du jeu.** Sur des images propres (FPS, menu, grain), AV1 ramène un clip à **environ 20 %** de sa taille, avec une perte de 0,4 à 3,6 dB sur des images déjà très nettes. Sur une scène très détaillée qui remplit déjà les 16 Mbit/s, on tombe à **environ 50 %**, pour environ 1 dB de perte.
- **Réencoder coûte toujours un peu de qualité.** Le replay est déjà compressé : même à 97 % de la taille, la scène détaillée perd 0,6 dB. Le format maison rend un clip plus petit, pas identique au bit près.
- **AV1 bat HEVC d'environ 30 à 40 %** à qualité égale (par exemple open world : AV1 CRF 38 à 39 % contre x265 CRF 22 à 58 %, pour 36,5 dB tous les deux).
- **Le remplissage CBR** ne pesait que 0 à 5 % dans ces essais avec x264. AMF peut se comporter autrement : le script le mesure sur de vrais clips (ligne « repack »), et s'il pèse beaucoup, c'est un gain sans aucune perte.
- **Le conteneur ne compte pas** : MKV au lieu de MP4 ne change pas la taille.

### Vitesse

Sur la machine de mesure (4 cœurs), AV1 `preset 8` encode 13 à 31 images par seconde, `preset 10` 35 à 47, `preset 6` 5 à 9. Une minute de replay 1080p60 compte 3 600 images. Je n'ai pas pu mesurer sur un Ryzen 7 8700F (8 cœurs, 16 threads) : il faut s'attendre à plusieurs fois plus vite, à confirmer avec le script. L'encodage doit tourner en arrière-plan, en priorité basse, quand aucun jeu n'est lancé.

Les encodeurs de carte graphique vont bien plus vite :

- **Radeon RX 6600** : HEVC (`hevc_amf`) oui, AV1 non (la RX 6600 décode l'AV1 mais ne l'encode pas).
- **RTX 40/50, Radeon RX 7000/9000, Intel Arc** : AV1 (`av1_nvenc`, `av1_amf`, `av1_qsv`).

Leur qualité à taille égale n'a pas pu être mesurée ici (pas de carte). Les valeurs de `Packing.cpp` pour ces encodeurs sont des points de départ à régler avec le script.

## Les pièces

- `src/archive/ClipArchive.*` : lecture, écriture, vérification et mise à jour des infos d'un `.cfclip`, arguments d'entrée FFmpeg, et `PayloadDevice` pour le lecteur.
- `src/archive/Packing.*` : choix de l'encodeur (carte graphique d'abord, puis processeur ; un encodeur listé par FFmpeg mais absent du PC est sauté) et arguments FFmpeg de compression et d'export MP4.
- `src/archive/Packer.*` : MP4 → `.cfclip` (copie ou AV1) avec vérification, `.cfclip` → MP4, recherche d'un encodeur AV1 qui marche vraiment sur le PC.
- `src/export/ClipPacker.*` : file d'attente sur son propre thread, utilisée par l'appli.
- `src/app/ClipArchiveActions.cpp` : branchement dans l'appli (remplacement du MP4, cache de lecture, export MP4).
- `src/export/MediaJobs.cpp` : l'import (FFprobe), la miniature, la capture d'image, l'export de l'éditeur et la réduction pour Discord acceptent un `.cfclip`.
- `tools/cfclip` : outil en ligne de commande pour essayer le format sans toucher à l'appli.
- `tests/ArchiveTests.cpp` : 16 tests, dont un aller-retour complet MP4 → `.cfclip` → MP4 avec le vrai FFmpeg (copie et AV1), la file d'attente, le déplacement d'une ligne de bibliothèque vers le `.cfclip` et le réglage.

### Essayer l'outil

Après `./scripts/package.ps1`, `cfclip.exe` est dans `dist/ClipForge` (il n'est ni dans le ZIP ni dans l'installateur). Il lui faut un FFmpeg avec `libsvtav1` et `libopus`, comme la version « full » de gyan.dev : le FFmpeg réduit livré avec ClipForge peut ne pas les avoir.

```powershell
./dist/ClipForge/cfclip.exe pack "D:\Clips\Replay 2026-12-01 21-03-11.mp4" --game Valorant --ffmpeg C:\ffmpeg\bin
./dist/ClipForge/cfclip.exe info "D:\Clips\Replay 2026-12-01 21-03-11.cfclip"
./dist/ClipForge/cfclip.exe mp4 "D:\Clips\Replay 2026-12-01 21-03-11.cfclip" partage.mp4 --ffmpeg C:\ffmpeg\bin
./dist/ClipForge/cfclip.exe pack clip.mp4 --codec hevc   # HEVC sur la carte graphique (RX 6600)
```

Le clip d'origine n'est jamais modifié ni supprimé.

### Mesurer sur de vrais clips

```powershell
python scripts/cfclip_bench.py "D:\Clips\Replay 1.mp4" "D:\Clips\Replay 2.mp4" --ffmpeg C:\ffmpeg\bin --out bench
```

Le script ne modifie rien. Il donne, pour chaque clip et chaque candidat (dont `hevc_amf` et `av1_nvenc` quand ils existent), la taille, la vitesse et la fidélité au clip d'origine (SSIM, PSNR), dans `bench/results.csv`.

## Pas encore fait

- Pas testé dans l'appli sous Windows : seules les briques (format, compression, file d'attente, bibliothèque, réglage) ont des tests automatiques. À vérifier en vrai : sauvegarde F8 → `.cfclip`, lecture dans l'éditeur (AV1 lu par le lecteur de Qt), export MP4, diaporama.
- Les clips déjà enregistrés en MP4 ne sont pas convertis.
- Un replay en cours de compression quand on quitte ClipForge reste en MP4.
- La copie de lecture d'un gros `.cfclip` (sans compression haute) se fait au moment d'ouvrir le clip et peut figer l'interface une fraction de seconde.
- Les encodeurs de carte graphique restent à calibrer sur un vrai PC.

## Piste complémentaire, sans format maison

Encoder directement en **HEVC à qualité constante** pendant la capture (AMF sur la RX 6600, au lieu de H.264 CBR) réduirait la taille dès la sauvegarde, sans réencodage ni perte de génération. ClipForge sait déjà choisir HEVC ; il manque un mode de débit à qualité constante (CQP ou QVBR). À tester en jeu avant tout, puisque ça touche la capture.
