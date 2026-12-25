# Architecture

Rules: [common architecture of xsuite](https://github.com/TsukiNi22/libx/blob/main/docs/dev/ARCHITECTURE.md).

```text
xscene/
├── include/xscene/ · src/xscene/ · tests/
│   ├── core/                 no interface
│   │   ├── scene/            model, store, trust of imported scenes
│   │   ├── apply/            plan, load, switch, close, snapshot
│   │   ├── app/              launch and window matching
│   │   ├── terminal/         driver interface, one per terminal, tmux
│   │   ├── macro/            script, record, replay
│   │   └── startup/          autostart review, login rules
│   ├── platform/
│   │   ├── linux/            gnome/, kde/, hyprland/, sway/, x11/
│   │   └── windows/          windows, start-up entries, input
│   └── ui/
│       ├── tty/
│       └── gui/              Qt window, tray, closing popup
└── extension/                GNOME Shell extension
```

| Replaced by libx | In xscene |
| ---------------- | --------- |
| `desktop` (window, input, clipboard) | most of `platform/`, macro replay |
| `term` | recording in a terminal, TUI |
| `app` (autostart, single instance) | part of `startup/` |
| `app` (`run_main`, `join`, `shell_quote`) | entry point, listed values, the shell line of a pane |
| `ui`, `suite` | theme, packaging |
