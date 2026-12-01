# Contribuer à ClipForge

Merci de vouloir aider. Ce guide décrit le chemin d'une modification, de la branche à la pull request fusionnée.

ClipForge capture le jeu de quelqu'un en arrière-plan : la fiabilité de la capture passe avant tout le reste. Une modification qui ajoute une fonction ne doit donc jamais dégrader le replay, même quand elle semble petite.

## 1. Avant de commencer

- Ouvre une issue pour un bug ou une idée non triviale, et attends un retour avant d'écrire beaucoup de code.
- Lis [PRODUCT.md](PRODUCT.md) (ce que fait l'app, ce qu'elle ne fait pas) et [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).
- Les interfaces et la documentation sont en **français**. Le code et les commentaires techniques peuvent être en anglais ou en français, en restant cohérents avec le fichier modifié.

## 2. Préparer l'environnement

Le projet se compile sous **Windows x64**, avec MSVC, CMake, Ninja et Qt. La procédure complète est dans [docs/BUILDING.md](docs/BUILDING.md). En résumé, dans PowerShell 7 :

```powershell
./scripts/bootstrap.ps1   # télécharge Qt, OBS et FFmpeg dans .deps
./scripts/build.ps1       # compile
./scripts/package.ps1     # prépare dist/ClipForge
./scripts/test.ps1        # tests unitaires (core_tests) puis tests de capture si demandés
```

Pour un test de capture réel, `./scripts/test.ps1 -Capture` (ou `-WindowCapture`) lance l'app en mode test et valide la vidéo produite. Lance-le dès que tu touches à la capture, au moteur OBS ou aux réglages qui l'affectent.

## 3. Une fonction, une branche, une pull request

- **Une pull request = une seule chose** : une fonction, un bug ou une documentation. Si tu as deux idées, deux branches.
- Pars toujours de `main` à jour :

  ```bash
  git fetch origin
  git checkout -b feat/nom-court origin/main
  ```

- Nommage des branches :
  - `feat/...` pour une fonction (`feat/audio-autre-application`)
  - `fix/...` pour un bug (`fix/issue-12-clip-noir`)
  - `docs/...` pour la documentation
- Ne pousse jamais directement sur `main`.

## 4. Écrire le code

- **Format** : le fichier [.clang-format](.clang-format) et [.editorconfig](.editorconfig) font foi (indentation de 4 espaces, LF, 110 colonnes). Lance `clang-format -i` sur les fichiers C++ modifiés.
- **Réglages** : tout nouveau réglage doit être présent dans `Settings::json()`, `Settings::fromJson()`, `validate()` et `repair()`. Un fichier de configuration d'une ancienne version ne doit jamais effacer les autres réglages : `repair()` corrige seulement le champ invalide.
- **Capture** : ne bloque jamais le thread de capture OBS. Les ressources OBS sont gérées uniquement par `ObsEngine` sur son thread.
- **Sécurité** : pas de secret (webhook, jeton, mot de passe) dans le code, les fichiers de test ou les captures d'écran. Les processus externes se lancent avec des tableaux d'arguments, jamais via un shell.
- **Tests** : ajoute un test dans `tests/CoreTests.cpp` (ou `MediaTests.cpp` pour les exports) pour toute logique nouvelle. Un bug corrigé doit avoir un test qui échouait avant.
- **Commentaires** : explique le *pourquoi* (un comportement de Windows, une contrainte de jeu), pas le *quoi*.

## 5. Commits

- Un commit = une étape cohérente, avec un message court à l'impératif, en français ou en anglais :
  - `Ajoute la configuration recommandée selon le PC`
  - `Corrige le clip noir au premier replay`
- Corps du message facultatif, pour le contexte et le « pourquoi ».
- Pas de fichier généré (`dist/`, `.deps/`, `build/`, `artifacts/`) dans les commits : ils sont déjà ignorés par `.gitignore`, vérifie avec `git status`.

## 6. Ouvrir la pull request

Avant de l'ouvrir, vérifie que :

- [ ] le projet compile (`./scripts/build.ps1`) ;
- [ ] `core_tests` passe ;
- [ ] tu as testé la capture si tu touches au moteur (et indiqué dans la description comment) ;
- [ ] la branche est à jour avec `main` ;
- [ ] les textes visibles sont en français et courts.

Dans la description, indique :

1. **ce qui change** et pourquoi, en quelques phrases ;
2. **comment tu l'as testé** (commandes lancées, matériel, jeu si pertinent) ;
3. **ce qui n'est pas testé** : c'est utile, ne le cache pas ;
4. le numéro de l'issue, avec `Closes #N` si la PR la résout.

Une PR qui mélange plusieurs sujets sera demandée à découper.

## 7. Revue

- Un mainteneur relit la PR. Réponds aux remarques par de nouveaux commits plutôt que de réécrire l'historique pendant la revue.
- Une fonction qui touche la capture ou l'encodage demande un test manuel sur un jeu réel avant fusion (Valorant et Fortnite sont les cas déjà vérifiés, voir [docs/FEATURES.md](docs/FEATURES.md)).
- Le mainteneur peut demander une modification qui te semble mineure ; si tu n'es pas d'accord, dis-le dans la PR, avec un argument.

## 8. Licence

En contribuant, tu acceptes que ta contribution soit distribuée sous la licence du projet, **GPL-3.0-or-later** (voir [LICENSE](LICENSE)). N'inclus pas de code dont tu n'as pas le droit de le redistribuer, et signale les bibliothèques tierces dans [THIRD_PARTY.md](THIRD_PARTY.md).
