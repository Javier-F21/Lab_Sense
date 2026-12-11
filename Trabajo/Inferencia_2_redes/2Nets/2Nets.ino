#include <ArduinoBLE.h>
#include <Arduino_LSM9DS1.h>
#include <Reconoce_Superficie_inferencing.h>
#include <Reconoce_inclinacion_inferencing.h>

BLEService uartService("6E400001-B5A3-F393-E0A9-E50E24DCCA9E");
BLECharacteristic txChar("6E400003-B5A3-F393-E0A9-E50E24DCCA9E", BLENotify, 120);

#define NUM_AXES         6
#define WIN_SUP_SAMPLES  178 // 1500 ms a 119 Hz
#define WIN_INC_SAMPLES  357 // 3000 ms a 119 Hz
#define STEP_SUP_SAMPLES 24  // ~200 ms
#define STEP_INC_SAMPLES 60  // ~500 ms

const float ALPHA_SUP = 0.65f;
const float ALPHA_INC = 0.70f;

float smooth_sup[3] = { 0.0f };
float smooth_inc[3] = { 0.0f };
bool first_sup = true;
bool first_inc = true;

float buf_imu[WIN_INC_SAMPLES * NUM_AXES];
unsigned long sample_count = 0;

const char* last_sup_label = "iniciando";
float last_sup_conf = 0.0f;
unsigned long last_sup_ms = 0;

const char* last_inc_label = "iniciando";
float last_inc_conf = 0.0f;
unsigned long last_inc_ms = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 3000);

  if (!IMU.begin()) {
    Serial.println("Error IMU");
    while (1);
  }

  if (BLE.begin()) {
    BLE.setLocalName("BiciIA_Live");
    BLE.setDeviceName("BiciIA_Live");
    BLE.setAdvertisedService(uartService);
    uartService.addCharacteristic(txChar);
    BLE.addService(uartService);
    BLE.advertise();
  }

  Serial.println("Sistema Dual Bici listo");
}

void loop() {
  BLE.poll();

  if (IMU.accelerationAvailable() && IMU.gyroscopeAvailable()) {
    float ax, ay, az, gx, gy, gz;
    IMU.readAcceleration(ax, ay, az);
    IMU.readGyroscope(gx, gy, gz);

    ax *= 9.80665f;
    ay *= 9.80665f;
    az *= 9.80665f;

    memmove(buf_imu, buf_imu + NUM_AXES, (WIN_INC_SAMPLES - 1) * NUM_AXES * sizeof(float));
    int idx = (WIN_INC_SAMPLES - 1) * NUM_AXES;
    buf_imu[idx + 0] = ax;
    buf_imu[idx + 1] = ay;
    buf_imu[idx + 2] = az;
    buf_imu[idx + 3] = gx;
    buf_imu[idx + 4] = gy;
    buf_imu[idx + 5] = gz;

    sample_count++;
    bool updated = false;

    // 1. Inferencia de Superficie (últimos 1500 ms cada ~200 ms)
    if (sample_count >= WIN_SUP_SAMPLES && (sample_count % STEP_SUP_SAMPLES == 0)) {
      unsigned long t0 = millis();
      int offset = (WIN_INC_SAMPLES - WIN_SUP_SAMPLES) * NUM_AXES;
      signal_t sig;
      numpy::signal_from_buffer(buf_imu + offset, WIN_SUP_SAMPLES * NUM_AXES, &sig);
      ei_impulse_result_t res = { 0 };

      // Llama al modelo de superficie (ID de proyecto)
      if (run_classifier(&sig, &res, false) == EI_IMPULSE_OK) {
        float max_val = 0.0f;
        for (size_t i = 0; i < 3; i++) {
          float raw = res.classification[i].value;
          smooth_sup[i] = first_sup ? raw : (ALPHA_SUP * smooth_sup[i] + (1.0f - ALPHA_SUP) * raw);
          if (smooth_sup[i] > max_val) {
            max_val = smooth_sup[i];
            last_sup_label = res.classification[i].label;
          }
        }
        first_sup = false;
        last_sup_conf = max_val;
        last_sup_ms = millis() - t0;
        updated = true;
      }
    }

    // 2. Inferencia de Inclinación (3000 ms completos cada ~500 ms)
    if (sample_count >= WIN_INC_SAMPLES && (sample_count % STEP_INC_SAMPLES == 0)) {
      unsigned long t0 = millis();
      signal_t sig;
      numpy::signal_from_buffer(buf_imu, WIN_INC_SAMPLES * NUM_AXES, &sig);
      ei_impulse_result_t res = { 0 };

      // Si aquí da error de función duplicada, dime exactamente qué mensaje sale
      if (run_classifier(&sig, &res, false) == EI_IMPULSE_OK) {
        float max_val = 0.0f;
        for (size_t i = 0; i < 3; i++) {
          float raw = res.classification[i].value;
          smooth_inc[i] = first_inc ? raw : (ALPHA_INC * smooth_inc[i] + (1.0f - ALPHA_INC) * raw);
          if (smooth_inc[i] > max_val) {
            max_val = smooth_inc[i];
            last_inc_label = res.classification[i].label;
          }
        }
        first_inc = false;
        last_inc_conf = max_val;
        last_inc_ms = millis() - t0;
        updated = true;
      }
    }

    if (updated) {
      char output[110];
      snprintf(output, sizeof(output), "SUP: %s (%.0f%%, %lums) | INC: %s (%.0f%%, %lums)",
               last_sup_label, last_sup_conf * 100.0f, last_sup_ms,
               last_inc_label, last_inc_conf * 100.0f, last_inc_ms);
      Serial.println(output);
      if (BLE.connected()) {
        txChar.writeValue((uint8_t*)output, strlen(output));
      }
    }
  }
}