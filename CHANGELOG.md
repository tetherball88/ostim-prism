# Changelog

## v2.4.0

### Changed

- **ESP-Free Pure SKSE Install (FOMOD Installer)** — Ported all OStim, OEndurance, and OCum HUD bar suppression and OCum cum-progress syncing natively into `OStimPrism.dll`, removing the need for `TT_OStimPrism.esp` and baked Papyrus quest scripts on new installs. New installs now have zero save footprint and can be safely installed or removed at any point mid-playthrough.
- **Automatic Mid-Save Upgrade Bridge (FOMOD)** — Added a FOMOD installer with two options:
  - **Standard Install (No ESP — Recommended)** — Auto-selected for new installs and new playthroughs.
  - **Mid-Save Upgrade Bridge (Updating from v2.3.0 or older)** — Auto-selected when `TT_OStimPrism.esp` is already active in your load order. Installs a lightweight cleanup stub that unregisters legacy script events, stops the old quest, and prevents missing-plugin warnings or ESL index shifts on existing saves.

### Fixed

- **Accurate OCum Progress, Futanari Support & `0%` Ring Display** — Fixed the OCum ring briefly jumping to the ejaculated load percentage on climax instead of remaining stored cum, fixed schlong-equipped female / futanari actors being skipped during OCum polling, and kept the empty `0%` cum ring track and tooltip visible when cum storage drains completely.
- **Reliable OCum Bar Hiding on New Games** — Added SkyUI widget-initialization retries on game load so OCum's native bar is reliably hidden even during slow New Game / character creation startups.
- **Hidden Main Panel Input Guard & Default INI Setting** — Prevented shared Magelight focus from routing menu navigation or scrolling into the hidden main panel when excitement bars stay visible (`Always Visible` + `Hide UI`), and restored `ExcitementVisibilityMode = 0` (`Auto Hide`) as the default in `OStimPrism.ini`.

---

## v2.3.0

### Added

- **3-Way Excitement Bars Visibility Toggle** — Added a quick toggle button on the excitement bars' hover toolbar (and `ExcitementVisibilityMode` in `OStimPrism.ini`) to control excitement bars & portraits independently from the main navigation grid:
  - **Auto Hide** (`0`, default) — Hides with the main UI on both idle timeout and the Hide UI hotkey.
  - **Visible on Idle** (`1`) — Excitement bars & portraits stay visible and updating while the navigation grid fades out on idle; the Hide UI hotkey still hides everything.
  - **Always Visible** (`2`) — Excitement bars & portraits stay visible on both idle fade-out and the Hide UI hotkey (while tracked game menus and scene end still hide the HUD cleanly).

### Fixed

- **Runaway Navigation Cursor Jumping to the End** — Replaced the JavaScript `setTimeout`/`setInterval` hold-to-repeat timer with event-driven repeats (`RE::ButtonEvent::IsHeld()` in Game Mode and native `keydown` repeat events in Focus Mode), preventing missed key-up or button-release events from sending the navigation cursor all the way to the end of the menu.

---

## v2.2.1

### Fixed

- **Random CTD on Scene Start/End (Scaleform Thread Safety)** — Fixed a rare crash (`SkyrimSE.exe` Scaleform GFx access violation) when starting or ending an OStim scene by dispatching the HUD crosshair prompt update (`SetCrosshairTarget`) through SKSE's UI task queue (`AddUITask`) instead of `AddTask`, preventing concurrent access with Scaleform UI rendering.

---

## v2.2.0

### Added

- **Themed Main Sidebar Icons (OIconForge & DDS Replacer Support)** — The 4 left sidebar buttons (**Navigation**, **Utility Options**, **Align Menu**, **Search**) now automatically load your active **OIconForge** theme icons via `OIconForge_ResolveStaticIcon` (and fall back cleanly to loose `Data/Interface/OStim/icons/OStim/symbols/*.dds` replacers or the bundled `.png` icons when OIconForge is not installed).

### Changed

- **MIT CommonLibVR Build & License Guard** — Switched the SKSE plugin build to MIT-licensed CommonLibVR (`SkyrimVM::GetImpl()`) and added a CMake guard refusing GPL CommonLib builds.

---

## v2.1.1

### Fixed

- **Controller D-Pad Multiple / Double Inputs** — Fixed a single D-Pad press registering as multiple steps and skipping past menu items:
  - Added directional press debouncing and cross-axis rocker filtering to prevent physical D-Pad switch bounce and accidental diagonal grazes from triggering extra moves.
  - Prevented duplicate inputs when Steam Input or controller remapping mods (**Gamepad++**, **Complete Controller Setup**, **DS4Windows**) send emulated keyboard presses or delayed control callbacks alongside native gamepad events.
  - Tuned hold-to-repeat timing (`450ms` initial delay, `115ms` repeat interval) across Focus Mode and direct controller play so firm D-Pad taps always step once while holding still scrolls smoothly.
  - Hardened release and focus-transition cleanup so simulated key taps and menu/focus switches never leave hold-to-repeat active.

---

## v2.1.0

### Added

- **Play Directly with a Controller or Mouse (No Focus Mode Required)** — You can now browse and control scenes right away using the controller, mouse, or keyboard buttons configured in your OStim MCM, without needing to switch into Focus / Cursor Mode first. Also works seamlessly with controller remapping mods like **Complete Controller Setup** and **Gamepad++**.
- **Right-Stick Scrolling & Arrow Key Support in Focus Mode** — When Focus Mode is active, you can now scroll long lists and icon grids with the controller's Right Stick, toggle the gamepad cursor by clicking the Right Stick to drag or resize panels, and navigate with standard keyboard **Arrow Keys** and **Enter** in addition to your OStim hotkeys.
- **Full Scene Controls & Option to Disable Focus Mode** — Ending a scene, changing animation speed, and toggling Auto-Mode with your OStim hotkeys now work directly even while Focus Mode is active. You can also set `ToggleFocus = 0` (or leave it empty) in `OStimPrism.ini` if you play strictly on a controller and want to disable Focus Mode completely.

### Fixed

- **Controller & Mouse Hotkeys in `OStimPrism.ini`** — Fixed `ToggleFocus` and `ToggleInspector` ignoring controller and mouse button codes (such as setting `ToggleFocus = 279` for the controller Y button).
- **Reliable `Left Alt` Toggle & Controller Continuity in Focus Mode** — Fixed `Left Alt` failing to toggle Focus Mode back off to camera control, and fixed controllers becoming unresponsive inside Focus Mode when **Auto Input Switch** switches input focus on a keyboard hotkey press.
- **Exiting Menus & Focus Mode Cleanly** — Fixed getting stuck in Focus Mode or inside the Search and Alignment menus; pressing **B** on a controller or **Esc** on a keyboard now cleanly backs out of submenus and exits Focus Mode, and the Alignment menu's **Close** button now properly closes the menu.
- **HUD Auto-Hide Wakeup** — Using OStim's Pull Out, Auto-Mode, or FreeCam controls now counts as activity so the HUD wakes back up and resets its idle timer.
- **Tween Menu (`Tab`), Skills, Level-Up & MessageBox Menus** — Added `TweenMenu`, `StatsMenu`, `LevelUp Menu`, and `MessageBoxMenu` to `TrackedMenus` so OStim Prism cleanly hides while they are open instead of overlapping and blocking input.

---

## v2.0.0

### Added

- **Icon Grid Menu Layout** — Navigation and utility menus can now be displayed as a compact icon grid with a bottom label bar, or switched back to the classic vertical list layout at any time.
- **Drag-and-Drop Positioning & Scaling** — Hovering over the main menu panel or the excitement circles panel reveals a layout toolbar to drag each block anywhere on screen, adjust its scale (30%–250%), and set custom grid dimensions (columns × rows). All layout choices are saved automatically to `OStimPrism.ini` so they carry over between saves and sessions.
- **Quick Toggles in the HUD** — Added a **Grid / List** toggle to the main panel's layout toolbar and a **Portraits / No Portraits** toggle to the excitement circles' toolbar, saving your preferences directly to `OStimPrism.ini`.
- **3D Actor Portraits** — When **Phantasm** is installed, excitement circles can now display 3D portraits of each participant with their climax count shown below. If Phantasm is not installed or portraits are toggled off, the circles automatically display the classic climax icon and counter.
- **Gamepad Support** — Added native controller navigation support when the UI is focused.
- **Seamless Focus Switching with Other Overlays** — Clicking between OStim Prism and other Magelight UI mods (such as **OStim Navigator**) now smoothly switches keyboard focus back and forth without closing either overlay.

### Changed

- **Migrated from PrismaUI to Magelight UI** — OStim Prism now runs on Magelight UI for smoother rendering, better performance when hidden, and cleaner keyboard/mouse focus handling.

---

## v1.0.0

### Changed

- Updated for Skyrim Special Edition **1.7.104**.

---

## v0.5.0

### Added

- **Keyboard Input Blocker** — Prevents other mods' hotkeys from triggering while you are typing or focused inside OStim Prism's inputs.

### Changed

- **Improved Mouse Scrolling in List Menus** — Hovering over a list item no longer auto-scrolls the entire list; use the mouse wheel to scroll when browsing with the mouse.

### Fixed

- Fixed an issue where navigating list menus with hotkeys could snap and scroll all the way to the top or bottom.

---

## v0.4.1

- Initial release on Nexus Mods.
