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

## v1.00 Hyper Studio
The native Studio now supports local .hui script files (8 slots), multiline source editing, file search, favourites, renaming, deletion confirmation, starter reset, validation, local export and a HUD preview/apply action. Design and Logic use the same bounded HyperScript program as Code. Syntax: `label Attempts: {attempts}`, `panel on`, `color #c5a8ff`, `size 12`, `bar attempts 100`, `on reset` or `on manual`. Up to four labels, 64 lines, 2048 bytes. Only numeric stat formatting and UI rendering are permitted; arbitrary Lua/native execution, network access, file access from scripts and game-physics changes are not implemented. Code font is generated at build time from licensed Roboto Mono. The current editor has a fixed starter line-number gutter, not synchronized to scroll. Native IME and rendering need real-device QA. Public catalogue, full freeform visual designer, custom events/variables API, FPS bypass and speed modification remain pending. See docs/HYPERSCRIPT.md.

## Catalogue release policy
Community cheats and extensions are reserved for v1.50 (not v2.00). v1.00 retains the Catalogue navigation icon, but shows only a coming-soon screen. Native community listing, apply and favourite actions are disabled; local Studio creation, export and HUD application, built-in cheats and their favourites remain available. The browser preview also hides catalogue items and import controls. Existing community-related stored preferences are retained for compatibility but not exposed through the Catalogue.

## v1.0 visual refinement
Native rendering now uses generated Gaussian-blurred alpha textures for the panel and selected cards, plus continuous radial orb shading and a separate soft halo. It uses cached sprites rather than repeated outlined geometry or runtime framebuffer blur. `tools/build_ui_assets.py` generates the original antialiased icon set and texture resources on both CI build targets; all assets are packaged. Navigation, arrows, favourite stars, Studio toolbar, detail rows and branding have been refined. Default compact size, colour preferences, local scripts, orb behaviour, and Catalogue v1.50 release gate remain. Version package remains v1.0.0 (display v1.0). Native build and visual/device QA are required for this revision.

## v1.0 approved home redesign
Native home now uses the exact original logo.png copied at build time, local GD username with guest fallback, customizable PNG avatar, compact changelog, clipped long carousel cards with short swipe/arrow animations, matte gradient panels and round toggle textures. The home FPS/speed/attempt shortcut list was replaced by the requested changelog; diagnostic FPS is still available in Cheats. Catalogue remains locked until v1.50. The changelog reports four built-in utilities, not the mockup's illustrative 12. No external account login or network request is required. Visual and touch testing in-game is still required.

## v1.0 in-game visual repair
The previous device screenshot showed a blank Popular Cheats rail despite passing builds. This revision removes the stencil-based CCClippingNode path entirely. It uses bounded long centre cards and pre-cropped, independently rendered neighbour previews, with arrow/swipe/dot selection and a short bounded slide-in (not a continuous finger-following scroll). Card, star and toggle actions remain local. The UI now uses bundled Inter bitmap regular/semibold fonts for ASCII text, with native font fallback for international names, matte gradients, consistent button textures, reduced Gaussian glow, and grouped changelog. The original mod logo remains byte-identical. CI validates geometry, PNG/font references and logo identity. In-game appearance and touch behaviour remain unverified until device testing. Catalogue remains locked until v1.50; no version bump.

## v1.0 shape and typography polish
Based on the actual in-game screenshot, bitmap text now scales against measured line height rather than raw atlas pixels. Added proportion-specific rounded button assets, true circular indicators, a matte shell with larger corner radius, a document icon, adjusted carousel proportions and nonreflective directional tonal shading. Profile, original logo, local utilities and Catalogue gate retained. The new build still needs actual in-game review; no image mockup substituted for source changes.

## v1.0 branding and motion
Updated the original H lettermark to a cleaner slanted shape with a restrained violet gradient. The package logo is the committed PNG and the UI asset generator copies it byte-for-byte; the editable design is in assets/hyper-logo.svg. The carousel now tracks horizontal drags with bounded elastic movement, accepts distance or quick flick gestures, settles on cancellation, and transitions with a short outgoing fade and incoming eased slide/fade. Menu labels fade in from zero opacity on opening and page changes; ordinary setting toggles do not replay the whole page. Reduced Motion skips these effects. Side previews remain stencil-free and stationary while the centre card transitions. Core gesture math tests added; native in-game motion requires device testing. Version v1.0, Catalogue v1.50 unchanged.
