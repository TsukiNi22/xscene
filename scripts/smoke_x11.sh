#!/usr/bin/env bash
#
# Edition:
##  25/12/2026 by Tsukini
#
# File Name:
##  smoke_x11.sh
#
# File Description:
##  The checks of docs/dev/MANUAL-TESTS.md which need a desktop, on a virtual X11 server with openbox, with the
##  installed package (CI only: it starts, types into and closes windows). The numbers are the ones of the list
#

set -euo pipefail

if [[ "${CI:-}" != "true" ]]; then
    echo "smoke_x11.sh closes windows and types keys: it is run by CI only" >&2
    exit 2
fi

work=$(mktemp -d)
export HOME="$work/home" XDG_RUNTIME_DIR="$work/runtime" XDG_DATA_HOME="$work/data" XDG_CONFIG_HOME="$work/config"
export TMUX_TMPDIR="$work/tmux" XSCENE_HOME="$work/xscene"
export LANG=C.UTF-8 LC_ALL=C.UTF-8 SHELL=/bin/bash DISPLAY=:99 QT_QPA_PLATFORM=xcb
unset WAYLAND_DISPLAY TMUX XDG_CURRENT_DESKTOP XDG_SESSION_TYPE VISUAL EDITOR TERMINAL
mkdir -p "$HOME/proj" "$XDG_RUNTIME_DIR" "$XDG_DATA_HOME/applications" "$XDG_CONFIG_HOME/autostart" "$TMUX_TMPDIR" "$XSCENE_HOME/config"
chmod 700 "$XDG_RUNTIME_DIR"
printf 'PS1="probe$ "\n' > "$HOME/.bashrc"
cd "$HOME"

pids=()
cleanup() {
    tmux kill-server 2> /dev/null || true
    for pid in "${pids[@]}"; do kill -KILL "$pid" 2> /dev/null || true; done
    rm -rf "$work"
}
trap cleanup EXIT

fail() {
    echo "FAILED: $*" >&2
    echo "--- windows" >&2
    wmctrl -l -x -p >&2 || true
    exit 1
}

row() {
    echo
    echo "=== $*"
}

wait_for() {
    local what=$1
    shift
    for _ in $(seq 150); do
        if "$@"; then return 0; fi
        sleep 0.2
    done
    fail "timeout: $what"
}

# Windows by their WM class, as "instance.Class"
count() { wmctrl -l -x | awk -v class="$1" '$3 == class' | wc -l; }
has() { [[ "$(count "$1")" -eq "$2" ]]; }
desktop_of() { wmctrl -l -x | awk -v class="$1" '$3 == class {print $2; exit}'; }
none() { [[ -z "$(wmctrl -l)" ]]; }
attached() { [[ -n "$(tmux list-clients -t "=$1" 2> /dev/null)" ]]; }
detached() { ! attached "$1"; }
lines() { [[ -f "$1" ]] && [[ "$(wc -l < "$1")" -eq "$2" ]]; }
contains() { [[ -f "$1" ]] && grep -qF -- "$2" "$1"; }

close_all() {
    local id
    for id in $(wmctrl -l | awk '{print $1}'); do wmctrl -i -c "$id" || true; done
    wait_for "every window closed" none
}

open_window() {
    local class=$1
    xterm -class "$class" -T "$class" -e sleep 600 &
    pids+=("$!")
    wait_for "window $class" has "xterm.$class" 1
}

# Run a command in a terminal and answer its questions in order: answer <y/n letters> <command...>
cat > "$work/answer.exp" << 'EOF'
set timeout 60
set stty_init "rows 40 columns 120"
set answers [split [lindex $argv 0] ""]
spawn -noecho {*}[lrange $argv 1 end]
set asked 0
expect {
    -ex {[y/N]} { send -- "[lindex $answers $asked]\r"; incr asked; exp_continue }
    timeout { exit 124 }
    eof {}
}
lassign [wait] pid spawn_id os_error code
exit $code
EOF
answer() { expect -f "$work/answer.exp" -- "$@"; }

# Record a macro: record <scene> <what is typed, one chunk after the other...>
cat > "$work/record.exp" << 'EOF'
set timeout 60
set stty_init "rows 40 columns 120"
spawn -noecho xscene record [lindex $argv 0]
expect { -ex {probe$ } {} timeout { exit 124 } eof { exit 1 } }
foreach chunk [lrange $argv 1 end] {
    send -- $chunk
    sleep 1.5
}
send -- "\x1d"
expect { -ex {[y/N]} { send -- "y\r" } timeout { exit 124 } eof { exit 1 } }
expect { timeout { exit 124 } eof {} }
lassign [wait] pid spawn_id os_error code
exit $code
EOF
record() { expect -f "$work/record.exp" -- "$@"; }

# A scene written by hand, then approved
scene() {
    local name=$1 file
    file=$(xscene new "$name" | sed -n 's/^created: //p')
    cat > "$file"
    answer y xscene trust "$name" > /dev/null
}

cat > "$XDG_DATA_HOME/applications/probe-app.desktop" << 'EOF'
[Desktop Entry]
Type=Application
Name=Probe
Exec=env xterm -class XSceneProbe -T probe -e sleep 600
StartupWMClass=XSceneProbe
EOF

Xvfb "$DISPLAY" -screen 0 1280x800x24 -nolisten tcp > "$work/xvfb.log" 2>&1 &
pids+=("$!")
wait_for "the X server" bash -c 'xdotool getmouselocation > /dev/null 2>&1'
openbox --sm-disable > "$work/openbox.log" 2>&1 &
pids+=("$!")
wait_for "the window manager" bash -c 'wmctrl -m > /dev/null 2>&1'

xscene --version
xscene --doctor

row "1, 2, 5, 7: a terminal runs its commands, an application goes to its workspace, both stay after xscene"
scene try << 'EOF'
[[terminal]]
cwd = "~/proj"
run = ["pwd > ~/where.txt"]

[[app]]
id = "probe-app"
workspace = 2
EOF
xscene load try
wait_for "the command of the terminal" contains "$HOME/where.txt" "$HOME/proj"
wait_for "the terminal" has xterm.XTerm 1
wait_for "the application" has xterm.XSceneProbe 1
[[ "$(desktop_of xterm.XSceneProbe)" = 1 ]] || fail "the application is not on the workspace 2"
close_all

row "3: a tmux session is attached again, its commands are not typed twice"
scene tried << 'EOF'
[[terminal]]
cwd = "~/proj"
tmux = "tried"
run = ["echo once >> ~/once.txt"]
EOF
xscene load tried
wait_for "the client of the session" attached tried
wait_for "the command of the session" lines "$HOME/once.txt" 1
xscene load tried | tee "$work/again.out"
contains "$work/again.out" "already open" || fail "an attached session was opened twice"
close_all
wait_for "the session left" detached tried
xscene load tried
wait_for "the client of the session, again" attached tried
sleep 2
lines "$HOME/once.txt" 1 || fail "the commands of the session were typed again"
close_all
tmux kill-server

row "4: a tab and a split are in tmux"
scene layout << 'EOF'
[[terminal]]
cwd = "~"
tmux = "layout"

[[terminal.split]]
direction = "down"
cwd = "~/proj"

[[terminal.tab]]
title = "second"
cwd = "~/proj"
EOF
xscene load layout
wait_for "the client of the session" attached layout
[[ "$(tmux list-windows -t =layout | wc -l)" -eq 2 ]] || fail "not two tmux windows"
[[ "$(tmux list-panes -s -t =layout | wc -l)" -eq 3 ]] || fail "not three panes"
close_all
tmux kill-server

row "8: edit runs the editor on the current terminal"
printf '#!/bin/bash\n[ -t 0 ] && [ -t 1 ] && echo "$1" > "%s"\n' "$work/edited" > "$work/editor.sh"
chmod +x "$work/editor.sh"
answer "" env EDITOR="$work/editor.sh" xscene edit try
contains "$work/edited" "try.toml" || fail "the editor did not get the terminal and the scene"

row "9, 10, 43: a snapshot holds each window once and brings it back at its place"
(cd "$HOME/proj" && exec xterm -T plain) &
pids+=("$!")
wait_for "the plain terminal" has xterm.XTerm 1
(cd "$HOME/proj" && exec xterm -T muxed -e tmux new-session -s demo) &
pids+=("$!")
wait_for "the client of the session" attached demo
open_window XSceneProbe
xscene snapshot now --dry-run | tee "$work/snapshot.out"
[[ "$(grep -c 'terminal [0-9]' "$work/snapshot.out")" -eq 2 ]] || fail "not two terminals in the snapshot"
[[ "$(grep -c 'tmux demo' "$work/snapshot.out")" -eq 1 ]] || fail "the tmux session is not once in the snapshot"
[[ "$(grep -c 'app probe-app' "$work/snapshot.out")" -eq 1 ]] || fail "the application is not once in the snapshot"
# shellcheck disable=SC2088 # the "~" xscene prints
contains "$work/snapshot.out" "~/proj" || fail "the folder of the terminal is not in the snapshot"
xscene snapshot now
close_all
tmux has-session -t =demo || fail "the tmux session did not stay"
xscene load now
wait_for "both terminals" has xterm.XTerm 2
wait_for "the application" has xterm.XSceneProbe 1
wait_for "the session attached again" attached demo
xscene snapshot again --dry-run | tee "$work/restored.out"
# shellcheck disable=SC2088 # the "~" xscene prints
contains "$work/restored.out" "~/proj" || fail "the terminal is not back in its folder"
close_all
tmux kill-server

row "17, 18, 19, 44: the other applications are closed after a question, forced after a second one"
printf '[close]\ntimeout = 3\n' > "$XSCENE_HOME/config/settings.toml"
scene closing << 'EOF'
close_others = true
keep = ["XSceneKept"]
EOF
open_window XSceneKept
open_window XSceneBystander
open_window XSceneStubborn
# A window which does not answer: asked to close, it stays
stubborn=${pids[-1]}
kill -STOP "$stubborn"
answer n xscene load closing | tee "$work/no.out"
contains "$work/no.out" "XSceneBystander" || fail "the other window is not listed"
if contains "$work/no.out" "XSceneKept"; then fail "a kept application is listed"; fi
has xterm.XSceneBystander 1 || fail "closed without a yes"
answer yn xscene load closing | tee "$work/cancel.out"
contains "$work/cancel.out" "Force them?" || fail "a window left open is not asked about"
wait_for "the window which answers closed" has xterm.XSceneBystander 0
has xterm.XSceneStubborn 1 || fail "forced without a yes"
answer yy xscene load closing
wait_for "the window forced" has xterm.XSceneStubborn 0
has xterm.XSceneKept 1 || fail "a kept application was closed"
close_all

row "20: from tmux, the terminal which shows the session is not listed"
open_window XSceneBystander
xterm -T host -e tmux new-session -s host &
pids+=("$!")
wait_for "the client of the session" attached host
tmux send-keys -t host "xscene load closing" Enter
asked() { tmux capture-pane -p -t host | grep -qF '[y/N]'; }
wait_for "the question" asked
tmux capture-pane -p -t host | tee "$work/host.out"
contains "$work/host.out" "XSceneBystander" || fail "the other window is not listed"
if contains "$work/host.out" "XTerm"; then fail "the terminal of the session is listed"; fi
tmux send-keys -t host n Enter
close_all
tmux kill-server

row "24, 27: a macro is typed into its terminal, accents and another layout included"
scene typed << 'EOF'
[[terminal]]
cwd = "~/proj"

[[macro]]
after = "terminal:1"
keys = ["text:echo 'é à ç € > ok' > typed.txt", "enter"]
EOF
for layout in us fr; do
    setxkbmap "$layout"
    rm -f "$HOME/proj/typed.txt"
    xscene load typed
    wait_for "the text of the macro ($layout)" contains "$HOME/proj/typed.txt" "é à ç € > ok"
    close_all
done
setxkbmap us

row "25: the macro stops when another window takes the focus"
scene steals << 'EOF'
[[terminal]]
cwd = "~/proj"

[[macro]]
after = "terminal:1"
keys = ["text:echo a > first.txt", "enter", "wait:5s", "text:echo b > second.txt", "enter"]
EOF
open_window XSceneBystander
xscene load steals > "$work/steals.out" 2>&1 &
load=$!
wait_for "the first command" contains "$HOME/proj/first.txt" a
wmctrl -x -a xterm.XSceneBystander
wait "$load" || true
cat "$work/steals.out"
contains "$work/steals.out" "the focus changed" || fail "the macro did not say that it stopped"
[[ ! -e "$HOME/proj/second.txt" ]] || fail "typed into another window"
close_all

row "16: a second window says that xscene is open"
xscene --gui > "$work/gui.log" 2>&1 &
gui=$!
pids+=("$gui")
shown() { wmctrl -l -x | awk '{print $3}' | grep -qi xscene; }
wait_for "the window of xscene" shown
if timeout 20 xscene --gui > "$work/second.out" 2>&1; then fail "a second window was opened"; fi
contains "$work/second.out" "already open" || fail "the second window says nothing: $(cat "$work/second.out")"
kill "$gui"
wait "$gui" || true
wait_for "the window of xscene closed" none

row "21, 23: the automatic snapshot is added to the session and removed from it"
xscene auto on
contains "$XDG_CONFIG_HOME/autostart/xscene.desktop" "xscene" || fail "no start-up entry"
xscene auto off
[[ ! -e "$XDG_CONFIG_HOME/autostart/xscene.desktop" ]] || fail "the start-up entry stayed"

row "29: a start-up entry disabled, then put back"
printf '[Desktop Entry]\nType=Application\nName=Probe start\nExec=true\n' > "$XDG_CONFIG_HOME/autostart/probe-start.desktop"
xscene startup disable probe-start
contains "$XDG_CONFIG_HOME/autostart/probe-start.desktop" "Hidden=true" || fail "not disabled"
xscene startup list | grep -E '^off +probe-start' || fail "not shown as off"
xscene startup restore
if contains "$XDG_CONFIG_HOME/autostart/probe-start.desktop" "Hidden=true"; then fail "not put back"; fi

row "31, 32: the login rules wait, can be cancelled, then ask the application to close"
printf '[login]\nclose = ["probe-app"]\ndelay = 5\n' > "$XSCENE_HOME/config/settings.toml"
open_window XSceneProbe
xscene login > "$work/login.out" 2>&1 &
login=$!
wait_for "the countdown" contains "$work/login.out" "closing probe-app in 5 s"
xscene login cancel
wait "$login"
cat "$work/login.out"
contains "$work/login.out" "cancelled" || fail "not cancelled"
has xterm.XSceneProbe 1 || fail "closed although cancelled"
xscene login
wait_for "the application closed" has xterm.XSceneProbe 0
rm "$XSCENE_HOME/config/settings.toml"

row "33, 35: what is typed is recorded, then played"
scene rec << 'EOF'
[[terminal]]
cwd = "~/proj"
EOF
record rec $'echo recorded >> file.txt\r'
lines "$HOME/proj/file.txt" 1 || fail "the recorded command did not run"
xscene load rec
wait_for "the macro played" lines "$HOME/proj/file.txt" 2
close_all

row "39: what is typed without echo is a secret step, never the text"
scene secret << 'EOF'
[[terminal]]
cwd = "~/proj"
EOF
record secret $'read -s v\r' $'probe-value-123\r'
xscene show secret | tee "$work/secret.out"
contains "$work/secret.out" "secret:" || fail "no secret step"
if grep -rqF "probe-value-123" "$XSCENE_HOME"; then fail "the value was written"; fi

row "41: a function key and an Alt key stay steps"
scene keys << 'EOF'
[[terminal]]
cwd = "~/proj"
EOF
record keys $'\e[1;5R' $'\e]' $'\x15'
xscene show keys | tee "$work/keys.out"
contains "$work/keys.out" "ctrl+f3" || fail "Ctrl+F3 is not a step"
contains "$work/keys.out" "alt+]" || fail "Alt+] is not a step"

# Last: a window manager unmaps the windows of the other workspaces
row "9: a window of another workspace is in the snapshot and comes back there"
close_all
open_window XSceneProbe
wmctrl -x -r xterm.XSceneProbe -t 1
sleep 1
xscene snapshot other --dry-run | tee "$work/other.out"
[[ "$(grep -c 'app probe-app \[workspace 2\]' "$work/other.out")" -eq 1 ]] || fail "the window of the other workspace is not in the snapshot"
xscene snapshot other
close_all
xscene load other
wait_for "the application" has xterm.XSceneProbe 1
[[ "$(desktop_of xterm.XSceneProbe)" = 1 ]] || fail "the application is not back on its workspace"
close_all

echo
echo "x11 ok"
