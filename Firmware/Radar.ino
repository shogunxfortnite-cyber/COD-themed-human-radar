#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <ld2410.h>
#include <math.h>

// PCB wiring from your KiCad schematic
constexpr int TFT_CS = 10;
constexpr int TFT_DC = 9;
constexpr int TFT_RST = 14;
constexpr int TFT_MOSI = 11; // TFT SDI
constexpr int TFT_SCK = 12;
constexpr int TFT_MISO = 13;

// ESP32 RX <- LD2410C TX; ESP32 TX -> LD2410C RX
constexpr int RADAR_RX = 17;
constexpr int RADAR_TX = 16;

// Starting filters. Tune gate sensitivity in HLKRadarTools as well.
constexpr uint8_t MIN_MOVE_ENERGY = 12;
constexpr uint8_t MIN_STILL_ENERGY = 12;

Adafruit_ILI9341 tft(TFT_CS, TFT_DC, TFT_RST);
HardwareSerial radarSerial(1);
ld2410 radar;

// Colors
constexpr uint16_t BLACK = 0x0000;
constexpr uint16_t INK = 0x0100;
constexpr uint16_t GRID = 0x0320;
constexpr uint16_t GREEN = 0x07E0;
constexpr uint16_t LIME = 0x87E0;
constexpr uint16_t CYAN = 0x07FF;
constexpr uint16_t WHITE = 0xFFFF;
constexpr uint16_t AMBER = 0xFD20;

constexpr int CX = 105;
constexpr int CY = 205;
constexpr int RADAR_RADIUS = 94;

struct TargetTrack {
  uint8_t samples = 0;
  bool active = false;
  int distanceCm = -1;
  int energy = 0;

  void update(bool detected, int distance, int signal) {
    // Five-sample filter: require repeated reports to switch state.
    samples = ((samples << 1) | (detected ? 1 : 0)) & 0x1F;

    int hits = 0;
    for (int bit = 0; bit < 5; ++bit) {
      if (samples & (1 << bit)) ++hits;
    }

    if (hits >= 3) active = true;
    if (hits <= 1) active = false;

    if (active && detected && distance >= 0) {
      distance = constrain(distance, 0, 600);
      signal = constrain(signal, 0, 100);

      if (distanceCm < 0) {
        distanceCm = distance;
        energy = signal;
      } else {
        // Smooth small distance and signal changes.
        distanceCm = (distanceCm * 3 + distance) / 4;
        energy = (energy * 3 + signal) / 4;
      }
    }

    if (!active) {
      distanceCm = -1;
      energy = 0;
    }
  }
};

TargetTrack moving;
TargetTrack stationary;

int oldMovingX = -1;
int oldMovingY = -1;
int oldStationaryX = -1;
int oldStationaryY = -1;

bool oldMovingActive = false;
bool oldStationaryActive = false;

int shownMovingCm = -999;
int shownMovingEnergy = -999;
int shownStationaryCm = -999;
int shownStationaryEnergy = -999;

int sweepAngle = 0;
int sweepDirection = 1;
int oldSweepX = -1;
int oldSweepY = -1;
uint32_t lastSweep = 0;

void drawRadarLogo(int x, int y, int radius, uint16_t color) {
  // Custom orbital radar mark.
  tft.drawCircle(x, y, radius, color);
  tft.drawCircle(x, y, radius - 8, GRID);
  tft.drawCircle(x, y, radius - 17, GRID);

  tft.drawLine(x - radius, y, x + radius, y, GRID);
  tft.drawLine(x, y - radius, x, y + radius, GRID);

  tft.drawLine(x, y, x + radius - 3, y - 8, color);
  tft.fillCircle(x + radius / 2, y - radius / 3, 4, LIME);
  tft.fillCircle(x, y, 5, WHITE);
}

void drawBootScreen() {
  tft.fillScreen(BLACK);
  tft.fillRect(0, 0, 320, 5, GREEN);
  tft.fillRect(0, 235, 320, 5, GREEN);

  tft.setTextSize(1);
  tft.setTextColor(CYAN);
  tft.setCursor(12, 13);
  tft.print("FIELD SYSTEMS  /  24 GHz");

  tft.setTextSize(3);
  tft.setTextColor(LIME);
  tft.setCursor(92, 35);
  tft.print("SPECTRA");

  tft.setTextSize(1);
  tft.setTextColor(WHITE);
  tft.setCursor(98, 69);
  tft.print("HUMAN PRESENCE RADAR");

  drawRadarLogo(160, 139, 48, GREEN);
  tft.drawCircle(160, 139, 59, GRID);

  tft.setTextColor(GREEN);
  tft.setCursor(102, 202);
  tft.print("BOOTING SENSOR");

  tft.drawRoundRect(39, 218, 242, 9, 4, GRID);
}

void updateBootScreen(uint32_t elapsedMs) {
  int width = map(elapsedMs, 0, 5000, 0, 234);
  width = constrain(width, 0, 234);
  tft.fillRoundRect(43, 220, width, 5, 2, LIME);

  // Moving status dots, without clearing the logo.
  int lit = (elapsedMs / 180) % 5;
  for (int i = 0; i < 5; ++i) {
    tft.fillCircle(267 + i * 9, 204, 2, i == lit ? LIME : GRID);
  }
}

void drawRadarGrid() {
  for (int radius = 23; radius <= RADAR_RADIUS; radius += 23) {
    tft.drawCircle(CX, CY, radius, GRID);
  }

  tft.drawFastHLine(CX - RADAR_RADIUS, CY,
                    RADAR_RADIUS * 2, GRID);
  tft.drawLine(CX, CY, CX - RADAR_RADIUS, CY - RADAR_RADIUS, GRID);
  tft.drawLine(CX, CY, CX, CY - RADAR_RADIUS, GRID);
  tft.drawLine(CX, CY, CX + RADAR_RADIUS, CY - RADAR_RADIUS, GRID);
  tft.drawLine(CX, CY, CX - 48, CY - 82, GRID);
  tft.drawLine(CX, CY, CX + 48, CY - 82, GRID);

  tft.setTextSize(1);
  tft.setTextColor(CYAN);
  tft.setCursor(18, 175);
  tft.print("1.5");

  tft.setCursor(50, 130);
  tft.print("3.0");

  tft.setCursor(89, 104);
  tft.print("6.0m");

  tft.fillCircle(CX, CY, 3, LIME);
}

void drawTargetDot(int x, int y, uint16_t color) {
  tft.fillCircle(x, y, 8, color);
  tft.drawCircle(x, y, 11, WHITE);
  tft.fillCircle(x, y, 2, WHITE);
}

void redrawActiveDots() {
  if (moving.active && moving.distanceCm >= 0) {
    int x = CX - 7;
    int y = CY - map(constrain(moving.distanceCm, 0, 600),
                     0, 600, 10, RADAR_RADIUS - 4);
    drawTargetDot(x, y, AMBER);
  }

  if (stationary.active && stationary.distanceCm >= 0) {
    int x = CX + 7;
    int y = CY - map(constrain(stationary.distanceCm, 0, 600),
                     0, 600, 10, RADAR_RADIUS - 4);
    drawTargetDot(x, y, LIME);
  }
}

void drawSweepLine(int x, int y, uint16_t color) {
  tft.drawLine(CX, CY, x, y, color);
}

void updateSweep() {
  if (millis() - lastSweep < 45) return;
  lastSweep = millis();

  // Erase just the old beam, restore the grid, then redraw target blips.
  if (oldSweepX >= 0) {
    drawSweepLine(oldSweepX, oldSweepY, BLACK);
    drawRadarGrid();
    redrawActiveDots();
  }

  sweepAngle += sweepDirection * 3;

  if (sweepAngle >= 180) {
    sweepAngle = 180;
    sweepDirection = -1;
  } else if (sweepAngle <= 0) {
    sweepAngle = 0;
    sweepDirection = 1;
  }

  float angle = sweepAngle * 0.0174533f;
  int x = CX + (int)(cosf(angle) * RADAR_RADIUS);
  int y = CY - (int)(sinf(angle) * RADAR_RADIUS);

  int tailAngle = sweepAngle - sweepDirection * 10;
  tailAngle = constrain(tailAngle, 0, 180);

  float tail = tailAngle * 0.0174533f;
  int tailX = CX + (int)(cosf(tail) * RADAR_RADIUS);
  int tailY = CY - (int)(sinf(tail) * RADAR_RADIUS);

  tft.drawLine(CX, CY, tailX, tailY, GRID);
  drawSweepLine(x, y, GREEN);

  oldSweepX = x;
  oldSweepY = y;
}

void drawCardFrame(int y, const char *title, uint16_t accent) {
  tft.fillRoundRect(213, y, 103, 82, INK, 8);
  tft.drawRoundRect(213, y, 103, 82, GRID, 8);

  tft.setTextSize(1);
  tft.setTextColor(accent);
  tft.setCursor(223, y + 9);
  tft.print(title);
}

void drawMainScreen() {
  tft.fillScreen(BLACK);

  tft.fillRect(0, 0, 320, 35, INK);
  tft.setTextSize(2);
  tft.setTextColor(LIME);
  tft.setCursor(9, 9);
  tft.print("SPECTRA");

  tft.setTextSize(1);
  tft.setTextColor(CYAN);
  tft.setCursor(225, 13);
  tft.print("LD2410C");

  tft.drawFastHLine(0, 35, 320, GREEN);

  drawRadarGrid();
  drawCardFrame(43, "MOTION", AMBER);
  drawCardFrame(133, "STILLNESS", LIME);

  tft.setTextSize(1);
  tft.setTextColor(GREEN);
  tft.setCursor(8, 226);
  tft.print("RANGE 0-6m");

  tft.setTextColor(CYAN);
  tft.setCursor(216, 226);
  tft.print("ENERGY / 100");
}

void updateCard(bool active, int distanceCm, int energy,
                int y, uint16_t accent,
                int &lastDistance, int &lastEnergy) {
  int nextDistance = active ? distanceCm : -1;
  int nextEnergy = active ? energy : 0;

  bool distanceChanged =
      nextDistance != lastDistance &&
      (nextDistance < 0 || lastDistance < 0 ||
       abs(nextDistance - lastDistance) >= 4);

  bool energyChanged = abs(nextEnergy - lastEnergy) >= 4;
  if (!distanceChanged && !energyChanged) return;

  tft.fillRect(221, y + 22, 87, 53, INK);

  tft.setTextSize(2);
  tft.setTextColor(active ? accent : GRID);
  tft.setCursor(222, y + 25);

  if (active) {
    tft.print(distanceCm);
    tft.setTextSize(1);
    tft.print(" cm");
  } else {
    tft.print("-- cm");
  }

  tft.setTextSize(1);
  tft.setTextColor(active ? WHITE : GRID);
  tft.setCursor(223, y + 50);
  tft.print("SIGNAL ");
  tft.print(nextEnergy);
  tft.print("%");

  tft.fillRect(223, y + 65, 80, 7, BLACK);

  if (active) {
    int barWidth = map(constrain(energy, 0, 100), 0, 100, 0, 78);
    tft.fillRect(224, y + 66, barWidth, 5, accent);
  }

  lastDistance = nextDistance;
  lastEnergy = nextEnergy;
}

void updateDots() {
  int moveX = -1;
  int moveY = -1;
  int stillX = -1;
  int stillY = -1;

  if (moving.active) {
    moveX = CX - 7;
    moveY = CY - map(constrain(moving.distanceCm, 0, 600),
                     0, 600, 10, RADAR_RADIUS - 4);
  }

  if (stationary.active) {
    stillX = CX + 7;
    stillY = CY - map(constrain(stationary.distanceCm, 0, 600),
                      0, 600, 10, RADAR_RADIUS - 4);
  }

  bool movingChanged =
      moving.active != oldMovingActive ||
      (moving.active && abs(moveY - oldMovingY) >= 3);

  bool stationaryChanged =
      stationary.active != oldStationaryActive ||
      (stationary.active && abs(stillY - oldStationaryY) >= 3);

  if (!movingChanged && !stationaryChanged) return;

  // Clear old target markers only; then redraw the radar and active markers.
  if (oldMovingActive) {
    tft.fillCircle(oldMovingX, oldMovingY, 12, BLACK);
  }

  if (oldStationaryActive) {
    tft.fillCircle(oldStationaryX, oldStationaryY, 12, BLACK);
  }

  drawRadarGrid();
  redrawActiveDots();

  oldMovingActive = moving.active;
  oldStationaryActive = stationary.active;
  oldMovingX = moveX;
  oldMovingY = moveY;
  oldStationaryX = stillX;
  oldStationaryY = stillY;
}

void setup() {
  Serial.begin(115200);

  SPI.begin(TFT_SCK, TFT_MISO, TFT_MOSI, TFT_CS);
  tft.begin();

  // Rotation 3 is the flipped landscape orientation.
  // If the screen is upside down, change 3 to 1.
  tft.setRotation(3);

  drawBootScreen();

  radarSerial.begin(256000, SERIAL_8N1, RADAR_RX, RADAR_TX);
  bool connected = radar.begin(radarSerial);

  Serial.println(connected
      ? "LD2410C connected"
      : "LD2410C not detected; check UART wiring");

  // Five-second boot animation while continuing to read the radar.
  uint32_t start = millis();
  uint32_t lastProgress = 0;

  while (millis() - start < 5000) {
    radar.read();

    uint32_t elapsed = millis() - start;
    if (elapsed - lastProgress >= 70) {
      updateBootScreen(elapsed);
      lastProgress = elapsed;
    }

    delay(4);
  }

  drawMainScreen();
}

void loop() {
  radar.read();

  static uint32_t lastUpdate = 0;

  if (millis() - lastUpdate >= 100) {
    lastUpdate = millis();

    bool movingDetected =
        radar.presenceDetected() &&
        radar.movingTargetDetected() &&
        radar.movingTargetEnergy() >= MIN_MOVE_ENERGY;

    bool stationaryDetected =
        radar.presenceDetected() &&
        radar.stationaryTargetDetected() &&
        radar.stationaryTargetEnergy() >= MIN_STILL_ENERGY;

    moving.update(
        movingDetected,
        radar.movingTargetDistance(),
        radar.movingTargetEnergy()
    );

    stationary.update(
        stationaryDetected,
        radar.stationaryTargetDistance(),
        radar.stationaryTargetEnergy()
    );

    updateCard(moving.active, moving.distanceCm, moving.energy,
               43, AMBER, shownMovingCm, shownMovingEnergy);

    updateCard(stationary.active, stationary.distanceCm, stationary.energy,
               133, LIME, shownStationaryCm, shownStationaryEnergy);

    updateDots();
  }

  updateSweep();
}
