/*
  ============================================================
        ELECROW ESP32 MINER LCD 2.8"
              PIXEL CLOCK + TOUCH
  ============================================================

  FUNCIONES TACTILES:

  ┌──────────────────────────────────────┐
  │ SEGUNDOS ON/OFF     MODO NOCTURNO    │
  │                                      │
  │              12:35                   │
  │               47                     │
  │                                      │
  │ CAMBIAR COLOR       PIXEL FALL       │
  └──────────────────────────────────────┘

  TOUCH:
  Superior izquierda  = Segundos
  Superior derecha    = Modo nocturno
  Inferior izquierda  = Cambiar color
  Inferior derecha    = Animación

  TFT:
  TFT_eSPI

  TOUCH XPT2046:
  SCLK = 14
  MISO = 4
  MOSI = 13
  CS   = 33
  ============================================================
*/

#include <WiFi.h>
#include <time.h>
#include <SPI.h>
#include <TFT_eSPI.h>

// ============================================================
// WIFI
// ============================================================

const char* WIFI_SSID = "TU_WIFI";
const char* WIFI_PASSWORD = "TU_PASSWORD";

// ============================================================
// HORA COLOMBIA
// ============================================================

const long GMT_OFFSET_SEC = -5 * 3600;
const int DAYLIGHT_OFFSET_SEC = 0;

// ============================================================
// TFT
// ============================================================

TFT_eSPI tft = TFT_eSPI();

#define SCREEN_WIDTH  320
#define SCREEN_HEIGHT 240

// ============================================================
// BACKLIGHT
// ============================================================

#define TFT_BACKLIGHT 27

// ============================================================
// TOUCH XPT2046
// ============================================================

#define TOUCH_SCLK 14
#define TOUCH_MISO 4
#define TOUCH_MOSI 13
#define TOUCH_CS   33

#define CMD_X 0xD0
#define CMD_Y 0x90

SPIClass touchSPI(VSPI);

// ============================================================
// CALIBRACION TOUCH
//
// Si la pantalla responde invertida o desplazada,
// modifica estos valores.
// ============================================================

// Valores RAW aproximados.
// Se pueden ajustar posteriormente con el monitor serial.

#define TOUCH_X_MIN  200
#define TOUCH_X_MAX 3900

#define TOUCH_Y_MIN  200
#define TOUCH_Y_MAX 3900

// ============================================================
// MATRIZ PIXEL CLOCK
// ============================================================

const uint8_t DIGITS[10][5] = {

  {
    0b111,
    0b101,
    0b101,
    0b101,
    0b111
  },

  {
    0b010,
    0b110,
    0b010,
    0b010,
    0b111
  },

  {
    0b111,
    0b001,
    0b111,
    0b100,
    0b111
  },

  {
    0b111,
    0b001,
    0b111,
    0b001,
    0b111
  },

  {
    0b101,
    0b101,
    0b111,
    0b001,
    0b001
  },

  {
    0b111,
    0b100,
    0b111,
    0b001,
    0b111
  },

  {
    0b111,
    0b100,
    0b111,
    0b101,
    0b111
  },

  {
    0b111,
    0b001,
    0b010,
    0b010,
    0b010
  },

  {
    0b111,
    0b101,
    0b111,
    0b101,
    0b111
  },

  {
    0b111,
    0b101,
    0b111,
    0b001,
    0b111
  }
};

// ============================================================
// CONFIGURACION PIXELES
// ============================================================

#define PIXEL_SIZE 20
#define PIXEL_GAP 4

#define DIGIT_WIDTH \
  ((PIXEL_SIZE * 3) + (PIXEL_GAP * 2))

#define DIGIT_HEIGHT \
  ((PIXEL_SIZE * 5) + (PIXEL_GAP * 4))

// ============================================================
// COLORES
// ============================================================

uint16_t backgroundColor = TFT_BLACK;

uint16_t pixelColor = TFT_CYAN;

uint16_t inactiveColor = TFT_DARKGREY;

uint16_t textColor = TFT_WHITE;

// ============================================================
// PALETA
// ============================================================

const uint16_t COLORS[] = {

  TFT_CYAN,
  TFT_GREEN,
  TFT_YELLOW,
  TFT_MAGENTA,
  TFT_ORANGE,
  TFT_WHITE

};

#define NUM_COLORS 6

int currentStyle = 0;

// ============================================================
// ESTADOS
// ============================================================

bool showSeconds = false;

bool nightMode = false;

// ============================================================
// HORA
// ============================================================

int currentHour = 0;

int currentMinute = 0;

int currentSecond = 0;

int lastMinute = -1;

int lastSecond = -1;

// ============================================================
// TOUCH
// ============================================================

unsigned long lastTouchTime = 0;

#define TOUCH_DELAY 600

// ============================================================
// BRILLO
// ============================================================

#define NORMAL_BRIGHTNESS 255

#define NIGHT_BRIGHTNESS 35

// ============================================================
// LEER TOUCH RAW
// ============================================================

uint16_t readTouch(uint8_t command) {

  digitalWrite(
    TOUCH_CS,
    LOW
  );

  delayMicroseconds(10);

  touchSPI.transfer(
    command
  );

  uint16_t value =
    touchSPI.transfer16(
      0x0000
    );

  digitalWrite(
    TOUCH_CS,
    HIGH
  );

  value >>= 3;

  return value & 0x0FFF;
}

// ============================================================
// LEER TOUCH Y CONVERTIR
// ============================================================

bool getTouchCoordinates(
  uint16_t &x,
  uint16_t &y
) {

  uint16_t rawX =
    readTouch(
      CMD_X
    );

  uint16_t rawY =
    readTouch(
      CMD_Y
    );

  // Valores fuera de rango
  // normalmente indican que
  // no se esta tocando.

  if (
    rawX < 100 ||
    rawX > 4090 ||
    rawY < 100 ||
    rawY > 4090
  ) {

    return false;
  }

  // Convertir RAW X a pantalla

  x = map(
    rawX,
    TOUCH_X_MIN,
    TOUCH_X_MAX,
    0,
    SCREEN_WIDTH - 1
  );

  y = map(
    rawY,
    TOUCH_Y_MIN,
    TOUCH_Y_MAX,
    0,
    SCREEN_HEIGHT - 1
  );

  x = constrain(
    x,
    0,
    SCREEN_WIDTH - 1
  );

  y = constrain(
    y,
    0,
    SCREEN_HEIGHT - 1
  );

  return true;
}

// ============================================================
// DIBUJAR PIXEL
// ============================================================

void drawPixelBlock(
  int x,
  int y,
  bool active,
  uint16_t color
) {

  if (active) {

    tft.fillRoundRect(
      x,
      y,
      PIXEL_SIZE,
      PIXEL_SIZE,
      4,
      color
    );

  } else {

    tft.drawRoundRect(
      x,
      y,
      PIXEL_SIZE,
      PIXEL_SIZE,
      4,
      inactiveColor
    );
  }
}

// ============================================================
// DIBUJAR DIGITO
// ============================================================

void drawDigit(
  int digit,
  int x,
  int y,
  uint16_t color
) {

  if (
    digit < 0 ||
    digit > 9
  ) {

    return;
  }

  for (
    int row = 0;
    row < 5;
    row++
  ) {

    for (
      int col = 0;
      col < 3;
      col++
    ) {

      bool active =
        (
          DIGITS[digit][row]
          >>
          (2 - col)
        ) & 1;

      int pixelX =
        x +
        col *
        (
          PIXEL_SIZE +
          PIXEL_GAP
        );

      int pixelY =
        y +
        row *
        (
          PIXEL_SIZE +
          PIXEL_GAP
        );

      drawPixelBlock(
        pixelX,
        pixelY,
        active,
        color
      );
    }
  }
}

// ============================================================
// COLON
// ============================================================

void drawColon(
  int x,
  int y,
  uint16_t color
) {

  tft.fillRoundRect(
    x,
    y + 20,
    PIXEL_SIZE,
    PIXEL_SIZE,
    4,
    color
  );

  tft.fillRoundRect(
    x,
    y + 60,
    PIXEL_SIZE,
    PIXEL_SIZE,
    4,
    color
  );
}

// ============================================================
// POSICION RELOJ
// ============================================================

void calculateClockPosition(
  int &x,
  int &y
) {

  int spacing = 8;

  int colonWidth =
    PIXEL_SIZE;

  int totalWidth =
    (DIGIT_WIDTH * 4) +
    (spacing * 5) +
    colonWidth;

  x =
    (
      SCREEN_WIDTH -
      totalWidth
    ) / 2;

  y =
    (
      SCREEN_HEIGHT -
      DIGIT_HEIGHT
    ) / 2;

  y -= 10;
}

// ============================================================
// FECHA
// ============================================================

void drawDate() {

  struct tm timeinfo;

  if (
    !getLocalTime(
      &timeinfo
    )
  ) {

    return;
  }

  char dateBuffer[40];

  strftime(
    dateBuffer,
    sizeof(dateBuffer),
    "%d/%m/%Y",
    &timeinfo
  );

  tft.setTextColor(
    textColor,
    backgroundColor
  );

  tft.setTextDatum(
    MC_DATUM
  );

  tft.drawString(
    dateBuffer,
    SCREEN_WIDTH / 2,
    225,
    2
  );
}

// ============================================================
// WIFI
// ============================================================

void drawWiFiStatus() {

  tft.setTextDatum(
    TL_DATUM
  );

  tft.setTextColor(
    textColor,
    backgroundColor
  );

  if (
    WiFi.status() ==
    WL_CONNECTED
  ) {

    tft.drawString(
      "WIFI",
      5,
      5,
      1
    );

  } else {

    tft.drawString(
      "OFFLINE",
      5,
      5,
      1
    );
  }
}

// ============================================================
// INDICADOR DE SEGUNDOS
// ============================================================

void drawSeconds() {

  // Limpiar zona

  tft.fillRect(
    135,
    190,
    50,
    25,
    backgroundColor
  );

  if (
    !showSeconds
  ) {

    return;
  }

  char buffer[5];

  sprintf(
    buffer,
    "%02d",
    currentSecond
  );

  tft.setTextDatum(
    MC_DATUM
  );

  tft.setTextColor(
    pixelColor,
    backgroundColor
  );

  tft.drawString(
    buffer,
    SCREEN_WIDTH / 2,
    202,
    2
  );
}

// ============================================================
// DIBUJAR RELOJ
// ============================================================

void drawClock(
  int hour,
  int minute
) {

  tft.fillScreen(
    backgroundColor
  );

  int startX;

  int startY;

  calculateClockPosition(
    startX,
    startY
  );

  int h1 =
    hour / 10;

  int h2 =
    hour % 10;

  int m1 =
    minute / 10;

  int m2 =
    minute % 10;

  int spacing = 8;

  drawDigit(
    h1,
    startX,
    startY,
    pixelColor
  );

  drawDigit(
    h2,
    startX +
    DIGIT_WIDTH +
    spacing,
    startY,
    pixelColor
  );

  int colonX =
    startX +
    (DIGIT_WIDTH * 2) +
    (spacing * 2);

  drawColon(
    colonX,
    startY,
    pixelColor
  );

  int minuteX =
    colonX +
    PIXEL_SIZE +
    spacing;

  drawDigit(
    m1,
    minuteX,
    startY,
    pixelColor
  );

  drawDigit(
    m2,
    minuteX +
    DIGIT_WIDTH +
    spacing,
    startY,
    pixelColor
  );

  drawDate();

  drawWiFiStatus();

  drawSeconds();
}

// ============================================================
// CAMBIAR COLOR
// ============================================================

void changeColor() {

  currentStyle++;

  if (
    currentStyle >=
    NUM_COLORS
  ) {

    currentStyle = 0;
  }

  if (
    !nightMode
  ) {

    pixelColor =
      COLORS[
        currentStyle
      ];
  }

  Serial.print(
    "Color cambiado: "
  );

  Serial.println(
    currentStyle
  );

  drawClock(
    currentHour,
    currentMinute
  );
}

// ============================================================
// MODO NOCHE
// ============================================================

void toggleNightMode() {

  nightMode =
    !nightMode;

  if (
    nightMode
  ) {

    pixelColor =
      TFT_DARKGREY;

    analogWrite(
      TFT_BACKLIGHT,
      NIGHT_BRIGHTNESS
    );

    Serial.println(
      "MODO NOCTURNO: ON"
    );

  } else {

    pixelColor =
      COLORS[
        currentStyle
      ];

    analogWrite(
      TFT_BACKLIGHT,
      NORMAL_BRIGHTNESS
    );

    Serial.println(
      "MODO NOCTURNO: OFF"
    );
  }

  drawClock(
    currentHour,
    currentMinute
  );
}

// ============================================================
// MOSTRAR / OCULTAR SEGUNDOS
// ============================================================

void toggleSeconds() {

  showSeconds =
    !showSeconds;

  Serial.print(
    "SEGUNDOS: "
  );

  if (
    showSeconds
  ) {

    Serial.println(
      "ON"
    );

  } else {

    Serial.println(
      "OFF"
    );
  }

  drawSeconds();
}

// ============================================================
// ANIMACION CAIDA DE PIXELES
// ============================================================

void pixelFallAnimation() {

  Serial.println(
    "Iniciando animacion..."
  );

  int startX;

  int startY;

  calculateClockPosition(
    startX,
    startY
  );

  // Crear pequeñas posiciones
  // aleatorias para los bloques.

  for (
    int step = 0;
    step < 12;
    step++
  ) {

    // Redibujar fondo

    tft.fillScreen(
      backgroundColor
    );

    // Dibujar bloques cayendo

    for (
      int i = 0;
      i < 25;
      i++
    ) {

      int x =
        random(
          20,
          300
        );

      int y =
        startY +
        random(
          0,
          100
        ) +
        step * 10;

      if (
        y < SCREEN_HEIGHT
      ) {

        tft.fillRoundRect(
          x,
          y,
          PIXEL_SIZE,
          PIXEL_SIZE,
          4,
          pixelColor
        );
      }
    }

    delay(50);
  }

  // Recuperar hora actual

  struct tm timeinfo;

  if (
    getLocalTime(
      &timeinfo
    )
  ) {

    currentHour =
      timeinfo.tm_hour;

    currentMinute =
      timeinfo.tm_min;

    currentSecond =
      timeinfo.tm_sec;
  }

  drawClock(
    currentHour,
    currentMinute
  );

  Serial.println(
    "Animacion terminada."
  );
}

// ============================================================
// TOUCH
// ============================================================

void checkTouch() {

  if (
    millis() -
    lastTouchTime <
    TOUCH_DELAY
  ) {

    return;
  }

  uint16_t x;

  uint16_t y;

  if (
    getTouchCoordinates(
      x,
      y
    )
  ) {

    lastTouchTime =
      millis();

    Serial.print(
      "TOUCH X: "
    );

    Serial.print(
      x
    );

    Serial.print(
      " Y: "
    );

    Serial.println(
      y
    );

    // ======================================================
    // SUPERIOR IZQUIERDA
    // SEGUNDOS
    // ======================================================

    if (
      x <
      SCREEN_WIDTH / 2
      &&
      y <
      SCREEN_HEIGHT / 2
    ) {

      toggleSeconds();
    }

    // ======================================================
    // SUPERIOR DERECHA
    // MODO NOCHE
    // ======================================================

    else if (
      x >=
      SCREEN_WIDTH / 2
      &&
      y <
      SCREEN_HEIGHT / 2
    ) {

      toggleNightMode();
    }

    // ======================================================
    // INFERIOR IZQUIERDA
    // CAMBIAR COLOR
    // ======================================================

    else if (
      x <
      SCREEN_WIDTH / 2
      &&
      y >=
      SCREEN_HEIGHT / 2
    ) {

      changeColor();
    }

    // ======================================================
    // INFERIOR DERECHA
    // ANIMACION
    // ======================================================

    else {

      pixelFallAnimation();
    }
  }
}

// ============================================================
// ANIMACION DE INICIO
// ============================================================

void startupAnimation() {

  tft.fillScreen(
    TFT_BLACK
  );

  tft.setTextDatum(
    MC_DATUM
  );

  tft.setTextColor(
    TFT_CYAN,
    TFT_BLACK
  );

  tft.drawString(
    "PIXEL CLOCK",
    SCREEN_WIDTH / 2,
    100,
    4
  );

  tft.setTextColor(
    TFT_WHITE,
    TFT_BLACK
  );

  tft.drawString(
    "ELECROW ESP32",
    SCREEN_WIDTH / 2,
    140,
    2
  );

  delay(1500);

  for (
    int i = 0;
    i < 20;
    i++
  ) {

    int x =
      random(
        20,
        300
      );

    int y =
      random(
        20,
        200
      );

    tft.fillRect(
      x,
      y,
      8,
      8,
      pixelColor
    );

    delay(50);
  }

  delay(500);

  tft.fillScreen(
    TFT_BLACK
  );
}

// ============================================================
// WIFI
// ============================================================

void connectWiFi() {

  Serial.println();

  Serial.println(
    "================================"
  );

  Serial.println(
    "PIXEL CLOCK"
  );

  Serial.println(
    "Conectando WiFi..."
  );

  WiFi.mode(
    WIFI_STA
  );

  WiFi.begin(
    WIFI_SSID,
    WIFI_PASSWORD
  );

  int attempts = 0;

  while (
    WiFi.status() !=
    WL_CONNECTED
    &&
    attempts < 30
  ) {

    delay(500);

    Serial.print(
      "."
    );

    attempts++;
  }

  Serial.println();

  if (
    WiFi.status() ==
    WL_CONNECTED
  ) {

    Serial.println(
      "WiFi conectado!"
    );

    Serial.print(
      "IP: "
    );

    Serial.println(
      WiFi.localIP()
    );

  } else {

    Serial.println(
      "No se pudo conectar."
    );
  }

  Serial.println(
    "================================"
  );
}

// ============================================================
// NTP
// ============================================================

void configureNTP() {

  Serial.println(
    "Configurando NTP..."
  );

  configTime(
    GMT_OFFSET_SEC,
    DAYLIGHT_OFFSET_SEC,
    "pool.ntp.org",
    "time.nist.gov",
    "time.google.com"
  );

  struct tm timeinfo;

  int attempts = 0;

  while (
    !getLocalTime(
      &timeinfo
    )
    &&
    attempts < 20
  ) {

    Serial.print(
      "."
    );

    delay(500);

    attempts++;
  }

  Serial.println();

  if (
    attempts < 20
  ) {

    Serial.println(
      "Hora sincronizada!"
    );

  } else {

    Serial.println(
      "No se pudo sincronizar."
    );
  }
}

// ============================================================
// SETUP
// ============================================================

void setup() {

  Serial.begin(
    115200
  );

  delay(1000);

  Serial.println();

  Serial.println(
    "Iniciando Pixel Clock..."
  );

  // ========================================================
  // TFT
  // ========================================================

  tft.init();

  tft.setRotation(
    1
  );

  // ========================================================
  // BACKLIGHT
  // ========================================================

  pinMode(
    TFT_BACKLIGHT,
    OUTPUT
  );

  analogWrite(
    TFT_BACKLIGHT,
    NORMAL_BRIGHTNESS
  );

  // ========================================================
  // TOUCH SPI
  // ========================================================

  pinMode(
    TOUCH_CS,
    OUTPUT
  );

  digitalWrite(
    TOUCH_CS,
    HIGH
  );

  touchSPI.begin(
    TOUCH_SCLK,
    TOUCH_MISO,
    TOUCH_MOSI,
    TOUCH_CS
  );

  Serial.println(
    "Touch SPI inicializado."
  );

  // ========================================================
  // COLOR
  // ========================================================

  pixelColor =
    TFT_CYAN;

  backgroundColor =
    TFT_BLACK;

  // ========================================================
  // RANDOM
  // ========================================================

  randomSeed(
    analogRead(
      0
    )
  );

  // ========================================================
  // ANIMACION
  // ========================================================

  startupAnimation();

  // ========================================================
  // WIFI
  // ========================================================

  connectWiFi();

  // ========================================================
  // NTP
  // ========================================================

  if (
    WiFi.status() ==
    WL_CONNECTED
  ) {

    configureNTP();

  } else {

    Serial.println(
      "Modo offline."
    );
  }

  // ========================================================
  // HORA INICIAL
  // ========================================================

  struct tm timeinfo;

  if (
    getLocalTime(
      &timeinfo
    )
  ) {

    currentHour =
      timeinfo.tm_hour;

    currentMinute =
      timeinfo.tm_min;

    currentSecond =
      timeinfo.tm_sec;

    lastMinute =
      currentMinute;

    lastSecond =
      currentSecond;

  } else {

    currentHour =
      12;

    currentMinute =
      0;

    currentSecond =
      0;

    lastMinute =
      0;

    lastSecond =
      0;
  }

  // ========================================================
  // MOSTRAR RELOJ
  // ========================================================

  drawClock(
    currentHour,
    currentMinute
  );

  Serial.println();

  Serial.println(
    "PIXEL CLOCK INICIADO"
  );

  Serial.println(
    "Touch zones:"
  );

  Serial.println(
    "Superior izquierda = Segundos"
  );

  Serial.println(
    "Superior derecha = Modo noche"
  );

  Serial.println(
    "Inferior izquierda = Color"
  );

  Serial.println(
    "Inferior derecha = Animacion"
  );
}

// ============================================================
// LOOP
// ============================================================

void loop() {

  // ========================================================
  // TOUCH
  // ========================================================

  checkTouch();

  // ========================================================
  // HORA
  // ========================================================

  struct tm timeinfo;

  if (
    getLocalTime(
      &timeinfo
    )
  ) {

    currentHour =
      timeinfo.tm_hour;

    currentMinute =
      timeinfo.tm_min;

    currentSecond =
      timeinfo.tm_sec;

    // ======================================================
    // CAMBIO DE MINUTO
    // Redibuja el reloj completo
    // ======================================================

    if (
      currentMinute !=
      lastMinute
    ) {

      lastMinute =
        currentMinute;

      drawClock(
        currentHour,
        currentMinute
      );
    }

    // ======================================================
    // CAMBIO DE SEGUNDO
    // Solo actualiza segundos
    // ======================================================

    if (
      currentSecond !=
      lastSecond
    ) {

      lastSecond =
        currentSecond;

      if (
        showSeconds
      ) {

        drawSeconds();
      }
    }
  }

  delay(50);
}
