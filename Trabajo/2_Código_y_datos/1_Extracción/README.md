# 1. Extracción de Datos (Data Logger BLE — 119 Hz)

Esta carpeta contiene el código encargado de la **adquisición de datos inerciales (IMU 6-DOF)** en ruta real utilizando un **Arduino Nano 33 BLE Rev1** (`Send_Accel_Giro_BLE/`) y una aplicación web móvil (`captura_bici.html`) que permite controlar la grabación, etiquetar cada tramo y exportar los registros en formato `.csv` listos para **Edge Impulse**.

---

## 📂 Contenido de la carpeta

| Archivo / Carpeta | Función |
| :--- | :--- |
| **`Send_Accel_Giro_BLE/`** | Firmware `.ino` para Arduino Nano 33 BLE Rev1 (sensor **LSM9DS1**) que muestrea a **119 Hz** y transmite los datos empaquetados en binario por **BLE**. |
| **`captura_bici.html`** | Aplicación web (*Web Bluetooth*) para el smartphone: controla inicio/parada, etiqueta los tramos, descarta los primeros 3 s y guarda los archivos `.csv`. |

---

## 🔄 Diagrama de Funcionamiento

```mermaid
flowchart LR
    A[Arduino Nano 33 BLE Rev1<br/>IMU LSM9DS1 a 119 Hz] -->|Paquetes BLE NUS<br/>5 muestras / notificación| B[App Web Móvil<br/>captura_bici.html]
    B -->|Comando '1' iniciar / '0' parar| A
    B -->|Descarte inicial 3 s<br/>+ Etiquetado manual| C[Archivos CSV<br/>categoria.timestamp.csv]
```

---

## 🚲 Montaje, Ubicación y Alimentación

* **Ubicación en el cuadro:** El sensor se coloca en el **tubo del cuadro justo detrás del eje/pipa de dirección** (en lugar del manillar) para reducir el ruido provocado por los giros bruscos, la vibración de los brazos y el movimiento del ciclista.
* **Fijación:** La placa y la batería van sujetas de forma rígida e inmóvil dentro de una caja/soporte con bridas para evitar holguras que falseen la señal de la IMU.
* **Alimentación autónoma:** Dado que el Arduino Nano 33 BLE opera a $3.3\text{ V}$ y no incluye cargador LiPo integrado, se alimenta mediante un **powerbank compacto USB** conectado directamente al puerto micro-USB (solución segura, regulada y con decenas de horas de autonomía).



| Montaje en bicicleta | Móvil: Interfaz | Móvil: Capturando datos | Móvil: Inicio de captura |
| :---: | :---: | :---: | :---: |
| <img src="../../3_Figuras/3_FigurasMontaje_2.jpg" width="220" alt="Montaje"> | <img src="../../3_Figuras/Captura_Extrac_ini.png" width="220" alt="Inicio"> | <img src="../../3_Figuras/Captura_Extrac_capturando.png" width="220" alt="Captura"> | <img src="../../3_Figuras/Captura_Extrac_ini_carretera_llano%20(1).png" width="220" alt="Inicio Captura"> |

---

## ⚙️ Arquitectura de Comunicación BLE y Muestreo

* **Sensor y frecuencia:** Se utiliza la IMU de 6 ejes integrada **LSM9DS1** (acelerómetro triaxial + giroscopio triaxial) muestreando a **119 Hz** (un dato cada $\approx 8.4\text{ ms}$). Se prescinde del magnetómetro para evitar distorsiones metálicas del cuadro y porque la superficie y la pendiente dependen únicamente de las vibraciones/impactos y del ángulo respecto a la gravedad.
* **Conversión de unidades en placa:** La aceleración se convierte directamente de $g$ a **$m/s^2$** ($\times 9.80665$) en el microcontrolador para mantener compatibilidad directa con **Edge Impulse**.
* **Empaquetado binario (sin saturar BLE):** Bluetooth Low Energy (BLE) no está diseñado para enviar cadenas de texto largas a más de 100 muestras por segundo de una en una. Para evitar saturar el enlace y perder paquetes:
  * Se emplea el servicio estándar **Nordic UART (`NUS`)** bajo el nombre `BiciIMU_Rev1` con intervalo de conexión rápido (`7.5 ms – 15 ms`).
  * El Arduino agrupa **5 muestras por cada notificación BLE** ($\approx 24\text{ notificaciones/s}$), empaquetándolas en una estructura binaria compacta (`timestamp`, `accX`, `accY`, `accZ`, `gyroX`, `gyroY`, `gyroZ`; **28 bytes por muestra**).
* **Indicadores LED en la placa:**
  * 🔴 **Rojo:** Inicializando IMU.
  * 🔵 **Azul:** Listo / esperando conexión o en pausa.
  * 🟢 **Verde:** Grabando y transmitiendo datos.

---

## 📱 Interfaz Móvil (`captura_bici.html`)

La aplicación web se abre en Chrome en Android (*Web Bluetooth* requiere HTTPS o `localhost`, por lo que puede alojarse en GitHub Pages o servirse en local):

* Botones grandes pensados para usar en paradas rápidas o con guantes.
* Al pulsar una categoría envía `'1'` al Arduino y aplica un **descarte inicial automático de 3 segundos (*warm-up*)** para eliminar el movimiento de tocar la pantalla.
* Mantiene la pantalla activa (`Wake Lock`) durante la ruta y acumula el tiempo total grabado por cada categoría.
* Al parar envía `'0'` y guarda el archivo automáticamente en una subcarpeta con fecha y hora (`DatosBici_Arduino_YYYY-MM-DD_HH-mm/`).

<!-- Cuando subas la captura a Trabajo/3_Figuras/, descomenta la línea de abajo -->
<!-- ![Interfaz de captura en el móvil](../../3_Figuras/captura_html_movil.png) -->

*(Espacio reservado para la captura de pantalla de `captura_bici.html`).*

---

## 📊 Cómo se representan y estructuran los datos (`.csv`)

Cada tramo grabado se guarda como un archivo independiente con el formato:

```text
<categoria>.<timestamp_ms>.csv
```

En su interior, cada archivo contiene la siguiente cabecera y valores numéricos con 4 decimales:

```csv
timestamp,accX,accY,accZ,gyroX,gyroY,gyroZ
0,0.1234,-3.4567,9.1234,0.5123,-1.2045,0.0891
8,0.1502,-3.4120,9.0875,0.4890,-1.1932,0.0940
...
```

| Columna | Descripción | Unidad |
| :--- | :--- | :--- |
| **`timestamp`** | Tiempo relativo desde la primera muestra válida (tras los 3 s de descarte) | ms |
| **`accX`, `accY`, `accZ`** | Aceleración lineal triaxial | $m/s^2$ |
| **`gyroX`, `gyroY`, `gyroZ`** | Velocidad angular triaxial | $^\circ/s$ |

### Etiquetado en captura vs. separación de modelos
Durante la extracción en ruta se capturaron **9 categorías combinadas** (superficie + pendiente):
* **Carretera:** `carretera_llano`, `carretera_subida`, `carretera_bajada`
* **Grava:** `grava_llano`, `grava_subida`, `grava_bajada`
* **Sendero:** `sendero_llano`, `sendero_subida`, `sendero_bajada`

> Posteriormente, en la fase de análisis (`../2_Análisis/`), estos mismos registros se separaron en **dos modelos independientes** reetiquetando los archivos por **superficie** (`carretera`, `grava`, `sendero`) y por **inclinación** (`llano`, `subida`, `bajada`) para optimizar el entrenamiento en Edge Impulse.