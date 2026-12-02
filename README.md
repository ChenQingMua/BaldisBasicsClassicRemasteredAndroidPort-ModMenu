# BBCR Mod Menu

A native mod menu for **Baldi's Basics Classic Remastered** (Android Port), built on Unity IL2CPP arm64.

Supports **arm64-v8a** only.

---

## Features

### Items

| Feature | Description |
|---|---|
| Auto Use Items | Uses the held item every 100 ms |
| Infinite Items | Item removal is intercepted, so items are never consumed |

### Text

| Feature | Description |
|---|---|
| RGB Text | Inserts a rainbow `<color>` tag before every character of every TMP label |
| Force Uppercase | Converts all TMP text to uppercase |

Both are marked experimental and require confirmation before enabling.
Effects apply after switching scene or when the text is refreshed.

### Movement

| Feature | Description |
|---|---|
| No Clip | Bypasses collision while moving |
| Anti Push | Immune to every external push (Gotta Sweep, First Prize, airflow, ...) |
| Speed | 1.0x – 20.0x, step 0.1 |
| Fly | Up / Down buttons, adjustable step |

### Player

| Feature | Description |
|---|---|
| Ignore Baldi / Null / Crafters / Principal / Playtime | NPCs no longer trigger on the player |
| Infinite Stamina | Stamina is pinned to 100 |

### Main

| Feature | Description |
|---|---|
| Toggle Sub Menus | Shows / hides the other panels |
| Export Save Data | Packs the save files into a zip via the system file picker |
| Import Save Data | Restores the save files from a zip and restarts the game |
| Unlock all Fun Settings and Null Style | Replaces the save with an unlocked one |
| About / Join Us | Info dialogs |

---

## Project layout

```
BBCR-ModMenu/
├── src/                        native sources (C++)
│   ├── And64InlineHook.cpp/.hpp    third-party inline hook, unmodified
│   ├── il2cpp.cpp/.h               runtime API wrappers
│   ├── log.cpp/.h                  bbcr.log writer
│   ├── manager.cpp/.h              feature manager, single Update hook
│   ├── movement.cpp/.h             no clip, speed, fly, anti push
│   ├── player.cpp/.h               NPC immunity, infinite stamina
│   ├── items.cpp                   auto use, infinite items
│   ├── text.cpp                    RGB text, force uppercase
│   ├── worker.cpp/.h               startup sequence
│   └── jni.cpp                     JNI entry points
├── java/bbcr/mod/menu/         menu UI (Java)
│   ├── Config.java                 settings persistence
│   ├── Entry.java                  bootstrapper
│   ├── JavaLog.java                java.log writer
│   ├── MainActivity.java           standalone launcher
│   ├── Menu.java                   all UI panels
│   ├── Native.java                 native declarations
│   ├── ProxyActivity.java          SAF proxy
│   └── Tool.java                   dialogs, save export / import
└── build.ps1                   builds classes2.dex + libModMenu.so
```

---

## Build

### Requirements

- Windows
- Android SDK (build-tools + a platform jar)
- .NET / PowerShell 5.1 or later
- JDK 11 or later
- Android NDK (clang, arm64)

The script auto-detects the SDK and JDK:

- SDK: `$env:ANDROID_SDK_ROOT`, `$env:ANDROID_HOME`, or `%LOCALAPPDATA%\Android\Sdk`
- NDK: newest directory under `<sdk>/ndk`
- JDK: `$env:JAVA_HOME`, or a JDK bundled with Android Studio

### Run

```powershell
powershell -ExecutionPolicy Bypass -File build.ps1
```

Optional overrides:

```powershell
powershell -ExecutionPolicy Bypass -File build.ps1 -Ndk C:\Android\Sdk\ndk\27.0.12077973 -Api 24
```

Output:

```
classes2.dex
libModMenu.so
```

The script verifies that every native method declared in `Native.java` has a matching
JNI export, and rejects any unresolved non-system symbol.

---

## Installation

1. Build, producing `classes2.dex` and `libModMenu.so`.
2. Put `classes2.dex` into the **APK root**.
3. Put `libModMenu.so` into `lib/arm64-v8a/`.
4. Declare the SAF proxy activity in `AndroidManifest.xml`:

```xml
<application>
    <activity
        android:name="bbcr.mod.menu.ProxyActivity"
        android:exported="false"
        android:theme="@android:style/Theme.Translucent.NoTitleBar" />
</application>
```

> Do **not** add `android:noHistory="true"`.
> That attribute destroys the activity as soon as it becomes invisible, so the
> system file picker result is never delivered.

5. Repack and sign the APK.

The menu starts automatically through `Entry.start(activity)`.

---

## Logs

Two logs are written to the game's external files directory:

```
/sdcard/Android/data/<package>/files/bbcr.log    native log
/sdcard/Android/data/<package>/files/java.log    Java log
```

`bbcr.log` covers the IL2CPP bootstrap, hook installation and feature state.
`java.log` covers save export / import.

If the external directory is not writable, both fall back to
`/data/data/<package>/files/`.

---

## Architecture notes

### Single Update hook

`PlayerMovement.Update` is hooked exactly once, in `manager.cpp`.
Other features register per-frame callbacks through `RegisterFrame` instead of
installing their own hooks. Hooking the same function twice corrupts both
trampolines with `And64InlineHook`, which silently disables every feature.

### Deferred feature requests

The menu restores saved settings in `applySavedConfig()` roughly 300 ms after
startup, while the native worker is still waiting for `libil2cpp.so`.

Requests received before the runtime is ready are queued and replayed once
initialisation completes:

- player features → `bb_replayPendingFeatures()` in `jni.cpp`
- speed / no clip → `ReapplyPending()` in `manager.cpp`
- items → `ReplayPendingItems()` in `items.cpp`

### Overlay window flags

Panels use `TYPE_APPLICATION` with:

```java
FLAG_NOT_FOCUSABLE | FLAG_NOT_TOUCH_MODAL
```

`FLAG_NOT_FOCUSABLE` is required. Without it the overlay joins the activity's
focus rank, and Unity's surface transaction can deadlock when returning from
the background.

---

## Dependencies

[And64InlineHook](https://github.com/Rprop/And64InlineHook) — included unmodified
in `src/And64InlineHook.cpp` / `.hpp`.

---

## Disclaimer

For personal and educational use only.
Do not redistribute modified APKs.
