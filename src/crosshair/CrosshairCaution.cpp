#include "CrosshairCaution.h"
#include <QHash>
namespace cf {
CrosshairCaution crosshairCaution(const QString &executable) {
    using enum CrosshairCaution::Level;
    static const QHash<QString, CrosshairCaution> known{
        // Patch notes 11.00: third-party overlays "such as Crosshair X" are against the fair use policy, and
        // the game
        // refuses to start next to them. https://www.reachthefinals.com/patchnotes/11-00
        {"discovery.exe",
         {Forbidden, "The Finals",
          "The Finals interdit les viseurs ajoutés par un autre logiciel. Il ne s'y affiche jamais."}},
        // Anticheat update, season 4: no crosshair overlay that can be modified while it runs, which ours
        // can.
        // https://www.ea.com/games/battlefield/battlefield-6/news/battlefield-6-anticheat-update-season-4
        {"bf6.exe",
         {Forbidden, "Battlefield 6",
          "Battlefield 6 interdit les viseurs modifiables ajoutés par un autre logiciel. Il ne s'y affiche "
          "jamais."}},
        // Nothing about crosshairs, but "better to be safe and not use it" for any program a player has
        // doubts about.
        // https://support.riotgames.com/en-us/valorant/account/third-party-applications
        {"valorant-win64-shipping.exe",
         {Unclear, "Valorant",
          "Riot ne dit pas si c'est autorisé et conseille d'éviter un logiciel en cas de doute. Éteint tant "
          "que tu ne choisis pas un viseur ici."}},
    };
    return known.value(QString(executable).replace('\\', '/').section('/', -1).toLower());
}
} // namespace cf
