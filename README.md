# Hyper Menu — v1.00 interface development
Free distribution, private source. Geode 6.0.0 / GD 2.2091, Windows and Android64. Version display v1.00; package version v1.0.0 (semantic versioning).

## Native UI
The former GD-style Popup has been replaced with a custom Cocos layer, translucent charcoal rounded panels, custom drawn icons, system sans-serif typography (Segoe UI on Windows, sans-serif on Android), a short entry transition, and no GD bitmap fonts or default popup skins. Navigation: Home, Cheats, Catalogue, Formatting, Studio, Changelog and Settings. Home features two arrow/swipe carousels with partially visible next cards; favourite and toggle controls are saved locally. Tapping a cheat opens its details; holding its toggle opens the same page. The orb is drawn from layered colours and appears in the main menu, pause and editor UI. Drag then release to snap to a screen edge, tap to open; per-context coordinates are stored. Orb size applies on re-entering a context. Orb lock and reduced motion persist. The plus/minus control expands the panel within the game viewport.

Native features retained: retry HUD, compact HUD, diagnostic FPS display and reduced motion. Retry values count observed resets, not authoritative all-time attempts. Native formatting offers two retry presets. Catalogue entries are built-in examples, not online downloads. Studio has four navigation views only, not an editor or scripting engine.

## Browser prototype
Open preview/index.html alongside preview/extensions.js. It retains the richer browser-only profile image/name customization, settings, swipe cards, long-press, labels/event simulation and validated local JSON extension drafts. It is not the native UI. No login required.

## Pending
Native device compilation and touch/font validation, full native avatar import, true all-time attempt count, FPS bypass and speed control, full native UI designer, Lua/HyperScript sandbox, event/format/UI extension API, editable logic graphs, custom cheats, online catalogue and moderation, and performance measurements. No Auto Wave or unrestricted native memory access. No public release until Windows and Android builds and device tests pass.
  
## Tests
Run the existing C++ and JavaScript core tests, then GitHub Actions for both targets. See docs/RELEASE.md for release process. 

## v1.00 polish revision
Compact default panel (80% viewport fit), expanded 96.5%, layered purple outlines, centred carousels, star favourites for tools and community items, local preset application and theme colour selection. Total attempts reads GD stat 2; it is not modified. Orb uses screen coordinates, saves interrupted drags, and edge snapping defaults off. Orb size, colour, glow and reset apply on next screen entry. No real blur, remote catalogue or full Studio runtime yet. FPS display is diagnostic, not bypass; speed remains inactive. New source requires native build/device verification.

### Native profile and catalogue controls
PNG import via Geode's native file picker, local-only copied image, maximum 2 MB and 1024 px per dimension, reset from Appearance. The header is validated before Cocos decoding; native picker/device behavior remains untested. Catalogue offers All/Cheats/Extensions tabs; entries are local presets only. Applying copies settings and does not install executable extensions.
