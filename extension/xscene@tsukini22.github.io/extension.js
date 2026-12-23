/*
 * Edition:
 *  23/12/2026 by Tsukini
 *
 * File Name:
 *  extension.js
 *
 * File Description:
 *  GNOME Shell side of xscene: the windows of the session listed, placed, put on a workspace, focused and asked to
 *  close. A GNOME Wayland program cannot do it by itself; only the xscene program may use this interface
*/

//----------------------------------------------------------------//
/* IMPORT */

import {Extension} from "resource:///org/gnome/shell/extensions/extension.js";
import GLib from "gi://GLib";
import Meta from "gi://Meta";
import Gio from "gi://Gio";

//----------------------------------------------------------------//
/* CONSTANT */

const VERSION = 1; // of the D-Bus interface
const OBJECT_PATH = "/io/github/tsukini22/xscene";
const INTERFACE_NAME = "io.github.tsukini22.xscene.Shell1";
const CALLER_NAME = "xscene"; // only this program is answered (basename of /proc/<pid>/exe)
const MAX_WORKSPACES = 36; // no workspace is made past this number

// ListWindows: id, title, class, pid, x, y, width, height (the shape libx reads)
// Workspaces are counted from 1; 0 = on every workspace
const INTERFACE = `
<node>
    <interface name="${INTERFACE_NAME}">
        <method name="Version"><arg type="u" direction="out" name="version"/></method>
        <method name="ListWindows"><arg type="a(tssuiiii)" direction="out" name="windows"/></method>
        <method name="ActivateWindow"><arg type="t" direction="in" name="id"/></method>
        <method name="MoveResizeWindow"><arg type="t" direction="in" name="id"/><arg type="i" direction="in" name="x"/><arg type="i" direction="in" name="y"/><arg type="i" direction="in" name="width"/><arg type="i" direction="in" name="height"/></method>
        <method name="CloseWindow"><arg type="t" direction="in" name="id"/></method>
        <method name="GetWorkspaces"><arg type="a(ti)" direction="out" name="workspaces"/></method>
        <method name="MoveToWorkspace"><arg type="t" direction="in" name="id"/><arg type="i" direction="in" name="workspace"/><arg type="b" direction="out" name="done"/></method>
        <method name="GetFocusedWindow"><arg type="t" direction="out" name="id"/></method>
    </interface>
</node>`;

//----------------------------------------------------------------//
/* TOOLS */

// The windows of applications (no panel, no dock), minimized ones included
function normalWindows() {
    return global.get_window_actors()
        .map((actor) => actor.get_meta_window())
        .filter((w) => w && w.get_window_type() === Meta.WindowType.NORMAL && !w.is_skip_taskbar());
}

// A maximized or full screen window ignores a new place
function restore(window) {
    if (window.is_fullscreen()) window.unmake_fullscreen();
    try {
        window.unmaximize(); // GNOME 49+
    } catch (e) {
        window.unmaximize(Meta.MaximizeFlags.BOTH);
    }
}

// Program behind a bus name ("" when it cannot be read)
function executableOf(sender) {
    try {
        const reply = Gio.DBus.session.call_sync("org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus",
            "GetConnectionUnixProcessID", new GLib.Variant("(s)", [sender]), new GLib.VariantType("(u)"),
            Gio.DBusCallFlags.NONE, 1000, null);
        const [pid] = reply.deepUnpack();
        const path = GLib.file_read_link(`/proc/${pid}/exe`).replace(/ \(deleted\)$/, ""); // a rebuilt binary still runs
        return GLib.path_get_basename(path);
    } catch (e) {
        return "";
    }
}

//----------------------------------------------------------------//
/* SERVICE */

class XsceneService {
    constructor() {
        this._impl = Gio.DBusExportedObject.wrapJSObject(INTERFACE, this);
        this._impl.export(Gio.DBus.session, OBJECT_PATH);
    }

    destroy() {
        this._impl.unexport();
    }

    /* methods (the *Async forms get the invocation: the caller is checked) */
    VersionAsync(params, invocation) {
        invocation.return_value(new GLib.Variant("(u)", [VERSION]));
    }

    ListWindowsAsync(params, invocation) {
        if (!this._allowed(invocation)) return;
        const list = normalWindows().map((w) => {
            const r = w.get_frame_rect();
            return [w.get_id(), w.get_title() ?? "", w.get_wm_class() ?? "", Math.max(0, w.get_pid()), r.x, r.y, r.width, r.height];
        });
        invocation.return_value(new GLib.Variant("(a(tssuiiii))", [list]));
    }

    ActivateWindowAsync(params, invocation) {
        const [id] = params;
        const window = this._window(invocation, id);

        if (window === null) return;
        window.activate(global.get_current_time());
        invocation.return_value(null);
    }

    MoveResizeWindowAsync(params, invocation) {
        const [id, x, y, width, height] = params;
        const window = this._window(invocation, id);

        if (window === null) return;
        restore(window);
        window.move_resize_frame(true, x, y, width, height);
        invocation.return_value(null);
    }

    // The window is asked to close, like its close button: the application may ask to save and stay
    CloseWindowAsync(params, invocation) {
        const [id] = params;
        const window = this._window(invocation, id);

        if (window === null) return;
        window.delete(global.get_current_time());
        invocation.return_value(null);
    }

    GetWorkspacesAsync(params, invocation) {
        if (!this._allowed(invocation)) return;
        const list = normalWindows().map((w) => [w.get_id(), w.is_on_all_workspaces() ? 0 : w.get_workspace().index() + 1]);
        invocation.return_value(new GLib.Variant("(a(ti))", [list]));
    }

    MoveToWorkspaceAsync(params, invocation) {
        const [id, workspace] = params;
        const window = this._window(invocation, id);
        let done = false;

        if (window === null) return;
        if (workspace >= 1 && workspace <= MAX_WORKSPACES) {
            const manager = global.workspace_manager;

            // Made when missing (dynamic workspaces)
            while (manager.get_n_workspaces() < workspace)
                manager.append_new_workspace(false, global.get_current_time());
            window.change_workspace_by_index(workspace - 1, false);
            done = true;
        }
        invocation.return_value(new GLib.Variant("(b)", [done]));
    }

    GetFocusedWindowAsync(params, invocation) {
        if (!this._allowed(invocation)) return;
        const window = global.display.focus_window;
        invocation.return_value(new GLib.Variant("(t)", [window ? window.get_id() : 0]));
    }

    /* access */
    _allowed(invocation) {
        if (executableOf(invocation.get_sender()) === CALLER_NAME) return true;
        invocation.return_dbus_error("org.freedesktop.DBus.Error.AccessDenied", "only xscene may use this extension");
        return false;
    }

    // The window of a call, null once the call is answered with an error
    _window(invocation, id) {
        if (!this._allowed(invocation)) return null;
        const window = normalWindows().find((w) => w.get_id() === id);

        if (window) return window;
        invocation.return_dbus_error("org.freedesktop.DBus.Error.UnknownObject", "no such window");
        return null;
    }
}

//----------------------------------------------------------------//
/* EXTENSION */

export default class XsceneExtension extends Extension {
    enable() {
        this._service = new XsceneService();
    }

    disable() {
        this._service.destroy();
        this._service = null;
    }
}
