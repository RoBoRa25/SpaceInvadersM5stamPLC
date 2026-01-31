# Space Invaders M5StamPLC 👾🚀

Homebrew remake of **Space Invaders** for **M5StamPLC** (M5Stack ecosystem), developed in Arduino/C++.

The game runs with a simple **state machine** (title → play → pause/game over/level clear) and uses **double-buffered rendering** via `M5Canvas` sprites for smooth, flicker-free animation.

- **Landscape (default):** 240×135  
- **Portrait:** 135×240  
- **HUD bar:** 16 px (`UI_H`) shown at the bottom

> Orientation is controlled at compile-time via `#define DISPLAY_LANDSCAPE 1`.

---

## ✨ Features

- ✅ Classic Space-Invaders gameplay: move, shoot, clear waves
- ✅ **Title screen** overlay + press **C** to start
- ✅ **Level system**: next wave after clearing all invaders (`ST_LEVELCLEAR`)
- ✅ **Difficulty scaling** by level:
  - invader step speed (`invStepMs`) and alien fire rate (`alienShotMs`) increase with level
  - invaders also speed up when few remain alive
- ✅ **Bunkers** with pixel-level damage (3 HP → 2 HP → 1 HP → destroyed)
- ✅ **UFO bonus** appears when invader count is low (random bonus points)
- ✅ **Auto-fire** when holding **BtnC** (shorter cooldown)
- ✅ Sound effects: shoot / hit / invader step / boom + start jingle

---

## 🕹️ Controls

| Button   | Function |
|----------|----------|
| **BtnA** | Move left *(press/hold)* |
| **BtnB** | Move right *(press/hold)* |
| **BtnC** | Start (TITLE) · Shoot (PLAY) · Restart (GAME OVER) · Next wave (LEVEL CLEAR) · Resume (PAUSE) |
| **Hold BtnC** | Auto-fire (reduced cooldown) |

---

## 🧠 How it works (architecture)

### 1) Game loop (≈60 FPS)
`UpdateGame()` is called every `loop()`:
- Reads input (`handleInput()`)
- If playing and **C is held**, tries auto-fire (`tryFire()`)
- Every `FRAME_MS` (16 ms):
  - `updatePlayer()` (A/B movement + clamp to screen)
  - `updateInvaderAnim()` (2-frame invader “feet” animation)
  - `updateInvaders()` (side-to-side marching, drop down at edges, speed-up)
  - `updateUfo()` (spawn/move UFO + beep)
  - `maybeAlienShoot()` (random column shooter → bullet)
  - `updateBullets()` (move bullets and deactivate off-screen)
  - `resolveCollisions()` (all hit detection + scoring/lives)
  - `drawPlayfield()` (render + push to LCD) + `drawHUD()`

### 2) State machine
`state` controls what the game draws/does:
- `ST_TITLE` — title overlay, **C** starts the game
- `ST_PLAY` — gameplay running
- `ST_PAUSE` — frozen, **C** resumes
- `ST_LEVELCLEAR` — all invaders destroyed, **C** loads next wave (level++)
- `ST_GAMEOVER` — lives ended, **C** restarts

### 3) Invaders movement + difficulty
- Invaders are a grid `INV_ROWS × INV_COLS` (portrait uses one more row than landscape).
- The formation moves horizontally by `invStepPixels` every `invStepMs`.
- When reaching left/right bounds, direction flips and formation drops by 8 px.
- As invaders are destroyed, `invStepMs` is reduced (they march faster).
- If the formation reaches near the player (`bottomY >= PLAYER_Y - 6`) → **Game Over**.

### 4) Shooting
- Player has a single bullet (`pBullet`) active at a time.
- Cooldown:
  - tap: `FIRE_COOLDOWN_MS` (260 ms)
  - hold: `FIRE_COOLDOWN_HOLD_MS` (140 ms)
- Aliens can have up to `A_BULLETS` (4) active bullets at once.
- Alien shooter is chosen by picking a random column and selecting the **lowest alive** invader in that column.

### 5) Bunkers (pixel HP)
- 3 bunkers are placed evenly across the screen.
- Each bunker is a pixel grid (`BUNK_W × BUNK_H`) storing HP per pixel (`bunkHP`):
  - 3 → green, 2 → yellow, 1 → red, 0 → empty
- Both player and alien bullets can damage bunkers (`damageBunkerAt()`).

### 6) UFO bonus
- UFO appears only when invaders alive are below `UFO_ALIVE_THRESHOLD`.
- Spawns with a cooldown (random 8–13 seconds), moves across the screen, and emits periodic beeps.
- If hit by player bullet, it awards a **random bonus** (`randomUfoBonus()`).

---

## 🛠️ Build and upload

1. Install **Arduino IDE**
2. Install/enable the **M5Stack** board support and required libraries
3. Open `SpaceInvadersM5stamPLC.ino`
4. Select the correct board and serial port
5. Compile and upload

---

## ⚙️ Configuration (quick tweaks)

Inside the sketch you can tune:

### Display
- `DISPLAY_LANDSCAPE` (1 = landscape, 0 = portrait)
- `TFT_ROTATION`
- `UI_H`, `PLAY_H`

### Player
- `PLAYER_W`, `PLAYER_H`, `PLAYER_SPEED`
- Fire rate: `FIRE_COOLDOWN_MS`, `FIRE_COOLDOWN_HOLD_MS`

### Invaders
- Grid: `INV_COLS`, `INV_ROWS`
- Size/spacing: `INV_W`, `INV_H`, `INV_GAPX`, `INV_GAPY`
- Start position: `INV_START_X`, `INV_START_Y`

### Bunkers
- `BUNKERS`, `BUNK_W`, `BUNK_H`, `BUNK_Y`

### UFO
- `UFO_ALIVE_THRESHOLD`

---

## 📁 Project structure

- `SpaceInvadersM5stamPLC.ino` → main game logic (state machine, invaders, bullets, bunkers, UFO, rendering, sound)

---

## 📸 Project photos in action

![Space Invaders on M5StamPLC - screenshot 1](images/spaceinvaders_m5stamplc_1.jpg)  
![Space Invaders on M5StamPLC - screenshot 2](images/spaceinvaders_m5stamplc_2.jpg)

---

## 🎥 Demo video

Watch the project in action here:

- 📸 Instagram: https://www.instagram.com/r0b0ra_2025

---

## 📜 Credits and license

📄 **License:** MIT (see the header in `SpaceInvadersM5stamPLC.ino` / `LICENSE` if provided)

---

## 👤 Author

- **Orazio88** (RoBoRa25)  
  Development for **M5StamPLC**, gameplay logic, graphics, controls, and sound.
