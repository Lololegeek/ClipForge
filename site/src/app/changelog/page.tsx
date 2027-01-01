import type { Metadata } from "next";
import Link from "next/link";
import { ArrowUpRight } from "lucide-react";
import { RELEASES_URL } from "@/lib/site";

export const metadata: Metadata = {
  title: "Changelog",
  description: "Nouveautés et changements de chaque version de ClipForge.",
};

const releases = [
  {
    version: "1.8.0",
    date: "1er janvier 2027",
    summary: "Tes viseurs en PNG s’importent en un clic, transparence comprise.",
    changes: [
      "Nouveau : « Importer un PNG » sur la page Viseur, ou glisse tes images dessus. Chaque image devient un viseur à son nom, et tu peux en ajouter plusieurs à la fois.",
      "Les bords vides d’une image sont retirés sans décaler son centre. Elle garde sa taille, jusqu’à 200 pixels à l’écran.",
      "Dans l’éditeur de viseurs, dépose une image pour l’ajouter comme une forme. Agrandie deux ou trois fois, elle garde des pixels nets.",
    ],
    url: "https://github.com/Lololegeek/ClipForge/releases/tag/v1.8.0",
  },
  {
    version: "1.7.0",
    date: "1er janvier 2027",
    summary: "Un viseur au milieu de l’écran, par-dessus tes jeux, à choisir ou à créer toi-même.",
    changes: [
      "Nouveau : une page Viseur, dans les deux interfaces. 24 modèles prêts à l’emploi, affichés au milieu du jeu. À activer avec « Afficher en jeu ».",
      "Nouveau : un éditeur pour créer tes viseurs avec des croix, points, cercles, carrés, chevrons ou une image. Un viseur se partage en copiant son code.",
      "Nouveau : un viseur différent selon le jeu, un raccourci pour l’afficher ou le cacher, et le masquage pendant le clic droit.",
      "Le viseur est une simple fenêtre : rien n’est chargé ni lu dans le jeu. Il n’a pas encore été essayé dans de vrais jeux. En plein écran exclusif, Windows ne le montre pas : choisis « plein écran fenêtré ».",
      "The Finals et Battlefield 6 interdisent ce type de logiciel : le viseur ne s’y affiche jamais. Dans Valorant, il reste éteint tant que tu n’en choisis pas un pour ce jeu. Ailleurs, vérifie les règles du jeu avant de l’activer.",
      "Correction : un clip n’apparaît plus deux fois quand le chemin de son dossier est écrit avec une autre casse.",
      "Correction : une vidéo dont le nom contient # ou % s’ouvre de nouveau dans le lecteur.",
      "Correction : les exports HEVC portent la marque attendue par les iPhone et les Mac.",
      "Correction : en « Taille d’origine », le filigrane garde des proportions normales sur une petite vidéo.",
    ],
    url: "https://github.com/Lololegeek/ClipForge/releases/tag/v1.7.0",
  },
  {
    version: "1.6.0",
    date: "29 décembre 2026",
    summary: "Des best-of tout prêts, un vrai ralenti sur tes kills, et tes clips sur ton téléphone.",
    changes: [
      "Nouveau : le best-of réunit les meilleurs kills d’une partie dans une vidéo. À lancer depuis tes clips, ou tout seul quand tu fermes le jeu.",
      "Nouveau : ralenti et zoom sur un kill en un clic dans l’éditeur (touche Z). Tu choisis ensuite la zone agrandie.",
      "Nouveau : des sous-titres automatiques. ClipForge écrit ce que tu dis, sur ton PC, avec ta carte graphique si elle le permet. Un modèle de 669 Mo est téléchargé la première fois.",
      "Nouveau : des textes sur la vidéo, à placer, étirer et déplacer, avec trois styles.",
      "Nouveau : envoie un clip sur ton téléphone en scannant un QR code. Il passe par ton Wi-Fi, sans cloud.",
      "Nouveau : une page Stats avec tes kills par jour et par jeu, tes records et ton meilleur clip de la semaine.",
      "Nouveau : l’export sans perte, presque instantané quand tu as seulement coupé le début et la fin.",
      "Nouveau : la voix de Discord peut aller sur sa propre piste, pour la baisser ou la couper après coup. À activer dans Paramètres.",
      "Correction : Ctrl+Y rétablit de nouveau la dernière modification dans l’éditeur.",
    ],
    url: "https://github.com/Lololegeek/ClipForge/releases/tag/v1.6.0",
  },
  {
    version: "1.5.0",
    date: "29 décembre 2026",
    summary: "Une barre de titre aux couleurs de ClipForge, et des réglages qui répondent à chaque clic.",
    changes: [
      "Nouveau : ClipForge a sa propre barre de titre, dans les deux interfaces. Déplacer, redimensionner ou agrandir la fenêtre d’un double-clic marche comme avant.",
      "Correction : dans la nouvelle interface, les réglages comme le nombre de kills ou les secondes à garder ne ratent plus de clics ni de glissés.",
      "La notification en haut à gauche repasse devant les autres fenêtres à chaque clip, et ne dépend plus de l’affichage de la fenêtre principale.",
    ],
    url: "https://github.com/Lololegeek/ClipForge/releases/tag/v1.5.0",
  },
  {
    version: "1.4.1",
    date: "28 décembre 2026",
    summary: "Des couleurs justes sur les écrans HDR, et des kills bien mieux repérés.",
    changes: [
      "Correction : sur un écran HDR, les clips ne sont plus trop blancs. Les couleurs sont celles que tu vois en jeu.",
      "Correction : les kills de Valorant sont maintenant reconnus. L’image trop blanche cachait ton pseudo dans la liste des éliminations.",
      "La lecture des éliminations à l’écran rate beaucoup moins de lignes, dans tous les jeux concernés.",
      "Correction : plusieurs kills d’affilée vont dans un seul clip, même avec un replay court.",
      "Correction : un clip automatique garde le nom du jeu, même si tu changes de fenêtre juste après le kill.",
      "Correction : un clip plus court que le replay est de nouveau rangé au format .cfclip.",
    ],
    url: "https://github.com/Lololegeek/ClipForge/releases/tag/v1.4.1",
  },
  {
    version: "1.4.0",
    date: "28 décembre 2026",
    summary: "Tes kills repérés dans chaque clip, et une nouvelle interface à essayer quand tu veux.",
    changes: [
      "Nouveau : tes kills sont repérés pendant la partie et affichés en rouge sur la barre de lecture du clip. N et Maj+N sautent de l’un à l’autre.",
      "Nouveau : ClipForge peut garder un clip tout seul à chaque kill. Les kills rapprochés vont dans le même clip, et tu choisis à partir de combien. À activer dans Paramètres > Kills.",
      "Nouveau : le nombre de kills s’affiche sur chaque clip, avec un tri et un filtre.",
      "Détection prévue pour 19 jeux ou séries, dont League of Legends, Counter-Strike 2, Dota 2, Valorant, Fortnite, Apex Legends, Overwatch 2 et Minecraft. Pour certains, il faut indiquer ton pseudo. Rien n’est lu dans la mémoire du jeu.",
      "Cette détection est toute nouvelle et a surtout été testée avec des parties simulées : si un jeu rate des kills, dis-le-nous sur GitHub.",
      "Nouveau : une nouvelle interface, à activer dans Paramètres. L’ancienne reste celle par défaut et tu peux y revenir à tout moment. Une présentation animée te la montre après la mise à jour.",
      "Nouveau : tes clips sont rangés par partie, et passer la souris sur un clip le parcourt sans l’ouvrir.",
      "Nouveau : trie une partie au clavier (jeter, favori ou garder). Rien n’est supprimé avant ta validation.",
      "Nouveau : l’éditeur coupe directement sur les images de la vidéo. Un passage retiré peut être remis, et le cadre passe en 9:16, 1:1 ou libre.",
      "Nouveau : export en un clic pour Discord, YouTube, le format vertical, GIF ou WebP.",
      "Nouveau : Ctrl+K trouve un clip, une action ou un réglage.",
      "Correction : la capture d’une fenêtre n’est plus noire sur un écran HDR.",
      "Correction : l’interface ne se bloque plus une seconde à la lecture du premier clip.",
      "Correction : un clip est reconnu même si son dossier contient des accents et que la casse du chemin diffère.",
      "Correction : les dates des clips s’affichent en français.",
    ],
    url: "https://github.com/Lololegeek/ClipForge/releases/tag/v1.4.0",
  },
  {
    version: "1.3.0",
    date: "20 décembre 2026",
    summary: "Les clips .cfclip s’ouvrent et s’exportent directement depuis l’Explorateur Windows.",
    changes: [
      "Nouveau : un double-clic sur un .cfclip l’ouvre dans l’éditeur de ClipForge, même s’il vient d’un autre dossier (il rejoint alors ta bibliothèque).",
      "Nouveau : clic droit sur un .cfclip > « Exporter en MP4 avec ClipForge » pour le partager sans ouvrir l’appli. Sous Windows 11, l’option est dans « Afficher plus d’options ».",
      "ClipForge devient l’application par défaut des .cfclip, avec son icône (version installée ; la version ZIP portable ne modifie pas Windows).",
      "Correction : la notification de sauvegarde affiche le nom du .cfclip au lieu de celui du MP4 temporaire.",
    ],
    url: "https://github.com/Lololegeek/ClipForge/releases/tag/v1.3.0",
  },
  {
    version: "1.2.0",
    date: "20 décembre 2026",
    summary: "Des clips beaucoup plus légers, avec le nouveau format .cfclip.",
    changes: [
      "Nouveau : les clips sont rangés au format .cfclip de ClipForge, sans réencodage et souvent plus légers. Clic droit > Exporter en MP4 pour les partager.",
      "Nouveau : réglage « Compression haute (AV1) » pour des clips encore plus petits, réencodés en arrière-plan à basse priorité.",
      "Correction : raccourcir un clip ne peut plus effacer le replay complet.",
      "Correction : un replay raté ne fausse plus le clip suivant.",
      "Correction : dans l’aperçu, le son au-dessus de 100 % ne se transforme plus en bruit.",
      "Correction : le filtre « Sans jeu » n’affiche plus 0 clip, et les fichiers temporaires ne deviennent plus des clips.",
      "Correction : l’export du diaporama ne reste plus bloqué, et le rapport de diagnostic ne fait plus planter à la fermeture.",
      "Mises à jour plus sûres : l’installateur écrit sur le disque est vérifié.",
    ],
    url: "https://github.com/Lololegeek/ClipForge/releases/tag/v1.2.0",
  },
  {
    version: "1.1.0",
    date: "6 décembre 2026",
    summary: "Ton profil Discord affiche ce que tu clippes, et le son peut venir d’une autre application.",
    changes: [
      "Nouveau : ton profil Discord affiche « Clippe <jeu> avec ClipForge » pendant que tu clippes, avec un bouton pour télécharger ClipForge. Désactivable dans les réglages.",
      "Nouveau : le son d’une application peut être enregistré même si tu filmes une autre fenêtre (par exemple Discord pendant qu’un jeu est capturé).",
      "Nouveau : configuration recommandée selon ton PC (Léger, Équilibré ou Maximum), proposée à l’installation. Seuls les réglages de capture changent, tes dossiers et raccourcis restent les mêmes.",
      "Correction : un clip sauvegardé juste après le lancement du replay n’est plus noir (issue n° 1).",
      "Mises à jour plus sûres : une mise à jour sans somme de contrôle est refusée, et les fichiers remplacés sont sauvegardés et restaurés automatiquement en cas d’échec.",
      "Un guide de contribution est ajouté pour celles et ceux qui veulent proposer des modifications.",
    ],
    url: "https://github.com/Lololegeek/ClipForge/releases/tag/v1.1.0",
  },
  {
    version: "1.0.1",
    date: "14 novembre 2026",
    summary: "Correction des clips entièrement noirs.",
    changes: [
      "Correction : sur certains écrans (HDR ou détectés comme tels), les clips et enregistrements d’écran étaient entièrement noirs. La capture est maintenant forcée en couleurs normales (SDR).",
    ],
    url: "https://github.com/Lololegeek/ClipForge/releases/tag/v1.0.1",
  },
  {
    version: "1.0.0",
    date: "12 novembre 2026",
    summary: "La première version officielle : plus légère pour ta carte graphique, avec diaporama, envoi Discord et mises à jour allégées.",
    changes: [
      "Résolution native de ton écran par défaut, curseur affiché ou non.",
      "Raccourcis avec Ctrl / Alt / Maj, touche pour poser un repère, push-to-talk pour le micro.",
      "Pistes audio séparées (jeu et micro) dans les clips.",
      "Réglages par jeu : chaque jeu peut avoir sa durée, sa qualité et son dossier.",
      "Charge de la carte graphique réduite : l’encodage matériel (AMD / NVIDIA) demande environ 40 % de travail en moins.",
      "Reprise automatique après une mise en veille.",
      "Diaporama de tes clips avec un récap à la fin, à enregistrer en image ou à exporter en vidéo MP4.",
      "Envoi vers Discord d’un clic, ou automatiquement après chaque clip.",
      "Noms de fichiers personnalisés ({jeu}, {date}, {heure}) et un dossier par jeu.",
      "Dossier surveillé : les vidéos ajoutées dedans apparaissent toutes seules ; glisser-déposer pour importer.",
      "Export : filigrane, volume égalisé et bouton pour annuler un export.",
      "Mises à jour plus légères : seuls les fichiers modifiés sont téléchargés.",
      "Nouvel écran d’accueil, notifications cliquables, rapport de diagnostic en un clic et nettoyage automatique des vieux clips.",
    ],
    url: "https://github.com/Lololegeek/ClipForge/releases/tag/v1.0.0",
  },
  {
    version: "0.9.0",
    date: "28 octobre 2026",
    summary: "Une interface plus nette, et un mode pour simplement regarder ses clips.",
    changes: [
      "Éditeur : nouveau mode « Regarder » où la vidéo prend toute la place, sans les outils de montage.",
      "Plein écran pour les clips (touche F, double-clic ou bouton, Échap pour sortir).",
      "Interface rafraîchie : textes plus clairs, sans jargon technique, et boutons plus doux.",
      "Messages d’erreur réécrits pour dire ce qui se passe et quoi faire.",
    ],
    url: "https://github.com/Lololegeek/ClipForge/releases/tag/v0.9.0",
  },
  {
    version: "0.8.0",
    date: "28 octobre 2026",
    summary: "Marqueurs, pistes audio séparées, recadrage, presets d’export et une bibliothèque qui se range toute seule.",
    changes: [
      "Pistes audio séparées : le jeu et le micro sont enregistrés à part, et l’éditeur règle le volume de chacun.",
      "Deux durées de clip : F8 garde la durée choisie, Maj+F8 garde tout le tampon.",
      "Marqueurs posés d’une touche pendant la partie, visibles sur la timeline de l’éditeur (N / Maj+N pour naviguer).",
      "Touche pour couper le micro, ou mode push-to-talk.",
      "Son de confirmation à la sauvegarde d’un clip.",
      "Nettoyage automatique du stockage (taille max et/ou ancienneté) vers la corbeille Windows ; les favoris sont protégés.",
      "Bibliothèque : filtre par jeu et sélection multiple (favoris, tags, corbeille en lot).",
      "Éditeur : recadrage (libre, 16:9, 9:16, 1:1) et capture d’une image en PNG, copiée dans le presse-papiers.",
      "Presets d’export Discord (moins de 10 Mo), YouTube et vertical 9:16, plus l’export GIF et WebP animé.",
      "Accueil : images perdues par l’encodeur et taille du tampon en mémoire.",
    ],
    url: "https://github.com/Lololegeek/ClipForge/releases/tag/v0.8.0",
  },
  {
    version: "0.7.0",
    date: "25 octobre 2026",
    summary: "Les réglages se modifient pendant le replay, la capture de jeu est plus fiable et le micro est plus simple à activer.",
    changes: [
      "Plus besoin d’arrêter la capture : « Appliquer » enregistre les réglages et redémarre le replay automatiquement avec les nouvelles valeurs. Les options de l’application (barre des tâches, mises à jour, touche de sauvegarde…) s’appliquent sans interruption.",
      "Capture de jeu : si le hook ne répond pas au bout de quelques secondes, ClipForge bascule sur la capture de la fenêtre du jeu (Windows Graphics Capture) au lieu de laisser un replay noir.",
      "Nouvelle option « Micro par défaut de Windows » dans les réglages audio, en plus de la liste des micros.",
      "Si le micro choisi est indisponible, le replay démarre quand même, sans micro, et vous prévient.",
    ],
    url: "https://github.com/Lololegeek/ClipForge/releases/tag/v0.7.0",
  },
  {
    version: "0.6.0",
    date: "25 octobre 2026",
    summary: "Le replay est actif dès le lancement, et clips, éditeur et miniatures s’affichent plus vite.",
    changes: [
      "Instant Replay démarre automatiquement dès l’ouverture de ClipForge, redémarre après un changement de réglages et retente en cas d’erreur. Une option permet de le désactiver.",
      "Les miniatures sont générées en parallèle, avec priorité aux clips que vous venez de sauvegarder.",
      "La grille de clips réutilise ses éléments et met les miniatures en cache pour défiler plus fluidement.",
      "L’éditeur affiche la miniature instantanément avant la vidéo; le déplacement sur la barre de lecture est lissé côté audio.",
      "Nouveaux raccourcis de l’éditeur : image par image avec , et . et coupure du son avec M.",
      "Un avertissement apparaît quand l’espace disque passe sous 2 Go.",
    ],
    url: "https://github.com/Lololegeek/ClipForge/releases/tag/v0.6.0",
  },
  {
    version: "0.5.0",
    date: "20 octobre 2026",
    summary: "Une bibliothèque plus rapide, un montage plus pratique et une capture plus résiliente.",
    changes: [
      "La bibliothèque évite de réanalyser les clips inchangés, réutilise les miniatures et met à jour les lignes sans recharger toute la liste.",
      "La recherche traite % et _ comme des caractères normaux. Les raccourcis Ctrl+F et Échap facilitent son utilisation.",
      "L’éditeur gagne les repères en mm:ss, l’aperçu de plage, une barre de découpe retravaillée et des raccourcis clavier pour lire, découper et annuler.",
      "Si l’encodeur matériel ne démarre plus ou échoue, ClipForge peut reprendre en H.264 logiciel. Le tampon repart à zéro et l’enregistrement manuel en cours s’arrête.",
    ],
    url: "https://github.com/Lololegeek/ClipForge/releases/tag/v0.5.0",
  },
  {
    version: "0.4.0",
    date: "19 octobre 2026",
    summary: "Les actions de clip sont recentrées et plus faciles à lire.",
    changes: [
      "Les points du menu d’actions sont maintenant centrés dans leur bouton.",
      "La version de l’application et de son installateur passe à 0.4.0.",
    ],
    url: "https://github.com/Lololegeek/ClipForge/releases/tag/v0.4.0",
  },
  {
    version: "0.3.0",
    date: "19 octobre 2026",
    summary: "ClipForge se concentre sur la sauvegarde des replays.",
    changes: [
      "Une seule touche configurable sauvegarde le replay (F8 par défaut, F1 à F24 disponibles).",
      "Les commandes de capture d’écran et d’enregistrement manuel quittent l’interface; F9 et F10 ne sont plus réservées.",
      "Les téléchargements de mise à jour sont écrits dans un fichier temporaire et vérifiés avec le SHA-256 de GitHub avant installation.",
    ],
    url: "https://github.com/Lololegeek/ClipForge/releases/tag/v0.3.0",
  },
  {
    version: "0.2.0",
    date: "19 octobre 2026",
    summary: "Retour de capture plus clair et raccourcis mieux protégés.",
    changes: [
      "Notifications facultatives pour les clips, les enregistrements et les erreurs.",
      "Les appuis répétés sur les raccourcis sont limités pour éviter les sauvegardes en double.",
      "Ajout du démarrage à l’ouverture de session et du téléchargement facultatif des mises à jour.",
    ],
    url: "https://github.com/Lololegeek/ClipForge/releases/tag/v0.2.0",
  },
  {
    version: "0.1.1",
    date: "19 octobre 2026",
    summary: "Les icônes Windows reprennent le logo du site.",
    changes: [
      "Correction de l’icône de l’application, de la fenêtre, de la barre des tâches et des raccourcis Windows.",
      "Les clips et les réglages existants sont préservés pendant la mise à jour.",
    ],
    url: "https://github.com/Lololegeek/ClipForge/releases/tag/v0.1.1",
  },
  {
    version: "0.1.0",
    date: "19 octobre 2026",
    summary: "Première version publique pour Windows x64.",
    changes: [
      "Replay hors ligne, bibliothèque locale et montage MP4 non destructif.",
      "Installateur par utilisateur sans droits administrateur, compte ou activation en ligne.",
      "Le logo du site est partagé par l’application, la barre des tâches et la zone de notification.",
    ],
    url: "https://github.com/Lololegeek/ClipForge/releases/tag/v0.1.0",
  },
];

export default function ChangelogPage() {
  return (
    <div className="mx-auto w-[min(60rem,100%-2rem)] py-16 sm:w-[min(60rem,100%-3rem)] sm:py-24">
      <header className="mb-14 max-w-2xl">
        <p className="text-accent mb-4 font-mono text-sm tracking-widest uppercase">
          Historique des versions
        </p>
        <h1 className="text-5xl font-semibold tracking-tight sm:text-6xl">Changelog.</h1>
        <p className="text-muted mt-5 text-lg">
          Les changements de ClipForge, version après version. Pour les fichiers et les sommes de
          contrôle, ouvre la release correspondante sur GitHub.
        </p>
      </header>

      <div className="border-line ml-2 border-l">
        {releases.map((release, index) => (
          <article
            key={release.version}
            className={`relative pb-12 pl-8 sm:pl-10 ${index === releases.length - 1 ? "pb-0" : ""}`}
          >
            <span className="bg-accent absolute top-1 left-[-5px] size-2.5 rounded-full ring-4 ring-[var(--canvas)]" />
            <div className="flex flex-wrap items-center gap-x-4 gap-y-2">
              <h2 className="text-ink font-mono text-2xl font-semibold">v{release.version}</h2>
              <span className="text-muted font-mono text-xs tracking-wider uppercase">
                {release.date}
              </span>
              {index === 0 && (
                <span className="bg-accent-surface text-accent rounded-full px-2.5 py-1 font-mono text-xs">
                  Dernière version
                </span>
              )}
            </div>
            <p className="text-ink mt-3 text-lg">{release.summary}</p>
            <ul className="text-muted mt-5 grid gap-3">
              {release.changes.map((change) => (
                <li key={change} className="relative pl-5 before:absolute before:top-[0.65em] before:left-0 before:size-1.5 before:rounded-full before:bg-current">
                  {change}
                </li>
              ))}
            </ul>
            <Link
              href={release.url}
              className="text-accent hover:text-ink mt-5 inline-flex items-center gap-1.5 text-sm transition-colors"
              target="_blank"
              rel="noreferrer"
            >
              Notes et téléchargements <ArrowUpRight className="size-4" />
            </Link>
          </article>
        ))}
      </div>

      <p className="text-muted border-line mt-16 border-t pt-6 text-sm">
        <Link className="text-accent hover:text-ink transition-colors" href={RELEASES_URL} target="_blank" rel="noreferrer">
          Toutes les releases GitHub <ArrowUpRight className="ml-1 inline size-3.5" />
        </Link>
      </p>
    </div>
  );
}
