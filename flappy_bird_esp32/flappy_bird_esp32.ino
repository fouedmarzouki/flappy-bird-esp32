/*
  Flappy Bird - ESP32 + OLED SH1106 (I2C 128x64) - 3 MODES : EASY / NORMAL / HARD
  Boutons : JAUNE = monter | ROUGE = descendre | NOIR = start

  Pins :
    OLED : SDA = GPIO27 , SCL = GPIO13 , VCC = 3V3 , GND = GND
    Bouton JAUNE -> GPIO32 , ROUGE -> GPIO33 , NOIR -> GPIO25 (autre patte -> GND)
    Buzzer (+) -> GPIO26 , (-) -> GND

  Librairies : "Adafruit SH110X" et "Adafruit GFX Library"

  Menu : JAUNE / ROUGE pour choisir le mode, NOIR pour commencer.
  Game over : NOIR = rejouer le meme mode, JAUNE ou ROUGE = retour au menu.
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <Preferences.h>

// ---------- Ecran ----------
#define SCREEN_W 128
#define SCREEN_H 64
#define OLED_ADDR 0x3C
Adafruit_SH1106G display = Adafruit_SH1106G(SCREEN_W, SCREEN_H, &Wire, -1);

// ---------- Pins ----------
const int PIN_SDA   = 27;
const int PIN_SCL   = 13;
const int BTN_UP    = 32;   // jaune
const int BTN_DOWN  = 33;   // rouge
const int BTN_START = 25;   // noir
const int BUZZER    = 26;

// ---------- Les 3 modes (modifie ces chiffres pour changer la difficulte) ----------
struct Mode {
  const char* name;
  int   gap;          // taille du trou entre les tuyaux (plus petit = plus dur)
  float pipeSpeed;    // vitesse des tuyaux
  float moveSpeed;    // vitesse de l'oiseau (monter/descendre)
  int   spacing;      // distance entre 2 tuyaux
};

const Mode MODES[3] = {
  { "EASY",   32, 1.5, 2.5, 76 },
  { "NORMAL", 26, 1.9, 2.7, 66 },
  { "HARD",   20, 2.6, 3.0, 58 }
};

int selMode = 1;                 // mode choisi (0 = easy, 1 = normal, 2 = hard)

// valeurs actives (remplies par applyMode)
int   GAP;
int   SPACING;
float PIPE_SPEED;
float MOVE_SPEED;

// ---------- Parametres fixes ----------
const int BIRD_X = 24;
const int BIRD_R = 3;
const int PIPE_W = 12;
const unsigned long FRAME_MS = 30;

// ---------- Etat du jeu ----------
enum State { MENU, PLAYING, OVER };
State state = MENU;

struct Pipe { float x; int gapY; bool passed; };
Pipe pipes[2];

float birdY;
int score = 0;
uint32_t highScores[3] = { 0, 0, 0 };   // un high score par mode
bool newBest = false;

unsigned long lastFrame = 0, overAt = 0, buzzerOffAt = 0;
bool lastStart = false, lastUp = false, lastDown = false;

Preferences prefs;

// ---------- Buzzer (compatible ESP32 core 2.x et 3.x) ----------
void buzzerSetup() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(BUZZER, 2000, 8);
#else
  ledcSetup(0, 2000, 8);
  ledcAttachPin(BUZZER, 0);
#endif
}

void setTone(int freq) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWriteTone(BUZZER, freq);
#else
  ledcWriteTone(0, freq);
#endif
}

void beep(int freq, int ms) {          // son non bloquant
  setTone(freq);
  buzzerOffAt = millis() + ms;
}

void buzzerUpdate() {
  if (buzzerOffAt && millis() > buzzerOffAt) {
    setTone(0);
    buzzerOffAt = 0;
  }
}

void playNow(int freq, int ms) {       // son bloquant (game over)
  setTone(freq);
  delay(ms);
  setTone(0);
}

// ---------- High scores (memoire NVS) ----------
void loadHighScores() {
  for (int i = 0; i < 3; i++) {
    char key[8];
    snprintf(key, sizeof(key), "hs%d", i);
    highScores[i] = prefs.getUInt(key, 0);
  }
}

void saveHighScore(int mode) {
  char key[8];
  snprintf(key, sizeof(key), "hs%d", mode);
  prefs.putUInt(key, highScores[mode]);
}

// ---------- Fonctions du jeu ----------
void applyMode() {
  GAP        = MODES[selMode].gap;
  PIPE_SPEED = MODES[selMode].pipeSpeed;
  MOVE_SPEED = MODES[selMode].moveSpeed;
  SPACING    = MODES[selMode].spacing;
}

int randomGapY() {
  return random(8, SCREEN_H - 8 - GAP + 1);
}

void resetGame() {
  birdY = (SCREEN_H - 2 * BIRD_R) / 2;
  score = 0;
  newBest = false;
  pipes[0] = { (float)SCREEN_W,             randomGapY(), false };
  pipes[1] = { (float)(SCREEN_W + SPACING), randomGapY(), false };
}

void drawMenu() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(0, 0);
  display.print("FLAPPY BIRD - MODE");

  for (int i = 0; i < 3; i++) {
    int y = 16 + i * 12;
    if (i == selMode) {
      display.fillRect(0, y - 2, SCREEN_W, 11, SH110X_WHITE);   // barre de selection
      display.setTextColor(SH110X_BLACK);
    } else {
      display.setTextColor(SH110X_WHITE);
    }
    display.setCursor(6, y);
    display.print(MODES[i].name);
    display.setCursor(78, y);
    display.print("Best ");
    display.print(highScores[i]);
  }

  display.setTextColor(SH110X_WHITE);
  display.setCursor(0, 56);
  display.print("UP/DOWN + START");
  display.display();
}

void drawGame() {
  display.clearDisplay();
  for (int i = 0; i < 2; i++) {
    int px = (int)pipes[i].x;
    int bottomY = pipes[i].gapY + GAP;
    display.fillRect(px, 0, PIPE_W, pipes[i].gapY, SH110X_WHITE);
    display.fillRect(px, bottomY, PIPE_W, SCREEN_H - bottomY, SH110X_WHITE);
  }
  display.fillCircle(BIRD_X + BIRD_R, (int)birdY + BIRD_R, BIRD_R, SH110X_WHITE);
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE, SH110X_BLACK);
  display.setCursor(0, 0);
  display.print(score);
  display.display();
}

void drawGameOver() {
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(2);
  display.setCursor(4, 0);
  display.print("GAME OVER");
  display.setTextSize(1);
  display.setCursor(0, 22);
  display.print("Mode: ");
  display.print(MODES[selMode].name);
  display.setCursor(0, 32);
  display.print("Score: ");
  display.print(score);
  display.print("  Best: ");
  display.print(highScores[selMode]);
  if (newBest) {
    display.setCursor(0, 42);
    display.print("NEW BEST!");
  }
  display.setCursor(0, 54);
  display.print("START=retry UP=menu");
  display.display();
}

void gameOver() {
  if (score > (int)highScores[selMode]) {
    highScores[selMode] = score;
    saveHighScore(selMode);
    newBest = true;
  }
  state = OVER;
  overAt = millis();
  drawGameOver();
  playNow(400, 150);
  playNow(300, 150);
  playNow(200, 300);
}

void updateGame(bool up, bool down) {
  if (up)   birdY -= MOVE_SPEED;
  if (down) birdY += MOVE_SPEED;

  // l'oiseau reste dans l'ecran
  if (birdY < 0) birdY = 0;
  if (birdY > SCREEN_H - 2 * BIRD_R - 1) birdY = SCREEN_H - 2 * BIRD_R - 1;

  for (int i = 0; i < 2; i++) {
    pipes[i].x -= PIPE_SPEED;

    // tuyau sorti de l'ecran -> on le replace derriere l'autre
    if (pipes[i].x < -PIPE_W) {
      pipes[i].x = pipes[1 - i].x + SPACING;
      pipes[i].gapY = randomGapY();
      pipes[i].passed = false;
    }

    // score
    if (!pipes[i].passed && pipes[i].x + PIPE_W < BIRD_X) {
      pipes[i].passed = true;
      score++;
      beep(1500, 50);
    }

    // collision avec les tuyaux
    bool overlapX = (BIRD_X + 2 * BIRD_R > pipes[i].x) && (BIRD_X < pipes[i].x + PIPE_W);
    if (overlapX) {
      if (birdY < pipes[i].gapY || birdY + 2 * BIRD_R > pipes[i].gapY + GAP) {
        gameOver();
        return;
      }
    }
  }
}

// ---------- Setup / Loop ----------
void setup() {
  Serial.begin(115200);
  pinMode(BTN_UP, INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);
  pinMode(BTN_START, INPUT_PULLUP);
  buzzerSetup();

  Wire.begin(PIN_SDA, PIN_SCL);
  if (!display.begin(OLED_ADDR, true)) {
    Serial.println("OLED introuvable - verifie le cablage SDA/SCL et l'adresse");
    while (true) delay(10);
  }

  prefs.begin("flappy", false);
  loadHighScores();

  randomSeed(esp_random());
  applyMode();
  resetGame();
  drawMenu();
}

void loop() {
  buzzerUpdate();
  if (millis() - lastFrame < FRAME_MS) return;
  lastFrame = millis();

  bool upNow    = digitalRead(BTN_UP)    == LOW;
  bool downNow  = digitalRead(BTN_DOWN)  == LOW;
  bool startNow = digitalRead(BTN_START) == LOW;
  bool upPressed    = upNow    && !lastUp;
  bool downPressed  = downNow  && !lastDown;
  bool startPressed = startNow && !lastStart;
  lastUp = upNow;
  lastDown = downNow;
  lastStart = startNow;

  switch (state) {
    case MENU:
      if (upPressed) {
        selMode = (selMode + 2) % 3;     // monter dans la liste
        beep(800, 20);
        drawMenu();
      } else if (downPressed) {
        selMode = (selMode + 1) % 3;     // descendre dans la liste
        beep(800, 20);
        drawMenu();
      } else if (startPressed) {
        applyMode();
        resetGame();
        state = PLAYING;
      }
      break;

    case PLAYING:
      updateGame(upNow, downNow);
      if (state == PLAYING) drawGame();
      break;

    case OVER:
      if (millis() - overAt > 500) {
        if (startPressed) {
          resetGame();
          state = PLAYING;
        } else if (upPressed || downPressed) {
          state = MENU;
          drawMenu();
        }
      }
      break;
  }
}
