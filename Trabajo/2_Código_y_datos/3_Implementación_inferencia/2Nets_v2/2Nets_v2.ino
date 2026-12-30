#define EIDSP_QUANTIZE_FILTERBANK 1
#include <ArduinoBLE.h>
#include <Arduino_LSM9DS1.h>
#include <Reconoce_Superficie_inferencing.h>

// ================= CONFIGURACIÓN BLUETOOTH (NORDIC UART) =================
BLEService uartService("6E400001-B5A3-F393-E0A9-E50E24DCCA9E");
BLECharacteristic rxChar("6E400002-B5A3-F393-E0A9-E50E24DCCA9E", BLEWrite | BLEWriteWithoutResponse, 20);
// 32 bytes para enviar los 6 porcentajes completos sin truncar
BLECharacteristic txChar("6E400003-B5A3-F393-E0A9-E50E24DCCA9E", BLENotify, 32);

// ================= CONFIGURACIÓN DE VENTANAS Y MUESTREO =================
#define SAMPLE_RATE_HZ      119
#define SAMPLE_PERIOD_US    (1000000UL / SAMPLE_RATE_HZ) // ~8403 us
#define NUM_AXES            6

// Ventanas exactas de los modelos
#define WIN_SUP_SAMPLES     178   // 1.5 s @ 119 Hz (Superficie: impulse_handle_1184722_4)
#define WIN_INC_SAMPLES     238   // 2.0 s @ 119 Hz (Inclinación: impulse_handle_1184771_2)

// Frecuencia de inferencia (paso deslizante)
#define STEP_SUP_SAMPLES    60    // Inferencia de superficie cada ~0.5 s
#define STEP_INC_SAMPLES    119   // Inferencia de inclinación cada ~1.0 s

// ================= CALIBRACIÓN DE MONTAJE (PITCH) =================
// Ángulo pitch de referencia de la bici original en llano (-21.70°)
static const float THETA_ORIG_RAD = -0.378759f;
static float pitch_cos = 1.0f;       // cos(0) = 1 (sin rotación al arrancar)
static float pitch_sin = 0.0f;       // sin(0) = 0
static bool  calibrando = false;
static int   cal_samples = 0;
static float cal_ax_sum = 0.0f, cal_ay_sum = 0.0f, cal_az_sum = 0.0f;
static const int CAL_TARGET_SAMPLES = 119; // 1.0 segundo @ 119 Hz

// Buffer compartido (tamaño del modelo más largo: 238 muestras x 6 ejes = 1428 floats)
static float buf_imu[WIN_INC_SAMPLES * NUM_AXES];
static unsigned long sample_count = 0;
static unsigned long last_sample_us = 0;

// ================= SUAVIZADO EXPONENCIAL (EMA) Y POSPROCESADO =================
// Peso asignado a la predicción NUEVA (valores bajos = mayor inercia y estabilidad)
static const float NEW_WEIGHT_SUP = 0.25f; // ~2.0 s de memoria (paso 0.5 s)
static const float NEW_WEIGHT_INC = 0.22f; // ~4.5 s de memoria (paso 1.0 s)

// Umbrales del filtro híbrido de superficie
static const float P_CAR_HIGH    = 0.80f;  // Asfalto muy claro
static const float P_SEN_HIGH    = 0.90f;  // Sendero extremo (sube a 0.95f si solo quieres giros muy bruscos)
static const float P_CAR_MAX     = 0.65f;  // Máximo asfalto permitido para entrar en grava
static const float P_GRA_MIN     = 0.10f;  // Mínima probabilidad directa de grava
static const float P_NON_CAR_MIN = 0.35f;  // Mínima suma (grava + sendero) para rescatar grava
static const int   HYST_SUP_N    = 2;      // Ventanas consecutivas para confirmar cambio de superficie

static float smooth_sup[3] = { 0.0f }; // [0]=carretera, [1]=grava, [2]=sendero
static float smooth_inc[3] = { 0.0f }; // [0]=bajada,    [1]=llano, [2]=subida
static bool first_sup = true;
static bool first_inc = true;

// Control de histéresis para evitar parpadeos por baches o micro-variaciones
static int current_sup_idx = 0;
static int pending_sup_idx = 0;
static int pending_sup_count = 0;

static int current_inc_idx = 1; // 1 = llano
static int pending_inc_idx = 1;
static int pending_inc_count = 0;

// Últimas predicciones válidas
static const char* last_sup_label = "calculando";
static float last_sup_conf = 0.0f;
static unsigned long last_sup_ms = 0;

static const char* last_inc_label = "calculando";
static float last_inc_conf = 0.0f;
static unsigned long last_inc_ms = 0;

void setLED(bool r, bool g, bool b) {
  digitalWrite(LEDR, r ? LOW : HIGH);
  digitalWrite(LEDG, g ? LOW : HIGH);
  digitalWrite(LEDB, b ? LOW : HIGH);
}

// Detecta si la bici está detenida (semáforo/parada) verificando acelerómetro Y giroscopio
bool isBikeStopped(int num_samples) {
  int start_sample = WIN_INC_SAMPLES - num_samples;
  float mean_ax = 0.0f, mean_ay = 0.0f, mean_az = 0.0f;
  float mean_gx = 0.0f, mean_gy = 0.0f, mean_gz = 0.0f;

  for (int i = start_sample; i < WIN_INC_SAMPLES; i++) {
    mean_ax += buf_imu[i * NUM_AXES + 0];
    mean_ay += buf_imu[i * NUM_AXES + 1];
    mean_az += buf_imu[i * NUM_AXES + 2];
    mean_gx += buf_imu[i * NUM_AXES + 3];
    mean_gy += buf_imu[i * NUM_AXES + 4];
    mean_gz += buf_imu[i * NUM_AXES + 5];
  }
  mean_ax /= num_samples;
  mean_ay /= num_samples;
  mean_az /= num_samples;
  mean_gx /= num_samples;
  mean_gy /= num_samples;
  mean_gz /= num_samples;

  float sum_sq_a = 0.0f, sum_sq_g = 0.0f;
  for (int i = start_sample; i < WIN_INC_SAMPLES; i++) {
    float dx = buf_imu[i * NUM_AXES + 0] - mean_ax;
    float dy = buf_imu[i * NUM_AXES + 1] - mean_ay;
    float dz = buf_imu[i * NUM_AXES + 2] - mean_az;
    sum_sq_a += (dx * dx + dy * dy + dz * dz);

    float dgx = buf_imu[i * NUM_AXES + 3] - mean_gx;
    float dgy = buf_imu[i * NUM_AXES + 4] - mean_gy;
    float dgz = buf_imu[i * NUM_AXES + 5] - mean_gz;
    sum_sq_g += (dgx * dgx + dgy * dgy + dgz * dgz);
  }

  // En bajada rápida sobre asfalto liso la aceleración es suave, pero el giroscopio sigue oscilando
  return ((sum_sq_a / num_samples) < 0.08f) && ((sum_sq_g / num_samples) < 12.0f);
}

void setup() {
  pinMode(LEDR, OUTPUT);
  pinMode(LEDG, OUTPUT);
  pinMode(LEDB, OUTPUT);
  setLED(true, false, false); // Rojo: iniciando

  Serial.begin(115200);
  unsigned long t_start = millis();
  while (!Serial && millis() - t_start < 2000); // No bloquea si vas con power bank en la bici

  if (!IMU.begin()) {
    Serial.println("ERROR: No se pudo inicializar el IMU LSM9DS1.");
    while (1) { setLED(true, false, false); delay(200); setLED(false, false, false); delay(200); }
  }

  if (!BLE.begin()) {
    Serial.println("ERROR: No se pudo iniciar BLE.");
    while (1);
  }

  BLE.setLocalName("BiciIA_Live");
  BLE.setDeviceName("BiciIA_Live");
  BLE.setAdvertisedService(uartService);
  uartService.addCharacteristic(rxChar);
  uartService.addCharacteristic(txChar);
  BLE.addService(uartService);
  BLE.setConnectionInterval(0x0006, 0x000C); // Conexión rápida BLE (7.5 ms - 15 ms)
  BLE.advertise();

  run_classifier_init();
  setLED(false, false, true); // Azul: listo (esperando BLE / funcionando)
  Serial.println("Sistema TinyML + BLE (BiciIA_Live) iniciado.");
  last_sample_us = micros();
}

void loop() {
  BLE.poll();
  if (rxChar.written()) {
    uint8_t cmd_buf[20] = {0};
    int len = rxChar.readValue(cmd_buf, sizeof(cmd_buf) - 1);
    if (len >= 3 && cmd_buf[0] == 'C' && cmd_buf[1] == 'A' && cmd_buf[2] == 'L') {
      calibrando = true;
      cal_samples = 0;
      cal_ax_sum = cal_ay_sum = cal_az_sum = 0.0f;
      Serial.println("Iniciando calibración de inclinación en llano (1 s)...");
    }
  }

  // LED Amarillo (R+G) mientras calibra, Verde si hay BLE, Azul si está libre
  if (calibrando) {
    setLED(true, true, false);   // Amarillo: calibrando offset en llano
  } else if (BLE.connected()) {
    setLED(false, true, false);  // Verde: conectado por BLE
  } else {
    setLED(false, false, true);  // Azul: listo / esperando BLE
  }



  // Mantener siempre actualizada la última lectura disponible de cada sensor
  static float last_ax = 0.0f, last_ay = 0.0f, last_az = 9.80665f;
  static float last_gx = 0.0f, last_gy = 0.0f, last_gz = 0.0f;

  if (IMU.accelerationAvailable()) {
    float ax, ay, az;
    IMU.readAcceleration(ax, ay, az);
    last_ax = ax * 9.80665f;
    last_ay = ay * 9.80665f;
    last_az = az * 9.80665f;
  }
  if (IMU.gyroscopeAvailable()) {
    float gx, gy, gz;
    IMU.readGyroscope(gx, gy, gz);
    last_gx = gx;
    last_gy = gy;
    last_gz = gz;
  }

  unsigned long now_us = micros();
  if (now_us - last_sample_us < SAMPLE_PERIOD_US) {
    return;
  }
  // Evitar acumulación de atrasos tras ejecutar run_classifier (~24 ms)
  if (now_us - last_sample_us > SAMPLE_PERIOD_US * 3) {
    last_sample_us = now_us;
  } else {
    last_sample_us += SAMPLE_PERIOD_US;
  }

  // 1. Si estamos calibrando, acumulamos muestras crudas (1 segundo)
  if (calibrando) {
    cal_ax_sum += last_ax;
    cal_ay_sum += last_ay;
    cal_az_sum += last_az;
    cal_samples++;

    if (cal_samples >= CAL_TARGET_SAMPLES) {
      float mean_ax = cal_ax_sum / CAL_TARGET_SAMPLES;
      float mean_ay = cal_ay_sum / CAL_TARGET_SAMPLES;
      float mean_az = cal_az_sum / CAL_TARGET_SAMPLES;

      // Ángulo de pitch inicial en el plano X-Z (cambia mean_ax por mean_ay si el eje longitudinal es Y)
      float theta0 = atan2f(mean_ax, mean_az);
      float delta = THETA_ORIG_RAD - theta0;
      pitch_cos = cosf(delta);
      pitch_sin = sinf(delta);

      // Reiniciamos el suavizado de inclinación para que responda al instante
      first_inc = true;
      current_inc_idx = 1; // llano
      pending_inc_count = 0;
      calibrando = false;

      float theta0_deg = theta0 * 57.29578f;

      Serial.print("Calibración OK. Offset pitch (grados): ");
      Serial.println(theta0_deg, 2);

      // Enviar confirmación y ángulo exacto al móvil por BLE
      if (BLE.connected()) {
        char cal_msg[24];
        snprintf(cal_msg, sizeof(cal_msg), "CAL_OK,%.1f", theta0_deg);
        txChar.writeValue((uint8_t*)cal_msg, strlen(cal_msg));
      }


    }
  }

  // 2. Rotar el acelerómetro con el ángulo calibrado antes de guardarlo en buf_imu
  float ax_cal = last_ax * pitch_cos + last_az * pitch_sin;
  float az_cal = -last_ax * pitch_sin + last_az * pitch_cos;

  // Desplazar ventana circular hacia la izquierda
  memmove(buf_imu, buf_imu + NUM_AXES, (WIN_INC_SAMPLES - 1) * NUM_AXES * sizeof(float));

  // Insertar muestra más reciente al final
  int idx = (WIN_INC_SAMPLES - 1) * NUM_AXES;
  buf_imu[idx + 0] = ax_cal;
  buf_imu[idx + 1] = last_ay;
  buf_imu[idx + 2] = az_cal;
  buf_imu[idx + 3] = last_gx;
  buf_imu[idx + 4] = last_gy;
  buf_imu[idx + 5] = last_gz;

  sample_count++;
  bool updated = false;

  // ================= 1. INFERENCIA SUPERFICIE (178 muestras = 1.5 s) =================
  if (sample_count >= WIN_SUP_SAMPLES && (sample_count % STEP_SUP_SAMPLES == 0)) {
    unsigned long t0 = millis();
    int offset = (WIN_INC_SAMPLES - WIN_SUP_SAMPLES) * NUM_AXES;
    signal_t sig;

    numpy::signal_from_buffer(buf_imu + offset, WIN_SUP_SAMPLES * NUM_AXES, &sig);
    ei_impulse_result_t res = { 0 };

    ei_default_impulse = impulse_handle_1184722_4;
    if (run_classifier(&sig, &res, false) == EI_IMPULSE_OK) {

      Serial.print("RAW SUP -> Car:");
      Serial.print(res.classification[0].value * 100, 1);
      Serial.print("% | Gra:");
      Serial.print(res.classification[1].value * 100, 1);
      Serial.print("% | Sen:");
      Serial.println(res.classification[2].value * 100, 1);

      // Suavizado EMA con peso correcto sobre la nueva inferencia
      for (size_t i = 0; i < 3; i++) {
        float raw = res.classification[i].value;
        smooth_sup[i] = first_sup ? raw : (NEW_WEIGHT_SUP * raw + (1.0f - NEW_WEIGHT_SUP) * smooth_sup[i]);
      }
      first_sup = false;

      // Índices: [0]=carretera, [1]=grava, [2]=sendero
      float p_car = smooth_sup[0];
      float p_gra = smooth_sup[1];
      float p_sen = smooth_sup[2];
      float p_no_asfalto = p_gra + p_sen;

      int candidate_idx = 0;
      float candidate_conf = p_car;

      if (p_car >= P_CAR_HIGH) {
        // 1. Asfalto muy claro
        candidate_idx = 0;
        candidate_conf = p_car;
      } else if (p_sen >= P_SEN_HIGH) {
        // 2. Sendero extremo (giros bruscos / pista muy rota)
        candidate_idx = 2;
        candidate_conf = p_sen;
      } else if (p_car < P_CAR_MAX && (p_gra >= P_GRA_MIN || p_no_asfalto >= P_NON_CAR_MIN)) {
        // 3. Zona intermedia (duda grava/sendero o vibración de pista) -> Grava
        candidate_idx = 1;
        candidate_conf = p_no_asfalto;
      } else {
        // 4. Zona neutra -> lo que gane
        if (p_sen > p_car) {
          candidate_idx = 2;
          candidate_conf = p_sen;
        } else {
          candidate_idx = 0;
          candidate_conf = p_car;
        }
      }

      if (candidate_idx == current_sup_idx) {
        pending_sup_count = 0;
        last_sup_label = res.classification[current_sup_idx].label;
        last_sup_conf = candidate_conf;
      } else {
        if (candidate_idx == pending_sup_idx) {
          pending_sup_count++;
        } else {
          pending_sup_idx = candidate_idx;
          pending_sup_count = 1;
        }

        // Exigir HYST_SUP_N ventanas seguidas (~1.0 s) o vuelta inequívoca a carretera (>85%)
        if (pending_sup_count >= HYST_SUP_N || (candidate_idx == 0 && p_car > 0.85f)) {
          current_sup_idx = candidate_idx;
          last_sup_label = res.classification[current_sup_idx].label;
          last_sup_conf = candidate_conf;
          pending_sup_count = 0;
        }
      }

      last_sup_ms = millis() - t0;
      updated = true;
    }
  }

  // ================= 2. INFERENCIA INCLINACIÓN (238 muestras = 2.0 s) =================
  if (sample_count >= WIN_INC_SAMPLES && (sample_count % STEP_INC_SAMPLES == 0)) {
    unsigned long t0 = millis();

    if (isBikeStopped(119)) {
      smooth_inc[0] = 0.0f;
      smooth_inc[1] = 0.99f;
      smooth_inc[2] = 0.0f;
      current_inc_idx = 1;
      pending_inc_count = 0;
      last_inc_label = "llano";
      last_inc_conf = 0.99f;
      last_inc_ms = millis() - t0;
      updated = true;
    } else {
      signal_t sig;
      numpy::signal_from_buffer(buf_imu, WIN_INC_SAMPLES * NUM_AXES, &sig);
      ei_impulse_result_t res = { 0 };

      ei_default_impulse = impulse_handle_1184771_2;
      if (run_classifier(&sig, &res, false) == EI_IMPULSE_OK) {
        for (size_t i = 0; i < 3; i++) {
          float raw = res.classification[i].value;
          smooth_inc[i] = first_inc ? raw : (NEW_WEIGHT_INC * raw + (1.0f - NEW_WEIGHT_INC) * smooth_inc[i]);
        }
        first_inc = false;

        // Índices: [0]=bajada, [1]=llano, [2]=subida
        float p_baj = smooth_inc[0];
        float p_lla = smooth_inc[1];
        float p_sub = smooth_inc[2];

        int cand_inc_idx = 1; // llano por defecto
        float cand_inc_conf = p_lla;

        if (p_sub >= 0.48f && p_sub > (p_baj + 0.15f)) {
          cand_inc_idx = 2; // subida
          cand_inc_conf = p_sub;
        } else if (p_baj >= 0.22f && p_sub < 0.25f) {
          // Rescate de bajada sin pedalear (p_baj ~22-35% aunque p_lla siga alto)
          cand_inc_idx = 0; // bajada
          cand_inc_conf = p_baj;
        } else {
          cand_inc_idx = 1; // llano
          cand_inc_conf = p_lla;
        }

        // Histéresis temporal: exigir 2 ventanas seguidas (2.0 s) para cambiar de inclinación
        if (cand_inc_idx == current_inc_idx) {
          pending_inc_count = 0;
          last_inc_label = res.classification[current_inc_idx].label;
          last_inc_conf = cand_inc_conf;
        } else {
          if (cand_inc_idx == pending_inc_idx) {
            pending_inc_count++;
          } else {
            pending_inc_idx = cand_inc_idx;
            pending_inc_count = 1;
          }

          if (pending_inc_count >= 2) {
            current_inc_idx = cand_inc_idx;
            last_inc_label = res.classification[current_inc_idx].label;
            last_inc_conf = cand_inc_conf;
            pending_inc_count = 0;
          }
        }

        last_inc_ms = millis() - t0;
        updated = true;
      }
    }
  }

  // ================= SALIDA DUAL: MONITOR SERIE + BLUETOOTH BLE =================
  if (updated) {
    int p_car_pct = (int)(smooth_sup[0] * 100.0f + 0.5f);
    int p_gra_pct = (int)(smooth_sup[1] * 100.0f + 0.5f);
    int p_sen_pct = (int)(smooth_sup[2] * 100.0f + 0.5f);

    int p_baj_pct = (int)(smooth_inc[0] * 100.0f + 0.5f);
    int p_lla_pct = (int)(smooth_inc[1] * 100.0f + 0.5f);
    int p_sub_pct = (int)(smooth_inc[2] * 100.0f + 0.5f);

    // 1. Texto completo con los 6 porcentajes para el Monitor Serie del PC
    char serial_out[140];
    snprintf(serial_out, sizeof(serial_out),
             "SUP: %s [C:%d%% G:%d%% S:%d%%] (%lums) | INC: %s [B:%d%% L:%d%% S:%d%%] (%lums)",
             last_sup_label, p_car_pct, p_gra_pct, p_sen_pct, last_sup_ms,
             last_inc_label, p_baj_pct, p_lla_pct, p_sub_pct, last_inc_ms);
    Serial.println(serial_out);

    // 2. Trama compacta <= 32 bytes para Bluetooth con todas las probabilidades
    // Formato: "C,85,10,5,24|L,12,80,8,18"
    if (BLE.connected()) {
      char ble_out[32];
      char s_code = toupper(last_sup_label[0]); // 'C', 'G' o 'S'
      char i_code = toupper(last_inc_label[0]); // 'B', 'L' o 'S'
      snprintf(ble_out, sizeof(ble_out), "%c,%d,%d,%d,%lu|%c,%d,%d,%d,%lu",
               s_code, p_car_pct, p_gra_pct, p_sen_pct, last_sup_ms,
               i_code, p_baj_pct, p_lla_pct, p_sub_pct, last_inc_ms);
      txChar.writeValue((uint8_t*)ble_out, strlen(ble_out));
    }
  }
}