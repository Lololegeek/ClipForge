# Sous-titres automatiques : moteur et modèle

ClipForge transcrit la voix avec [whisper.cpp](https://github.com/ggml-org/whisper.cpp) et **Parakeet Ultra** de Moondream, sur la carte graphique (Vulkan : AMD, NVIDIA, Intel) ou, à défaut, sur le processeur.

| Élément | D'où il vient | Où il va |
|---|---|---|
| `parakeet-cli.exe`, `parakeet.dll`, `ggml*.dll` | Binaires officiels, étiquette `b5907` (`scripts/bootstrap.ps1`) | `tools/speech` |
| `ggml-vulkan.dll` | Compilé par `build-vulkan.ps1` à partir des sources de la même étiquette : whisper.cpp ne publie pas ce module pour Windows | `tools/speech/gpu`, chargé seulement pour essayer la carte graphique |
| `parakeet-ultra-q8_0.bin` (669 Mo) | Fabriqué par `convert.py`, hors de l'installateur | Téléchargé à la première utilisation dans `%LOCALAPPDATA%\ClipForge\ClipForge\speech`, vérifié par SHA-256 |

## Refaire le modèle

1. Télécharger `model.safetensors` de [moondream/parakeet-ultra](https://huggingface.co/moondream/parakeet-ultra).
2. Télécharger `ggml-parakeet-tdt-0.6b-v3-f16.bin` (les 3 premiers Mo suffisent) de [ggml-org/parakeet-GGUF](https://huggingface.co/ggml-org/parakeet-GGUF) : même architecture et même vocabulaire, il donne l'en-tête du fichier.
3. Lancer `python convert.py`, puis `parakeet-quantize … q8_0` (commandes en tête du script).
4. Publier le fichier, puis mettre à jour l'adresse, la taille et l'empreinte dans `src/speech/SpeechModel.cpp`.

La version `q8_0` a été retenue après mesure : mêmes erreurs que le modèle complet, y compris avec un fort bruit de jeu. `q4_0` est deux fois plus légère mais se trompe plus dans le bruit ; les versions `_k` ne se chargent pas dans cette version de whisper.cpp.
