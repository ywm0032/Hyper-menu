# Hyper Menu v1.00 development guide

This free build targets Geode 6.0.0 and Geometry Dash 2.2091. The repository and development artifacts are private. The community catalogue remains scheduled for v1.50. This build contains no community downloader, installer, publisher or rating service.

## Try the new menu

Open Create, Search or a level list. Drag H to a clear spot, then tap it. The larger orb has a dark circular base, a shadow and an optional accent halo. The dashboard moves away from the launcher while scaling and fading in over 0.55 seconds. Reduced Motion skips the movement. The compact window moves by its header. The glow switch controls both the frame and the orb.

A successful change shows a green check. Information uses purple, warnings use amber and errors use red. Each notice has a bottom timer that drains from right to left. The newest notice replaces the previous one. Reduced Motion keeps the timer and removes the entrance and exit movement.

## Make a practice HUD without code

1. In **Formatting → HUDs**, create a HUD and give it a name.
2. In **Animations**, create an animation. Choose Popup, set the duration to 250 ms and scrub the timeline. The optional middle keyframe changes the value at one point between start and finish.
3. In **Events**, create an event. Set Trigger to `onAttempt` and Action to Play. Choose your animation. Leave Target empty to use linked items. More actions can add a notification or update a variable.
4. In **Labels**, add Current Progress. Under General set Visible in to Practice. Under Connections choose the HUD, event and animation you just created. Drag the label in the preview or use Transform to select a screen anchor and offsets.
5. Add a Progress bar under Components, set Data source to `progress` and Maximum to 100, then connect it to the same HUD. Use a preset if you want to switch between several HUDs. With no preset active, every enabled HUD whose condition passes is eligible.
6. Try the result on a disposable local level in practice mode. The preview uses the latest available values. Some statistics start at zero outside a level.

On desktop, drag the separators to resize the list and inspector. On mobile, use the folder button for the list, **Edit** to open the inspector and swipe over drawable settings to switch tabs. The columns button expands the preview.

## Workspace and files

| Manager | What works in this build |
| --- | --- |
| Labels | 30 starter labels, rename, duplicate, reorder, toggle, delete, appearance, conditions, refresh intervals, alignment, transforms and connections |
| HUDs | Multiple named interfaces, visibility conditions, linked events and animation, drag positioning, corner resize, nine anchors, grid snap and layer order |
| Events | 22 trigger names, conditions, thresholds, delay, cooldown, repeat limit and up to three actions per event. Actions can show or hide items, change text, colour or opacity, play or stop motion, set or add variables, notify, play one of two bundled sounds or switch HUDs |
| Animations | 16 effects, timing, four easing choices, start and end values, intensity, loop, repeats, reverse, one intermediate keyframe, timeline, play, pause and restart |
| Images | Local PNG import up to 2 MB and 1024 pixels per side, preview, symmetric edge crop, aspect lock, tint, opacity, transform, events and motion |
| Components | Text, images, Lucide icons, panels, graphs, progress bars, buttons, toggles, sliders, dividers, spacers, containers, rows, columns, grids and scroll views. Connect inputs to an event or a variable. Group children under a component in Connections |
| Variables | Searchable built-ins, custom expressions, suggested variable insertion, live values, inline diagnostics and arithmetic |
| Presets | Manual HUD selection and automatic selection by a condition. The first matching automatic preset wins until its condition stops applying |

Edits save locally. Project undo and redo keep up to 20 snapshots in memory. The toolbar exports `hyper-workspace.hui` to the mod save directory. Importing a workspace replaces the current project after validation. Undo restores the previous project. Use the inspector's Import and Export buttons for an individual label or component. Individual exports include linked records. Imports assign new IDs and reject conflicting custom variables. PNGs remain separate in the local save directory.

Open **Hyper Studio → More → HUD project** or use the code icon in Formatting. Project Code edits one record at a time. It supports draft recovery for the most recently edited item, syntax colours, validation, formatting, replace-all and undo or redo. Apply commits to the same workspace used by the visual managers. Cancel discards that draft. The [original quick HUD editor](HYPERSCRIPT.md) still has its own files, tabs and preview for compatibility.

## HyperFormat and HyperScript

A label can contain expressions and rich text. Use quoted text for a gamemode such as `gamemode == "Wave"`. The variable library lists built-ins and their latest values.

```text
<if fps >= 60><color=#22C55E>FPS: {fps:0}</color><else><color=#EF4444>FPS: {fps:0}</color></if>
Progress: {progress:0.0}%    Accuracy: {noclip.accuracy:0.00}%
{runTime:mm:ss}    {sessionTime:hh:mm:ss}
{round(clicks / max(runTime, 1), 2)} CPS
```

Expressions support comparisons, boolean logic, arithmetic, parentheses, round, floor, ceil, abs, min, max, sqrt, pow, sin, cos, log and clamp. Rich text supports bold, italic, underline, strike, size, font, colour, gradient text, opacity, outline, shadow, panels and an animation wrapper. Inter and Roboto Mono ship with the mod.

Each workspace item starts with an item type and numeric ID. The following importable workspace connects a progress label to an attempt event and an animation.

```text
# HyperScript workspace v1
@hud 1
name Training
@animation 2
name Arrival
effect popup
duration 250
@event 3
name New attempt
trigger onAttempt
action Play
animation 2
@label 4
name Run progress
hud 1
event 3
animation 2
text <b>Run {attempt}</b>   {progress:0.0}%
visibility Practice
anchor 1
x 0
y 12
```

Project Code also accepts one component tag in the selected component tab. **Format** converts it to item properties. Use one example at a time.

```text
<progressbar value={progress} max=100 width=240 height=12 radius=6 color=#9333EA background=#262626 animation=smooth />
```

```text
<graph type=line value={fps} history=10s color=#A855F7 width=200 height=80 smooth=true />
```

The evaluator only reads values and runs built-in expressions and actions. It exposes no native calls, shell, network or arbitrary file paths. Projects are limited to 96 KiB and 96 records. The live overlay considers the first 40 drawable records. Group nesting is capped at eight. Expressions have length, operation and depth limits. Graphs keep up to 300 samples. Malformed project structures are rejected before replacement. Formula errors can also appear during preview or runtime.

## Tool coverage and limits

| Area | Delivered | Limits and remaining work |
| --- | --- | --- |
| Gameplay | Per-player Noclip, RGB or HEX tint, fades, thresholds and restart, speed multiplier with increments and smoothing, restart controls, effect toggles, practice freeze and collision tests | Scaled boxes are approximate visual tests. Collision shapes in the physics engine stay unchanged. Restart keys are R, T or Y. Speed and music timing need device checks. |
| Practice | StartPos navigation, names, favourites and best progress, music seek and volume, interval checkpoints, recent history, latest checkpoint removal, stepping, restart conditions, section repetition, best-path ghost and death review | Smart sorting uses horizontal position. Portal reconstruction, arbitrary checkpoint removal and a library of runs are pending. Reach the section start once to create its checkpoint. Music sync works on the current music channel. |
| Performance | Menu and gameplay frame interval requests, Windows VSync where supported, reduced detail, adaptive effects, frame and FPS histories, process memory and update timing | Device limits still apply. Unlimited and background FPS, capability detection and full CPU or GPU profiling remain open. |
| Visuals | Hitbox outlines, trails, custom death particles, progress bar, object and environment colour adjustments, player opacity and visibility switches | Coverage depends on GD layers and effects. Transition suppression applies to mirror transitions. The pause toggle hides the pause button. The object tint targets solids. Boxes and trails approximate recent movement. |
| Analytics | Collision IDs, input gaps, 5% heatmap sections, practice suggestions, press and release timeline, run comparison, mode statistics, density estimates, personal records and consecutive challenges | Timing uses matching input order and the previous run. Paths retain up to 14,400 samples, inputs up to 4,096. Input delay is time until the next sampled update. Frame-perfect labels count short taps. Challenge history is a win count. Full session archives, exact timing-window inference and automatic training plans remain open. |
| Editor | Object, trigger, group, colour, duplicate and layer search, selection, unused group scan, X or Y alignment, grid, zoom, focus, density, statistics, group connections and five rotating local backups | Links are a snapshot of up to 256 connections to the selected target group. Tap Links to clear. Group scans cover membership and primary targets. Duplicate detection uses ID, position and rotation. Automatic backups run about every two minutes. Restore creates a new local level. Identically named local levels with the same ID share a backup key. |
| Studio | Shared item records, no-code event links, variable and action editors, field suggestions, component shorthand, live previews and graph styles | Free-form logic wiring, full nested tag documents, multi-keyframe animation curves, arbitrary fonts, rounded image masks, other image formats, portable embedded images and comprehensive code completion remain open. |

## Protection and testing status

The shield marks protected attempts. Gameplay assists flagged in the tool list request protection automatically. Turning a tool off leaves the current attempt marked. The protected path skips percentage saves and normal completion processing, requests a fresh attempt and guards level completion, currency, diamonds and score updates. Android also has separate coin-check and local score guards. The corresponding Windows functions are inlined. Manual protection and optional triggers remain available.

These guards still require in-game verification. Do not rely on them for ranked play. Use [the device checklist](RELEASE.md) to compare a normal local attempt with protected attempts and to check how other mods interact with the hooks. Successful builds confirm compilation and packaging only.
