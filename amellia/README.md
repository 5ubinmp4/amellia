# Amellia 🎮

A frame-perfect macro bot for **Geometry Dash 2.209**, built with **Geode v6.1.0**.
Record and play back gameplay macros with precise frame timing. Inspired by xdbot.

> **Mod ID:** `5ubinmp4.amellia` → builds to **`5ubinmp4.amellia.geode`**

---

## ✨ Features

- **Record** gameplay inputs (button presses/releases) with frame-perfect timing
- **Play back** recorded macros automatically
- **Save / Load** macros to/from `.amellia` files
- **On-screen status** display showing current mode and frame count
- **Auto-restart** on death during playback
- **Dual player support** — records and plays inputs for both Player 1 and Player 2
- **Pause-menu integration** — an "Amellia" button on the pause screen opens the control panel
- Configurable settings via Geode's mod settings menu

---

## 📦 Installation

1. Install [Geode](https://geode-sdk.org/) (v6.1.0+ for GD 2.209)
2. Get `5ubinmp4.amellia.geode` (build it — see below)
3. Place it in `Geometry Dash/geode/mods/`
4. Launch the game

---

## 🔨 Getting the `.geode` file

A Geode `.geode` is a ZIP containing a compiled Windows `.dll` (built against the
GD 2.209 bindings) plus `mod.json`. The binary must be compiled **on Windows**
with the Geode SDK — it cannot be produced on Linux/macOS for the Windows game.

You have two ways to get `5ubinmp4.amellia.geode`:

### Option A — GitHub Actions (easiest, no local setup)

A workflow is included at `.github/workflows/build.yml`.

1. Push this project to a GitHub repository
2. GitHub Actions builds it on a Windows runner using the official
   `geode-sdk/build-geode-mod` action (Geode 6.1.0, GD 2.209, Win64)
3. Download the **`5ubinmp4.amellia.geode`** artifact from the Actions run
4. Drop it in `Geometry Dash/geode/mods/`

### Option B — Build locally on Windows

**Prerequisites (Windows):**
- [Geode CLI](https://docs.geode-sdk.org/getting-started/geode-cli/)
  (`winget install GeodeSDK.GeodeCLI` or via Scoop)
- Clang/LLVM (the Geode CLI installs the SDK + prebuilt binaries for you)

**Steps:**
```powershell
# 1. Install the Geode SDK (sets GEODE_SDK env var + downloads prebuilt headers/libs)
geode sdk install
geode sdk install-binaries

# 2. Build the mod (the CLI handles configure + compile + package)
geode build

#    -- or manually with CMake --
cmake -B build -G Ninja
cmake --build build --config Release
```

The finished `5ubinmp4.amellia.geode` appears in the build output folder.
Move it to `Geometry Dash/geode/mods/`.

---

## 🎯 Usage

### Recording a Macro

1. Enter any level (normal or practice mode)
2. Open the **pause menu**
3. Click the **"Amellia"** button
4. Click **"Record"** — the level restarts and recording begins
5. Play through the level as normal
6. Open pause menu → click **"Stop"**, or complete the level to finish recording

### Playing Back a Macro

1. Record a macro **or** load a saved one
2. Open the Amellia panel from pause menu
3. Click **"Play"** — the level restarts and playback begins automatically
4. Your inputs are replayed frame-by-frame

### Saving & Loading Macros

- Type a name in the text field, then click **"Save"**
- Click **"Load"** to see a list of saved macros — click one to load it
- Macro files are stored in:
  ```
  Geometry Dash/geode/mods/5ubinmp4.amellia/macros/*.amellia
  ```

### On-Screen Status

During gameplay, a small indicator appears in the bottom-left:

| Text  | Color | Meaning              |
|-------|-------|----------------------|
| `IDLE`| Gray  | No macro active      |
| `REC` | Red   | Recording in progress|
| `PLAY`| Green | Playing back a macro |

Shows: `Amellia | MODE | Frame: N | Actions: N`

---

## ⚙️ Settings

| Setting | Description | Default |
|---------|-------------|---------|
| Show Status Display | Toggle the on-screen indicator | On |
| Auto-Restart on Death | Restart automatically when the player dies during playback | On |
| Status Display Scale | Size of the status text | 0.7 |

Configure via Geode mod settings (gear icon next to the mod).

---

## 🏗️ Technical Details (GD 2.209 / Geode v6.1.0)

The code was written against the **actual 2.209 binding definitions**:

| API | Location | Notes |
|-----|----------|-------|
| `GJBaseGameLayer::update(float)` | base class | PlayLayer inherits without overriding → hooked on `GJBaseGameLayer`, filtered via `this == PlayLayer::get()` |
| `GJBaseGameLayer::resetLevel()` | base class | Same as above |
| `PlayLayer::levelComplete()` | PlayLayer | Overridden → hooked directly |
| `PlayLayer::onExit()` | PlayLayer | Overridden → hooked directly |
| `PlayerObject::pushButton(PlayerButton)` | PlayerObject | Returns **`bool`** on 2.209 |
| `PlayerObject::releaseButton(PlayerButton)` | PlayerObject | Returns **`bool`** on 2.209 |
| `PauseLayer::customSetup()` | PauseLayer | Adds the Amellia button |
| `m_player1` / `m_player2` | GJBaseGameLayer | `PlayerObject*` |
| `m_level` | GJBaseGameLayer | `GJGameLevel*` |
| `m_levelName` | GJGameLevel | `std::string` |
| `m_levelID` | GJGameLevel | `geode::SeedValueRSV` (anti-tamper; implicit `operator int()`) |
| `enum class PlayerButton` | — | `Jump=1, Left=2, Right=3` |
| Float settings | — | Read with `getSettingValue<double>` on Geode v6 |

### Macro File Format (`.amellia`)

```
AMELLIA_MACRO_V1
level_name:Example Level
level_id:12345
action_count:42
0 1 1 0
30 1 0 0
60 2 1 0
90 2 0 0
```

Each action line: `frame button press player2`
- `frame` — physics frame number (uint32)
- `button` — PlayerButton value (1=Jump, 2=Left, 3=Right)
- `press` — 1 for pushButton, 0 for releaseButton
- `player2` — 1 for Player 2, 0 for Player 1

---

## 📁 Project Structure

```
amellia/
├── mod.json                       # Geode v6.1.0 metadata, gd: 2.209, id: 5ubinmp4.amellia
├── CMakeLists.txt                 # v6 build (setup_geode_mod + GEODE_SDK)
├── .github/workflows/build.yml    # CI: builds 5ubinmp4.amellia.geode on Windows
├── src/
│   ├── main.cpp                   # All hooks (GJBaseGameLayer, PlayLayer, PlayerObject, PauseLayer)
│   ├── Amellia.cpp                # Core macro engine (singleton)
│   ├── AmelliaUI.cpp              # UI panels (control panel + load popup)
│   └── include/
│       ├── Macro.hpp              # Macro data structures & file I/O
│       ├── Amellia.hpp            # Amellia engine class declaration
│       └── AmelliaUI.hpp          # UI class declarations
└── README.md
```

---

## ⚠️ Note on the target GD version

`mod.json` targets `"win": "2.209"`. If your copy of the game reports **2.2091**
instead, change the `gd` block to `"win": "2.2091"` (and `"android": "2.2091"`)
and rebuild — the bindings exist for both.

---

## 📝 License

MIT License — free to use, modify, and distribute.

---

# Amellia (Tiếng Việt) 🇻🇳

Mod bot macro cho **Geometry Dash 2.209**, xây bằng **Geode v6.1.0**.
Ghi và phát lại macro với độ chính xác từng khung hình. Lấy cảm hứng từ xdbot.

> **Mod ID:** `5ubinmp4.amellia` → build ra **`5ubinmp4.amellia.geode`**

## Lấy file `.geode`

File `.geode` chứa `.dll` Windows compile từ bindings GD 2.209 — phải build
**trên Windows**, không build được trên Linux/macOS cho game Windows.

**Cách 1 — GitHub Actions (dễ nhất):**
1. Push project lên GitHub
2. Workflow `.github/workflows/build.yml` tự build trên Windows runner
3. Tải artifact **`5ubinmp4.amellia.geode`** từ trang Actions
4. Cho vào `Geometry Dash/geode/mods/`

**Cách 2 — Build trên Windows:**
```powershell
geode sdk install
geode sdk install-binaries
geode build
```
File `5ubinmp4.amellia.geode` xuất hiện trong thư mục build.

## Cách dùng

1. Vào level → mở pause menu → bấm **"Amellia"**
2. Dùng bảng điều khiển: **Record** / **Play** / **Stop** / **Save** / **Load**
