/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author Tsukini

File Name:
##  @file texts.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/ui/gui/texts.hpp"

_nodiscard x::design::Texts xscene::ui::gui::gui_texts(const x::design::Language language)
{
    x::design::Texts texts(language);

    texts.add("gui.title", "Scenes", "Scènes");
    texts.add("gui.subtitle", "What a scene opens and runs", "Ce qu'une scène ouvre et lance");
    texts.add("gui.load", "Load", "Charger");
    texts.add("gui.snapshot", "Snapshot", "Capturer");
    texts.add("gui.new", "New", "Nouvelle");
    texts.add("gui.edit", "Edit", "Modifier");
    texts.add("gui.import", "Import", "Importer");
    texts.add("gui.remove", "Delete", "Supprimer");
    texts.add("gui.approve", "Approve", "Approuver");
    texts.add("gui.empty", "No scene yet. A scene opens your terminals and applications again, in one go.", "Aucune scène. Une scène rouvre terminaux et applications d'un seul geste.");
    texts.add("gui.empty.snapshot", "Snapshot what is open", "Capturer ce qui est ouvert");
    texts.add("gui.empty.new", "Write one", "En écrire une");
    texts.add("gui.search", "Search a scene (Ctrl+F)", "Chercher une scène (Ctrl+F)");
    texts.add("gui.search.none", "No scene matches \"{name}\"", "Aucune scène ne correspond à « {name} »");
    texts.add("gui.tip.load", "Open what the scene describes (Enter)", "Ouvrir ce que la scène décrit (Entrée)");
    texts.add("gui.tip.close", "Close what this scene opened, asked first", "Fermer ce que la scène a ouvert, après confirmation");
    texts.add("gui.tip.edit", "Open its file in your editor (Ctrl+E)", "Ouvrir son fichier dans l'éditeur (Ctrl+E)");
    texts.add("gui.tip.remove", "Delete the scene, asked first (Del)", "Supprimer la scène, après confirmation (Suppr)");
    texts.add("gui.tip.snapshot", "Save what is open now as a scene (Ctrl+S)", "Enregistrer ce qui est ouvert comme scène (Ctrl+S)");
    texts.add("gui.tip.new", "A starting scene to edit (Ctrl+N)", "Une scène de départ à modifier (Ctrl+N)");
    texts.add("gui.tip.import", "Add a scene from a file, or drop it on the window (Ctrl+O)", "Ajouter une scène depuis un fichier, ou le déposer sur la fenêtre (Ctrl+O)");
    texts.add("shortcut.load", "Load the chosen scene", "Charger la scène choisie");
    texts.add("shortcut.snapshot", "Snapshot what is open", "Capturer ce qui est ouvert");
    texts.add("shortcut.edit", "Edit the chosen scene", "Modifier la scène choisie");
    texts.add("shortcut.import", "Import a scene file", "Importer un fichier de scène");
    texts.add("shortcut.delete", "Delete the chosen scene (from the list)", "Supprimer la scène choisie (depuis la liste)");
    texts.add("status.planned", "planned", "prévu");
    texts.add("status.done", "done", "fait");
    texts.add("status.skipped", "skipped", "ignoré");
    texts.add("status.failed", "failed", "échec");
    texts.add("gui.invalid", "{name} (invalid)", "{name} (invalide)");
    texts.add("gui.unapproved", "{name} (not approved)", "{name} (non approuvée)");
    texts.add("gui.changed", "{name} (changed)", "{name} (modifiée)");
    texts.add("gui.loading", "Loading {name}...", "Chargement de {name}...");
    texts.add("gui.loaded", "{name} loaded", "{name} chargée");
    texts.add("gui.failed", "{name} loaded with failures", "{name} chargée avec des échecs");
    texts.add("gui.saved", "{name} saved from what is open", "{name} enregistrée d'après ce qui est ouvert");
    texts.add("gui.removed", "{name} deleted", "{name} supprimée");
    texts.add("gui.added", "{name} added", "{name} ajoutée");
    texts.add("gui.name", "Name of the scene", "Nom de la scène");
    texts.add("gui.replace", "Replace the scene {name}?", "Remplacer la scène {name} ?");
    texts.add("gui.delete", "Delete the scene {name}? Its file is removed.", "Supprimer la scène {name} ? Son fichier est effacé.");
    texts.add("gui.review.title", "Approve {name}?", "Approuver {name} ?");
    texts.add("gui.review.new", "This scene would do the following. Approve it only if you know every line.", "Cette scène ferait ceci. Ne l'approuver que si chaque ligne est connue.");
    texts.add("gui.review.changed", "This scene changed since it was approved. Read it again before approving.", "Cette scène a changé depuis son approbation. La relire avant d'approuver.");
    texts.add("gui.editor", "No application opened the file: {name}", "Aucune application n'a ouvert le fichier : {name}");
    texts.add("gui.close", "Close", "Fermer");
    texts.add("gui.close.others", "This scene closes the other applications. Close them? (No: they stay open)", "Cette scène ferme les autres applications. Les fermer ? (Non : elles restent ouvertes)");
    texts.add("gui.close.opened", "Close what {name} opened?", "Fermer ce que {name} a ouvert ?");
    texts.add("gui.closing", "Closing ({count})", "Fermeture ({count})");
    texts.add("gui.closing.left", "{closed} closed, {open} still open", "{closed} fermées, {open} encore ouvertes");
    texts.add("gui.closing.waiting", "waiting (unsaved work?)", "en attente (travail non enregistré ?)");
    texts.add("gui.force", "Force", "Forcer");
    texts.add("gui.closed", "What {name} opened is closed", "Ce que {name} a ouvert est fermé");
    texts.add("gui.nothing", "Nothing of {name} to close", "Rien de {name} à fermer");
    texts.add("gui.restore", "Restore", "Restaurer");
    texts.add("gui.restore.name", "Before the restart", "Avant le redémarrage");
    texts.add("gui.restore.question", "Open again what was there before the restart?", "Rouvrir ce qui était là avant le redémarrage ?");
    texts.add("gui.busy", "A scene is loading", "Une scène est en cours de chargement");
    texts.add("gui.running", "xscene is already open", "xscene est déjà ouvert");
    texts.add("gui.login.title", "Login rules", "Règles de connexion");
    texts.add("gui.login.countdown", "Closing in {count} s", "Fermeture dans {count} s");
    texts.add("gui.login.rules", "Asked to close: {names}", "Fermeture demandée à : {names}");
    texts.add("gui.login.now", "Close now", "Fermer maintenant");
    texts.add("gui.record.state", "{count} steps, {key} stops", "{count} étapes, {key} arrête");
    texts.add("gui.record.hidden", "Password: not recorded, ends with Enter or Tab", "Mot de passe : non enregistré, finit par Entrée ou Tab");
    texts.add("gui.record.password", "Password next", "Mot de passe ensuite");
    texts.add("gui.record.stop", "Stop", "Arrêter");
    texts.add("gui.record.review", "Check and edit the steps before saving", "Vérifier et corriger les étapes avant d'enregistrer");
    texts.add("gui.record.warning", "Everything typed in other windows is recorded, passwords too, unless \"Password next\" is on",
        "Tout ce qui est tapé dans les autres fenêtres est enregistré, mots de passe compris, sauf si « Mot de passe ensuite » est actif");
    texts.add("gui.record.empty", "No step left to save", "Plus aucune étape à enregistrer");
    texts.add("gui.record.nothing", "Nothing was recorded", "Rien n'a été enregistré");
    texts.add("gui.record.save", "Save", "Enregistrer");
    texts.add("gui.tray.load", "Load {name}", "Charger {name}");
    texts.add("gui.tray.snapshot", "Snapshot...", "Capturer...");
    return texts;
}
