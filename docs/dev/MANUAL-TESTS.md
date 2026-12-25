# Checks by hand

What the unit tests cannot reach: the real desktop, terminals and programs.

The CI runs a part of this list:

- virtual X11 with openbox, installed package (`scripts/smoke_x11.sh`): 1-4, 7-10, 17-20, 24, 25, 27, 33, 35, 41, and the X11 half of 43 and 44. It covers only a part of 5, 16, 21, 23, 29, 31, 32 and 39.
- real Windows (`scripts/smoke_windows.ps1`): 45 and 48.

The real desktops, logins and devices stay by hand.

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

## Recording
33. `xscene record try --after terminal:1`, type a command, `Ctrl+]`: the steps shown are what was typed.
34. In a recording run `sudo -k true`: the password is a `secret:` step, never in the list.
35. Play the recorded macro with `xscene load try`.
36. On X11, `xscene record try --global`: the window stays on top, the count grows, its own clicks are not recorded.
37. `Password next`, type, change window: nothing of the password in the review.
38. `ctrl+alt+end` ends it; `Cancel` writes nothing.
39. In a recording: `read -s v` then a value, `ssh` to a test host, `sudo -S -k true`: each is a `secret:` step.
40. In a recording open `vim`, `htop` and a shell with a custom prompt, change of window: no reply is a step.
41. A recording with `Ctrl+F3` and `Alt+]`: both stay steps.
42. After `record --global` stops: the password warning stays, the list is editable, a bad line is refused, `Save` keeps the edit.

## X11 and Sway
43. On each: `xscene snapshot now`, close, `xscene load now`: windows come back on their workspace.
44. On each: a macro typed into its window, and `close_others` asking first.

## Windows
45. The zip on a clean machine: `xscene.exe --version` and `--gui` start.
46. A scene with a Windows Terminal tab and split, an app placed, then `close_others`.
47. An elevated window: refused and said, the rest of the load goes on.
48. `xscene startup disable <name>`: off in the Task Manager; `startup restore`: on again.
49. An entry of every user: `disable` says an administrator is needed, nothing changes.
50. `xscene auto on` and `login on`: both start at the next login.
