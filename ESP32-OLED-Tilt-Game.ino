#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define BTN_PIN 4

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

const int MPU_ADDR = 0x68;

// Tumhari calibrated directions
const bool SWAP_XY  = true;
const bool INVERT_X = true;
const bool INVERT_Y = true;

// Calibration offsets
float axOffset = 0, ayOffset = 0;

// Player Ball + Physics
float ballX = 64, ballY = 38;
float ballVX = 0, ballVY = 0;
const int ballR = 4;

// Motion Trail
const int TRAIL_LEN = 5;
float trailX[TRAIL_LEN];
float trailY[TRAIL_LEN];

// Coin
int coinX = 30, coinY = 30;
const int coinR = 3;

// Bouncing Enemy
float enemyX = 20, enemyY = 20;
float enemyVX = 1.4, enemyVY = 1.1;
const int enemySize = 7;

// Game States
enum GameState { HOME, PLAYING, PAUSED, GAMEOVER };
GameState state = HOME;

int score = 0;
int highScore = 0;
int lives = 3;
unsigned long stateChangeTime = 0;
unsigned long invincibleUntil = 0;

// Button Debounce
bool lastBtnState = HIGH;
unsigned long lastDebounceTime = 0;

// 5x5 Heart Bitmap
void drawHeart(int x, int y, bool filled) {
  if (filled) {
    display.drawPixel(x + 1, y, SSD1306_WHITE);
    display.drawPixel(x + 3, y, SSD1306_WHITE);
    display.drawFastHLine(x, y + 1, 5, SSD1306_WHITE);
    display.drawFastHLine(x, y + 2, 5, SSD1306_WHITE);
    display.drawFastHLine(x + 1, y + 3, 3, SSD1306_WHITE);
    display.drawPixel(x + 2, y + 4, SSD1306_WHITE);
  } else {
    display.drawPixel(x + 1, y, SSD1306_WHITE);
    display.drawPixel(x + 3, y, SSD1306_WHITE);
    display.drawPixel(x, y + 1, SSD1306_WHITE);
    display.drawPixel(x + 2, y + 1, SSD1306_WHITE);
    display.drawPixel(x + 4, y + 1, SSD1306_WHITE);
    display.drawPixel(x, y + 2, SSD1306_WHITE);
    display.drawPixel(x + 4, y + 2, SSD1306_WHITE);
    display.drawPixel(x + 1, y + 3, SSD1306_WHITE);
    display.drawPixel(x + 3, y + 3, SSD1306_WHITE);
    display.drawPixel(x + 2, y + 4, SSD1306_WHITE);
  }
}

void readAccel(float &ax, float &ay, float &az) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 6, true);

  int16_t rawX = (int16_t)((Wire.read() << 8) | Wire.read());
  int16_t rawY = (int16_t)((Wire.read() << 8) | Wire.read());
  int16_t rawZ = (int16_t)((Wire.read() << 8) | Wire.read());

  ax = rawX / 16384.0;
  ay = rawY / 16384.0;
  az = rawZ / 16384.0;
}

void spawnCoin() {
  for (int i = 0; i < 10; i++) {
    coinX = random(10, SCREEN_WIDTH - 10);
    coinY = random(18, SCREEN_HEIGHT - 10);
    float dx = coinX - ballX;
    float dy = coinY - ballY;
    if (dx * dx + dy * dy > 400) break;
  }
}

void startGame() {
  ballX = 64;
  ballY = 38;
  ballVX = 0;
  ballVY = 0;
  for (int i = 0; i < TRAIL_LEN; i++) {
    trailX[i] = ballX;
    trailY[i] = ballY;
  }
  enemyX = 12;
  enemyY = 18;
  enemyVX = 1.4;
  enemyVY = 1.1;
  score = 0;
  lives = 3;
  state = PLAYING;
  invincibleUntil = millis() + 1000;
  spawnCoin();
}

void checkButton() {
  bool reading = digitalRead(BTN_PIN);
  if (reading == LOW && lastBtnState == HIGH && (millis() - lastDebounceTime > 220)) {
    lastDebounceTime = millis();
    if (state == HOME || state == GAMEOVER) {
      startGame();
    } else if (state == PLAYING) {
      state = PAUSED;
    } else if (state == PAUSED) {
      state = PLAYING;
    }
  }
  lastBtnState = reading;
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  Wire.begin(21, 22);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED nahi mila!");
    while (1);
  }

  // MPU-6050 Wake Up
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission(true);

  // Calibration Screen
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(26, 22);
  display.println("Calibrating...");
  display.setCursor(12, 36);
  display.println("Keep board flat!");
  display.display();

  float sumX = 0, sumY = 0;
  for (int i = 0; i < 50; i++) {
    float ax, ay, az;
    readAccel(ax, ay, az);
    sumX += ax;
    sumY += ay;
    delay(15);
  }
  axOffset = sumX / 50.0;
  ayOffset = sumY / 50.0;

  randomSeed(analogRead(0) + millis());
  state = HOME;
  stateChangeTime = millis();
}

void loop() {
  checkButton();

  float ax, ay, az;
  readAccel(ax, ay, az);

  float tx = ax - axOffset;
  float ty = ay - ayOffset;

  if (SWAP_XY) {
    float temp = tx;
    tx = ty;
    ty = temp;
  }
  if (INVERT_X) tx = -tx;
  if (INVERT_Y) ty = -ty;

  // --- 1. HOME SCREEN ---
  if (state == HOME) {
    display.clearDisplay();
    display.drawRect(0, 0, 128, 64, SSD1306_WHITE);

    display.setTextSize(2);
    display.setCursor(10, 10);
    display.println("TILT GAME");

    display.setTextSize(1);
    display.setCursor(32, 30);
    display.println("ESP32 ARCADE");

    // Blinking prompt
    if ((millis() / 500) % 2 == 0) {
      display.setCursor(14, 48);
      display.println("Press Btn to Play");
    }
    display.display();

    // Shake se bhi start kar sakte ho
    if (millis() - stateChangeTime > 800 && (abs(tx) + abs(ty) > 1.2)) {
      startGame();
      delay(300);
    }
  }

  // --- 2. PLAYING / PAUSED ---
  else if (state == PLAYING || state == PAUSED) {
    if (state == PLAYING) {
      if (abs(tx) < 0.04) tx = 0;
      if (abs(ty) < 0.04) ty = 0;

      // Update Motion Trail
      for (int i = TRAIL_LEN - 1; i > 0; i--) {
        trailX[i] = trailX[i - 1];
        trailY[i] = trailY[i - 1];
      }
      trailX[0] = ballX;
      trailY[0] = ballY;

      // Smooth Physics
      ballVX = (ballVX + tx * 1.45) * 0.86;
      ballVY = (ballVY + ty * 1.45) * 0.86;
      ballX += ballVX;
      ballY += ballVY;

      // Soft Wall Bounce
      if (ballX < ballR + 1) {
        ballX = ballR + 1;
        ballVX = -ballVX * 0.55;
      } else if (ballX > SCREEN_WIDTH - ballR - 2) {
        ballX = SCREEN_WIDTH - ballR - 2;
        ballVX = -ballVX * 0.55;
      }

      if (ballY < 13 + ballR) {
        ballY = 13 + ballR;
        ballVY = -ballVY * 0.55;
      } else if (ballY > SCREEN_HEIGHT - ballR - 2) {
        ballY = SCREEN_HEIGHT - ballR - 2;
        ballVY = -ballVY * 0.55;
      }

      // Move Enemy
      enemyX += enemyVX;
      enemyY += enemyVY;
      if (enemyX <= 1 || enemyX >= SCREEN_WIDTH - enemySize - 1) enemyVX = -enemyVX;
      if (enemyY <= 13 || enemyY >= SCREEN_HEIGHT - enemySize - 1) enemyVY = -enemyVY;

      // Coin Collision
      float cdx = ballX - coinX;
      float cdy = ballY - coinY;
      if (cdx * cdx + cdy * cdy <= (ballR + coinR + 1) * (ballR + coinR + 1)) {
        score++;
        if (score > highScore) highScore = score;
        spawnCoin();

        if (abs(enemyVX) < 3.2) enemyVX *= 1.06;
        if (abs(enemyVY) < 2.8) enemyVY *= 1.06;
      }

      // Enemy Collision
      if (millis() > invincibleUntil) {
        float ex = enemyX + enemySize / 2.0;
        float ey = enemyY + enemySize / 2.0;
        if (abs(ballX - ex) < (ballR + enemySize / 2.0 - 1) &&
            abs(ballY - ey) < (ballR + enemySize / 2.0 - 1)) {
          lives--;
          if (lives <= 0) {
            state = GAMEOVER;
            stateChangeTime = millis();
          } else {
            invincibleUntil = millis() + 1500;
            ballVX = -ballVX * 1.2;
            ballVY = -ballVY * 1.2;
          }
        }
      }
    }

    // Draw Frame
    display.clearDisplay();

    // Top HUD
    display.setTextSize(1);
    display.setCursor(2, 2);
    display.print("S:");
    display.print(score);

    for (int i = 0; i < 3; i++) {
      drawHeart(52 + (i * 8), 3, i < lives);
    }

    display.setCursor(92, 2);
    display.print("HI:");
    display.print(highScore);

    display.drawRect(0, 11, 128, 53, SSD1306_WHITE);

    // Coin
    display.drawCircle(coinX, coinY, coinR, SSD1306_WHITE);
    display.drawPixel(coinX, coinY, SSD1306_WHITE);

    // Enemy
    display.drawRect((int)enemyX, (int)enemyY, enemySize, enemySize, SSD1306_WHITE);
    display.drawLine((int)enemyX, (int)enemyY, (int)enemyX + enemySize - 1, (int)enemyY + enemySize - 1, SSD1306_WHITE);
    display.drawLine((int)enemyX + enemySize - 1, (int)enemyY, (int)enemyX, (int)enemyY + enemySize - 1, SSD1306_WHITE);

    // Motion Trail
    for (int i = 0; i < TRAIL_LEN; i++) {
      if (i < 2) {
        display.drawPixel((int)trailX[i], (int)trailY[i], SSD1306_WHITE);
        display.drawPixel((int)trailX[i] + 1, (int)trailY[i], SSD1306_WHITE);
      } else {
        display.drawPixel((int)trailX[i], (int)trailY[i], SSD1306_WHITE);
      }
    }

    // Player Ball
    bool showBall = true;
    if (millis() < invincibleUntil && ((millis() / 100) % 2 == 0)) {
      showBall = false;
    }
    if (showBall) {
      display.fillCircle((int)ballX, (int)ballY, ballR, SSD1306_WHITE);
    }

    // Pause Overlay
    if (state == PAUSED) {
      display.fillRect(34, 26, 60, 18, SSD1306_BLACK);
      display.drawRect(34, 26, 60, 18, SSD1306_WHITE);
      display.setCursor(46, 31);
      display.print("PAUSED");
    }

    display.display();
  }

  // --- 3. GAME OVER SCREEN ---
  else if (state == GAMEOVER) {
    display.clearDisplay();
    display.setTextSize(2);
    display.setCursor(10, 4);
    display.println("GAME OVER");

    display.setTextSize(1);
    display.setCursor(24, 25);
    display.print("Score: ");
    display.print(score);
    display.print("  Hi: ");
    display.print(highScore);

    display.setCursor(28, 42);
    display.println("Press Button");

    display.setCursor(16, 53);
    display.println("or Shake to Play");
    display.display();

    if (millis() - stateChangeTime > 1000 && (abs(tx) + abs(ty) > 1.2)) {
      startGame();
      delay(300);
    }
  }

  delay(20);
}