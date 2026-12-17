# Changelog

## v1.00 — Garage, particle and label fixes

- Save local cosmetic changes immediately and reapply them when opening the garage and starting a level.
- Filter particle systems and batches, including landing dust, level effects, temporary effects and player flames. Advanced No Particles now includes separate level and death options.
- Remove boxes from label and text previews. Show alignment guides while moving a label. Keep saved HUD designs intact.

## v1.00 — Utilities and touch controls

- Added local access to the three main Demons and shared garage controls in Utilities. Added ship fires to cosmetic choices.
- Made Show Touches start with one circle per finger. Added an independent three-second hold ring, an optional trail and a timer. Advanced retains the previous editor and presets.

## v1.00 — Interactive welcome tour

- Added a split-logo entrance, a progress bar and eight hands-on cards after the AI disclosure. An interrupted first tour remembers its place.
- Added a twelve-handle Show Touches shape editor. The preview, saved presets and gameplay overlay use the same outline.
- Fixed HyperFormat suggestions inside conditional comparisons and parsing of quoted delimiters.

## v1.00 — Preview Studio and practice

- Added a local Cosmetic Preview Studio with per-form frames, primary and secondary colours, trails and test bursts.
- Added a separate five-obstacle practice simulation with contact feedback, frame stepping and local counters.
- Added cursor-aware HyperFormat completion, syntax colours, conditional expressions, reactive colours and gameplay input states. Kept CPS tracking active when recording is off.
- Fixed the touch renderer's compatibility with the Cocos parent API on both platforms.

## v1.00 — Touches, cosmetics and welcome

- Replaced touch dots with a configurable multi-input display and touch preview. Added timer styles, paths, animated shapes, local image imports, four image and style presets and Windows key markers.
- Added garage-only cosmetic switches, original equipment restoration and controls for all nine forms, colours, trails and death effects.
- Shared H placement across menu, browsing, editor and pause layers. Added migration from separate positions and size-aware clamping.
- Handled objectless deaths during simulation and tracked sustained contacts independently in dual play. Added collision sound and kept assisted attempts local.
- Added a first-launch AI disclosure, risk notice, confirmed Geode uninstall and an eight-page welcome tour.

## v1.00 — Stability fixes

- Kept trails recording past four minutes while bounding the size of the ghost path.
- Fixed lost event links on long names, split Unicode characters in duplicate names and incorrect success messages after a failed save.
- Reused unchanged HUD text and kept temporary drawing changes attached to the original player and effects.
- Cancelled stale input callbacks and cleared session state on interrupted level loads.
- Checked PNG integrity, preset values and workspace text before use. A saved workspace that fails to load gets a local recovery copy when storage is available.
- Deferred automatic level backups during playtests and checked that the editor still has a level before acting.

## v1.00 — Guide, Editor Tools and hitbox trails

- Added a searchable offline book with 15 chapters, saved reading position, bookmarks, tested examples and direct links to settings.
- Added a dedicated ruler tab with 22 filters, a camera tour of matches, 24 previewable position changes, native undo and redo, group inspection, interactive density analysis, backups and playtest controls.
- Updated the red and blue trails with dense rectangular outlines and separate passes for the outer and inner tracks. Settings retain custom values that differ from the previous defaults.
- Kept v1.00 free and the Community Catalogue scheduled for v1.50.

## v1.00 — interface development
- Replaced default GD popup with native custom drawn translucent panels and system sans-serif typography.
- Added icon navigation, home carousels, favourites, native cheat details, label presets, catalogue and Studio shells.
- Added gradient-style draggable Hyper Orb in main, pause and editor contexts with independent saved positions.
- Retained practice utilities and extension preview. No Auto Wave.
- Native builds and device behaviour require verification.

### v1.00 polish revision
- Free drag and persistent position on release/cancellation; optional snap.
- Compact default layout, layered glow, accent colours, centred carousels, favourite stars and local presets.
- Read-only total attempts stat and geometry regression tests.

- Native PNG profile picker and local catalogue filters; PNG header checks.

### v1.00 Studio revision
- Native multiline Code editor, local file manager, validated HyperScript UI runtime, Design/Logic controls and Preview/Apply.
- Custom monospaced editor font and bounded parser tests.

### v1.00 catalogue release gate
- Retained Catalogue navigation; community cheats/extensions coming in v1.50.
- Home features local Hyper Studio instead of community carousel; community actions disabled.

### v1.0 visual refinement
- Replaced layered outline glow with true Gaussian-soft alpha textures and continuous orb shading.
- Original antialiased icon set; refreshed navigation, detail pages, favourites, Studio shortcuts and toolbar.
- Retained compact sizing and Catalogue v1.50 gate. No version bump.

### v1.0 approved home layout
- Original mod logo and local GD account name; compact release summary replaces old shortcuts and Free/Local.
- Long clipped carousel cards with arrows, dots, stars, toggles and animated slide.
- Matte surfaces, reduced glow and rounded switches; Studio shortcuts retained.
- Catalogue remains scheduled for v1.50; no version bump.

### v1.0 in-game visual repair
- Remove stencil-based carousel rendering; bounded centre and side preview cards with short transitions.
- Inter regular/semibold UI fonts, textured matte buttons, clearer changelog groups, Studio icons and stronger accent contrast.
- Asset integrity checks, no liquid-glass overlays, original logo and account username retained.

### v1.0 shape polish
- Density-aware Inter typography, rounded icon buttons and version badge, circular indicators.
- Taller matte carousel cards, improved profile/changelog proportions and Studio controls.
- More restrained dimensional gradients; original logo and v1.50 Catalogue gate preserved.

### v1.0 branding and motion
- Refined shared H logo, bounded drag/flick gestures and eased carousel fade/slide transitions.
- Text reveal on menu entry and page navigation; reduced-motion support and gesture tests.

### v1.0 fullscreen dashboard
- Fullscreen by default; independent screen-edge glow, spaced sidebar and dashboard panels, welcome banner.
- Long rounded cheat cards with overlapping slide/fade transitions and drag-responsive neighbouring previews.
- Retained compact mode, local features and v1.50 Catalogue gate.

### v1.0 glow and motion repair
- Brighter additive Gaussian edge and card emission; genuine rounded corner assets with nine-slice rendering.
- Centre-based popup scale/fade and continuous scissor-clipped carousel track with eased snapping.
- Keep Reduced Motion, full-screen/compact mode and v1.50 Catalogue gate.

### v1.0 approved flat dashboard
- Floating right navigation, separated translucent black panels, solid purple controls, gradient welcome username.
- Rounded ambient screen glow without a bright perimeter stroke, no control glow or foreground blur.
- Continuous swipes with selection colour interpolation, popup/text reveal and animated closing.

### v1.0 reference fidelity
- Official Lucide icons, darker scrim, rounded ambient glow and clearer text spacing.
- Reuse carousel card nodes on swipe completion, with cyclic identity tests.

### v1.0 dashboard and interaction update

- Aligned the dashboard columns, navigation, profile, changelog and Studio row with the approved landscape reference.
- Consolidated flat rounded surfaces and the soft edge glow. The package includes 29 official Lucide icons.
- Made carousel motion interruptible. Four reusable cards support continuous drags, rapid reversals and instant selection with Reduced Motion.
- Added PNG chunk bounds checks and guarded against stale picker results. Replacing an avatar releases the old managed texture.
- Design and Logic preserve comments in Code. Logic can change the progress statistic and goal. Renaming has a dedicated view.
- The community catalogue remains scheduled for v1.50.

### v1.00 Studio, Cheats and compact mode

- Extended the dashboard theme to every native page and increased text resolution. The package now contains 49 official Lucide icons.
- Added header dragging and a saved position for the compact window. Fullscreen retains fixed placement.
- Reorganised Cheats into four utility cards with favourites, manual Safe Mode and optional per-utility Auto Safe Mode triggers.
- Added desktop and mobile Studio layouts with editable syntax colours, scrollable line numbers, file tabs, find, undo, redo and snippets. Design, Logic and Code share the same local HyperScript files.
- Kept package version v1.0.0 and reserved the community catalogue for v1.50.

### v1.00 · Connected Formatting and gameplay tools

- Enlarged the H orb and added it to Create, Search, level browsers and other menu scenes. Added a softer shadow, optional halo, slower opening and timed notices with a shrinking bar.
- Added tool categories, tap and hold controls, practice restrictions, conflicts, automatic protection, gameplay reset and analytics.
- Added eight connected Formatting managers, item and workspace transfers, HyperFormat, event actions, animations, a HUD canvas and project editing in Studio.
- Added editor search, alignment, camera focus, a target group connection view, density statistics and five local backup slots.
- Kept the Community Catalogue scheduled for v1.50. See [feature status](docs/FEATURES.md) for limits and remaining tests.
### v1.00 · Control feedback, gameplay modes and speed

- Added press and release motion, centred captions, opaque page changes, configurable themes and launcher settings.
- Fixed normal-mode Noclip defaults. Previously saved practice filters are visible and can be changed directly. Added player checks, a guard against unprotected assists and a Safety view with active tools, reasons and conflicts.
- Added a dedicated Speedhack page, range activation, keybindings, three local preset slots, pitch controls, fixed update requests, floating shortcuts and manual confirmation options.
- Expanded practice controls, collision displays, cosmetic effects, touch drawing, pause settings and playtest trails. See [coverage and limits](docs/FEATURES.md) for details.

### v1.00 · Gameplay and personalisation

- Moved attempt protection out of the HUD. Load gameplay settings during level setup, recheck both players at mode changes and keep built-in game checks intact.
- Split Noclip controls into Players, Tint and Limits. Fixed player filtering in mixed-mode dual sections, invalid Auto Clicker ranges, input timing with fixed updates and interrupted respawns.
- Added separate confirmations for turning off Safe Mode and Auto Safe Mode. Assisted attempts remain local and show a separate badge when both settings are off.
- Reorganised Settings into five swipeable tabs with previews and per-tab defaults. Removed outer glow from the compact window and H button. Timed notices now have a straight, square-ended line and adjustable duration.

### v1.00 · Touch controls, labels and rendering

- Reworked H tracking, held switches, yellow favourite stars and tap dismissal of notices. The flat timer line follows the lower corner.
- Added an HSV colour wheel with brightness, RGB and HEX input, selected swatches and a live preview.
- Added custom label creation, clear default backdrops, native GD fonts and inline event linking for labels, images, HUDs and components.
- Added native hitboxes and refreshed the custom dual-player overlay. Solid Wave Trail now applies width and pulse controls when the streak is drawn.
- Reapply the selected FPS target across scene changes and report elapsed-time render FPS independently of gameplay speed.

### v1.00 · Hitbox pairs, precise positioning and welcome guide

- Added outer and inner player outlines with matching trails, separate dual-player history, colours and timing controls.
- Added Input Markers, Player Guides, Ground Indicator and Progress Alerts.
- Updated screen anchors and live previews to follow the device's aspect ratio. Centring includes the visible glyphs on each line. Dragging and resizing respect rotation and scale.
- Expanded the font picker to 12 self-previewing choices.
- Added a skippable welcome animation with the player's GD name and a four-page swipe guide. Replay it from Settings → Profile.
