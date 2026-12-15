# Private source / public distribution
1. Import the source into a private repository. Keep GitHub Actions artifacts private during development.
2. Run the workflow for Windows and Android64. Investigate SDK/API errors; do not release if either target fails.
3. Test menu opening, pause/resume, retry HUD visibility, FPS display restoration and save persistence with other mods disabled, then test conflicts. Verify exactly how resets correspond to attempts before advertising an all-level attempt count.
4. Obtain a trusted clean .geode build. Publish the compiled binary only using a separate public release location; do not change the source repo to public. Geode index submission requires compliance with its current rules.
5. Keep extensions declarative. Review exported JSON with `node community/review.cjs path.json`, inspect text and values, and manually curate the catalogue. No public marketplace is deployed. A real marketplace needs reviewed submission, moderation, signed packages, version compatibility and rollback before public installs.
6. Keep normal gameplay and leaderboards unaffected by gameplay-modifying features. Test any future practice-only controls before enabling them, including safe reset on exit, level completion and mode changes.

## v1.00 device checks

Run on Windows and Android64 with a disposable local level. Keep the development package private.

- Check both Studio layouts, keyboard focus, line scrolling, Find, tab switching, undo, and applying a preview. Restart the game and verify the drafts.
- Drag the compact header to each corner, switch to fullscreen and back, and reopen from pause. Confirm typing, tapping switches and swiping the carousel leave the window in place. Repeat with Reduced Motion on.
- Establish a baseline percentage, then test a death and a completion with manual protection. Check that the badge appears and the saved percentage stays unchanged.
- Select one Auto trigger. Test with only an unselected utility active, then with the selected one active. Turn it off mid-attempt and verify protection ends on the next attempt. Check that normal records resume afterwards.
- Repeat in practice mode and after leaving the level. Verify that protection does not change existing records, other levels or an existing test-mode state.

### Additional v1.00 regression checks

- Navigate Main → Create → Search → browser → level info and back. Repeat from the editor and pause screen. Check for exactly one draggable H, a restored position, usable underlying controls and a smooth opening at the correct point.
- Toggle a feature, save a preset, cause an invalid colour and trigger a conflict. Check the icon, tint, newest-message replacement, right-to-left timer and dismissal after a scene transition. Repeat with Reduced Motion.
- Link a label, HUD, event and animation using [the workspace guide](FEATURES.md). Resize and drag on desktop and Android landscape. Check nested group offsets, scroll clipping, transformed slider hit areas, layer order and portrait keyboard dismissal. Reopen after a restart.
- Compare the saved percentage, completion flag, currency, diamonds, coins, pending local scores and score updates before and after a marked death, mid-attempt toggle, quit, practice exit, assisted completion and subsequent unassisted retry. Use a disposable local level. Check other levels for unintended changes.
- Test Player 2, mode changes, restart delays, speed and music restoration, moving objects, section checkpoints and editor test play. Time the overlay on a dense level with effects enabled and disabled.
- Back up a disposable local level and restore it as a separate copy. Check object and trigger counts, metadata and the original before relying on automatic backups.

### Controls and Noclip regression checks

1. In a disposable local level, leave Noclip off and collide with a spike. Check for a normal death. Enable Noclip, allow both modes, choose Any and enable Player 1. Look for the green shield, tint and counter on a repeat collision. Confirm that the run continues.
2. Enable Practice only. Confirm the amber status and normal death in a new normal attempt. Enter practice and check that the same collision is skipped. Try the shortcut for both modes on an older save. Test each player in a dual section and change the gamemode filter.
3. Set a death limit and try automatic restart on and off. Disable Noclip mid-run and verify that the shield remains until a clean restart. Check percentage and rewards before and after protected finishes and the practice finish preview.
4. Hold and cancel H, tiles, gears, controls and floating shortcuts. Check text alignment and transitions in compact and full screen. Repeat at different aspect ratios with Reduced Motion enabled.
5. Try 0.5× between 20% and 40%, test the key release during a pause, verify music recovery and load a saved speed slot. Compare Frame Stepper and fixed updates separately. Check that switching off the last conflicting clock tool restores the suspended one.
6. Verify Hide Pause Menu can be undone, touch markers leave gameplay input intact, and editor trail previews clear after playtest. Check PNG themes, blur, font fallback and launch shortcuts on each platform.

### Attempt state and customisation

- Test a normal hazard at the start of a disposable level with Noclip enabled before loading. Repeat after pause, restart, changing levels and refreshing HUD labels. Check for one overlay and one contact per incident.
- In a Cube and Ship dual section, select Ship and verify each player separately. Try Player 2 alone before and after the dual portal. Check Auto Clicker in practice with and without fixed updates.
- Open each safety warning from Safety and Utilities. Verify Keep on, Back and tapping outside cancel. Confirm both off, restart cleanly, then enable an assist. Expect Local only through the rest of the attempt. Verify no progress or rewards are credited.
- Try Reset assists during a custom respawn wait. Verify a single restart and normal controls. Check the music volume and pitch after mode switches, practice exit and quit.
- Test all five Settings tabs, swiping, per-tab defaults, avatar selection and preview controls. Confirm fullscreen glow is optional and absent in compact mode and around H. Test short and long notices with straight ends throughout the countdown.

### Device checks for launcher, HUD and rendering

- Drag H by an off-centre grip in Create, Search, pause and the editor. Reverse a flick and grab H while it snaps. Cancel a touch, re-enter the scene and check the saved position. Repeat with snap off and Reduced Motion on.
- Hold a switch and release after one second. Check for a single state change. Hold the tool title to open settings. Star and unstar a disabled tool. Tap a toast over a button and verify the underlying action was not triggered.
- Make a custom label with a name and format. Check all 12 fonts, no default backdrop and an explicit background. Create an event from the label and verify the action, edit link, undo, redo and save. Try black, white, RGB, HEX, ring selection and cancel in the colour picker.
- Test native and custom hitboxes with moving hazards and dual players. Check death-only and frame stepping. Disable the overlay and check GD's own practice setting. Test solid and pulsing wave trails on a copy of the same path at 0.5×, 1× and 2× trail width.
- With the bypass enabled, compare measured FPS against a separate render counter during play, pause, resume and scene changes. Check recovery from GD's 120 FPS reset and restoration on disable. Record VSync, device refresh rate and power mode.
- Compare 30 → 120 → 60 in one scene. Compare 30 for menus and 120 in gameplay during pause, resume and app backgrounding. Try the Android launcher with a separate 60 FPS limit. Confirm the previous limit returns after disabling the bypass. On Windows test both positions of VSync Control and switch fullscreen twice.

### First launch, label placement and player boxes

- On a fresh profile, wait two seconds on the main menu. Check the dimming, glow, typed greeting, pause, GD name and upward movement. Test Skip, Finish, Back, dots, interrupted swipes and replay from the Profile tab. Test Reduced Motion and switching scenes during the delay.
- On wide and narrow screens, compare a centred multiline label in the editor and in play. Try all 12 font samples, all nine anchors and a rotated and scaled image. Change an offset and reload the level. Check a grouped element and a scroll view.
- Compare red outer and blue inner player boxes and trails in normal, mini and mixed dual sections. Check moving platforms, death-only, frame step, checkpoint restore, teleport and reset. Check a long level with both trails on. Compare live geometry with GD's native draw, including any overlap if GD's own player outlines are enabled.
- Try press/release marks, horizontal and vertical guides, gravity-aware ground indicators and repeated progress milestones. Confirm that Player Guides triggers local-only protection.

### Book, ruler and dense trails

- Read and swipe on a phone, open Contents, search a setting, copy a code sample and check that bookmarks and reading position survive a restart. Compare with Reduced Motion on and off.
- Test hitbox trails at 30, 60, 120 and 240 FPS. Compare the blue track through the red grid against a normal jump. Check dual mode, mini changes, teleports, stationary players, a reset and a paused frame. Verify that a custom profile retains non-default colours and settings.
- On a disposable local level, make a twelve-block selection. Check all 22 filters with locked layers. Compare the preview, Apply, native Undo and Redo in a grid, arc, circle and mirrored staircase. Confirm group links, free ID, focus, analysis and backup restore. Check both single and multi-selection, and that an active playtest blocks edits.

### Stability regression checks for v1.00

The portable suite in `tests/stability.inc` runs with the core job. It covers preset recovery, bad image and text data, long label names, conditional styling, animation updates and a simulated ten-minute attempt.

Use the following checks in the game on both targets.

1. Open a local level, leave during loading, enter another level and repeat pause, restart and quit. Check that there is one HUD, music returns to its usual pitch and the previous attempt's timers do not fire.
2. Open and close the keyboard while editing a label or source file. Navigate back with the keyboard open. Confirm that text from an old page cannot change a new one.
3. Link an event to a long label name. Duplicate a name containing a multibyte character. Relaunch and verify both labels and their links.
4. Check a static label beside a changing counter. Check a conditional colour with unchanged visible text, then a typewriter and count-up animation. Repeat with Reduced Motion.
5. Play a level past four minutes with a trail enabled, switch size and enter dual mode. Check that the most recent player movement remains visible.
6. In a separate local copy, preview a layout, change the selection and try Apply. Check undo and redo after a fresh preview. With auto backup enabled, playtest past the backup interval and confirm the snapshot waits for editing to resume.
7. Repeat with the other mods normally installed. Record the game version, platform, steps and Geode crash log if a check fails.

### Welcome, cosmetics and input regression checks

Use a disposable local profile and test Android64 and Windows.

1. Check a new install and an upgrade. Skip typing, press Back, cancel removal, agree and swipe all eight pages. Relaunch, replay in Profile and repeat with Reduced Motion. Check the confirmed uninstall path last on a spare installation. Restart GD afterwards and verify the saved projects remain.
   Leave during a card after agreeing. Reopen and verify the same card and position on the progress bar. Try both fingers on the touch card, release them after changing pages and replay the guide with a non-Latin username.
2. Try one earned and one locked item for each form, both colour channels, glow, a trail and a death effect. Save, restart, switch master overrides on and off, earn an item during the test and reset all. Check the original save, unlocks and balances.
3. Move H, enter Search and Create, then the garage, pause, resume, restart and open the editor. Verify one H and the same relative centre. Change resolution and scale. Check the boundaries, lock, snap option and Reset position.
4. Compare input actions with Show Touches off and on. Test 1, 2 and 4 point rings at 0.75, 1.5 and 3 seconds. Look for smooth rounded ends and a seamless full circle. Try rapid alternating taps, two moving fingers, two simultaneous holds, a mouse drag, held keys and focus loss. Check timer freeze on release, elapsed real time at different speeds and immediate clearing on pause, retry and quit. Draw two different touch outlines, save one per preset, relaunch and check both outlines. Cancel an edit and verify the last applied outline.
5. Test each shape, each timer, press/hold/release effects, Paint and all four touch presets. Save a different image in each slot, then apply Defaults, relaunch and reload each slot. Try a transparent PNG, a JPEG, static WebP, a truncated image and one wider than 1024 pixels. Monitor memory during repeated imports and long drags.
6. On local test levels cover cube, ship, ball, UFO, wave, robot, spider and swing in normal, practice, platformer and dual. Compare saws, floor and ceiling spikes, moving and rotating objects, invisible hazards, custom hazards, lethal slopes and the level bounds. Test orbs, pads, portals, ordinary landings and triggers. Check single-player filters, dual counters, flash and sound. Check that assisted runs grant no records or rewards even after turning the switch off.

### Utilities and simple touch controls

- Enable Unlock Demons while viewing each locked main Demon. Test after swiping and after reopening the carousel. Check below and at the 10, 20 and 30 coin thresholds. Verify local runs stay protected through pause, a toggle change and retries. Confirm an earned Demon and an unrelated level have normal progress.
- Compare the Utilities and Cosmetics switches. Try Ship Fire, both master switches, saving with a temporary item and Reset All. Check the garage, score submissions and the saved outfit.
- Test all four combinations of trail and timer. Check that a single tap draws one disk, with a half ring at 1.5 seconds and a full ring after 3 seconds. At 5 seconds the timer should still advance. Check two fingers, a drag, cancellation and a new tap. Return to Advanced and check old presets.

### Local playgrounds and HyperFormat

- Inside Cosmetics open Preview Studio. Cycle all nine player forms and the first and last frames. Test colour, scale, trails, bursts and Reduced Motion. Confirm nothing changes in the real garage. Reopen the preview to verify its saved choices.
- Inside Practice open Collision Sandbox. Try holding the square in a saw, a clear jump and a block landing. Check Play, Pause, Step and Reset. Confirm native attempts, rewards and records stay unchanged.
- In a custom label type `{cps.pe` and complete the suggestion. Try `<color={if(input.held,'#51E69C','#B987FF')}>{input.state}</color>`. Compare player filters and peak CPS with recording off. Check that a custom variable still loads on an older project and that highlights survive editing and page transitions.
