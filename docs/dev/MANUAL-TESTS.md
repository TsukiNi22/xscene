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

## Snapshot
9. Open a terminal in a folder, a tmux session and a browser, then `xscene snapshot now --dry-run`: each appears once.
10. `xscene snapshot now`, close them, `xscene load now`: they come back at their place.
11. A terminal holding several windows in one process: check the folder of each.

## GNOME extension
12. Enable it, then `xscene --doctor`: windows `Ok`.
13. `gdbus call` of `ListWindows` from another program is refused (`AccessDenied`).

## Window and tray
14. `xscene --gui`: load, snapshot, new, edit, import, delete; an unapproved scene shows its lines first.
15. Close the window with a tray: it stays in the tray, a load from there notifies. Without a tray, it quits.
16. A second `xscene --gui` says it is already open. Light and dark both readable.

## Closing apps
17. A scene with `close_others = true`, an unsaved editor open: asked first, the others close, the editor is listed.
18. `Cancel`: the editor stays. `Force`: it is killed.
19. The desktop shell, a `keep` app, xcluster and the terminal running `xscene` are never listed.
20. From inside tmux: `close_others` does not list the terminal that holds the session.

## Automatic snapshot
21. `xscene auto on`, log out and in: one `xscene` runs in the background.
22. Restart the computer, open `xscene`: the earlier session is offered once, `No` is not asked again.
23. `xscene auto off`: nothing of `xscene` starts at the next login.

## Macros
24. A macro `keys = ["text:echo ok", "enter"]` after a terminal: typed there, nowhere else.
25. Click another window while a long `text:` is typed: the macro stops, nothing goes to the other window.
26. `secret:<name>` with a locked keyring: asked by the keyring, then typed; nothing of it on the terminal.
27. Accents and another keyboard layout: the text comes out as written.
28. Without access to `/dev/uinput`: the load says why, everything else still opens.

## Start-up and login
29. `xscene startup disable <name>`, log out and in: it does not start. `startup restore`: it starts again.
30. The entry disabled by xscene is shown as off by the settings of the desktop.
31. `xscene login on` with a rule, log in: the countdown shows, `Cancel` leaves everything open.
32. Let it end: the app is asked to close, an unsaved one stays listed, `Force` only on the click.
