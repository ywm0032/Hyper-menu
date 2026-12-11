# Hyper Menu v1.00

A free Geometry Dash mod for Geode 6.0.0 and GD 2.2091 on Android64 and Windows. Source and development builds stay private. The game displays **v1.00** and the package uses **v1.0.0**.

The **Community Cheat and Extension Catalogue** is scheduled for **v1.50**. The v1.00 Catalogue tab shows the release plan and links to local creation in Hyper Studio. It cannot fetch or install community items.

## Native dashboard

Tap the H orb on the main menu, pause screen or editor. Drag the orb to reposition it. Use the window button beside Close to switch between fullscreen and compact mode. In compact mode, drag the title bar to move the window. The menu remembers its relative position and keeps the controls on screen. Orb positions are saved separately for each game screen.

- The profile uses the signed-in GD account, then the local player name, with Guest as the fallback. Tap the avatar to choose a local PNG up to 2 MB and 1024 px per dimension. Appearance can reset the picture.
- Swipe Popular Cheats, tap a neighbour or arrow, or select a dot. You can drag across multiple cards, reverse a snap or leave the page while cards are moving. Star and switch actions affect the centred utility. Tap a card or hold its switch for details.
- The four built-in utilities are Attempt HUD, Compact HUD, FPS display and Reduced Motion. The retry HUD counts observed resets. The FPS display uses Cocos diagnostics. The mod does not change game speed or bypass FPS limits.
- Reduced Motion skips the opening, page and closing transitions and makes carousel selection immediate on release. The screen glow has a separate switch.

All pages use translucent black panels, solid controls, padded high-resolution bitmap fonts and a soft rounded glow at the screen edges. Lucide SVGs are rasterised at build time from lucide-static 0.468.0. The package includes the icon licence, Inter and Roboto Mono licences. International names use the system font with a solid colour fallback. The interface works offline.

## Cheats and progress protection

Star a utility to add it to Favourites. Its switch toggles the utility. Tap the title to open its settings.

- **Safe Mode** protects the current and following attempts. Protected attempts skip new level percentage saves, and the game handles deaths and completions in test mode. A green shield and SAFE MODE badge mark the attempt.
- **Auto Safe Mode** protects attempts when at least one enabled utility has its **Auto trigger** turned on. Pick triggers on the cards or in utility settings, then enable Auto Safe Mode. Both modes and all triggers start off.
- Switching protection off during an attempt takes effect on the next attempt. Existing records are left alone. This feature targets level results. Local retry counts and other game statistics can still change.

## Hyper Studio

Design, Logic and Code edit the same local `.hui` file. Design controls labels, colour, size, panel and progress bar visibility. Logic controls refresh events, the statistic to track and the progress goal. Visual changes preserve unrelated source lines and comments. An edit that would invalidate the file is rejected.

Windows opens the desktop layout with Project Explorer, snippets, console and a properties panel. Android opens the mobile layout with larger text, a right-hand tool strip and bottom mode buttons. Tap Desktop or Mobile to switch. The columns icon expands the editor. More includes larger text, undo, redo and export.

Code autosaves drafts, colours the source and tracks the cursor and line numbers. Use Find to cycle through matches. Build HUD validates the active HyperScript file. Run opens Preview, Apply HUD installs a local snapshot and Disable restores the standard HUD. Up to eight local files support search, favourites, renaming, deletion and export. The editor can show three open tabs. See [HyperScript](docs/HYPERSCRIPT.md) for limits and commands.

## Development and testing

The [build workflow](.github/workflows/build.yml) tests the core, generates and validates assets, compiles both native targets and combines them into a private Geode development package. To run the standalone checks locally, use a C++20 compiler and Node.

```sh
g++ -std=c++20 -Wall -Wextra -Wpedantic -Werror -Icore tests/core.cpp -o /tmp/hyper-test
/tmp/hyper-test
node --test tests/extensions.test.cjs
```

The CMake option `HYPER_CORE_ONLY` also builds the standalone C++ tests. A native build needs the Geode SDK and the workflow's font, Lucide and UI generation steps. The older browser prototype in `preview/` is separate from the native mod.

Before release, test the orb, account and PNG picker, Studio keyboard and preview, HUD resets, swipe interruptions and Reduced Motion in-game on both platforms. See [release checks](docs/RELEASE.md) and the [changelog](CHANGELOG.md).
