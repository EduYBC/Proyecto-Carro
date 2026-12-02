#include <Servo.h>

// ===== Pines de la Shield LAFVIN 4WD =====
const int PIN_DIR_A = 2;   // Direccion motores izquierdos
const int PIN_PWM_A = 5;   // Velocidad motores izquierdos
const int PIN_DIR_B = 4;   // Direccion motores derechos
const int PIN_PWM_B = 6;   // Velocidad motores derechos

const int PIN_TRIG  = 12;  // Ultrasonico HC-SR04 (Puerto P1)
const int PIN_ECHO  = 13;
const int PIN_SERVO = 10;  // Servo de camara (Puerto P4)

// ===== Parametros ajustables =====
const int VELOCIDAD_MANUAL    = 180; // 0 a 255
const int VELOCIDAD_GIRO      = 150;
const int VELOCIDAD_AUTO      = 130;
const int DISTANCIA_OBSTACULO = 22;  // cm para evadir

const int SERVO_MIN = 30;
const int SERVO_MAX = 150;
int anguloServo = 90;

// 0 = Manual, 1 = Evasion (%A#), 2 = Seguimiento (%Z#)
int modoAutonomo = 0;
String tramaSerie = "";

Servo servoCamara;

// ===== Movimiento =====
void Move_Forward(int velocidad) {
  digitalWrite(PIN_DIR_A, HIGH);
  analogWrite(PIN_PWM_A, velocidad);
  digitalWrite(PIN_DIR_B, LOW);
  analogWrite(PIN_PWM_B, velocidad);
}

void Move_Backward(int velocidad) {
  digitalWrite(PIN_DIR_A, LOW);
  analogWrite(PIN_PWM_A, velocidad);
  digitalWrite(PIN_DIR_B, HIGH);
  analogWrite(PIN_PWM_B, velocidad);
}

void Rotate_Left(int velocidad) {
  digitalWrite(PIN_DIR_A, LOW);
  analogWrite(PIN_PWM_A, velocidad);
  digitalWrite(PIN_DIR_B, LOW);
  analogWrite(PIN_PWM_B, velocidad);
}

void Rotate_Right(int velocidad) {
  digitalWrite(PIN_DIR_A, HIGH);
  analogWrite(PIN_PWM_A, velocidad);
  digitalWrite(PIN_DIR_B, HIGH);
  analogWrite(PIN_PWM_B, velocidad);
}

void STOP() {
  digitalWrite(PIN_DIR_A, LOW);
  analogWrite(PIN_PWM_A, 0);
  digitalWrite(PIN_DIR_B, HIGH);
  analogWrite(PIN_PWM_B, 0);
}

// ===== Ultrasonico (cm) =====
float medirDistancia() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  long duracion = pulseIn(PIN_ECHO, HIGH, 25000);
  if (duracion == 0) return 400.0;
  return duracion / 58.0;
}

// ===== Modo 1: Evasion de obstaculos (%A#) =====
void ejecutarEvasion() {
  float distancia = medirDistancia();

  if (distancia > 0 && distancia <= DISTANCIA_OBSTACULO) {
    STOP();
    delay(120);
    Move_Backward(VELOCIDAD_AUTO);
    delay(250);
    Rotate_Right(VELOCIDAD_GIRO);
    delay(350);
    STOP();
  } else {
    Move_Forward(VELOCIDAD_AUTO);
  }
  delay(40);
}

// ===== Modo 2: Seguimiento de objetos (%Z#) =====
void ejecutarSeguimiento() {
  float distancia = medirDistancia();

  if (distancia > 0 && distancia <= 10) {
    Move_Backward(VELOCIDAD_AUTO);
  } else if (distancia > 10 && distancia <= 20) {
    STOP();
  } else if (distancia > 20 && distancia <= 45) {
    Move_Forward(VELOCIDAD_AUTO);
  } else {
    STOP();
  }
  delay(40);
}

// ===== Procesar trama %X# enviada por ESP32-CAM =====
void procesarComando(char cmd) {
  switch (cmd) {
    case 'F':
      modoAutonomo = 0;
      Move_Forward(VELOCIDAD_MANUAL);
      break;

    case 'B':
      modoAutonomo = 0;
      Move_Backward(VELOCIDAD_MANUAL);
      break;

    case 'L':
      modoAutonomo = 0;
      Rotate_Left(VELOCIDAD_GIRO);
      break;

    case 'R':
      modoAutonomo = 0;
      Rotate_Right(VELOCIDAD_GIRO);
      break;

    case 'S':
      modoAutonomo = 0;
      STOP();
      break;

    case 'H': // Subir camara (si va al reves, cambia +4 por -4)
      anguloServo = constrain(anguloServo + 4, SERVO_MIN, SERVO_MAX);
      servoCamara.write(anguloServo);
      break;

    case 'G': // Bajar camara (si va al reves, cambia -4 por +4)
      anguloServo = constrain(anguloServo - 4, SERVO_MIN, SERVO_MAX);
      servoCamara.write(anguloServo);
      break;

    case 'A': // Evasion de obstaculos
      modoAutonomo = 1;
      break;

    case 'Z': // Seguimiento de objetos
      modoAutonomo = 2;
      break;

    case 'T': // Seguidor de linea deshabilitado
      modoAutonomo = 0;
      STOP();
      break;

    default:
      break;
  }
}

void leerSerieESP32() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();

    if (c == '%') {
      tramaSerie = "%";
    } else if (tramaSerie.length() > 0) {
      tramaSerie += c;
      if (c == '#') {
        if (tramaSerie.length() >= 3) {
          procesarComando(tramaSerie.charAt(1));
        }
        tramaSerie = "";
      } else if (tramaSerie.length() > 10) {
        tramaSerie = "";
      }
    }
  }
}

void setup() {
  // Sincronizado con Serial2.begin(115200, ...) en ESP32Cam_Code_OV3660.ino
  Serial.begin(115200);

  pinMode(PIN_DIR_A, OUTPUT);
  pinMode(PIN_PWM_A, OUTPUT);
  pinMode(PIN_DIR_B, OUTPUT);
  pinMode(PIN_PWM_B, OUTPUT);

  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);

  servoCamara.attach(PIN_SERVO);
  servoCamara.write(anguloServo);

  STOP();
}

void loop() {
  leerSerieESP32();

  if (modoAutonomo == 1) {
    ejecutarEvasion();
  } else if (modoAutonomo == 2) {
    ejecutarSeguimiento();
  }
}
