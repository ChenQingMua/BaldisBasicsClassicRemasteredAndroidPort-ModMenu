# Contributing

## Building

```powershell
powershell -ExecutionPolicy Bypass -File build.ps1
```

Produce `classes2.dex` and `libModMenu.so`. The build script verifies that every
native method declared in `Native.java` has a matching JNI export and rejects
unresolved non-system symbols.

## Adding a feature

1. Pick the right source file:

   | Area | File |
   |---|---|
   | Movement, speed, fly, anti push | `src/movement.cpp` |
   | NPC immunity, stamina | `src/player.cpp` |
   | Items | `src/items.cpp` |
   | Text | `src/text.cpp` |

2. If the feature needs per-frame work, register a callback instead of hooking
   `PlayerMovement.Update` again:

   ```cpp
   RegisterFrame(&MyBefore, &MyAfter);
   ```

   Hooking the same function twice corrupts both trampolines.

3. All IL2CPP calls must run on the Unity main thread. Background threads may
   only set an `std::atomic<bool>` flag that the frame callback consumes.

4. Declare the JNI export in `src/jni.cpp` and the matching `native` method in
   `java/bbcr/mod/menu/Native.java`. The build fails if they do not match.

5. Add the checkbox in `java/bbcr/mod/menu/Menu.java`.

6. If the setting should persist, restore it in `applySavedConfig()`. Requests
   made before the runtime is ready must be queued; see the existing
   `ReapplyPending` / `ReplayPendingItems` implementations.

## Code style

- Comments are intentionally omitted. Keep the code readable through naming.
- Native code uses the `bb` namespace.
- `src/And64InlineHook.cpp` and `.hpp` are third-party; do not modify them.

## Reporting issues

Include both logs:

```
/sdcard/Android/data/<package>/files/bbcr.log
/sdcard/Android/data/<package>/files/java.log
```
