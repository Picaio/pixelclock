# 🕒 Elecrow ESP32 Miner LCD 2.8" - Pixel Clock Interactivo

Proyecto de un reloj digital estilo **Pixel Clock** desarrollado para la placa **Elecrow ESP32 Miner LCD de 2.8 pulgadas**.

El proyecto utiliza la pantalla TFT integrada para mostrar la hora mediante una matriz de píxeles y aprovecha la pantalla táctil para controlar diferentes funciones del sistema.

El reloj se sincroniza automáticamente mediante **WiFi y NTP**, permitiendo mantener la hora actualizada sin necesidad de utilizar un módulo RTC externo.

---

## 📺 Vista general

Este proyecto convierte el ESP32 Miner LCD en un reloj digital interactivo con una estética inspirada en pantallas de píxeles.

El sistema incluye:

- 🕒 Reloj digital estilo Pixel Clock.
- 🌐 Sincronización automática de hora mediante WiFi.
- ⏱️ Servidores NTP para obtener la hora actual.
- 📅 Visualización de fecha.
- 📶 Indicador de conexión WiFi.
- 🎨 Cambio de color mediante pantalla táctil.
- ✨ Animación de caída de píxeles.
- 🔢 Contador de segundos opcional.
- 🌙 Modo nocturno.
- 👆 Control mediante pantalla táctil XPT2046.
- 🎬 Animación de inicio.
- 💡 Retroiluminación de la pantalla.

---

## 🖥️ Hardware

### Elecrow ESP32 Miner LCD 2.8"

El proyecto fue desarrollado utilizando la placa:

**Elecrow ESP32 Miner LCD - 2.8 inch**

Características principales utilizadas:

- ESP32
- Pantalla TFT de 2.8 pulgadas
- Resolución de 320 × 240 píxeles
- Controlador gráfico ILI9341
- Pantalla táctil resistiva XPT2046
- Comunicación SPI

---

## 🔌 Conexiones

### Pantalla TFT

La configuración utilizada para la pantalla TFT mediante `TFT_eSPI` es:

| Función | GPIO |
|---|---:|
| TFT_MISO | GPIO 33 |
| TFT_MOSI | GPIO 13 |
| TFT_SCLK | GPIO 14 |
| TFT_CS | GPIO 15 |
| TFT_DC | GPIO 2 |
| TFT_RST | -1 |
| TFT_BL | GPIO 27 |

### Pantalla táctil XPT2046

Para el controlador táctil se utiliza una comunicación SPI directa:

| Función | GPIO |
|---|---:|
| TOUCH_SCLK | GPIO 14 |
| TOUCH_MISO | GPIO 4 |
| TOUCH_MOSI | GPIO 13 |
| TOUCH_CS | GPIO 33 |

> **Nota:** La configuración del touch se realiza directamente mediante SPI y no mediante la función `getTouch()` de `TFT_eSPI`.

Esta implementación se realizó debido a que la lectura directa del controlador XPT2046 permitió obtener un funcionamiento más estable con esta placa.

---

# 🧰 Requisitos

## Software

- Arduino IDE
- ESP32 Arduino Core
- Librería `TFT_eSPI`

Se recomienda utilizar una versión de ESP32 compatible con la configuración de la librería `TFT_eSPI` incluida en el proyecto.

---

## 📚 Librerías

El proyecto utiliza:

```cpp
#include <WiFi.h>
#include <time.h>
#include <SPI.h>
#include <TFT_eSPI.h>
