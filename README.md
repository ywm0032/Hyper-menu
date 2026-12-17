# Hyper Menu v1.00

A free Geometry Dash mod for Geode 6.0.0 and GD 2.2091 on Android64 and Windows. Source and development builds stay private. The game displays **v1.00** and the package uses **v1.0.0**.

The **Community Cheat and Extension Catalogue** is scheduled for **v1.50**. The v1.00 Catalogue tab shows the release plan and links to local creation in Hyper Studio. It cannot fetch or install community items.

## Field guide and Editor Tools

Tap the **book** on the sidebar for the offline guide. Contents opens 15 chapters. Search by tool, setting, variable or phrase. Swipe to read, bookmark a page, or copy an example. The caption above each example tells you where to paste it. The guide remembers the last page you read.

In a local level editor, open H and tap the **ruler**. The old Editor Tools shortcut in Cheats opens the same workspace. Search, focus, measure and arrange selected objects. Check the preview before applying a layout. The two history arrows act on GD's undo and redo lists. Try **Versions** first to keep a local copy.

## First launch

The H logo assembles and the greeting types your Geometry Dash name. Tap to advance to the AI disclosure, or enable Reduced Motion to go straight there. **Agree** opens the tour. **Uninstall** opens a confirmation and asks Geode to keep the mod’s saved data during removal. Restart the game to finish unloading it.

The eight cards include a movable H, a collision probe, nine player forms, a multi-touch pad and a label that reacts when held. Swipe the text side or use the dots, Back and Next. An interrupted first tour resumes at the last selected card after agreement. Skip or Finish completes it. To see the warning and tour again, open **Settings → Profile → Replay guide**.

## Native dashboard

Tap the larger H orb on the main menu, Create, Search, level lists, level info, the pause screen or the editor. It has a soft dark shadow. The optional screen glow appears only in fullscreen. The menu opens from the orb over about half a second. Drag the orb to reposition it. Use the window button beside Close to switch between fullscreen and compact mode. In compact mode, drag the title bar to move the window. The menu remembers its relative position and keeps the controls on screen. The H button shares one relative screen position across the main menu, browsing screens, pause screen and editor. Its size and opacity come from Settings.

- The profile uses the signed-in GD account, then the local player name, with Guest as the fallback. Tap the avatar to choose a local PNG up to 2 MB and 1024 px per dimension. Use **Settings → Profile** to reset the picture.
- Swipe Popular Cheats, tap a neighbour or arrow, or select a dot. You can drag across multiple cards, reverse a snap or leave the page while cards are moving. Star and switch actions affect the centred utility. Tap a card or hold its switch for details.
- The dashboard keeps the four original shortcuts. Open Cheats for gameplay, practice, performance, visuals, analytics, level editing and safety. A status notice uses a coloured Lucide icon and a bar that shrinks from the right. The most recent message replaces the previous one.
- Reduced Motion skips the opening, page and closing transitions and makes carousel selection immediate on release. The screen glow has a separate switch.

All pages use translucent black panels, solid controls and padded high-resolution bitmap fonts. Lucide SVGs are rasterised at build time from lucide-static 0.468.0. The package includes the icon licence, Inter and Roboto Mono licences. International names use the system font with a solid colour fallback. The interface works offline.

## Make a label

Go to **Formatting → Labels → New label → Custom label**. Enter a name and a format such as `{level.name}  {progress:0.0}%  /  {fps:0} FPS`. Tap Apply. **Appearance → Font** previews 12 faces in their own type. **Centre** aligns the item and its text together. Set a screen anchor before fine-tuning X and Y offsets. Labels start as plain text. Increase BG opacity to add a panel.

Use **General → Event** on a label, HUD, image or component to create an event, select an existing one or edit the current link. Use **Back to item** to return. An event created this way stays available in Events.

## Utilities and local unlocks

Open **Cheats → Utilities**. **Unlock Demons** makes Clubstep, Theory of Everything 2 and Deadlocked playable from the main carousel. If you still need coins, the run stays local through retries and until you exit, even if the switch changes. The option leaves the coin balance alone.

**Unlock All Icons** covers all nine forms. **More unlocks** adds individual switches for each form, ship fires, death effects, trails and colours. **All cosmetics** shares the garage settings with Cheats → Cosmetics. **Unlock all** also includes the main Demons. **Reset All** in this panel turns off both groups.

Hyper Menu saves local garage picks immediately for each account, including on Android. Keep the corresponding unlock switch enabled to restore the pick on the next launch. Disabling an unlock restores the earned choice. Turning it back on restores the local pick. Reset All clears those picks for the current account. Your GD save and score updates use your earned outfit.

## Icon Studio

Open **Cheats → Cosmetics → Icon Studio** or search for **Icon Studio**. Pick one of four local draft slots. Draw or fill on the 16 × 16 grid, erase, mirror strokes, rotate your work or change any of the three inks. Each completed stroke autosaves. Undo and redo cover up to 32 edits while you stay in a slot.

- **Wear cube** sets a local copy for the garage, your own profile and cube gameplay. To apply later edits, wear it again. **Take off** or selecting a different garage cube brings back the regular appearance. Designs never change collisions.
- **Share → Copy code** puts a 134-character HMI1 code on the clipboard. To share publicly, paste just that code as a post on your GD profile. Other players with this build see the newest valid design on the first page when they open the profile. They may also see it on subsequently loaded cube comments and leaderboard rows in that session. To unshare, remove the code posts and refresh the profile. Existing viewers may have cached copies. Unmodified clients display the standard GD icon.
- To share privately, send the code yourself. A friend can open **Share → Paste code** to load it into a draft. The code contains three colours, pixels and a checksum. Hyper Menu never uploads designs or posts messages.
- **Import** fits a PNG, JPEG or WebP into the three-colour grid (up to 2 MB, 1024 × 1024). **Save PNG** writes a transparent 256 × 256 image.

## Labels and particles

- The label canvas has no backing box or selection border. Alignment guides appear while dragging. Text components and the classic counter preview are also frameless. Explicit panels in a saved HUD still work during play.
- **No Particles** hides gameplay emitters and fire effects for both players. To hide selected effects, turn off the master switch and use **Advanced No Particles**. Ground includes landing dust. Level and trigger effects covers particle objects. Temporary FX includes glitter. Death effects includes custom bursts. Performance Mode and Screenshot Mode have their own particle switches.

## Local previews

- **Cheats → Cosmetics → Preview Studio** lets you choose a frame for each of nine forms, change the colours and preview trails and death effects.
- **Cheats → Practice → Collision Sandbox** opens a menu-only lane. Play, pause, step, jump or drag the probe through the five obstacle types. The local counters show contacts and time spent clear.
- Enable **Cheats → Universal → Show Touches**. Hold its name or tap its gear to set the colour, ring width, trail and timer. Each finger gets one dot. Short taps stay visible for at least one drawing frame. The round-ended ring fills clockwise over three seconds and stays full. The timer continues until release.
- **Advanced** keeps your effects, shapes and four preset slots. In **Shapes & images → Draw shape**, drag the twelve handles and choose Apply. Each preset stores the outline, colours, timer, trail and any imported image.

## Local tools and practice

- Open **Cheats → Utilities → More tools** for profiles, themes, level notes and attempt history. The selected level is the current or last played level. Three favourite lists link back to the saved notes.
- Save a tool profile before setting an automatic rule. All selected filters must match. The lowest matching slot wins, and edits go to that slot until the rule stops matching. Profiles share imported media. Theme files include background artwork and visual settings. Save each theme to one of four slots or export a .hmtheme file.
- Search in Cheats for **Cheat Indicator**. Green means no restricted Hyper Menu assist has been used on this attempt. Red stays on after disabling an assist until a clean restart. Protection for assisted runs remains active even with Auto Safe Mode off. This indicator cannot certify leaderboard eligibility or check other mods.
- Star tools, enable **Quick Access Wheel**, then hold the floating H. Drag onto a shortcut and release. Return to the centre to cancel. The wheel takes the first starred tools in menu order, up to the selected slot count.
- Search for **Practice Music Bypass**, **Menu Music Changer** or **Death Sound Customiser** to choose a track or import MP3, WAV or OGG. Import accepts up to 32 MB for music and 4 MB for sound effects. Only existing downloaded IDs work. Use Audio Mixer for offset, speed, channel levels, pause playback and fade time. Speed changes use channel pitch.
- **Hyper Analytics** graphs the last 64 attempts per level. Deaths and attempts use 5% sections. Accuracy measures time clear of contact. Smart Practice recommends a range. Tap **Use section** and enable Section Practice to repeat it locally. Personal Ghost Replay stores a sampled path, independent of official scores.
- **Physics Bypass** runs in normal and practice mode. Set the update rate and enable **Lock delta** for fixed deltas. Use **Practice only** to limit it to practice. Assisted attempts stay local until a clean restart. **Screenshot Mode** clears overlays while playing. Pause to get the controls back.
- **Hyper Studio → Animate** opens the shared timeline. In Events, use Scale, Move X, Move Y, Colour, Show, Hide or Play to change a HUD item during play. Reduced Motion disables optional effects.
- Show Touches is visible in Hyper Menu. The sample pad owns its touches so you get one preview per finger. Advanced uses the same pad and the settings on the right are paged.

## FPS Bypass

Open **Cheats → Performance → FPS Bypass**. Enable the switch and set Gameplay FPS and Menu FPS separately. The game uses Menu FPS during level pauses. The live readout shows measured FPS beside the active target. Switch on **FPS display** to keep measuring after you close the panel.

Try 30 then 144 without restarting the attempt. Choose zero to four decimal places and move the label to a free corner. The counter has a dark backing. Turn off **Show target** for the measured rate alone. The frame timer waits only for unused time in each frame. On Android, a high refresh request keeps the surface available for fast switches while the frame timer handles lower targets. On Windows, enabling **VSync Control** takes priority over automatic VSync handling. Turning off FPS Bypass restores the previous timing settings. Screen refresh, driver limits and rendering load can still limit the result.

## Hitboxes and practice tools

Open **Cheats → Visuals**. Show Hitboxes draws the outer box in red and the inner box in blue. Hitbox Trail draws thin, square outlines at 4 ms intervals by default. Its 120 paired samples cover about 0.48 seconds for each player. It interpolates visual samples between frames without altering physics. Hold a name to choose colours, player filters, history length, spacing or opacity. Input Markers, Player Guides and Ground Indicator also live under Visuals. Use **Practice → Progress Alerts** for timed milestone notices.

## Controls and shortcuts

Hold a button to lift it and release to settle it back. Page changes keep the background opaque. **Settings** opens five tabs. Swipe between Theme, Motion, H button, Controls and Profile. Preview a transition with Replay, adjust the H size and opacity, or set a notification duration and tap Test notice. Reset tab restores only that tab’s preferences. The gradient and local PNG themes are optional. Reduced Motion disables animated controls, page travel and snow.

**Cheats → Speedhack** opens the multiplier, range, key and preset panels. Hold a preset slot to save and tap to load. **Cheats → Shortcuts** includes keyboard bindings, optional floating controls and an Actions page. **Cheats → Safety** shows why a run is protected and which tools are waiting for a mode or another tool.

## Cheats and progress protection

Noclip defaults to normal and practice with automatic attempt protection. If an older setting says **Practice only**, tap **Noclip in both modes** at the bottom of Cheats. Open the gear beside Noclip for **Players**, **Tint** and **Limits**. Players shows the practice filter, gamemode and both player switches. Each dual player is checked against their own gamemode. An amber tile explains a waiting condition. See [the test checklist](docs/RELEASE.md) before testing protected attempts.

Tap a tool name to toggle it. Hold the name for 0.45 seconds or tap its gear for settings and presets. Tapping or holding the switch toggles once. The separate star turns yellow when saved. Tap a notification to dismiss it. Reset assists disables the new tools and restores their defaults. Your personal dashboard settings and Formatting project stay in place.

- **Safe Mode** marks all attempts. **Auto Safe Mode** defaults on for new installations and applies to gameplay assists and any selected triggers. Both switches require confirmation before turning off. Back or tapping outside cancels the change.
- A green shield means a safety policy is active. **Local only** means the attempt still has a record guard, even when both policies are off. An assisted attempt stays local until a clean restart. The guard is independent of the visible badge. Built-in game checks remain intact.
- **Development build**. Test with disposable local levels. Completion, percentage, reward and score guards need verification on each platform. Local attempts and other counters can still change.

## Formatting

Labels, HUDs, Events, Animations, Images, Components, Variables and Presets each have a separate manager. Use the code icon on an item to edit its HyperScript, or choose **More → HUD project** in Hyper Studio. See the [workspace guide and feature status](docs/FEATURES.md) for a walkthrough, limits, and features still in development.

## Hyper Studio

The original quick HUD editor remains available for older files. Its Design, Logic and Code modes edit the same local `.hui` file. Design controls labels, colour, size, panel and progress bar visibility. Logic controls refresh events, the statistic to track and the progress goal. Visual changes preserve unrelated source lines and comments. An edit that would invalidate the file is rejected.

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
