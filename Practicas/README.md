# Práctica 1 — ML Embebido con Edge Impulse (Arduino Nano 33 BLE Sense)

En esta carpeta se recoge el desarrollo de la **Práctica 1** de Laboratorio de Sensores, centrada en la creación de bases de datos, entrenamiento de modelos neuronales en **Edge Impulse** y su despliegue en tiempo real sobre un **Arduino Nano 33 BLE Sense**.

---

## 📂 Contenido de la carpeta

| Archivo / Carpeta | Descripción |
| :--- | :--- |
| **`Tarea_2_reconocer_nombre/`** | Código fuente (`.ino`) y documentación de la tarea de reconocimiento de voz. |
| **`Tarea_3_reconoce_giro/`** | Código fuente (`.ino`) y documentación de la tarea de reconocimiento de inclinaciones (IMU). |
| **`LabSense_reconocimiento_de_voz_inferencing.zip`** | Librería de Arduino exportada desde Edge Impulse para la **Tarea 2**. |
| **`LabSense_Giros_inferencing.zip`** | Librería de Arduino exportada desde Edge Impulse para la **Tarea 3**. |

---

## 🎙️ Tarea 2 — Reconocimiento de voz (Palabra clave)

**Objetivo:** Entrenar un modelo de clasificación de audio en Edge Impulse para reconocer una palabra elegida (en este caso, el nombre **"Javier"**) y desplegarlo en el Arduino Nano 33 BLE Sense para accionar el LED integrado.

### Implementación técnica
* **Sensor y muestreo:** Micrófono **PDM** en modo mono a **16 kHz** (`PDM.begin(1, EI_CLASSIFIER_FREQUENCY)`), con ganancia configurada en `127`.
* **Inferencia continua:** Implementada con `run_classifier_continuous()` y **4 *slices* por ventana de modelo** (`EI_CLASSIFIER_SLICES_PER_MODEL_WINDOW 4`), gestionando doble *buffer* de audio para evitar pérdida de muestras.
* **Librería utilizada:** `LabSense_reconocimiento_de_voz_inferencing.h`.
* **Lógica de salida (LED RGB, activo a nivel bajo `LOW`):**
  Se evalúa la clase con mayor probabilidad siempre que supere un umbral de confianza **> 0.6 (60 %)**:

| Clase detectada | Color del LED | Pines (`RED=22`, `GREEN=23`, `BLUE=24`) |
| :--- | :--- | :--- |
| **`Javier`** | 🟢 Verde | `GREEN = LOW` |
| **`ruido`** | 🔵 Azul | `BLUE = LOW` |
| **`otros`** | 🔴 Rojo | `RED = LOW` |

---

## 🧭 Tarea 3 — Reconocimiento de inclinaciones (Sensor Fusion IMU)

**Objetivo:** Desarrollar un modelo que identifique las distintas orientaciones e inclinaciones del microcontrolador (ejes *Roll*, *Pitch* y *Yaw*) e ilumine el LED RGB integrado con un color distinto para cada posición.

### Implementación técnica
* **Sensores utilizados:** Fusión de sensores (**Sensor Fusion**) mediante la IMU integrada `Arduino_LSM9DS1`:
  * **Acelerómetro** (`accX`, `accY`, `accZ`): acotado a un rango de `±2.0 g` y convertido a $m/s^2$ (`× 9.80665`).
  * **Giroscopio** (`gyrX`, `gyrY`, `gyrZ`).
* **Inferencia:** Ejecución por ventana con `run_classifier()` y tiempos de muestreo controlados por `micros()` según `EI_CLASSIFIER_INTERVAL_MS`.
* **Librería utilizada:** `LabSense_Giros_inferencing.h`.
* **Lógica de salida (LED RGB por PWM con `analogWrite`):**
  La clase ganadora se muestra si su confianza es **≥ 0.4 (40 %)**; en caso contrario el LED se apaga (`0, 0, 0`).

| Etiqueta en el modelo | Orientación | Color del LED | RGB `(r, g, b)` |
| :--- | :--- | :--- | :--- |
| **`RollPos`** | Roll positivo | 🔴 Rojo | `(255, 0, 0)` |
| **`RollNeg`** | Roll negativo | 🩷 Rosa | `(255, 50, 150)` |
| **`PitPos`** | Pitch positivo | 🟢 Verde | `(0, 255, 0)` |
| **`PitNeg`** | Pitch negativo | 🟡 Amarillo | `(255, 255, 0)` |
| **`YawPos`** | Yaw positivo | 🔵 Azul | `(0, 0, 255)` |
| **`YawNeg`** | Yaw negativo | 🟣 Morado | `(180, 0, 255)` |

---

## ⚙️ Cómo ejecutar los proyectos en Arduino IDE

1. Descarga el archivo `.zip` correspondiente a la tarea (`LabSense_reconocimiento_de_voz_inferencing.zip` o `LabSense_Giros_inferencing.zip`).
2. En **Arduino IDE**, ve a **Programa → Incluir librería → Añadir biblioteca .ZIP...** y selecciona el archivo descargado.
3. Abre el sketch `.ino` de la carpeta `Tarea_2_reconocer_nombre/` o `Tarea_3_reconoce_giro/`.
4. Selecciona la placa **Arduino Nano 33 BLE** y el puerto COM correspondiente, compila y sube el código.
5. Abre el **Monitor Serie** a **115200 baudios** (ambos programas esperan a que se abra el puerto serie con `while (!Serial);` para empezar a mostrar las predicciones).