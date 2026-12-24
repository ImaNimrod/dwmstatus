# dwmstatus

A simple status utility for window managers. It periodically updates the status text with
information such as the current date/time, battery level, hostname, and volume.

By default, status text is printed to stdout, making it ideal for piping into other status consumers.

### Example

```bash
# Using dwmstatus with dwl (patched with bar support)
dbus-run-session sh -c 'dwmstatus | dwl'
```

## Dependencies

- Meson
- Ninja
- C compiler with C23 support
- GLib 2.0

### Optional dependencies

- WirePlumber 0.5 and PipeWire (for volume monitoring)
- Xlib (for updating the X11 status root window name directly)

## Building

```bash
meson setup build
meson compile -C build
```

Install with:

```bash
meson install -C build
```

## Configuration

Modules can be enabled or disabled through Meson options.

| Option | Type | Default | Description |
| ------ | ---- | ------- | ----------- |
| `battery` | string | `''` | Battery device name (e.g. `BAT0`). Empty string disables battery module. |
| `hostname` | boolean | `false` | Enable hostname display. |
| `volume` | boolean | `false` | Enable volume module through WirePlumber and PipeWire. |
| `x11` | boolean | `false` | Update the X11 root window name directly instead of printing to stdout. |

### Example

```bash
# Enable battery and volume modules:
meson setup build -Dbattery=BAT0 -Dvolume=true
```
