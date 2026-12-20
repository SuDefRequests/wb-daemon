# wb-daemon

Wireless device battery levels on Linux, as a **service** instead of an app.

A small background daemon reads vendor HID protocols (Logitech, Razer, Compx/Zebronics, ...)
and publishes them on D-Bus. Every consumer then shares one poller: a CLI, a tray icon, a
status-bar widget, a GNOME extension, a shell script.

```
        ┌─────────────────────────────┐
        │  wb-daemon (runs always)    │
        │  core + one file per brand  │
        └──────────────┬──────────────┘
                       │ org.wb.Daemon on the session bus
        ┌──────────────┼───────────────┬──────────────┐
        ▼              ▼               ▼              ▼
      wb CLI        tray app       Waybar widget   your app (libwb)
```

## Why

`UPower` covers standard HID/Bluetooth batteries, but gaming peripherals with vendor
protocols (Logitech HID++, Razer, Compx dongles) are not exposed anywhere. This project
exposes them once, as a service, so nobody has to reimplement the HID part.

## Build

```sh
make            # builds wb-daemon and wb
```

Dependencies: C++17 compiler, GLib/GIO (`glib2-devel` on Fedora, `libglib2.0-dev` on Ubuntu).

## Access to HID devices

hidraw nodes are root-only by default. Install the udev rule once:

```sh
sudo cp udev/60-wb-daemon.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules && sudo udevadm trigger
# unplug/replug the receiver
```

## Run

```sh
./wb-daemon &          # or: systemctl --user start wb-daemon with systemd/wb-daemon.service
./wb                   # table
./wb --json            # for scripts and status bars
```

Example:

```
$ wb
Zebronics wireless mouse          100%  2.4 GHz receiver

$ wb --json
[{"name":"Zebronics wireless mouse","via":"2.4 GHz receiver","percent":100,"charging":false}]
```

## Adding a device family

All device support lives in `src/plugins/`, one file per brand:

1. Drop `src/plugins/<brand>.cpp` in (it implements `void PollBrand(PollContext&)`,
   the same shape as the Wireless-Device-Battery-Monitor drivers).
2. Add one line to `src/plugins/registry.cpp`.
3. Add the `.cpp` to the `Makefile`.

That's the whole contract: the core, the D-Bus API and the CLI never change.

## SDK

`include/wb.h` is a C API for consumers (`-lwb`):

```c
#include <wb.h>

int n;
wb_device_t *devs = wb_list(&n);
for (int i = 0; i < n; i++)
    printf("%s: %d%%\n", devs[i].name, devs[i].percent);
wb_free(devs, n);
```

## D-Bus interface

Service `org.wb.Daemon`, object `/org/wb/Daemon`:

```
ListDevices() → a(ssib)          name, via, percent, charging
DeviceAdded(s key, s name, s via, i percent, b charging)   signal
DeviceRemoved(s key)            signal
Version → s
```

The daemon caches polls for 5 seconds, refuses to start twice, and rescans
every 30 seconds, emitting `DeviceAdded` / `DeviceRemoved` so consumers
(tray, notifications, widgets) can react without polling themselves.

`./wb-daemon --dump` prints one-shot JSON and exits, useful for debugging
without the bus.

## Devices supported

| Brand | Devices | How |
|---|---|---|
| Zebronics / Compx | wireless mice on the `3554:FC0A` 2.4 GHz receiver | feature report 06 on `FF02:0002` |
| Sony | Pulse 3D (`054C:0D5E`), Gold / Platinum wireless (`12BA:0035` / `0050`) | listen-only input reports |
| Glorious | Model I 2 Wireless (`093A:821D`) | listen-only receiver frames |

**122 device families** are registered - the Linux-portable subset of the
upstream project, including Logitech, Razer, SteelSeries, Corsair, HyperX,
Sony, Keychron, Glorious, Rapoo, Zowie, ROG, MCHOSE and many more.  See
`src/plugins/registry.cpp` for the full ordered list.  The remaining upstream
drivers need Linux equivalents for Windows-only backends (Bluetooth / BLE,
audio endpoints, device registry) and are welcome as contributions.

More brands welcome - one file each.

## License

GPL-3.0-or-later. The HID backend is derived from
[Wireless-Device-Battery-Monitor](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor)
(GPL-3.0), so this project carries the same license.
