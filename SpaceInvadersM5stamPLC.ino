/*
  Project Name: Space Invaders M5StamPLC
  Author: Orazio88 [RoBoRa25 -- https://github.com/RoBoRa25 ]
  Date: [31.01.2026]

  Description:
  This program was created by Orazio88 and handles [brief description of functions].

  MIT License
  Copyright (c) 2025 Orazio Franco <robora2025@gmail.com>

  Permission is hereby granted, free of charge, to any person obtaining a copy
  of this software and associated documentation files (the "Software"), to deal
  in the Software without restriction, including without limitation the rights
  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
  copies of the Software, and to permit persons to whom the Software is
  furnished to do so, subject to the following conditions:

  The above copyright notice and this permission notice shall be included in all
  copies or substantial portions of the Software.

  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
  SOFTWARE.

*/
#include <Arduino.h>
#include <M5StamPLC.h>
#include <M5GFX.h>

// =================== Display / Grid ===================
// Display orientation selector:
//  - DISPLAY_LANDSCAPE 0: portrait 135x240 (default)
//  - DISPLAY_LANDSCAPE 1: landscape 240x135
#define DISPLAY_LANDSCAPE 1

#if DISPLAY_LANDSCAPE
#define TFT_ROTATION 1
#define ScreenW 240
#define ScreenH 135
#else
#define TFT_ROTATION 0
#define ScreenW 135
#define ScreenH 240
#endif

#define UI_H 16
#define PLAY_H (ScreenH - UI_H)

// ================= Colors RGB565 =================
#define C_BLACK 0x0000
#define C_WHITE 0xFFFF
#define C_GRAY 0x7BEF
#define C_DGRAY 0x39E7
#define C_GREEN 0x07E0
#define C_RED 0xF800
#define C_YELLOW 0xFFE0
#define C_CYAN 0x07FF

// ================= Game State =================
enum GameState {
  ST_TITLE,
  ST_PLAY,
  ST_PAUSE,
  ST_GAMEOVER,
  ST_LEVELCLEAR
};
static GameState state = ST_TITLE;
static long score = 0;
static int lives = 3;
static int level = 1;

// ================= Player =================
#define PLAYER_W 13
#define PLAYER_H 6
#if DISPLAY_LANDSCAPE
#define PLAYER_Y (PLAY_H - 10)
#else
#define PLAYER_Y (PLAY_H - 18)
#endif
#define PLAYER_SPEED 3
static int playerX = (ScreenW - PLAYER_W) / 2;

// ================= Bullets =================
struct Bullet {
  int x, y, vy;
  bool active;
};

// player bullet
static Bullet pBullet = { 0, 0, -6, false };
static uint32_t lastFireAt = 0;
#define FIRE_COOLDOWN_MS 260
#define FIRE_COOLDOWN_HOLD_MS 140

// alien bullets
#define A_BULLETS 4
static Bullet aBullets[A_BULLETS];
static uint32_t lastAlienShot = 0;
static uint32_t alienShotMs = 700;

// ================= Invaders =================
#define INV_COLS 9
#if DISPLAY_LANDSCAPE
#define INV_ROWS 4  // landscape: one less line
#else
#define INV_ROWS 5
#endif
#define INV_W 10
#define INV_H 8
#define INV_GAPX 4
#define INV_GAPY 6
#define INV_START_X 6
#if DISPLAY_LANDSCAPE
#define INV_START_Y 4
#else
#define INV_START_Y 28
#endif

static uint8_t inv[INV_ROWS][INV_COLS];  // 1 alive, 0 dead
static int invOffsetX = 0;
static int invOffsetY = 0;
static int invDir = 1;  // +1 right, -1 left
static int invStepPixels = 2;
static uint32_t invStepMs = 520;
static uint32_t lastInvStep = 0;

// animation blink 2 frame
static bool invAnimFrame = false;
static uint32_t lastInvAnim = 0;
static uint32_t invAnimMs = 220;

// ================= Bunkers =================
#define BUNKERS 3
#define BUNK_W 28
#define BUNK_H 14
#if DISPLAY_LANDSCAPE
#define BUNK_Y (PLAYER_Y - 26)
#else
#define BUNK_Y (PLAYER_Y - 30)
#endif

static int bunkX[BUNKERS];
static uint8_t bunkHP[BUNKERS][BUNK_W][BUNK_H];  // 0..3

// ================= UFO =================
#define UFO_ALIVE_THRESHOLD 18

static bool ufoActive = false;
static int ufoX = -20;
#if DISPLAY_LANDSCAPE
static const int ufoY = 2;
#else
static const int ufoY = 12;
#endif
static int ufoDir = 1;  // 1 -> right, -1 -> left
static const int ufoSpeed = 2;

static uint32_t lastUfoSpawn = 0;
static uint32_t ufoSpawnMs = 9000;  // start, random 8..13s
static uint32_t ufoSoundAt = 0;

// ================= Timing =================
#define FRAME_MS 16
static uint32_t lastFrame = 0;

static M5Canvas canvas(&M5StamPLC.Lcd);
static M5Canvas hud(&M5StamPLC.Lcd);

/** MASK HARDWARE  ------------------------------------------------------**/
#define PUSHIMAGE(i) M5StamPLC.Lcd.pushImage(FIELD_X0, FIELD_Y0, FieldW, FieldH, i)
#define LDCFILLRECT(x, y, w, h, color) M5StamPLC.Lcd.fillRect(x, y, w, h, color)
#define LDCSETTEXTCOLOR(color, backgroundcolor) M5StamPLC.Lcd.setTextColor(color, backgroundcolor);
#define LDCSETCURSOR(x, y) M5StamPLC.Lcd.setCursor(x, y)
#define LCDPRINT(...) M5StamPLC.Lcd.printf(__VA_ARGS__)
#define SETTONE(f, t) M5StamPLC.tone(f, t)
#define BTN_LEFT (M5StamPLC.BtnA.wasPressed() || M5StamPLC.BtnA.isPressed())
#define BTN_RIGHT (M5StamPLC.BtnB.wasPressed() || M5StamPLC.BtnB.isPressed())
#define BTN_FIRE (M5StamPLC.BtnC.wasReleased())
#define BTN_FIRE_HOLD (M5StamPLC.BtnC.wasHold())

/** BASE LINE  ---------------------------------------------------------**/
void InitGame(void);
void UpdateGame(void);
void ResetGame(bool full);
/** DISPLAY RENDER  ----------------------------------------------------**/
void drawHUD(void);
void drawPlayfield(void);
/** SOUND  -------------------------------------------------------------**/
void jingleStart(void);
void sfxShoot(void);
void sfxHit();
void sfxBoom(void);
void sfxStep(void);
/** ENGINE  ------------------------------------------------------------**/
/*Utils*/
bool rectHit(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh);
int aliveInvaders(void);
void clearBullets(void);
void resetInvaders(void);
void resetBunkers(void);
void resetUfo(void);
/*Shooting*/
void tryFire(void);
/*Bunker damage*/
bool damageBunkerAt(int x, int y);
/*UFO*/
void updateUfo(void);
int randomUfoBonus(void);
/*Update*/
void updatePlayer(void);
void updateBullets(void);
void maybeAlienShoot(void);
void updateInvaderAnim(void);
void updateInvaders(void);
void resolveCollisions(void);
/** KEY  ---------------------------------------------------------------**/
void handleInput(void);


//========================================================================
void setup() {
  M5StamPLC.begin();
  M5StamPLC.Lcd.setRotation(TFT_ROTATION);
  randomSeed((uint32_t)esp_random());
  InitGame();
}

//========================================================================
void loop() {
  M5StamPLC.update();
  UpdateGame();
}

/** BASE LINE  ---------------------------------------------------------**/
void InitGame(void) {
  canvas.setColorDepth(16);
  canvas.createSprite(ScreenW, PLAY_H);
  canvas.fillScreen(C_BLACK);

  hud.setColorDepth(16);
  hud.createSprite(ScreenW, UI_H);
  hud.fillScreen(C_BLACK);

  ResetGame(true);
  drawPlayfield();
}

void UpdateGame(void) {
  handleInput();
  if (state == ST_PLAY && BTN_FIRE_HOLD) tryFire();  // autofire with hold
  uint32_t now = millis();
  if (now - lastFrame >= FRAME_MS) {
    lastFrame = now;
    if (state == ST_PLAY) {
      updatePlayer();
      updateInvaderAnim();
      updateInvaders();
      updateUfo();
      maybeAlienShoot();
      updateBullets();
      resolveCollisions();
    }
    drawPlayfield();
  }
  delay(2);
}

void ResetGame(bool full) {
  if (full) {
    score = 0;
    lives = 3;
    level = 1;
  }
  playerX = (ScreenW - PLAYER_W) / 2;
  clearBullets();
  resetInvaders();
  resetBunkers();
  resetUfo();
  state = ST_TITLE;
}
/**---------------------------------------------------------------------**/

/** DISPLAY RENDER  ----------------------------------------------------**/
void drawHUD(void) {
  hud.fillScreen(C_BLACK);
  hud.setTextColor(C_WHITE, C_BLACK);
  hud.setCursor(2, 3);
  if (state == ST_TITLE) hud.printf("SPACE INVADERS  C=START");
  else if (state == ST_PAUSE) hud.printf("PAUSE  Lv:%d Sc:%ld", level, score);
  else if (state == ST_GAMEOVER) hud.printf("GAME OVER  Sc:%ld", score);
  else if (state == ST_LEVELCLEAR) hud.printf("CLEAR!  C=NEXT  Sc:%ld", score);
  else hud.printf("Lv:%d Sc:%ld V:%d", level, score, lives);
  hud.pushSprite(0, ScreenH - UI_H);
}

void drawPlayfield(void) {
  canvas.fillScreen(C_BLACK);
  // title overlay
  if (state == ST_TITLE) {
    canvas.setTextColor(C_GREEN, C_BLACK);
    canvas.setTextSize(2);

#if DISPLAY_LANDSCAPE
    int w1 = canvas.textWidth("SPACE INVADERS");
    int x1 = (ScreenW - w1) / 2;
    canvas.setCursor(x1, 60);
    canvas.print("SPACE INVADERS");
    canvas.setTextSize(1);
    canvas.setTextColor(C_WHITE, C_BLACK);
    const char* help = "A/B muovi  C spara";
    int wh = canvas.textWidth(help);
    canvas.setCursor((ScreenW - wh) / 2, 100);
    canvas.print(help);
#else
    canvas.setCursor(18, 70);
    canvas.print("SPACE");
    canvas.setCursor(18, 92);
    canvas.print("INVADERS");
    canvas.setTextSize(1);
    canvas.setCursor(22, 125);
    canvas.setTextColor(C_WHITE, C_BLACK);
    canvas.print("A/B muovi  C spara");
#endif
  }
  // UFO
  if (ufoActive) {
    const int uw = 18, uh = 7;
    canvas.fillRect(ufoX, ufoY, uw, uh, C_RED);
    canvas.fillRect(ufoX + 3, ufoY + 2, uw - 6, 2, C_WHITE);
    canvas.drawRect(ufoX, ufoY, uw, uh, C_WHITE);
  }
  // bunkers
  for (int b = 0; b < BUNKERS; b++) {
    int bx = bunkX[b];
    for (int x = 0; x < BUNK_W; x++) {
      for (int y = 0; y < BUNK_H; y++) {
        uint8_t hp = bunkHP[b][x][y];
        if (!hp) continue;
        uint16_t col = (hp == 3) ? C_GREEN : (hp == 2 ? C_YELLOW : C_RED);
        canvas.drawPixel(bx + x, BUNK_Y + y, col);
      }
    }
    canvas.drawRect(bx, BUNK_Y, BUNK_W, BUNK_H, C_DGRAY);
  }
  // invaders (blink 2 frame)
  for (int r = 0; r < INV_ROWS; r++) {
    for (int c = 0; c < INV_COLS; c++) {
      if (!inv[r][c]) continue;
      int ix = INV_START_X + invOffsetX + c * (INV_W + INV_GAPX);
      int iy = INV_START_Y + invOffsetY + r * (INV_H + INV_GAPY);
      canvas.fillRect(ix, iy, INV_W, INV_H, C_WHITE);
      // eye
      canvas.fillRect(ix + 2, iy + 2, 2, 2, C_BLACK);
      canvas.fillRect(ix + INV_W - 4, iy + 2, 2, 2, C_BLACK);
      // alternating “feet”
      if (invAnimFrame) {
        canvas.drawFastHLine(ix + 1, iy + INV_H - 1, 3, C_BLACK);
        canvas.drawFastHLine(ix + INV_W - 4, iy + INV_H - 1, 3, C_BLACK);
      } else {
        canvas.drawFastHLine(ix + 3, iy + INV_H - 1, 4, C_BLACK);
      }
    }
  }
  // player
  canvas.fillRect(playerX, PLAYER_Y, PLAYER_W, PLAYER_H, C_CYAN);
  canvas.drawRect(playerX, PLAYER_Y, PLAYER_W, PLAYER_H, C_WHITE);
  // bullets
  if (pBullet.active) canvas.drawFastVLine(pBullet.x, pBullet.y - 3, 6, C_WHITE);
  for (int i = 0; i < A_BULLETS; i++) {
    if (!aBullets[i].active) continue;
    canvas.drawFastVLine(aBullets[i].x, aBullets[i].y - 2, 5, C_RED);
  }
  canvas.pushSprite(0, 0);
  drawHUD();
}
/**---------------------------------------------------------------------**/

/** SOUND  -------------------------------------------------------------**/
void jingleStart(void) {
  const int n[] = { 988, 0, 1319, 0, 1568, 0, 1319, 988 };
  const int d[] = { 80, 30, 90, 30, 110, 30, 90, 180 };
  for (int i = 0; i < 8; i++) {
    if (n[i]) SETTONE(n[i], d[i]);
    delay(d[i]);
  }
  delay(50);
}
void sfxShoot(void) {
  SETTONE(1600, 18);
}
void sfxHit() {
  SETTONE(900, 25);
}
void sfxBoom(void) {
  SETTONE(220, 120);
}
void sfxStep(void) {
  SETTONE(520, 6);
}
/**---------------------------------------------------------------------**/

/** ENGINE  ------------------------------------------------------------**/
/*Utils*/
bool rectHit(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh) {
  return !(ax + aw < bx || ax > bx + bw || ay + ah < by || ay > by + bh);
}

int aliveInvaders(void) {
  int n = 0;
  for (int r = 0; r < INV_ROWS; r++)
    for (int c = 0; c < INV_COLS; c++)
      if (inv[r][c]) n++;
  return n;
}

void clearBullets(void) {
  pBullet.active = false;
  for (int i = 0; i < A_BULLETS; i++) aBullets[i].active = false;
}

void resetInvaders(void) {
  for (int r = 0; r < INV_ROWS; r++)
    for (int c = 0; c < INV_COLS; c++)
      inv[r][c] = 1;
  invOffsetX = 0;
  invOffsetY = 0;
  invDir = 1;
  // slower at base, then slightly faster at higher levels
  invStepPixels = 2;
  invStepMs = (level <= 1) ? 520 : (level <= 3 ? 460 : 400);
  alienShotMs = (level <= 1) ? 720 : (level <= 3 ? 620 : 540);
  lastInvStep = millis();
  invAnimFrame = false;
  lastInvAnim = millis();
}

void resetBunkers(void) {
  int fieldW = BUNKERS * BUNK_W;
  int gap = (ScreenW - fieldW) / (BUNKERS + 1);
  if (gap < 2) gap = 2;
  for (int b = 0; b < BUNKERS; b++) bunkX[b] = gap + b * (BUNK_W + gap);

  for (int b = 0; b < BUNKERS; b++) {
    for (int x = 0; x < BUNK_W; x++) {
      for (int y = 0; y < BUNK_H; y++) {
        bool hole = (y < 6 && x > 10 && x < 17);
        bunkHP[b][x][y] = hole ? 0 : 3;
      }
    }
  }
}

void resetUfo(void) {
  ufoActive = false;
  ufoX = -20;
  lastUfoSpawn = millis();
  ufoSpawnMs = 8000 + random(0, 5000);
}

/*Shooting*/
void tryFire(void) {
  if (state != ST_PLAY) return;
  if (pBullet.active) return;

  uint32_t now = millis();
  uint32_t cd = BTN_FIRE_HOLD ? FIRE_COOLDOWN_HOLD_MS : FIRE_COOLDOWN_MS;
  if (now - lastFireAt < cd) return;

  lastFireAt = now;
  pBullet.active = true;
  pBullet.x = playerX + PLAYER_W / 2;
  pBullet.y = PLAYER_Y - 2;
  pBullet.vy = -6;
  sfxShoot();
}

/*Bunker damage*/
bool damageBunkerAt(int x, int y) {
  for (int b = 0; b < BUNKERS; b++) {
    int bx = bunkX[b];
    int by = BUNK_Y;
    if (x >= bx && x < bx + BUNK_W && y >= by && y < by + BUNK_H) {
      int lx = x - bx;
      int ly = y - by;
      if (bunkHP[b][lx][ly] > 0) {
        bunkHP[b][lx][ly]--;
        return true;
      }
      return false;
    }
  }
  return false;
}

/*UFO*/
void updateUfo(void) {
  if (state != ST_PLAY) return;
  int alive = aliveInvaders();
  if (alive > UFO_ALIVE_THRESHOLD) {
    ufoActive = false;
    return;
  }
  uint32_t now = millis();
  // spawn con cooldown
  if (!ufoActive && (now - lastUfoSpawn) > ufoSpawnMs) {
    ufoActive = true;
    ufoDir = (random(0, 2) == 0) ? 1 : -1;
    ufoX = (ufoDir > 0) ? -20 : (ScreenW + 20);
    ufoSoundAt = now;
    lastUfoSpawn = now;
    ufoSpawnMs = 8000 + random(0, 5000);  // 8..13s
  }
  if (ufoActive) {
    ufoX += ufoDir * ufoSpeed;
    // beep
    if (now - ufoSoundAt > 260) {
      ufoSoundAt = now;
      SETTONE(950, 6);
    }
    if (ufoDir > 0 && ufoX > ScreenW + 22) ufoActive = false;
    if (ufoDir < 0 && ufoX < -22) ufoActive = false;
  }
}

int randomUfoBonus(void) {
  // 50/100/150/300 come “originale”
  static const int bonus[] = { 50, 100, 150, 300 };
  return bonus[random(0, 4)];
}

/*Update*/
void updatePlayer(void) {
  if (state != ST_PLAY) return;
  if (BTN_LEFT) playerX -= PLAYER_SPEED;
  if (BTN_RIGHT) playerX += PLAYER_SPEED;

  if (playerX < 0) playerX = 0;
  if (playerX > ScreenW - PLAYER_W) playerX = ScreenW - PLAYER_W;
}

void updateBullets(void) {
  if (state != ST_PLAY) return;
  if (pBullet.active) {
    pBullet.y += pBullet.vy;
    if (pBullet.y < 0) pBullet.active = false;
  }
  for (int i = 0; i < A_BULLETS; i++) {
    if (!aBullets[i].active) continue;
    aBullets[i].y += aBullets[i].vy;
    if (aBullets[i].y > PLAY_H) aBullets[i].active = false;
  }
}

void maybeAlienShoot(void) {
  if (state != ST_PLAY) return;
  uint32_t now = millis();
  if (now - lastAlienShot < alienShotMs) return;
  lastAlienShot = now;

  int col = random(0, INV_COLS);
  int shooterRow = -1;
  for (int r = INV_ROWS - 1; r >= 0; r--) {
    if (inv[r][col]) {
      shooterRow = r;
      break;
    }
  }
  if (shooterRow < 0) return;

  int slot = -1;
  for (int i = 0; i < A_BULLETS; i++)
    if (!aBullets[i].active) {
      slot = i;
      break;
    }
  if (slot < 0) return;

  int sx = INV_START_X + invOffsetX + col * (INV_W + INV_GAPX) + INV_W / 2;
  int sy = INV_START_Y + invOffsetY + shooterRow * (INV_H + INV_GAPY) + INV_H;

  aBullets[slot] = { sx, sy, +4, true };
  SETTONE(700, 10);
}

void updateInvaderAnim(void) {
  if (state != ST_PLAY) return;
  uint32_t now = millis();
  if (now - lastInvAnim >= invAnimMs) {
    lastInvAnim = now;
    invAnimFrame = !invAnimFrame;
  }
}

void updateInvaders(void) {
  if (state != ST_PLAY) return;
  uint32_t now = millis();
  if (now - lastInvStep < invStepMs) return;
  lastInvStep = now;

  int minC = 999, maxC = -999, minR = 999, maxR = -999;
  for (int r = 0; r < INV_ROWS; r++) {
    for (int c = 0; c < INV_COLS; c++) {
      if (!inv[r][c]) continue;
      if (c < minC) minC = c;
      if (c > maxC) maxC = c;
      if (r < minR) minR = r;
      if (r > maxR) maxR = r;
    }
  }
  if (maxC < 0) return;

  int leftX = INV_START_X + invOffsetX + minC * (INV_W + INV_GAPX);
  int rightX = INV_START_X + invOffsetX + maxC * (INV_W + INV_GAPX) + INV_W;

  invOffsetX += invDir * invStepPixels;

  if (leftX <= 2 && invDir < 0) {
    invDir = +1;
    invOffsetY += 8;
  } else if (rightX >= ScreenW - 2 && invDir > 0) {
    invDir = -1;
    invOffsetY += 8;
  }

  sfxStep();

  // accelera un po' quando ne restano pochi, ma non “troppo”
  int alive = aliveInvaders();
  if (alive < 10) invStepMs = (invStepMs > 240) ? invStepMs - 6 : invStepMs;
  else if (alive < 20) invStepMs = (invStepMs > 300) ? invStepMs - 3 : invStepMs;

  int bottomY = INV_START_Y + invOffsetY + maxR * (INV_H + INV_GAPY) + INV_H;
  if (bottomY >= PLAYER_Y - 6) {
    state = ST_GAMEOVER;
    sfxBoom();
  }
}

void resolveCollisions(void) {
  if (state != ST_PLAY) return;
  // player bullet vs bunkers
  if (pBullet.active && damageBunkerAt(pBullet.x, pBullet.y)) {
    pBullet.active = false;
    sfxHit();
  }
  // alien bullets vs bunkers
  for (int i = 0; i < A_BULLETS; i++) {
    if (!aBullets[i].active) continue;
    if (damageBunkerAt(aBullets[i].x, aBullets[i].y)) {
      aBullets[i].active = false;
      sfxHit();
    }
  }
  // player bullet vs UFO
  if (pBullet.active && ufoActive) {
    const int uw = 18, uh = 7;
    if (rectHit(pBullet.x - 1, pBullet.y - 3, 3, 6, ufoX, ufoY, uw, uh)) {
      ufoActive = false;
      pBullet.active = false;
      int bonus = randomUfoBonus();
      score += bonus;
      SETTONE(1800, 60);
      delay(10);
    }
  }
  // player bullet vs invaders
  if (pBullet.active) {
    for (int r = 0; r < INV_ROWS; r++) {
      for (int c = 0; c < INV_COLS; c++) {
        if (!inv[r][c]) continue;
        int ix = INV_START_X + invOffsetX + c * (INV_W + INV_GAPX);
        int iy = INV_START_Y + invOffsetY + r * (INV_H + INV_GAPY);
        if (rectHit(pBullet.x - 1, pBullet.y - 3, 3, 6, ix, iy, INV_W, INV_H)) {
          inv[r][c] = 0;
          pBullet.active = false;
          score += (10 + (INV_ROWS - 1 - r) * 2) * level;
          SETTONE(1200, 18);
          if (aliveInvaders() == 0) state = ST_LEVELCLEAR;
          return;
        }
      }
    }
  }
  // alien bullets vs player
  for (int i = 0; i < A_BULLETS; i++) {
    if (!aBullets[i].active) continue;
    if (rectHit(aBullets[i].x - 1, aBullets[i].y - 2, 3, 5, playerX, PLAYER_Y, PLAYER_W, PLAYER_H)) {
      aBullets[i].active = false;
      lives--;
      sfxBoom();
      delay(60);
      if (lives <= 0) state = ST_GAMEOVER;
      else clearBullets();
      return;
    }
  }
}

/**---------------------------------------------------------------------**/

/** KEY  ---------------------------------------------------------------**/
void handleInput(void) {
  if (!BTN_FIRE) return;

  if (state == ST_TITLE) {
    state = ST_PLAY;
    jingleStart();
    return;
  }
  if (state == ST_LEVELCLEAR) {
    level++;
    clearBullets();
    resetInvaders();
    resetBunkers();
    resetUfo();
    state = ST_PLAY;
    jingleStart();
    return;
  }
  if (state == ST_GAMEOVER) {
    ResetGame(true);
    state = ST_PLAY;
    jingleStart();
    return;
  }

  // in play: shoot
  if (state == ST_PLAY) tryFire();
  else if (state == ST_PAUSE) {
    state = ST_PLAY;
    SETTONE(784, 60);
    delay(70);
  }
}
/**---------------------------------------------------------------------**/