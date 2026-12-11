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
