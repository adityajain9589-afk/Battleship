# Verification — 16 November 2026

Completed locally on Windows using GCC 13.1 (MinGW), CMake 3.30, Node 24.20, npm 11.19, and Python 3.12.

## Automated checks

- CMake configured and built `battleship_engine`, `engine_tests`, and `battleship_server` successfully in Release mode.
- CTest: **2/2 test suites passed**: 32 C++ engine checks and 73 HTTP checks.
- The HTTP suite exercised a full game to victory and reset, rejected malformed/out-of-range/stale requests, checked CORS and privacy redaction, and verified that only one concurrent write with the same revision succeeds.
- `npm.cmd run build`: passed after the final frontend change (Vite 7.3.8, 90 modules).
- `npm install` audit: zero reported vulnerabilities at installation time.
- `git diff --check`: passed; Git only reported normal Windows line-ending conversion notices.
- No desktop graphics dependency includes, symbols, or link options remain in backend, frontend source, or the build script.

## Browser checks

Verified against the real Crow API in the in-app browser:

1. Home screen and Start Game.
2. Server-computed placement preview and enabled deployment control.
3. All five ships deployed for Player 1, then redacted handoff.
4. All five ships deployed for Player 2, then handoff back to Player 1.
5. Battle shows the current fleet and concealed enemy waters.
6. A hit remains with Player 1 and disables that target.
7. A miss immediately shows the handoff screen; a second miss hands command back.
8. All remaining enemy ship cells attacked to reach the winner screen.
9. Play Again resets into the Player 1 handoff screen.
10. Mobile battle layout checked at a 390×844 viewport, with stacked boards and no horizontal overflow. Desktop layout also inspected.

`battle-preview.jpg` captures the verified battle screen.

Browser testing caught and resolved two issues: Crow's older OPTIONS behavior failed real browser preflight despite basic HTTP checks (upgraded to pinned v1.3.5), and scrolling toward Deploy could change a hovered origin (click/tap now locks the selected origin).

## Limits and operating scope

- Visual Studio, Linux, and macOS commands are documented but were not run here.
- Browser checks were interactive, not a persistent automated end-to-end test suite. Mobile layout was emulated, not tested on physical hardware.
- Sessions are intentionally in memory, loopback-only, and unauthenticated for trusted pass-device play. Restarting the server clears them.
- Generated build folders, frontend bundles, installed dependencies, and local environment files are excluded from version control.
- Verification servers were stopped after testing. Run the README commands to play.
