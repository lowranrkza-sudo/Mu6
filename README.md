# Mu6 (MU Online Season 6 Android Port)

Clean starter repository for building the MU Online Season 6 (`LouisEmulator/Main5.2`, `arm64-v8a`) Android APK via GitHub Actions.

## Build
Open **Actions** -> **Build MU Online S6** (`.github/workflows/build-s6.yml`) -> **Run workflow**.

## Included Clean Files
- `.github/workflows/build-s6.yml` — Verified Season 6 Android workflow (no legacy 0.97d patches)
- `app/src/main/cpp/mu_part1.h`, `mu_part2.h`, `mu_part3.h` — Clean Season 6 embedded offline test server (0xC3/0xC4 unwrap, 0xF1 0x02 switch character, `diagLog` persistent logger)
- `app/src/main/cpp/` — Native platform, audio, text, spawns, gates, and Win32/GL shims
- `game-android/` — AndroidManifest, MainActivity, and patch helper
- `stubs/` — Minimal Windows header stubs
