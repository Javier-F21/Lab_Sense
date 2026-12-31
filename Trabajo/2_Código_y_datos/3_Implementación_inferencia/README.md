# 3. Implementación e Inferencia Dual en Tiempo Real (`BiciIA_Live`)

Esta carpeta contiene el firmware final que ejecuta **dos modelos TinyML de Edge Impulse de forma simultánea** en el **Arduino Nano 33 BLE Rev1** (`LSM9DS1`), integrando muestreo inercial a **$119\text{ Hz}$**, autocalibración de inclinación en llano (`CAL`), inferencia dual en placa con suavizado temporal (**EMA**) y transmisión de resultados por **Bluetooth Low Energy (BLE)**.

---

## 📂 Contenido de la carpeta

| Archivo / Carpeta | Descripción |
| :--- | :--- |
| **`2Nets_v2/`** | Código principal `.ino` que integra la adquisición de la IMU (6 ejes), el buffer deslizante compartido, la calibración de *pitch* en llano, la inferencia dual (**Superficie** + **Inclinación**) y el envío por BLE. |
| **`Reconoce_Superficie_inferencing.zip`** | Librería C++ unificada exportada desde Edge Impulse con ambos modelos cuantizados (`impulse_handle_1184722_4` para superficie e `impulse_handle_1184771_2` para inclinación). |
| **`biciia_live_ciclocomputador_ble_v4.html`** | Interfaz web móvil que se conecta a `BiciIA_Live` por Web Bluetooth para mostrar las predicciones en tiempo real, lanzar la calibración (`CAL LLANO`) y exportar el registro `ruta_telemetria_*.csv`. |

---

## 🔄 Diagrama de Funcionamiento

```mermaid
flowchart LR
    A[IMU LSM9DS1<br/>6 ejes: acc m/s² + gyro °/s] -->|Temporizador micros()<br/>SAMPLE_PERIOD_US ≈ 8403 µs| B[Buffer deslizante compartido<br/>buf_imu · 238 × 6 floats]
    B -->|Últimas 178 muestras (1.5 s)<br/>cada 60 muestras (~0.5 s)| C[Modelo Superficie<br/>impulse_handle_1184722_4]
    B -->|Ventana completa 238 muestras (2.0 s)<br/>cada 119 muestras (~1.0 s)| D[Modelo Inclinación<br/>impulse_handle_1184771_2]
    C -->|EMA + Histéresis| E[Salida Dual]
    D -->|EMA + Histéresis| E
    E -->|BLE NUS · BiciIA_Live<br/>Serial 115200| F[Smartphone / Monitor Serie]
```

---

## ⚙️ Partes Clave del Firmware

### 1. Convivencia de dos modelos (`handles` explícitos) y ahorro de RAM
Para ejecutar los dos modelos de Edge Impulse en el mismo microcontrolador sin duplicar el SDK ni colisionar símbolos, se unifican ambos modelos dentro de `Reconoce_Superficie_inferencing` y se activa `#define EIDSP_QUANTIZE_FILTERBANK 1` antes de los `#include` para cuantizar los filtros DSP y reducir el consumo de RAM.

```cpp
#define EIDSP_QUANTIZE_FILTERBANK 1
#include <ArduinoBLE.h>
#include <Arduino_LSM9DS1.h>
#include <Reconoce_Superficie_inferencing.h>
```

* **Superficie:** `impulse_handle_1184722_4` (3 clases: `carretera`, `grava`, `sendero`).
* **Inclinación:** `impulse_handle_1184771_2` (3 clases: `bajada`, `llano`, `subida`).

---

### 2. Lectura y temporización de los valores de la IMU (`LSM9DS1`)
En el bucle principal (`loop()`), el microcontrolador mantiene siempre actualizada la última lectura válida disponible del acelerómetro y del giroscopio, convirtiendo la aceleración de $g$ a **$\text{m/s}^2$** ($\times 9.80665$) para coincidir con las unidades de entrenamiento en Edge Impulse.

Para mantener una frecuencia de muestreo estable a **$119\text{ Hz}$** sin acumular retrasos tras ejecutar `run_classifier` ($\approx 24\text{ ms}$), se controla el periodo con `micros()`:

```cpp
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
```

---

### 3. Ventanas de detección para cada modelo (Buffer deslizante compartido)
Para no duplicar memoria en la placa, ambas redes comparten un **único buffer deslizante** (`buf_imu`) con capacidad para `WIN_INC_SAMPLES * NUM_AXES` floats (`238 * 6 = 1428` floats), desplazando las muestras antiguas hacia la izquierda con `memmove` al llegar cada nuevo dato:

```cpp
#define SAMPLE_RATE_HZ      119
#define SAMPLE_PERIOD_US    (1000000UL / SAMPLE_RATE_HZ) // ~8403 us
#define NUM_AXES            6

// Ventanas exactas de los modelos
#define WIN_SUP_SAMPLES     178   // 1.5 s @ 119 Hz (Superficie: impulse_handle_1184722_4)
#define WIN_INC_SAMPLES     238   // 2.0 s @ 119 Hz (Inclinación: impulse_handle_1184771_2)

// Frecuencia de inferencia (paso deslizante)
#define STEP_SUP_SAMPLES    60    // Inferencia de superficie cada ~0.5 s
#define STEP_INC_SAMPLES    119   // Inferencia de inclinación cada ~1.0 s
```

| Parámetro | Modelo de Superficie (`1184722_4`) | Modelo de Inclinación (`1184771_2`) |
| :--- | :--- | :--- |
| **Clases** | `[0] carretera`, `[1] grava`, `[2] sendero` | `[0] bajada`, `[1] llano`, `[2] subida` |
| **Tamaño de ventana** | `178` muestras ($1.5\text{ s}$) | `238` muestras ($2.0\text{ s}$) |
| **Tramo leído de `buf_imu`** | Últimas `178` muestras (`offset = (WIN_INC_SAMPLES - WIN_SUP_SAMPLES) * 6`) | Ventana completa (`238` muestras desde el índice `0`) |
| **Frecuencia de inferencia** | Cada `STEP_SUP_SAMPLES = 60` muestras ($\approx 0.5\text{ s}$) | Cada `STEP_INC_SAMPLES = 119` muestras ($\approx 1.0\text{ s}$) |
| **Peso nuevo en EMA** | `NEW_WEIGHT_SUP = 0.25f` ($\approx 2.0\text{ s}$ de memoria) | `NEW_WEIGHT_INC = 0.22f` ($\approx 4.5\text{ s}$ de memoria) |

---

### 4. Filtrado de probabilidades con Media Móvil Exponencial (EMA) e Histéresis
Las probabilidades en bruto (`res.classification[i].value`) devueltas por cada red neuronal no se envían directamente para evitar saltos o parpadeos bruscos en terrenos irregulares. Se suavizan mediante un filtro **EMA**:

$$s_t = w_{\text{new}} \cdot x_t + (1 - w_{\text{new}}) \cdot s_{t-1}$$

Donde $x_t$ es la probabilidad actual en bruto, $s_{t-1}$ el estado suavizado anterior y $w_{\text{new}}$ el peso asignado a la nueva predicción (`0.25` para superficie y `0.22` para inclinación).

```cpp
// Suavizado EMA con inicialización limpia en la primera lectura
for (size_t i = 0; i < 3; i++) {
  float raw = res.classification[i].value;
  smooth_sup[i] = first_sup ? raw : (NEW_WEIGHT_SUP * raw + (1.0f - NEW_WEIGHT_SUP) * smooth_sup[i]);
}
first_sup = false;
```

Sobre las probabilidades suavizadas se aplican dos capas de estabilidad directamente en el microcontrolador:
* **Histéresis temporal:** exige `HYST_SUP_N = 2` ventanas consecutivas ($\approx 1.0\text{ s}$) para cambiar de superficie (salvo vuelta inequívoca a carretera con `p_car > 0.85f`) y **2 ventanas consecutivas** ($2.0\text{ s}$) para cambiar de inclinación.
* **Umbrales híbridos en superficie:** rescate de `grava` en zona intermedia (`p_car < P_CAR_MAX` y `p_gra >= P_GRA_MIN || p_no_asfalto >= P_NON_CAR_MIN`) para no perder los tramos de pista suelta frente a `sendero`.
* **Detección de parado (`isBikeStopped`):** evalúa la varianza de acelerómetro y giroscopio; solo fuerza `llano` cuando ambos están en reposo (`var_a < 0.08f && var_g < 12.0f`) para evitar falsos "parado" al bajar planeando por asfalto liso.

---

### 5. Autocalibración de inclinación en llano (`CAL`)
Para compensar la diferencia geométrica entre bicicletas ($\approx 9^\circ$ entre el cuadro de referencia y una segunda bici), el firmware escucha el comando `"CAL"` por BLE (`rxChar`), promedia las lecturas crudas durante 1 segundo (`119` muestras), calcula el ángulo de *pitch* inicial $\theta_0 = \operatorname{atan2}(\bar{a}_x, \bar{a}_z)$ y aplica una rotación 2D antes de insertar en `buf_imu`:

```cpp
float ax_cal = last_ax * pitch_cos - last_az * pitch_sin;
float az_cal = last_ax * pitch_sin + last_az * pitch_cos;
```

---

### 6. Comunicación BLE (`BiciIA_Live` — Nordic UART Service)
* **UUID Servicio:** `6E400001-B5A3-F393-E0A9-E50E24DCCA9E`
* **UUID Característica RX (`BLEWrite`):** `6E400002-B5A3-F393-E0A9-E50E24DCCA9E` (comandos `"CAL"`).
* **UUID Característica TX (`BLENotify`, 32 bytes):** `6E400003-B5A3-F393-E0A9-E50E24DCCA9E` (trama compacta con los 6 porcentajes y tiempos de inferencia, p. ej. `C,85,10,5,24|L,12,80,8,18`).
* **Indicadores LED:** 🔴 Rojo (iniciando IMU) | 🔵 Azul (listo / libre) | 🟢 Verde (conectado por BLE).

---

## 🛠️ Requisitos y Compilación en Arduino IDE

1. Instalar en el **Gestor de Tarjetas** el paquete *Arduino Mbed OS Nano Boards* y seleccionar **Arduino Nano 33 BLE**.
2. Instalar las librerías **`ArduinoBLE`** y **`Arduino_LSM9DS1`**.
3. Añadir como librería `.ZIP` (`Programa → Incluir librería → Añadir biblioteca .ZIP...`) el archivo **`Reconoce_Superficie_inferencing.zip`**.
4. Abrir el `.ino`, compilar y cargar en la placa. En el Monitor Serie (`115200`) aparecerá:
   ```text
   Sistema TinyML + BLE (BiciIA_Live) iniciado.
   ```