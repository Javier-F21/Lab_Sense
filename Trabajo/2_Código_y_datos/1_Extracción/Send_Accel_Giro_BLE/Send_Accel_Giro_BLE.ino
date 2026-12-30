#include <ArduinoBLE.h>
#include <Arduino_LSM9DS1.h>

// Servicio Nordic UART (NUS) estándar para Web Bluetooth / Apps BLE
BLEService uartService("6E400001-B5A3-F393-E0A9-E50E24DCCA9E");
BLECharacteristic rxChar("6E400002-B5A3-F393-E0A9-E50E24DCCA9E", BLEWrite | BLEWriteWithoutResponse, 20);
BLECharacteristic txChar("6E400003-B5A3-F393-E0A9-E50E24DCCA9E", BLENotify, 240);

bool isRecording = false;
unsigned long startTime = 0;

// Buffer para agrupar 5 muestras (5 * 24 bytes = 120 bytes por paquete BLE)
struct Sample {
  uint32_t t;
  float ax, ay, az;
  float gx, gy, gz;
} __attribute__((packed));

Sample buffer[5];
int sampleIdx = 0;

void setLED(bool r, bool g, bool b) {
  digitalWrite(LEDR, r ? LOW : HIGH);
  digitalWrite(LEDG, g ? LOW : HIGH);
  digitalWrite(LEDB, b ? LOW : HIGH);
}

void setup() {
  pinMode(LEDR, OUTPUT);
  pinMode(LEDG, OUTPUT);
  pinMode(LEDB, OUTPUT);
  setLED(true, false, false); // Rojo: iniciando

  if (!IMU.begin()) {
    while (1) { setLED(true, false, false); delay(200); setLED(false, false, false); delay(200); }
  }

  if (!BLE.begin()) {
    while (1);
  }

  BLE.setLocalName("BiciIMU_Rev1");
  BLE.setDeviceName("BiciIMU_Rev1");
  BLE.setAdvertisedService(uartService);
  uartService.addCharacteristic(rxChar);
  uartService.addCharacteristic(txChar);
  BLE.addService(uartService);


  // NUEVA LÍNEA: Fuerza conexión BLE rápida (7.5 ms - 15 ms) para evitar pérdida de paquetes
  BLE.setConnectionInterval(0x0006, 0x000C);
  
  BLE.advertise();

  setLED(false, false, true); // Azul: listo y esperando conexión
}

void loop() {
  BLEDevice central = BLE.central();

  if (central) {
    while (central.connected()) {
      // Comprobar comandos desde el móvil ('1' = iniciar grabación, '0' = parar)
      if (rxChar.written()) {
        uint8_t cmd = rxChar.value()[0];
        if (cmd == '1') {
          isRecording = true;
          startTime = millis();
          sampleIdx = 0;
          setLED(false, true, false); // Verde: grabando
        } else if (cmd == '0') {
          isRecording = false;
          setLED(false, false, true); // Azul: en pausa
        }
      }

      // Leer IMU a 119 Hz cuando hay datos nuevos disponibles
      if (isRecording && IMU.accelerationAvailable() && IMU.gyroscopeAvailable()) {
        float ax, ay, az, gx, gy, gz;
        IMU.readAcceleration(ax, ay, az);
        IMU.readGyroscope(gx, gy, gz);

        buffer[sampleIdx].t = millis() - startTime;
        // Convertir aceleración de g a m/s^2 (9.80665) para Edge Impulse
        buffer[sampleIdx].ax = ax * 9.80665f;
        buffer[sampleIdx].ay = ay * 9.80665f;
        buffer[sampleIdx].az = az * 9.80665f;
        buffer[sampleIdx].gx = gx;
        buffer[sampleIdx].gy = gy;
        buffer[sampleIdx].gz = gz;
        sampleIdx++;

        if (sampleIdx >= 5) {
          txChar.writeValue((uint8_t*)buffer, sizeof(buffer));
          sampleIdx = 0;
        }
      }
    }
    // Si se desconecta, detener grabación
    isRecording = false;
    setLED(false, false, true);
  }
}