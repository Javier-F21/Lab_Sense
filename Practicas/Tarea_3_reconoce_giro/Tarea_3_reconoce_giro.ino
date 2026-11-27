
/* Edge Impulse ingestion SDK
 * Sensor Fusion: Accelerometer + Gyroscope
 */

#include <LabSense_Giros_inferencing.h>
#include <Arduino_LSM9DS1.h>
#include <string.h>
#include <math.h>

enum sensor_status {
    NOT_USED = -1,
    NOT_INIT,
    INIT,
    SAMPLED
};

typedef struct {
    const char *name;
    float *value;
    uint8_t (*poll_sensor)(void);
    bool (*init_sensor)(void);
    sensor_status status;
} eiSensors;

// ---------------- CONFIGURACIÓN ----------------

#define CONVERT_G_TO_MS2 9.80665f
#define MAX_ACCEPTED_RANGE 2.0f

#define N_SENSORS 6

// Pines del LED RGB integrado
#define RED 22
#define GREEN 23
#define BLUE 24

// ---------------- DECLARACIONES ----------------

float ei_get_sign(float number);

bool init_IMU(void);

uint8_t poll_acc(void);
uint8_t poll_gyr(void);

void setColor(int r, int g, int b);
void controlar_led(ei_impulse_result_t result);

// ---------------- VARIABLES ----------------

static const bool debug_nn = false;

static float data[N_SENSORS];

static bool ei_connect_fusion_list(const char *input_list);

static int8_t fusion_sensors[N_SENSORS];
static int fusion_ix = 0;

// ---------------- SENSORES ----------------

eiSensors sensors[] = {
    {"accX", &data[0], &poll_acc, &init_IMU, NOT_USED},
    {"accY", &data[1], &poll_acc, &init_IMU, NOT_USED},
    {"accZ", &data[2], &poll_acc, &init_IMU, NOT_USED},

    {"gyrX", &data[3], &poll_gyr, &init_IMU, NOT_USED},
    {"gyrY", &data[4], &poll_gyr, &init_IMU, NOT_USED},
    {"gyrZ", &data[5], &poll_gyr, &init_IMU, NOT_USED}
};

// ---------------- SETUP ----------------

void setup() {

    Serial.begin(115200);
    while (!Serial);

    Serial.println("Edge Impulse Sensor Fusion Inference");

    // Configurar LED RGB
    pinMode(RED, OUTPUT);
    pinMode(GREEN, OUTPUT);
    pinMode(BLUE, OUTPUT);

    setColor(0, 0, 0);

    // Conectar sensores necesarios para el modelo
    if (ei_connect_fusion_list(EI_CLASSIFIER_FUSION_AXES_STRING) == false) {
        ei_printf("ERR: Errors in sensor list detected\r\n");
        return;
    }

    // Inicializar sensores
    for (int i = 0; i < fusion_ix; i++) {

        if (sensors[fusion_sensors[i]].status == NOT_INIT) {

            sensors[fusion_sensors[i]].status =
                (sensor_status)sensors[fusion_sensors[i]].init_sensor();

            if (!sensors[fusion_sensors[i]].status) {
                ei_printf("%s initialization failed.\r\n",
                          sensors[fusion_sensors[i]].name);
            }
            else {
                ei_printf("%s initialization successful.\r\n",
                          sensors[fusion_sensors[i]].name);
            }
        }
    }
}

// ---------------- LOOP ----------------

void loop() {

    ei_printf("\nStarting inferencing in 2 seconds...\r\n");

    delay(200);

    if (EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME != fusion_ix) {
        ei_printf("ERR: Sensors don't match the model\r\n");
        ei_printf("Required sensors: %s\r\n",
                  EI_CLASSIFIER_FUSION_AXES_STRING);
        return;
    }

    ei_printf("Sampling...\r\n");

    float buffer[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE] = { 0 };

    for (size_t ix = 0;
         ix < EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE;
         ix += EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME) {

        int64_t next_tick = (int64_t)micros() +
            ((int64_t)EI_CLASSIFIER_INTERVAL_MS * 1000);

        for (int i = 0; i < fusion_ix; i++) {

            if (sensors[fusion_sensors[i]].status == INIT) {

                sensors[fusion_sensors[i]].poll_sensor();

                sensors[fusion_sensors[i]].status = SAMPLED;
            }

            if (sensors[fusion_sensors[i]].status == SAMPLED) {

                buffer[ix + i] =
                    *sensors[fusion_sensors[i]].value;

                sensors[fusion_sensors[i]].status = INIT;
            }
        }

        int64_t wait_time = next_tick - (int64_t)micros();

        if (wait_time > 0) {
            delayMicroseconds(wait_time);
        }
    }

    // Crear señal para Edge Impulse
    signal_t signal;

    int err = numpy::signal_from_buffer(
        buffer,
        EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE,
        &signal
    );

    if (err != 0) {
        ei_printf("ERR:(%d)\r\n", err);
        return;
    }

    // Ejecutar clasificador
    ei_impulse_result_t result = { 0 };

    err = run_classifier(&signal, &result, debug_nn);

    if (err != EI_IMPULSE_OK) {
        ei_printf("ERR:(%d)\r\n", err);
        return;
    }

    // Mostrar predicciones
    ei_printf("Predictions (DSP: %d ms., Classification: %d ms., Anomaly: %d ms.):\r\n",
        result.timing.dsp,
        result.timing.classification,
        result.timing.anomaly
    );

    for (size_t ix = 0; ix < EI_CLASSIFIER_LABEL_COUNT; ix++) {

        ei_printf("%s: %.5f\r\n",
            result.classification[ix].label,
            result.classification[ix].value
        );
    }

    // Controlar LED según la predicción
    controlar_led(result);

#if EI_CLASSIFIER_HAS_ANOMALY == 1
    ei_printf("Anomaly score: %.3f\r\n", result.anomaly);
#endif
}

// ---------------- COMPROBACIÓN DEL MODELO ----------------

#if !defined(EI_CLASSIFIER_SENSOR) || \
    (EI_CLASSIFIER_SENSOR != EI_CLASSIFIER_SENSOR_FUSION && \
     EI_CLASSIFIER_SENSOR != EI_CLASSIFIER_SENSOR_ACCELEROMETER)

#error "Invalid model for current sensor"
#endif

// ---------------- FUNCIONES SENSOR FUSION ----------------

static int8_t ei_find_axis(char *axis_name) {

    for (int ix = 0; ix < N_SENSORS; ix++) {

        if (strstr(axis_name, sensors[ix].name)) {
            return ix;
        }
    }

    return -1;
}

static bool ei_connect_fusion_list(const char *input_list) {

    char *buff;
    bool is_fusion = false;

    char *input_string = (char *)ei_malloc(strlen(input_list) + 1);

    if (input_string == NULL) {
        return false;
    }

    memset(input_string, 0, strlen(input_list) + 1);

    strncpy(input_string, input_list, strlen(input_list));

    memset(fusion_sensors, 0, N_SENSORS);

    fusion_ix = 0;

    buff = strtok(input_string, "+");

    while (buff != NULL) {

        int8_t found_axis = ei_find_axis(buff);

        is_fusion = false;

        if (found_axis >= 0) {

            if (fusion_ix < N_SENSORS) {

                fusion_sensors[fusion_ix++] = found_axis;

                sensors[found_axis].status = NOT_INIT;
            }

            is_fusion = true;
        }

        buff = strtok(NULL, "+ ");
    }

    ei_free(input_string);

    return is_fusion;
}

float ei_get_sign(float number) {

    return (number >= 0.0) ? 1.0 : -1.0;
}

// ---------------- INICIALIZACIÓN IMU ----------------

bool init_IMU(void) {

    static bool init_status = false;

    if (!init_status) {
        init_status = IMU.begin();
    }

    return init_status;
}

// ---------------- LECTURA ACELERÓMETRO ----------------

uint8_t poll_acc(void) {

    if (IMU.accelerationAvailable()) {

        IMU.readAcceleration(data[0], data[1], data[2]);

        for (int i = 0; i < 3; i++) {

            if (fabs(data[i]) > MAX_ACCEPTED_RANGE) {

                data[i] = ei_get_sign(data[i]) *
                          MAX_ACCEPTED_RANGE;
            }
        }

        data[0] *= CONVERT_G_TO_MS2;
        data[1] *= CONVERT_G_TO_MS2;
        data[2] *= CONVERT_G_TO_MS2;
    }

    return 0;
}

// ---------------- LECTURA GIROSCOPIO ----------------

uint8_t poll_gyr(void) {

    if (IMU.gyroscopeAvailable()) {

        IMU.readGyroscope(data[3], data[4], data[5]);
    }

    return 0;
}

// ---------------- CONTROL LED RGB ----------------

void setColor(int r, int g, int b) {

    analogWrite(RED, 255 - r);
    analogWrite(GREEN, 255 - g);
    analogWrite(BLUE, 255 - b);
}

void controlar_led(ei_impulse_result_t result) {

    int mejor = 0;

    for (int i = 1; i < EI_CLASSIFIER_LABEL_COUNT; i++) {

        if (result.classification[i].value >
            result.classification[mejor].value) {

            mejor = i;
        }
    }

    // Si la confianza es inferior al 60%, apagar LED
    if (result.classification[mejor].value < 0.4) {

        setColor(0, 0, 0);
        return;
    }

    const char *label = result.classification[mejor].label;

    if (strcmp(label, "PitNeg") == 0) {
        setColor(255, 255, 0);       // Amarillo
    }
    else if (strcmp(label, "PitPos") == 0) {
        setColor(0, 255, 0);         // Verde
    }
    else if (strcmp(label, "RollNeg") == 0) {
        setColor(255, 50, 150);      // Rosa
    }
    else if (strcmp(label, "RollPos") == 0) {
        setColor(255, 0, 0);         // Rojo
    }
    else if (strcmp(label, "YawNeg") == 0) {
        setColor(180, 0, 255);       // Morado
    }
    else if (strcmp(label, "YawPos") == 0) {
        setColor(0, 0, 255);         // Azul
    }
    else {
        setColor(0, 0, 0);
    }
}
