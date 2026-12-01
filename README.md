<p align="center">
  <img src="assets/hdialog.png" width="160" alt="hdialog icon">
</p>

# hdialog

`hdialog` is a Haiku-native command-line utility for presenting custom dialogs
from shell scripts and administration tools. It is inspired by
[swiftDialog](https://github.com/swiftDialog/swiftDialog), but uses the Haiku
API and follows Haiku interface conventions rather than reproducing a macOS
interface.

The current milestone supports a title and message, configurable primary and
secondary buttons, image icons, text and password input, checkboxes, selection
menus, progress, an optional automatic timeout, window dimensions, and useful
process exit codes for scripts.

## Building on Haiku

The native application icon is generated in HVIF format during the build.
Install the conversion tool once if it is not already available:

```sh
pkgman install hvif_tools
```

```sh
make
```

The resulting `build/hdialog` contains its application signature, version, and
HVIF icon resources for Tracker and Deskbar. The artwork source is
`assets/hdialog.svg`; `assets/hdialog.png` is the README rendering.

Run `make hpkg` on Haiku to build a local package. The archive is written to
`build/hdialog-0.1.0-1-<arch>.hpkg` and installs the command as `bin/hdialog`.
The package target supports x86_64 and modern 32-bit x86 Haiku toolchains.

## Usage

```sh
build/hdialog --title "Maintenance" \
    --message "Updates are ready to install." \
    --button1text "Install" \
    --button2text "Later"
```

The process exits with `0` for the primary button, `2` for the secondary
button or a closed window, and `4` when the timeout expires. Invalid command
line arguments exit with `64`.

Options may be written as `--name value` or `--name=value`. Run
`build/hdialog --help` for the complete list.

Dialogs start at 420 × 160 pixels and grow to fit the controls' minimum size.
Use `--width` and `--height` to request different dimensions.

An input dialog writes its value to standard output when the primary button is
pressed:

```sh
name=$(build/hdialog --title "Welcome" --textfield "Name:" \
    --button1text "Continue" --button2text "Cancel")
```

Dialogs show the built-in `info` image by default. The scalable built-in images
are `info`, `warning`, `error`, `question`, and `success`:

```sh
build/hdialog --title "Complete" --message "Installation finished." \
    --icon success
```

Use `--icon /path/to/image` for an image supported by Haiku's Translation Kit,
or `--icon none` for no image. Icons default to 64 px; `--iconsize` accepts
32–256 pixels. File images
preserve their aspect ratio. When the path is not a translatable image,
`hdialog` asks `BNodeInfo` for its native Tracker/MIME icon, so applications,
documents, and folders can be used directly. Use `--progress 0` to create a
progress dialog.

Native form controls can be combined in one dialog:

```sh
build/hdialog --title "Connection" \
    --textfield "Password:" --password \
    --checkbox "Remember this setting" --checked \
    --select "Home" --select "Work" --selected "Home"
```

On confirmation, the text value remains the first stdout line. A checkbox adds
`checked=true` or `checked=false`, and a selection menu adds
`selection=Item`. `--select` may be repeated to add menu items.

### Named fields and JSON

Use `--field NAME=LABEL` for repeatable named fields and
`--passwordfield NAME=LABEL` when the value should be hidden. An initial value
can be assigned with `--fieldvalue NAME=VALUE`. Field values and validation
rules can appear before or after the field declaration:

```sh
result=$(build/hdialog --title "Account" \
    --field "username=User name:" \
    --fieldvalue "username=Arthur" \
    --passwordfield "password=Password:" \
    --checkbox "Remember account" \
    --select "Home" --select "Work" \
    --json)
```

Successful JSON output has a stable structure suitable for scripts:

```json
{"fields":{"username":"Arthur","password":"secret"},"checked":false,"selection":"Home"}
```

Without `--json`, named values are written as `name=value`, one per line.
Names must be unique. JSON strings are escaped without requiring an external
JSON library.

Named fields support live validation. The primary button remains disabled and
an inline explanation is shown until every rule passes:

```sh
build/hdialog --title "Registration" \
    --field "name=Name:" --required name \
    --field "age=Age:" --required age --number age \
    --min "age=18" --max "age=120" --json
```

`--required NAME` rejects an empty value. `--number NAME` requires a complete
numeric value. `--min NAME=NUMBER` and `--max NAME=NUMBER` imply numeric
validation and may be used independently.

### JSON input

Use `--jsonfile PATH` to read dialog options from a UTF-8 JSON file.
The file contains an array of strings in command-line order, without the
program name. Each string is one argument, so repeatable options and named
field rules work exactly as on the command line.

```json
["--title", "Maintenance", "--message", "Install updates?",
 "--button1text", "Install", "--button2text", "Later", "--json"]
```

```sh
build/hdialog --jsonfile maintenance.json
```

Use `--jsonfile` anywhere on the command line alongside other options. The
file's arguments are processed at that position, so a later title overrides
an earlier one and repeated selection items keep their order. Each file must
contain complete options and values. Nested `--jsonfile` options are rejected.
An unreadable file, malformed
input, or invalid dialog option exits with status 64.

### File and folder pickers

`hdialog` uses Haiku's native `BFilePanel` to choose a file or folder:

```sh
build/hdialog --title "Open document" \
    --filepicker "Document:" --path /boot/home --json

build/hdialog --title "Choose destination" \
    --folderpicker "Folder:" --path /boot/home
```

The chosen value is returned as `path=/boot/home/...` in line output or as the
JSON `path` property. File and folder picker modes cannot be combined.

## Scripting with `hey`

While a dialog is running, its title, message, progress, and current input can
be addressed through Haiku's standard scripting interface:

```sh
hey hdialog get Title
hey hdialog set Title to "Installing"
hey hdialog set Message to "Downloading packages…"
hey hdialog set Progress to 50
hey hdialog get Input
```

`Title`, `Message`, and `Progress` are readable and writable. `Input` is
read-only. A progress bar must be created at launch with `--progress`; values
set through `hey` must remain between 0 and 100.

## Testing

The command-line parser is independent of the Haiku API, so its tests can run
on Haiku or another system with a C++17 compiler:

```sh
make test
```

## Direction

Planned milestones include multiple selection, save panels, and
richer scripted automation.

## Licence

This project is licensed under the MIT License. See `LICENSE`.
