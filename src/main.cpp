#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DFRobotDFPlayerMini.h>

// ================= OLED =================
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C
#define SDA_PIN 21
#define SCL_PIN 22

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ================= DFPLAYER =================
#define DF_TX 16
#define DF_RX 17

HardwareSerial mp3Serial(2);
DFRobotDFPlayerMini mp3;

// ================= BOTONES =================
#define BTN_MUSIC 32
#define BTN_LEFT  33
#define BTN_RIGHT 25
#define BTN_JUMP  26

// ================= MARIO =================
int marioX;
float marioY;
float velY;
bool onGround;

#define MARIO_W 6
#define MARIO_H 8
#define GROUND_Y 56
#define GRAVITY 0.6
#define JUMP_FORCE -7.5

// ================= OBSTÁCULOS =================
#define MAX_OBSTACLES 21

struct Obstacle {
  int x, y, w, h;
  int type;   // 0=bloque,1=barra,2=circulo,3=fuego,4=bandera
};

Obstacle obstacles[MAX_OBSTACLES];
int scrollSpeed = 2;

// ================= ESTADOS =================
enum GameState {
  STATE_PLAYING,
  STATE_WIN,
  STATE_LOSE
};

GameState gameState;

// ================= MÚSICA =================
int volumeLevel = 20;                 // 0–30
bool musicBtnHeld = false;
unsigned long musicPressTime = 0;

// ================= PROTOTIPOS =================
void initGame();
void initObstacles();
void handleMario();
void updateObstacles();
void drawGame();
void drawObstacles();
bool collide(int,int,int,int,int,int,int,int);
void handleMusic();
bool restartPressed();
void drawWinScreen();
void drawLoseScreen();

// ================= SETUP =================
void setup() {
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);
  display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);

  pinMode(BTN_LEFT, INPUT);
  pinMode(BTN_RIGHT, INPUT);
  pinMode(BTN_JUMP, INPUT);
  pinMode(BTN_MUSIC, INPUT);

  mp3Serial.begin(9600, SERIAL_8N1, DF_RX, DF_TX);
  mp3.begin(mp3Serial);
  mp3.volume(volumeLevel);
  mp3.play(1);                 // Música de juego

  randomSeed(analogRead(0));
  initGame();
}

// ================= LOOP =================
void loop() {

  handleMusic();

  if (gameState == STATE_PLAYING) {
    handleMario();
    updateObstacles();

    display.clearDisplay();
    drawGame();
    drawObstacles();
    display.display();
  }
  else if (gameState == STATE_WIN) {
    drawWinScreen();
    if (restartPressed()) {
      mp3.stop();
      mp3.play(1);             // vuelve a música de juego
      initGame();
    }
  }
  else if (gameState == STATE_LOSE) {
    drawLoseScreen();
    if (restartPressed()) {
      mp3.stop();
      mp3.play(1);             // vuelve a música de juego
      initGame();
    }
  }

  delay(25);
}

// ================= REINICIO =================
bool restartPressed() {
  return digitalRead(BTN_LEFT) ||
         digitalRead(BTN_RIGHT) ||
         digitalRead(BTN_JUMP);
}

// ================= INIT =================
void initGame() {
  marioX = 20;
  marioY = GROUND_Y - MARIO_H;
  velY = 0;
  onGround = true;
  gameState = STATE_PLAYING;
  initObstacles();
}

// ================= OBSTÁCULOS =================
void initObstacles() {
  int x = 140;

  for (int i = 0; i < MAX_OBSTACLES - 1; i++) {
    obstacles[i].x = x;
    obstacles[i].y = random(36, 52);
    obstacles[i].w = random(6, 14);
    obstacles[i].h = random(6, 14);
    obstacles[i].type = random(0, 4);
    x += random(30, 60);
  }

  // Bandera final
  obstacles[MAX_OBSTACLES - 1].x = x + 40;
  obstacles[MAX_OBSTACLES - 1].y = 30;
  obstacles[MAX_OBSTACLES - 1].w = 6;
  obstacles[MAX_OBSTACLES - 1].h = 22;
  obstacles[MAX_OBSTACLES - 1].type = 4;
}

// ================= MARIO =================
void handleMario() {
  if (digitalRead(BTN_LEFT))  marioX -= 2;
  if (digitalRead(BTN_RIGHT)) marioX += 2;

  if (digitalRead(BTN_JUMP) && onGround) {
    velY = JUMP_FORCE;
    onGround = false;
  }

  velY += GRAVITY;
  marioY += velY;

  if (marioY >= GROUND_Y - MARIO_H) {
    marioY = GROUND_Y - MARIO_H;
    velY = 0;
    onGround = true;
  }
}

// ================= COLISIÓN =================
void updateObstacles() {
  for (int i = 0; i < MAX_OBSTACLES; i++) {
    obstacles[i].x -= scrollSpeed;

    if (collide(marioX, marioY, MARIO_W, MARIO_H,
                obstacles[i].x, obstacles[i].y,
                obstacles[i].w, obstacles[i].h)) {

      mp3.stop();

      if (obstacles[i].type == 4) {
        mp3.play(3);           // Música de victoria
        gameState = STATE_WIN;
      } else {
        mp3.play(2);           // Música de derrota
        gameState = STATE_LOSE;
      }
      return;
    }
  }
}

bool collide(int x1,int y1,int w1,int h1,
             int x2,int y2,int w2,int h2) {
  return !(x1+w1 < x2 || x1 > x2+w2 ||
           y1+h1 < y2 || y1 > y2+h2);
}

// ================= DIBUJO =================
void drawGame() {
  display.drawLine(0, GROUND_Y, SCREEN_WIDTH, GROUND_Y, SSD1306_WHITE);
  display.fillRect(marioX, marioY, MARIO_W, MARIO_H, SSD1306_WHITE);
  display.fillRect(marioX+1, marioY-4, MARIO_W-2, 4, SSD1306_WHITE);
}

void drawObstacles() {
  for (int i = 0; i < MAX_OBSTACLES; i++) {
    int x = obstacles[i].x;
    int y = obstacles[i].y;
    int w = obstacles[i].w;
    int h = obstacles[i].h;

    switch (obstacles[i].type) {
      case 0: display.fillRect(x, y, w, h, SSD1306_WHITE); break;
      case 1: display.fillRect(x, y, w + 10, 4, SSD1306_WHITE); break;
      case 2: display.fillCircle(x + w/2, y + h/2, min(w,h)/2, SSD1306_WHITE); break;
      case 3:
        display.fillTriangle(x, y+h, x+w/2, y, x+w, y+h, SSD1306_WHITE);
        display.fillCircle(x+w/2, y+h/2, w/4, SSD1306_WHITE);
        break;
      case 4:
        display.drawLine(x, y, x, y + 20, SSD1306_WHITE);
        display.fillTriangle(x, y, x + 10, y + 5, x, y + 10, SSD1306_WHITE);
        break;
    }
  }
}

// ================= GANASTE =================
void drawWinScreen() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(18, 2);
  display.print("GANASTE");

  int cx = 64, cy = 40, r1 = 16, r2 = 7;
  display.drawLine(cx, cy-r1, cx+r2, cy-r2, SSD1306_WHITE);
  display.drawLine(cx+r2, cy-r2, cx+r1, cy, SSD1306_WHITE);
  display.drawLine(cx+r1, cy, cx+r2, cy+r2, SSD1306_WHITE);
  display.drawLine(cx+r2, cy+r2, cx, cy+r1, SSD1306_WHITE);
  display.drawLine(cx, cy+r1, cx-r2, cy+r2, SSD1306_WHITE);
  display.drawLine(cx-r2, cy+r2, cx-r1, cy, SSD1306_WHITE);
  display.drawLine(cx-r1, cy, cx-r2, cy-r2, SSD1306_WHITE);
  display.drawLine(cx-r2, cy-r2, cx, cy-r1, SSD1306_WHITE);

  display.display();
}

// ================= PERDISTE =================
void drawLoseScreen() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(14, 4);
  display.print("PERDISTE");

  display.drawCircle(64, 38, 15, SSD1306_WHITE);
  display.fillCircle(58, 34, 2, SSD1306_WHITE);
  display.fillCircle(70, 34, 2, SSD1306_WHITE);
  display.drawLine(56, 46, 72, 46, SSD1306_WHITE);

  display.display();
}

// ================= VOLUMEN =================
void handleMusic() {
  bool pressed = digitalRead(BTN_MUSIC);

  if (pressed && !musicBtnHeld) {
    musicBtnHeld = true;
    musicPressTime = millis();
  }

  if (pressed && musicBtnHeld && millis() - musicPressTime > 600) {
    volumeLevel = min(30, volumeLevel + 1);
    mp3.volume(volumeLevel);
    delay(150);
  }

  if (!pressed && musicBtnHeld) {
    if (millis() - musicPressTime < 600) {
      volumeLevel = max(0, volumeLevel - 2);
      mp3.volume(volumeLevel);
    }
    musicBtnHeld = false;
  }
}
