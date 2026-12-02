# Robot Car 4WD con Arduino Uno y ESP32-CAM

Proyecto de vehículo robótico 4WD basado en placa LAFVIN R3 (Arduino Uno) y módulo ESP32-CAM (OV3660), configurado para operar por Wi-Fi con video en tiempo real y modos autónomos por ultrasonido (sin seguidor de línea).

## Funciones implementadas

- **Control manual Wi-Fi + FPV:** Movimiento direccional (`F`, `B`, `L`, `R`, `S`) y transmisión de video MJPEG (`/stream` en el puerto `81`).
- **Inclinación motorizada de cámara:** Control vertical mediante servomotor SG90 en el pin `D10` (`H` / `G`).
- **Evasión de obstáculos:** Navegación autónoma con sensor ultrasónico HC-SR04 (`A`).
- **Seguimiento de objetos:** Mantenimiento de distancia con sensor ultrasónico HC-SR04 (`Z`).
- **LED Flash:** Encendido y apagado directo desde el ESP32-CAM (`W` / `w`).

> Nota: El modo seguidor de línea (`T`) se encuentra deshabilitado intencionalmente; los pines `D7`, `D8` y `D9` quedan disponibles.

## Estructura del repositorio

```text
robot-car-esp32cam/
├── Arduino_Car_Control/
│   └── Arduino_Car_Control.ino
├── ESP32Cam_Code_OV3660/
│   ├── ESP32Cam_Code_OV3660.ino
│   ├── app_httpd.cpp
│   └── Notes.txt
├── .gitignore
└── README.md
```

## Protocolo serie (ESP32-CAM → Arduino Uno)

El ESP32-CAM crea un punto de acceso Wi-Fi (`esp32cam-XXXX`, IP `192.168.4.1`), recibe comandos HTTP en `/state?cmd=X` (puerto `80`) y reenvía tramas `%X#` por `Serial2` a **115200 baudios** hacia los pines `D0 (RX)` / `D1 (TX)` del Arduino Uno.

| Comando HTTP | Trama enviada | Acción |
| :--- | :--- | :--- |
| `F` / `B` / `L` / `R` / `S` | `%F#`, `%B#`, `%L#`, `%R#`, `%S#` | Adelante, atrás, izquierda, derecha, detener |
| `H` / `G` | `%H#` / `%G#` | Subir / bajar cámara (servo en `D10`) |
| `A` | `%A#` | Activar evasión de obstáculos |
| `Z` | `%Z#` | Activar seguimiento de objetos |
| `T` | `%T#` | Detener (seguidor de línea deshabilitado) |
| `W` / `w` | *(Interno en ESP32-CAM)* | Encender / apagar LED flash |

## Instrucciones de carga

### 1. Arduino Uno / LAFVIN R3 (`Arduino_Car_Control`)
1. **Desconecta el cable del ESP32-CAM** en el puerto `P2` (`D0`/`D1`) antes de subir el código.
2. Abre `Arduino_Car_Control/Arduino_Car_Control.ino` en Arduino IDE.
3. Selecciona la placa **Arduino Uno** y el puerto COM correspondiente, y sube el sketch.
4. Reconecta el ESP32-CAM en `P2` con el carro apagado respetando el orden de pines (`VCC/5V`, `GND`, `RX`, `TX`).

### 2. ESP32-CAM OV3660 (`ESP32Cam_Code_OV3660`)
El módulo suele venir programado de fábrica con este firmware. Si necesitas volver a cargarlo:
1. Instala en el Gestor de Tarjetas el paquete **esp32 by Espressif Systems (v2.0.14)**.
2. Selecciona **Herramientas → Placa → esp32 → AI Thinker ESP32-CAM**.
3. Abre `ESP32Cam_Code_OV3660/ESP32Cam_Code_OV3660.ino` y súbelo al módulo.
