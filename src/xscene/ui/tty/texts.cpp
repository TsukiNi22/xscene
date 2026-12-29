/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 29/12/2026 by @author Tsukini

File Name:
##  @file texts.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/ui/tty/texts.hpp"

_nodiscard x::design::Texts xscene::ui::tty::tty_texts(const x::design::Language language)
{
    x::design::Texts texts(language);

    /* list */
    texts.add("tty.scenes", "Scenes", "Scènes");
    texts.add("tty.none", "none: press n", "aucune : n");
    texts.add("tty.nomatch", "no match", "aucun résultat");
    texts.add("tty.empty", "No scene yet. A scene opens your terminals and applications again, in one go.", "Aucune scène. Une scène rouvre terminaux et applications d'un seul geste.");
    texts.add("tty.empty.snapshot", "s: snapshot what is open", "s : capturer ce qui est ouvert");
    texts.add("tty.empty.new", "n: write one", "n : en écrire une");

    /* state of a scene */
    texts.add("tty.changed", "{name} (changed)", "{name} (modifiée)");
    texts.add("tty.unapproved", "{name} (not approved)", "{name} (non approuvée)");
    texts.add("tty.invalid", "{name} (invalid)", "{name} (invalide)");

    /* actions under way and their results */
    texts.add("tty.loading", "loading {name}", "chargement de {name}");
    texts.add("tty.loading.status", "loading...", "chargement...");
    texts.add("tty.closing", "closing...", "fermeture...");
    texts.add("tty.forcing", "forcing...", "fermeture forcée...");
    texts.add("tty.restoring", "restoring...", "restauration...");
    texts.add("tty.restoring.title", "restoring", "restauration");
    texts.add("tty.progress", "{closed} closed, {open} still open", "{closed} fermée(s), {open} encore ouverte(s)");
    texts.add("tty.closed", "closed", "fermé");
    texts.add("tty.stuck", "{count} could not be closed", "{count} impossible(s) à fermer");
    texts.add("tty.loaded", "{name} loaded", "{name} chargée");
    texts.add("tty.loaded.failures", "{name} loaded with failures", "{name} chargée avec des échecs");
    texts.add("tty.still", "{count} still open: f forces", "{count} encore ouverte(s) : f force");
    texts.add("tty.restored", "restored", "restauré");
    texts.add("tty.restored.failures", "restored with failures", "restauré avec des échecs");
    texts.add("tty.nothing", "nothing of {name} to close", "rien de {name} à fermer");
    texts.add("tty.saved", "{name} saved from what is open", "{name} enregistrée depuis ce qui est ouvert");
    texts.add("tty.edited", "{name} saved", "{name} enregistrée");
    texts.add("tty.removed", "{name} deleted", "{name} supprimée");
    texts.add("tty.busy", "still working: quit when it ends", "en cours : quitter à la fin");

    /* questions */
    texts.add("tty.ask.restore", "Open again what was there before the restart?", "Rouvrir ce qui était là avant le redémarrage ?");
    texts.add("tty.ask.others", "Close the other applications? (no: they stay)", "Fermer les autres applications ? (non : elles restent)");
    texts.add("tty.ask.close", "Close what {name} opened?", "Fermer ce que {name} a ouvert ?");
    texts.add("tty.ask.changed", "Changed: approve {name}?", "Modifiée : approuver {name} ?");
    texts.add("tty.ask.approve", "Approve and load {name}?", "Approuver et charger {name} ?");
    texts.add("tty.ask.replace", "Replace the scene {name}?", "Remplacer la scène {name} ?");
    texts.add("tty.ask.new", "Name of the new scene", "Nom de la nouvelle scène");
    texts.add("tty.ask.snapshot", "Save what is open as the scene", "Enregistrer ce qui est ouvert sous le nom");
    texts.add("tty.ask.force", "Force them? What is not saved is lost", "Forcer ? Ce qui n'est pas enregistré est perdu");
    texts.add("tty.ask.delete", "Delete the scene {name}?", "Supprimer la scène {name} ?");

    /* key hints */
    texts.add("tty.hint.load", "load", "charger");
    texts.add("tty.hint.close", "close", "fermer");
    texts.add("tty.hint.snapshot", "snapshot", "capturer");
    texts.add("tty.hint.new", "new", "nouvelle");
    texts.add("tty.hint.edit", "edit", "modifier");
    texts.add("tty.hint.delete", "delete", "supprimer");
    texts.add("tty.hint.refresh", "refresh", "relire");
    texts.add("tty.hint.filter", "filter", "filtrer");
    texts.add("tty.hint.force", "force", "forcer");
    texts.add("tty.hint.scroll", "scroll", "défiler");
    texts.add("tty.hint.list", "list", "liste");
    texts.add("tty.hint.details", "details", "détails");
    texts.add("tty.hint.keep", "keep", "garder");
    texts.add("tty.hint.clear", "clear", "effacer");
    texts.add("tty.hint.help", "help", "aide");
    texts.add("tty.hint.quit", "quit", "quitter");

    /* help */
    texts.add("tty.help", "Keys", "Touches");
    texts.add("tty.key.load", "enter - load the chosen scene", "entrée - charger la scène choisie");
    texts.add("tty.key.close", "c - close what it opened", "c - fermer ce qu'elle a ouvert");
    texts.add("tty.key.snapshot", "s - save what is open as a scene", "s - enregistrer ce qui est ouvert");
    texts.add("tty.key.new", "n - write a new scene", "n - écrire une nouvelle scène");
    texts.add("tty.key.edit", "e - edit its file", "e - modifier son fichier");
    texts.add("tty.key.delete", "d - delete it", "d - la supprimer");
    texts.add("tty.key.filter", "/ - filter the names (esc clears)", "/ - filtrer les noms (échap efface)");
    texts.add("tty.key.scroll", "tab - read the details: arrows, page up and down", "tab - lire les détails : flèches, page haut et bas");
    texts.add("tty.key.force", "f - force what stayed open", "f - forcer ce qui est resté ouvert");
    texts.add("tty.key.refresh", "r - read the scenes again", "r - relire les scènes");
    texts.add("tty.key.quit", "q - quit", "q - quitter");

    /* state of an item of a load */
    texts.add("status.planned", "planned", "prévu");
    texts.add("status.done", "done", "fait");
    texts.add("status.skipped", "skipped", "ignoré");
    texts.add("status.failed", "failed", "échec");

    return texts;
}
