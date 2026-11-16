# Battleship · Naval Command

A local pass-the-device game with a **C++20 game engine**, Crow REST API, React/Vite, Tailwind CSS, and Axios. The desktop rendering dependency is completely removed. C++ determines every placement, attack, turn, winner, and preview; React presents the results.

## Windows setup

Install Git, CMake 3.24+, Node.js 22.12+ (Node 24 works), and either Visual Studio 2022 Build Tools with **Desktop development with C++**, or MinGW-w64 GCC 13+ with `mingw32-make` on PATH. Optional Python 3.9+ enables HTTP integration tests. First configure needs internet access to fetch pinned Crow and Asio sources.

Open PowerShell in this repository. For Visual Studio:

```powershell
cmake -S backend -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
.\build\Release\battleship_server.exe
```

For MinGW-w64 instead:

```powershell
cmake -S backend -B build-mingw -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build-mingw --parallel 4
ctest --test-dir build-mingw --output-on-failure
.\build-mingw\battleship_server.exe
```

Keep the compiler's `bin` directory on PATH when running MinGW executables so Windows finds its runtime DLLs. Do not reuse one build folder for different generators. `build.bat` also configures, builds, and tests with the default CMake generator.

Keep the backend terminal running. In a second PowerShell terminal from the repository root:

```powershell
cd frontend
npm.cmd ci
Copy-Item .env.example .env
npm.cmd run dev
```

Open **http://localhost:5173**. Ctrl+C stops each server. Use `localhost` for the frontend unless you also change the allowed origin. Vite uses a strict port so it cannot silently switch to an origin the API does not allow.

### Configuration

Frontend `.env` (restart Vite after changing):

```dotenv
VITE_API_URL=http://127.0.0.1:18080/api
```

Backend variables, set before starting the executable:

```powershell
$env:PORT = "18080"
$env:BATTLESHIP_ORIGIN = "http://localhost:5173"
```

The server binds only to **127.0.0.1**. CORS permits one exact frontend origin, GET/POST/OPTIONS, and Content-Type, with no wildcard or credentials. For `npm.cmd run preview`, use origin `http://localhost:4173` and restart the backend.

### Other platforms and offline tests

On Linux/macOS, install a C++20 compiler, CMake, Git, Node, and optionally Python:

```sh
cmake -S backend -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/battleship_server
# second terminal
cd frontend && npm ci && npm run dev
```

The engine can build without downloading any dependencies:

```powershell
cmake -S backend -B build-engine -DBATTLESHIP_BUILD_SERVER=OFF
cmake --build build-engine --config Release
ctest --test-dir build-engine -C Release --output-on-failure
```

After the first full configure, `-DFETCHCONTENT_UPDATES_DISCONNECTED=ON` avoids dependency update checks. Turn it off when changing dependency versions. Builds, node_modules, dist, and private `.env` files are ignored by Git.

## Game rules

1. Each player deploys five ships on a 10×10 grid: Carrier (5), Battleship (4), Cruiser (3), Submarine (3), Destroyer (2), in that order.
2. Choose Horizontal/Vertical or press H/V. Hover or focus a cell to request a C++ preview. Click/tap (or keyboard-activate) a cell to lock the origin; select another cell to change it. Green is valid; red is overlap or out of bounds. Choose **Deploy ship** to confirm. Ships may touch.
3. A handoff screen conceals all boards before Player 2 deployment and before handing back to Player 1 for battle.
4. Select an enemy coordinate to attack. A hit keeps your turn. A miss switches players and immediately shows a handoff screen. Repeated attacks are rejected.
5. Destroy all 17 enemy ship cells to win. **Play again** clears both fleets and hands the device to Player 1. **Restart operation** resets the current session immediately.

**Hide boards** and leaving the browser tab conceal the UI until explicit resume. Reloading returns home; no game ID or boards are persisted in browser storage.

## C++ OOP architecture

```text
Game owns two Players
  Player owns one Board
    Board owns its fleet of Ships and its 10×10 grid
```

- `Ship.hpp/.cpp`: private name, occupied cells, individual hits, size, and sunk status. Duplicate hit registration is idempotent.
- `Board.hpp/.cpp`: owns grid and fleet; previews placement; checks bounds/overlap; places canonical ships; rejects repeat attacks; reports hit/miss/sunk results.
- `Player.hpp`: small inline class containing name and board. Its fleet accessor refers to the board's fleet, avoiding duplicate ownership.
- `Game.hpp/.cpp`: placement/battle/finished phases, active player, orientation, handoff, winner, reset, and increasing revisions.
- `Constants.hpp`: renderer-independent grid size, fleet specifications, coordinates, enums, and domain exception.
- `API.cpp`: Crow routing, JSON, validation, session lifetime, CORS, and synchronization. The engine depends on neither Crow nor JSON.

Private members demonstrate encapsulation. Public game operations abstract internal representations. Constructors establish initial state. Composition models ownership directly; STL arrays/vectors own their values, so no artificial inheritance or unnecessary smart pointers are needed. Const accessors give the serializer read-only access.

## React → Axios → Crow → C++

`frontend/src/services/api.js` creates a configurable Axios client. `App.jsx` owns the server snapshot and temporary UI state: loading, error, cursor, preview, privacy curtain. `Board` and `Fleet` are reusable presentation components. Context is unnecessary for this shallow tree.

```text
User interaction → Axios JSON request → Crow validation
  → session Game → Player/Board/Ship → redacted JSON snapshot → React render
```

React contains no placement, combat, turn, or victory algorithms. Preview cells and valid/invalid flags come from C++. Hooks cancel obsolete previews and conceal the UI when the tab becomes hidden. Disabled buttons improve UX; server validation is authoritative. A ref blocks simultaneous UI mutations; revision checks reject stale/concurrent writes. On an uncertain mutation failure, the UI hides boards and offers explicit resynchronization, avoiding accidental extra moves after timeouts.

## REST API

Base: `http://127.0.0.1:18080/api`. Coordinates are zero-based integers 0–9; the UI displays A–J and 1–10. Player numbers are 1 and 2. All game-action POSTs require the latest integer `revision`. Send `Content-Type: application/json`.

| Method | Endpoint | JSON body | Result |
| --- | --- | --- | --- |
| GET | `/health` | — | `{ "status": "ok" }` |
| POST | `/games` | — | 201, new snapshot with random `id` |
| GET | `/games/{id}` | — | State, turn, winner, revision, permitted boards |
| POST | `/games/{id}/orientation` | `{ "revision": 0, "orientation": "vertical" }` | Snapshot; horizontal/vertical only |
| POST | `/games/{id}/preview` | `{ "revision": 1, "row": 0, "col": 0 }` | `{ "valid": true, "cells": [{"row":0,"col":0}, ...], "revision": 1 }`; no mutation |
| POST | `/games/{id}/ships` | `{ "revision": 1, "row": 0, "col": 0 }` | Place next ship with saved orientation; snapshot |
| POST | `/games/{id}/handoff` | `{ "revision": 6 }` | Acknowledge handoff; current player's permitted state |
| POST | `/games/{id}/attacks` | `{ "revision": 14, "row": 2, "col": 4 }` | Snapshot with hit/miss/sunk message, turn, winner |
| POST | `/games/{id}/reset` | `{ "revision": 15 }` | Empty fleets, no winner, Player 1 handoff; revision increases |

Revision values are illustrative: use the actual last returned value. Invalid previews can include cells beyond the board; the UI paints only visible cells.

Every snapshot contains `id`, `revision`, `phase`, `currentPlayer`, `handoff`, `winner` (null or player number), `message`, and `gridSize`. Active placement/battle snapshots also have `orientation`, `placedCount`, `fleet` (own name/size/placed/sunk metadata), `ownBoard`, and `enemyBoard`. Boards are 10×10 arrays of `water`, `ship`, `hit`, or `miss` strings. Unhit enemy ships serialize as `water`. No enemy occupied-cell list is serialized.

**Handoff and finished snapshots omit both boards and fleet metadata.** GET cannot bypass handoff; moves and previews are rejected until acknowledgement. Reset keeps the ID but increases the revision to invalidate old requests.

Errors use `{ "error": "Human-readable message" }`:

- **400** malformed JSON, missing/invalid field types/ranges.
- **403** actual request from an unapproved Origin.
- **404** unknown/expired session or unknown action.
- **409** stale revision, wrong phase, handoff pending, overlap, repeated attack.
- **413** action body over 2 KiB.
- **500** unexpected server error, with no internal details exposed.
- **503** session capacity reached.

### Session/privacy scope

Server-memory sessions expire after four idle hours and are capped at 256. Expired sessions are pruned on session requests. Server restart loses all games. A mutex serializes session access across Crow workers. IDs use `std::random_device` and collision checks.

This is a trusted **single-device local game**, not authenticated online multiplayer. Anyone controlling that browser/device or knowing the ID can acknowledge a handoff. Curtains prevent accidental disclosure, not deliberate inspection of browser memory/network history. The server is loopback-only. There is no database, login, online matchmaking, or persistent storage.

## Files and migration

```text
backend/include/        Ship, Board, Player, Game, Constants, API declarations
backend/src/            Engine implementations, Crow API, server entry point
backend/tests/          C++ engine tests and Python HTTP regression tests
backend/CMakeLists.txt  Engine library, server, CTest, pinned dependencies
frontend/src/components/ Board.jsx, Fleet.jsx
frontend/src/services/   api.js
frontend/src/App.jsx     Home, placement, handoff, battle, victory screens
frontend/src/styles.css  Tailwind and responsive naval theme
frontend/.env.example    API URL template
frontend/package-lock.json Reproducible frontend dependencies
build.bat                Windows configure/build/test helper
```

The original `src/Board.hpp`, `src/Constants.hpp`, and `src/main.cpp` were reviewed and replaced by separate engine/server/frontend code. Original screenshots in `assets/` remain as historical assets and are not used by the app. The original compile script is replaced with CMake commands.

## Verification

```powershell
ctest --test-dir build -C Release --output-on-failure
# Individual check counts:
ctest --test-dir build -C Release -V
cd frontend
npm.cmd run build
```

Engine tests cover bounds, overlap, vertical hits, repeated shots, invalid phases, handoff enforcement, turns, revisions, victory, and reset. HTTP tests launch and stop their own server on an available loopback port, play a complete game, check redaction/CORS/JSON/status/session isolation, and race duplicate writes. CMake registers HTTP tests only if Python is available.

Validated on Windows with MinGW GCC 13.1, CMake 3.30, Node 24, Python 3.12. Visual Studio and Linux/macOS instructions have not been executed here. See `VERIFICATION.md` for final results and browser checks.

Dependencies: [Crow releases](https://github.com/CrowCpp/Crow/releases), [Asio](https://think-async.com/Asio/), [Vite](https://vite.dev/guide/), [React](https://react.dev/), [Tailwind](https://tailwindcss.com/), [Axios](https://axios-http.com/). Crow is pinned to v1.3.5, Asio to asio-1-30-2; frontend versions are locked in package-lock.json.
