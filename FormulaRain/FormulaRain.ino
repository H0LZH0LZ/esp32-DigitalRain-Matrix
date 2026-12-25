// Formelregen – der Matrix-Effekt mit Formeln der Elektrotechnik, für das LILYGO T-Display-S3
// (ESP32-S3, 1,9"-Display 170x320).
//
//   formulas.h     die Formeln            config.h   Tempo, Helligkeit, Startwerte
//   rain.h/.cpp    Animation, Zeichnen    board.h    Pins
//
// BOOT: drehen
// KEY kurz: Pause/weiter · lang: Tempo
#include <Preferences.h>
#include <esp_random.h>
#include "lgfx_config.h"
#include "config.h"
#include "button.h"
#include "rain.h"

static LGFX        lcd;
static FormulaRain rain;
static Preferences prefs;
static Button      bootButton(board::BTN_BOOT);
static Button      keyButton(board::BTN_KEY);
static uint8_t     rotation;
static uint16_t*   frame = nullptr;   // ein Bild, RGB565 in der Bytefolge des Displays

static void rotate() {
  rotation = (rotation + 1) & 3;
  lcd.setRotation(rotation);
  rain.resize(lcd.width(), lcd.height());
  prefs.putUChar("rotation", rotation);
}

static void nextSpeed() {
  rain.setSpeed((rain.speed() + 1) % FormulaRain::SPEEDS);
  prefs.putUChar("speed", rain.speed());
}

void setup() {
  Serial.begin(115200);
  pinMode(board::LCD_POWER, OUTPUT);    // Display-Versorgung einschalten
  digitalWrite(board::LCD_POWER, HIGH);

  prefs.begin("formelregen");
  rotation = prefs.getUChar("rotation", DEFAULT_ROTATION) & 3;

  lcd.init();
  lcd.setRotation(rotation);
  lcd.fillScreen(0);
  lcd.setBrightness(LCD_BRIGHTNESS);

  // 110 KB im internen, DMA-fähigen RAM (PSRAM wird nicht gebraucht)
  frame = static_cast<uint16_t*>(heap_caps_malloc(size_t(lcd.width()) * lcd.height() * 2, MALLOC_CAP_DMA));
  if (!frame) Serial.println("FEHLER: kein Speicher fuer das Bild");

  rain.begin(lcd.width(), lcd.height(), esp_random(), true);
  rain.setSpeed(prefs.getUChar("speed", DEFAULT_SPEED));

  bootButton.begin();
  keyButton.begin();
  Serial.println("Formelregen");
}

void loop() {
  const uint32_t now = millis();

  if (bootButton.poll(now) != ButtonEvent::None) rotate();
  switch (keyButton.poll(now)) {
    case ButtonEvent::Short:    rain.setPaused(!rain.paused()); break;
    case ButtonEvent::Long:
    case ButtonEvent::VeryLong: nextSpeed(); break;
    default: break;
  }

  static uint32_t lastFrame = 0;
  if (!frame || now - lastFrame < FRAME_MS) { delay(1); return; }
  lastFrame = now;
  rain.update(now);
  rain.render(frame);
  lcd.pushImage(0, 0, lcd.width(), lcd.height(), reinterpret_cast<const lgfx::swap565_t*>(frame));

  // Bildrate alle 10 s auf der seriellen Konsole
  static uint32_t frames = 0, since = 0;
  frames++;
  if (now - since >= 10000) {
    Serial.printf("FPS: %.1f\n", frames * 1000.0f / (now - since));
    frames = 0;
    since  = now;
  }
}
