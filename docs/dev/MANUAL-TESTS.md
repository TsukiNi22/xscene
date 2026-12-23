# Checks by hand

What the unit tests cannot reach: the real desktop, terminals and programs.

## Terminals and apps
1. `xscene new try`, add a terminal with `run = ["echo ok"]` and an app, then `xscene load try`.
2. The terminal opens in its folder, `ok` is printed, the app starts.
3. With `tmux = "try"`: load twice, the session is attached, its commands are not typed again.
4. Add a tab and a split: they appear in tmux (or in Windows Terminal).

## Windows
5. Give the app `workspace = 2`: its window moves there (GNOME, KDE, Hyprland).
6. Without the GNOME extension: the load says placing is not available, everything still opens.

## Detached start
7. Quit `xscene` after a load: the apps and terminals stay open.
8. `xscene edit try` runs `$EDITOR` on the current terminal.
