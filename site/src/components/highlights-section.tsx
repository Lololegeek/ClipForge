import Image from "next/image";
import { Reveal } from "@/components/reveal";
import { Section, SectionTitle } from "@/components/sections";

const HIGHLIGHTS = [
  {
    title: "Le best-of d’une partie",
    body: "Tes meilleurs kills réunis dans une vidéo, à la demande ou tout seul quand tu fermes le jeu.",
  },
  {
    title: "Ralenti et zoom sur un kill",
    body: "Un clic dans l’éditeur, ou la touche Z. Tu choisis ensuite la zone agrandie.",
  },
  {
    title: "Des clips sur ton téléphone",
    body: "Scanne le QR code : la vidéo passe par ton Wi-Fi, sans cloud ni compte.",
  },
  {
    title: "Export sans perte",
    body: "Presque instantané quand tu as seulement coupé le début et la fin.",
  },
  {
    title: "Tes stats",
    body: "Kills par jour et par jeu, records et meilleur clip de la semaine.",
  },
  {
    title: "La voix de Discord à part",
    body: "Sur sa propre piste, pour la baisser ou la couper après coup.",
  },
] as const;

const basePath = process.env.NEXT_PUBLIC_BASE_PATH ?? "";

/** What ClipForge does with a clip once it is saved. */
export function HighlightsSection() {
  return (
    <Section id="nouveautes">
      <SectionTitle>
        Le montage,
        <br />
        presque tout seul.
      </SectionTitle>
      <Reveal className="mt-12 grid items-center gap-8 lg:grid-cols-[7fr_5fr] lg:gap-14">
        <figure>
          <Image
            src={`${basePath}/sous-titres.jpg`}
            alt="Vidéo exportée par ClipForge avec le sous-titre « Couvre-moi, je recharge. »"
            width={1280}
            height={720}
            className="h-auto w-full rounded-xl"
          />
          <figcaption className="text-muted mt-3 text-sm">
            Export réel, voix de synthèse. Vidéo :{" "}
            <a
              className="underline underline-offset-4"
              href="https://peach.blender.org/"
              target="_blank"
              rel="noopener noreferrer"
            >
              Big Buck Bunny, © Blender Foundation
            </a>{" "}
            (
            <a
              className="underline underline-offset-4"
              href="https://creativecommons.org/licenses/by/3.0/"
              target="_blank"
              rel="noopener noreferrer"
            >
              CC BY 3.0
            </a>
            ).
          </figcaption>
        </figure>
        <div>
          <h3 className="text-3xl font-semibold tracking-tight">Des sous-titres automatiques</h3>
          <p className="text-muted mt-4 text-lg">
            ClipForge écrit ce que tu dis, en français et dans 24 autres langues. Tu corriges un mot
            ou tu changes le style quand tu veux.
          </p>
          <p className="text-muted mt-4">
            Tout se passe sur ton PC : avec la carte graphique si possible, sinon le processeur. Un
            modèle de 669 Mo est téléchargé la première fois.
          </p>
        </div>
      </Reveal>
      <ul className="mt-16 grid gap-x-14 gap-y-10 sm:grid-cols-2 lg:grid-cols-3">
        {HIGHLIGHTS.map((h) => (
          <li key={h.title}>
            <h3 className="text-xl font-semibold tracking-tight">{h.title}</h3>
            <p className="text-muted mt-2">{h.body}</p>
          </li>
        ))}
      </ul>
    </Section>
  );
}
