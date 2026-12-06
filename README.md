# Hyper Menu — combined development build (v0.2.0)
Free public binary distribution; private source repository. **Not an installable or released Geode package.** This is an incremental source build spanning the roadmap, not a finished eight-batch release.

## Browser interface
Open `preview/index.html` with `preview/extensions.js` next to it. No server or login needed. The icon navigation, two swipeable card carousels, favourites, local avatar, accent, fullscreen, long-press details, local settings, label token preview, simulated events, and declarative extension creation, import/export and application are implemented in the prototype. FPS and speed values are preferences, not active game hacks. Example listings are not downloadable. Applying an extension copies settings; unmarking does not revert those settings. Local storage is browser-dependent. The featured catalogue JSON is a separately curated example, not connected to a public service.

## Native Geode scaffold
Target Geode 6.0.0, GD 2.2091, Windows and Android64. The C++ adapter implements a draft popup with Home, Tools and Info, main/pause launchers, persistent HUD and reduced-motion toggles, Cocos diagnostic FPS display, and observed reset count. Resets may not map one-to-one to the game's all-time attempts. HUD refreshes on reset and settings changes. The diagnostic FPS toggle applies when changed, not automatically at launch. Native compilation and real device behavior are unverified; this is not the final visual interface. No FPS bypass, speed hack, hitbox hook or native extension runtime is implemented. No Auto Wave. The core provides bounded practice speed calculation, formatting and counters, without applying physics changes.

## Local tests
```
g++ -std=c++20 -Wall -Wextra -Wpedantic -Werror -Icore tests/core.cpp -o /tmp/hyper-core-test
/tmp/hyper-core-test
node --test tests/extensions.test.cjs
```
For native builds install matching SDK and CLI (https://docs.geode-sdk.org/), set GEODE_SDK and configure the platform. The workflow is a starter and has not been run. See `docs/RELEASE.md` for the release checklist. Do not rename this ZIP to .geode.

## Roadmap status
1. Foundation: core + prototype.
2. UI: browser design implemented; native menu scaffold only.
3. Gameplay: retry/HUD and FPS display draft; actual game hooks not tested; speed and bypass pending.
4. Formatting/events: prototype simulator and C++ formatter; full native runtime pending.
5. Extensions: local JSON creator, validator and application; no arbitrary code execution.
6. Marketplace: manual review utility and sample catalogue; no public backend.
7. Optimisation/compatibility: bounded values and private CI starter; no device benchmarks.
8. Testing/release: local tests and release checklist; native build, QA and public distribution pending.
