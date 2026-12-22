import Gio from 'gi://Gio';
import GLib from 'gi://GLib';
import * as Main from 'resource:///org/gnome/shell/ui/main.js';

const UUID = 'three-body-wallpaper@hat-factory';

export default class ThreeBodyWallpaperExtension {
    enable() {
        this._subprocess = null;
        this._settings = new Gio.Settings({
            schema_id: 'org.gnome.shell.extensions.three-body-wallpaper',
        });
    }

    disable() {
        if (this._subprocess) {
            this._subprocess.force_exit();
            this._subprocess = null;
        }
    }

    startEngine(executablePath) {
        if (this._subprocess) return;
        const subprocess = new Gio.Subprocess({
            argv: [executablePath, '--host=gnome-shell'],
            flags: Gio.SubprocessFlags.NONE,
        });
        subprocess.init(null);
        this._subprocess = subprocess;
    }

    pauseEngine(paused) {
        GLib.spawn_sync(null,
            ['gdbus', 'call', '--session',
             '--dest', 'org.hat_factory.ThreeBodyWallpaper',
             '--object-path', '/org/hat_factory/ThreeBodyWallpaper',
             '--method', 'org.hat_factory.ThreeBodyWallpaper.SetPaused',
             paused ? 'true' : 'false'],
            null,
            GLib.SpawnFlags.SEARCH_PATH,
            null);
    }
}
