# 3\. Implementación e Inferencia Dual en Tiempo Real (`BiciIA\_Live`)

Esta carpeta contiene el firmware final que ejecuta **dos modelos TinyML de Edge Impulse de forma simultánea** en el **Arduino Nano 33 BLE Rev1** (`LSM9DS1`), integrando muestreo inercial a **$119\\text{ Hz}$**, autocalibración de inclinación en llano (`CAL`), inferencia dual en placa con suavizado temporal (**EMA**) y transmisión de resultados por **Bluetooth Low Energy (BLE)**.

\---

## 📂 Contenido de la carpeta

|Archivo / Carpeta|Descripción|
|-|-|
|**`2Nets\_v2/`**|Código principal `.ino` que integra la adquisición de la IMU (6 ejes), el buffer deslizante compartido, la calibración de *pitch* en llano, la inferencia dual (**Superficie** + **Inclinación**) y el envío por BLE.|
|**`Reconoce\_Superficie\_inferencing.zip`**|Librería C++ unificada exportada desde Edge Impulse con ambos modelos cuantizados (`impulse\_handle\_1184722\_4` para superficie e `impulse\_handle\_1184771\_2` para inclinación).|
|**`biciia\_live\_ciclocomputador\_ble\_v4.html`**|Interfaz web móvil que se conecta a `BiciIA\_Live` por Web Bluetooth para mostrar las predicciones en tiempo real, lanzar la calibración (`CAL LLANO`) y exportar el registro `ruta\_telemetria\_\*.csv`.|

\---

## 🔄 Diagrama de Funcionamiento

```mermaid
flowchart LR

&#x20;   A\["IMU LSM9DS1<br/>6 ejes: acc m/s² + gyro °/s"] -->|"Temporizador micros()<br/>SAMPLE\_PERIOD\_US"| B\["Buffer deslizante compartido<br/>buf\_imu · WIN\_INC\_SAMPLES × 6"]

&#x20;   B -->|"Tramo más reciente<br/>WIN\_SUP\_SAMPLES · cada 24 muestras"| C\["Modelo Superficie<br/>namespace sup::"]

&#x20;   B -->|"Ventana completa<br/>WIN\_INC\_SAMPLES · cada 60 muestras"| D\["Modelo Inclinación<br/>namespace inc::"]

&#x20;   C -->|"EMA α = 0.65"| E\["publishPrediction"]

&#x20;   D -->|"EMA α = 0.70"| E

&#x20;   E -->|"BLE NUS · BiciIA\_Live<br/>Serial 115200"| F\["Smartphone / Monitor Serie"]

```

\---

## ⚙️ Partes Clave del Firmware

### 1\. Convivencia de dos modelos (`handles` explícitos) y ahorro de RAM

Para ejecutar los dos modelos de Edge Impulse en el mismo microcontrolador sin duplicar el SDK ni colisionar símbolos, se unifican ambos modelos dentro de `Reconoce\_Superficie\_inferencing` y se activa `#define EIDSP\_QUANTIZE\_FILTERBANK 1` antes de los `#include` para cuantizar los filtros DSP y reducir el consumo de RAM.

```cpp
#define EIDSP\_QUANTIZE\_FILTERBANK 1
#include <ArduinoBLE.h>
#include <Arduino\_LSM9DS1.h>
#include <Reconoce\_Superficie\_inferencing.h>
```

* **Superficie:** `impulse\_handle\_1184722\_4` (3 clases: `carretera`, `grava`, `sendero`).
* **Inclinación:** `impulse\_handle\_1184771\_2` (3 clases: `bajada`, `llano`, `subida`).

\---

### 2\. Lectura y temporización de los valores de la IMU (`LSM9DS1`)

En el bucle principal (`loop()`), el microcontrolador mantiene siempre actualizada la última lectura válida disponible del acelerómetro y del giroscopio, convirtiendo la aceleración de $g$ a **$\\text{m/s}^2$** ($\\times 9.80665$) para coincidir con las unidades de entrenamiento en Edge Impulse.

Para mantener una frecuencia de muestreo estable a **$119\\text{ Hz}$** sin acumular retrasos tras ejecutar `run\_classifier` ($\\approx 24\\text{ ms}$), se controla el periodo con `micros()`:

```cpp
// Mantener siempre actualizada la última lectura disponible de cada sensor
static float last\_ax = 0.0f, last\_ay = 0.0f, last\_az = 9.80665f;
static float last\_gx = 0.0f, last\_gy = 0.0f, last\_gz = 0.0f;

if (IMU.accelerationAvailable()) {
  float ax, ay, az;
  IMU.readAcceleration(ax, ay, az);
  last\_ax = ax \* 9.80665f;
  last\_ay = ay \* 9.80665f;
  last\_az = az \* 9.80665f;
}
if (IMU.gyroscopeAvailable()) {
  float gx, gy, gz;
  IMU.readGyroscope(gx, gy, gz);
  last\_gx = gx;
  last\_gy = gy;
  last\_gz = gz;
}

unsigned long now\_us = micros();
if (now\_us - last\_sample\_us < SAMPLE\_PERIOD\_US) {
  return;
}
// Evitar acumulación de atrasos tras ejecutar run\_classifier (\~24 ms)
if (now\_us - last\_sample\_us > SAMPLE\_PERIOD\_US \* 3) {
  last\_sample\_us = now\_us;
} else {
  last\_sample\_us += SAMPLE\_PERIOD\_US;
}
```

\---

### 3\. Ventanas de detección para cada modelo (Buffer deslizante compartido)

Para no duplicar memoria en la placa, ambas redes comparten un **único buffer deslizante** (`buf\_imu`) con capacidad para `WIN\_INC\_SAMPLES \* NUM\_AXES` floats (`238 \* 6 = 1428` floats), desplazando las muestras antiguas hacia la izquierda con `memmove` al llegar cada nuevo dato:

```cpp
#define SAMPLE\_RATE\_HZ      119
#define SAMPLE\_PERIOD\_US    (1000000UL / SAMPLE\_RATE\_HZ) // \~8403 us
#define NUM\_AXES            6

// Ventanas exactas de los modelos
#define WIN\_SUP\_SAMPLES     178   // 1.5 s @ 119 Hz (Superficie: impulse\_handle\_1184722\_4)
#define WIN\_INC\_SAMPLES     238   // 2.0 s @ 119 Hz (Inclinación: impulse\_handle\_1184771\_2)

// Frecuencia de inferencia (paso deslizante)
#define STEP\_SUP\_SAMPLES    60    // Inferencia de superficie cada \~0.5 s
#define STEP\_INC\_SAMPLES    119   // Inferencia de inclinación cada \~1.0 s
```

|Parámetro|Modelo de Superficie (`1184722\_4`)|Modelo de Inclinación (`1184771\_2`)|
|-|-|-|
|**Clases**|`\[0] carretera`, `\[1] grava`, `\[2] sendero`|`\[0] bajada`, `\[1] llano`, `\[2] subida`|
|**Tamaño de ventana**|`178` muestras ($1.5\\text{ s}$)|`238` muestras ($2.0\\text{ s}$)|
|**Tramo leído de `buf\_imu`**|Últimas `178` muestras (`offset = (WIN\_INC\_SAMPLES - WIN\_SUP\_SAMPLES) \* 6`)|Ventana completa (`238` muestras desde el índice `0`)|
|**Frecuencia de inferencia**|Cada `STEP\_SUP\_SAMPLES = 60` muestras ($\\approx 0.5\\text{ s}$)|Cada `STEP\_INC\_SAMPLES = 119` muestras ($\\approx 1.0\\text{ s}$)|
|**Peso nuevo en EMA**|`NEW\_WEIGHT\_SUP = 0.25f` ($\\approx 2.0\\text{ s}$ de memoria)|`NEW\_WEIGHT\_INC = 0.22f` ($\\approx 4.5\\text{ s}$ de memoria)|

\---

### 4\. Filtrado de probabilidades con Media Móvil Exponencial (EMA) e Histéresis

Las probabilidades en bruto (`res.classification\[i].value`) devueltas por cada red neuronal no se envían directamente para evitar saltos o parpadeos bruscos en terrenos irregulares. Se suavizan mediante un filtro **EMA**:

$$s\_t = w\_{\\text{new}} \\cdot x\_t + (1 - w\_{\\text{new}}) \\cdot s\_{t-1}$$

Donde $x\_t$ es la probabilidad actual en bruto, $s\_{t-1}$ el estado suavizado anterior y $w\_{\\text{new}}$ el peso asignado a la nueva predicción (`0.25` para superficie y `0.22` para inclinación).

```cpp
// Suavizado EMA con inicialización limpia en la primera lectura
for (size\_t i = 0; i < 3; i++) {
  float raw = res.classification\[i].value;
  smooth\_sup\[i] = first\_sup ? raw : (NEW\_WEIGHT\_SUP \* raw + (1.0f - NEW\_WEIGHT\_SUP) \* smooth\_sup\[i]);
}
first\_sup = false;
```

Sobre las probabilidades suavizadas se aplican dos capas de estabilidad directamente en el microcontrolador:

* **Histéresis temporal:** exige `HYST\_SUP\_N = 2` ventanas consecutivas ($\\approx 1.0\\text{ s}$) para cambiar de superficie (salvo vuelta inequívoca a carretera con `p\_car > 0.85f`) y **2 ventanas consecutivas** ($2.0\\text{ s}$) para cambiar de inclinación.
* **Umbrales híbridos en superficie:** rescate de `grava` en zona intermedia (`p\_car < P\_CAR\_MAX` y `p\_gra >= P\_GRA\_MIN || p\_no\_asfalto >= P\_NON\_CAR\_MIN`) para no perder los tramos de pista suelta frente a `sendero`.
* **Detección de parado (`isBikeStopped`):** evalúa la varianza de acelerómetro y giroscopio; solo fuerza `llano` cuando ambos están en reposo (`var\_a < 0.08f \&\& var\_g < 12.0f`) para evitar falsos "parado" al bajar planeando por asfalto liso.

\---

### 5. Autocalibración de inclinación en llano (`CAL`)
Para compensar la diferencia geométrica entre bicicletas (~9° entre el cuadro de referencia y una segunda bici), el firmware escucha el comando `"CAL"` por BLE (`rxChar`), promedia las lecturas crudas durante 1 segundo (`119` muestras), calcula el ángulo de *pitch* inicial y aplica una rotación 2D antes de insertar los datos en `buf_imu`:

$$
\theta_0 = \text{atan2}(\bar{a}_x, \bar{a}_z)
$$

```cpp
float ax_cal = last_ax * pitch_cos - last_az * pitch_sin;
float az_cal = last_ax * pitch_sin + last_az * pitch_cos;
```

\---

### 6. Comunicación BLE (`BiciIA_Live` — Nordic UART Service) e Interfaz Web

En `setup()`, la placa se anuncia como **`BiciIA_Live`** exponiendo el servicio estándar **Nordic UART Service (NUS)** en modo notificación (`BLENotify`)[cite: 5], con un intervalo de conexión rápido para minimizar la latencia. Mientras está conectada al PC por USB imprime por el Monitor Serie, y cuando va montada en la bicicleta con la *power bank* envía exactamente la misma trama por Bluetooth al móvil sin bloquear la ejecución si no hay ningún dispositivo conectado[cite: 5].

El formato compacto que recibe la interfaz web (`RX BLE:`) sigue la estructura:

```text
RX BLE: <sup_clase>,<p_car>,<p_grv>,<p_snd>,<lat_sup_ms>|<inc_clase>,<p_llano>,<p_subida>,<p_bajada>,<lat_inc_ms>
```

| Montaje en bicicleta | Móvil: Interfaz | Móvil: Ejemplo Detección | Móvil: Cálculo Compensación |
| :---: | :---: | :---: | :---: |
| <img src="../../3_Figuras/3_FigurasMontaje_2.jpg" width="220" alt="Montaje"> | <img src="../../3_Figuras/Captura_Compu.png" width="220" alt="Inicio"> | <img src="../../3_Figuras/Captura_Compu_2.png" width="220" alt="Captura"> | <img src="../../3_Figuras/Captura_Compu_Compensacion.png" width="220" alt="Inicio Captura"> |


\---

### 🛠️ Requisitos y Compilación en Arduino IDE

1. Instalar en el **Gestor de Tarjetas** el paquete *Arduino Mbed OS Nano Boards* y seleccionar **Arduino Nano 33 BLE**.
2. Instalar las librerías **`ArduinoBLE`** y **`Arduino\_LSM9DS1`**.
3. Añadir como librería `.ZIP` (`Programa → Incluir librería → Añadir biblioteca .ZIP...`) el archivo **`Reconoce\_Superficie\_inferencing.zip`**.
4. Abrir el `.ino`, compilar y cargar en la placa. En el Monitor Serie (`115200`) aparecerá:

```text
   Sistema TinyML + BLE (BiciIA\_Live) iniciado.
   ```

