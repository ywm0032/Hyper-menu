# Hyper Menu v1.00 development guide

This free build targets Geode 6.0.0 and Geometry Dash 2.2091. The repository and development artifacts are private. The community catalogue remains scheduled for v1.50. This build contains no community downloader, installer, publisher or rating service.

## The book and ruler

**Guide** runs offline. Its 15 chapters include 125 tutorials, 70 variable entries and a reference page for each available tool. The Windows edition includes VSync. Search scans titles, article text, settings and examples. Use the bookmark beside an article to save it. The bookmark next to Search filters to saved pages. Use the arrows under the list to browse article titles, and the arrows under the reader or a horizontal swipe to change pages. Copy places the full example on the clipboard. Open goes to the relevant editor or settings without applying the example or toggling a tool.

**Editor Tools** is a standalone workspace. In the GD editor, tap H and choose the ruler. Swipe to switch sections. The tools use the selection and level that are open now.

- **Select** has 22 filters. Match ID reads the first selected object. Count and the camera tour leave the selection intact. Select all replaces it with up to 2,000 matching unlocked objects. Duplicate candidates share type, rounded coordinates, rotation, both editor layers and colour IDs. Review candidates individually because scale, groups and trigger data may differ.
- **Align and Patterns** show the existing and proposed object centres. Larger previews sample up to 400 points. Apply checks the selection and positions again, stores one native transform undo entry and moves the centres. Mirror and rotate leave each object's own orientation unchanged. Distribution preserves endpoints. The history arrows operate on the editor's full history.
- **Grid & view** includes independent X and Y snapping, both axes, nudging, grid size, zoom and selection focus. Half-cell origin puts centres at 15, 45, 75 and onward on a 30-unit grid.
- **Groups** reads the first ten membership slots exposed by GD, direct targets and the editor's suggested free ID. Copy ID never assigns groups. Toggle links draws a snapshot. Toggle again to remove it.
- **Analysis** scans the level on request and counts centres in 32 horizontal sections. Focus moves to the mean position of the selected section. Rescan after editing. A dense area may still run smoothly.
- **Versions** rotates through five local snapshots. Auto backup runs about every two minutes. Restore copy creates a new level with the saved object string. Check level settings separately. **Playtest** manages wave and ghost paths, smoothing, trail clearing and visibility.

## Try the new menu

Open Create, Search or a level list. Drag H to a clear spot, then tap it. The larger orb has a dark circular base, a soft shadow. The dashboard moves away from the launcher while scaling and fading in over 0.55 seconds. Reduced Motion skips the movement. The compact window moves by its header. Only fullscreen uses the optional edge glow.

**Settings** opens Customise. Swipe or tap Theme, Motion, H button, Controls and Profile. Preview H before closing the menu. Use Motion → Replay to preview page travel. Reset tab restores that section’s options and preserves other tabs, the imported files and the saved launcher position.

A successful change shows a green check. Information uses purple, warnings use amber and errors use red. A thin, square-ended line along the bottom drains from right to left. Choose Controls → Notice time to set a duration between 1 and 6 seconds and tap Test notice. The newest notice replaces the previous one. Reduced Motion keeps the timer and removes the entrance and exit movement.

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
| Labels | Custom label editor, 30 starter labels, rename, duplicate, reorder, toggle, delete, appearance, conditions, refresh intervals, alignment, transforms and connections |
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

Expressions support comparisons, boolean logic, arithmetic, parentheses, round, floor, ceil, abs, min, max, sqrt, pow, sin, cos, log and clamp. Rich text supports bold, italic, underline, strike, size, font, colour, gradient text, opacity, outline, shadow, panels and an animation wrapper. Inter and Roboto Mono ship with the mod. The 12 font buttons show Inter, Inter Bold, Inter Light, Inter Black, Roboto Mono, Roboto Mono Bold, GD Big, GD Chat, GD Gold, GD 01, GD 05 and GD 12. Numbered fonts use GD's local font assets. International text can fall back to the system font. Text has no background until you set BG opacity or use an explicit panel. Use **General → Event** to attach a new or existing event. A new event plays a connected animation on death, or turns the item purple if it has no animation. Change its trigger or action in the event inspector.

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

## Noclip and tool status

New Noclip settings allow both normal and practice runs. Protection is mandatory whenever Noclip is active, even with optional Auto Safe Mode turned off. If a previous installation saved **Practice only**, use **Noclip in both modes** on Cheats to change it. Hold Noclip or tap its gear. Players includes the practice and gamemode filters, both player switches and the two counters. The filter follows each player’s own mode in dual sections. Player 2 alone waits for a dual section. Tint previews the colour and opacity. Limits controls the maximum number of contacts, minimum accuracy and automatic restart. Leaving both limits at zero disables them. Contacts within 80 ms count as a single incident. Accuracy estimates time without contact.

An amber tile gives the reason a switch is waiting. See **Safety → Waiting & conflicts** for a combined list. Tap a tool in any Safety list to inspect it. Safe Mode marks all attempts. Auto Safe Mode marks assists and your selected triggers. Switch either one off in Cheats → Safety and confirm the account risk warning. Back, Keep on and tapping outside cancel. Both settings can be off together. A remaining record guard is shown in amber as Local only, and clears on a clean restart. Removing or refreshing the HUD cannot clear this guard. Ordinary object collisions are eligible for Noclip. Forced resets, system deaths and leaving the level can still end a run.

## Speedhack and shortcuts

Choose **Cheats → Speedhack**. A factor of 1× leaves gameplay speed unchanged. Tap a quick speed or adjust the multiplier from 0.10× to 4×. Set the step, music sync, smoothing and optional practice restriction. **Range** applies the target from Start up to End. Outside that interval the target returns to 1×. The whole assisted attempt stays protected. **Keys** supports a temporary hold and separate increment and decrement keys. Hold any of the three slots under **Presets** to save the speed settings. Tap the slot to load.

**Fixed Update Rate** schedules 30–480 game updates per simulated second with bounded catch-up. The engine still controls internal physics ticks. **Frame Stepper** uses individual 1/240 s updates in practice and suspends conflicting clock tools. **Pitch Shifter** applies up to one octave in either direction. Audio timing and device-specific limits need testing.

**Shortcuts** can show a vertical strip with restart, practice, pause and speed buttons. Set the position, size, colours, opacity, enabled buttons and hold mode. Hold mode requires 0.45 seconds. Manual restart and practice confirmation options require a second press within a configurable interval. A queued restart or mode change from pause runs when you resume. Instant Complete opens a protected practice finish preview. It never deliberately issues a success, score or reward. Clone local level makes a separate copy from the editor. Graphics is Windows-only. The Windows game settings shortcut opens from the main menu. Letter and digit bindings are intended for keyboards.

## Tool coverage and limits

| Area | Delivered | Limits and remaining work |
| --- | --- | --- |
| Gameplay | Per-player Noclip, RGB or HEX tint, fades, thresholds and restart, speed multiplier with increments and smoothing, restart controls, effect toggles, practice freeze, collision tests, respawn wait, death hitboxes, trajectory guide, gravity arrow, coin tracers, percentages, confirmations and death-frame stop | Scaled boxes are approximate visual tests. Collision shapes in the physics engine stay unchanged. The trajectory guide projects recent movement and ignores future clicks, obstacles and portals. Gravity direction, progress formatting and coin tracers need checks in rotated and moving sections. |
| Practice | StartPos navigation, names, favourites and best progress, music seek and volume, interval checkpoints, recent history, latest checkpoint removal, stepping, restart conditions, section repetition, best-path ghost, death review, automatic practice entry, saved motion restoration, extra cube jumps, practice auto clicker, attempt freeze and experimental platformer controls | Smart sorting uses horizontal position. Portal reconstruction, arbitrary checkpoint removal and a library of runs are pending. Reach the section start once to create its checkpoint. Music sync works on the current music channel. |
| Performance | Menu and gameplay frame pacing, Android surface requests, Windows VSync where supported, reduced detail, adaptive effects, frame and FPS histories, process memory and update timing | Device limits still apply. Unlimited and background FPS, capability detection and full CPU or GPU profiling remain open. |
| Visuals | Hitbox outlines, trails, custom death particles, progress bar, object and environment colour adjustments, player opacity and visibility, glow, shader, lightning, circle, particle and flame filters, icon tints, rotation, streak styling, touch dots, paint, pause zoom and result indicators | Coverage depends on GD layers and effects. Transition suppression applies to mirror transitions. The pause button and pause menu have separate controls. The object tint targets solids. Boxes and trails approximate recent movement. |
| Analytics | Collision IDs, input gaps, 5% heatmap sections, practice suggestions, press and release timeline, run comparison, mode statistics, density estimates, personal records and consecutive challenges | Timing uses matching input order and the previous run. Paths retain up to 14,400 samples, inputs up to 4,096. Input delay is time until the next sampled update. Frame-perfect labels count short taps. Challenge history is a win count. Full session archives, exact timing-window inference and automatic training plans remain open. |
| Editor Tools | Sidebar ruler or Cheats → Editor Tools. Eight sections cover filtering, centre alignment, patterns, grid, camera, groups, density, local versions and playtest trails. | Editing requires a local editor with playtesting stopped. Preview shows centres only. Group links show up to 256 connections to primary targets. Identically named local levels with the same ID share a backup key. |
| Studio | Shared item records, no-code event links, variable and action editors, field suggestions, component shorthand, live previews and graph styles | Free-form logic wiring, full nested tag documents, multi-keyframe animation curves, arbitrary fonts, rounded image masks, other image formats, portable embedded images and comprehensive code completion remain open. |

## Screen position and alignment

The editor preview uses the same aspect ratio as the running game. The nine anchors apply to a screen or a parent container. Choosing a different anchor resets X and Y to the appropriate edge insets or zero at the centre. Positive X moves right and positive Y moves down. Use **Centre** for both the box and its text. Then override the text alignment separately in Appearance. Rotated and scaled items use transformed bounds for dragging and resizing. An explicit anchor on a grouped child places it relative to the parent instead of a flow slot.

## Controls to try in-game

- Drag H from anywhere inside its circle. The stored point is the centre of H. Turn off **Snap to edge** to leave it at the release point. Turn off **Smooth dragging** for direct movement.
- Tap the star beside a tool to save it. Hold the name to open settings. Hold the switch to toggle once. A short tap dismisses a notice.
- Drag on the colour wheel for hue and saturation. Adjust brightness or enter HEX or three comma-separated RGB values. The ring marks the current selection. Original restores the saved colour and Cancel discards the draft.
- **Show Hitboxes** overlays a red outer box and blue inner box for each selected player. **Hitbox Trail** records the two rectangles together, including mini and dual changes. The history holds up to 144 paired samples per player. The default uses 120 samples spaced 4 ms apart, with a 0.45 outline and no fill or fade. The renderer draws all outer outlines first so red edges do not cut through the blue track. Intermediate positions are interpolated for display. Large jumps, stalls and teleports start a new history. Size changes start a fresh pair without interpolating dimensions. Choose colours, player visibility, interval, thickness, fading, opacity and optional input-colour dots. If GD returns an empty or unscaled inner rectangle during a transition, the visual fallback uses 30% of each outer dimension.
- **Input Markers** plots press and release points. **Player Guides** adds alignment lines and marks an attempt as assisted. **Ground Indicator** uses separate colours for ground, air and dash states. **Progress Alerts** reports thresholds once per attempt, with optional elapsed time.
- The object layer of **Show Hitboxes** uses GD's debug renderer by default. Changing outline colours, thickness or filters switches to Custom, which draws up to 360 nearby active objects and both players. Custom outlines approximate shapes using bounding rectangles. Changing the renderer leaves actual collision sizes untouched.
- **Solid Wave Trail → Trail size** adjusts the native width from 0.1× to 5×. Freeze pulse keeps that width steady as the path follows the player. Solid fill and pulse lock are independent.
- **FPS Bypass** has separate menu and gameplay settings from 30 to 1,000 FPS. Pausing the level uses Menu FPS. The render clock skips missed deadlines. A compatible Android launcher temporarily defers its limiter to the mod. Windows can release vertical sync unless VSync Control explicitly requests it. Turning the tool off restores the previous interval. The FPS display and `{fps}` count render loops over elapsed time, independent of speed or physics ticks. A target cannot guarantee the same measured or displayed rate under VSync or device limits.

## Further work

- Gameplay still needs exact collision resizing, full portal-aware StartPos, automatic coin collection, one-attempt completion conversion and the pause icon kit. Force Platformer changes input and mode flags in practice. It cannot rebuild a level for a different game mode.
- The custom ghost trail draws fading outlines. The ship and robot filters target particle emitters. Orb suppression covers activation circles. High-quality circle geometry, currency-layer hiding and independent per-effect coverage are incomplete.
- The engine TPS override, click-between-frames integration, game-wide transition and list themes, automatic song downloads and chest changes remain open. The menu language choices translate common captions. Descriptions, messages, project content and parts of the inspector remain in their original language.
- Editor zoom accepts a wider input range. Engine limits can still apply. The editor does not change upload verification, copying restrictions, original credits, ratings or legitimate completion data. Utilities can temporarily open the three coin-gated main Demons and garage cosmetics. These choices leave the account’s earned unlocks unchanged.
- See the Studio and Formatting limits above. The community catalogue stays reserved for v1.50.

## Protection and testing status

The shield marks protected attempts. Gameplay assists flagged in the tool list request protection automatically. Turning a tool off leaves the current attempt marked. The protected path skips percentage saves and normal completion processing, requests a fresh attempt and guards level completion, currency, diamonds and score updates. Android also has separate coin-check and local score guards. The corresponding Windows functions are inlined. Manual protection and optional triggers remain available.

These guards still require in-game verification. Do not rely on them for ranked play. Use [the device checklist](RELEASE.md) to compare a normal local attempt with protected attempts and to check how other mods interact with the hooks. Successful builds confirm compilation and packaging only.
