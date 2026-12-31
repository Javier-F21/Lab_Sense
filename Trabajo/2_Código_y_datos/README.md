# Código y Datos — Pipeline Experimental (Arduino Nano 33 BLE + TinyML)

Esta carpeta reúne el código fuente para la **extracción de datos**, los **registros en crudo y análisis** de las rutas realizadas, y la **implementación final de inferencia en tiempo real** con el modelo entrenado en **Edge Impulse** y transmitido por **BLE** al smartphone.

---

## 📂 Estructura de la carpeta

| Subcarpeta / Archivo | Fase | Contenido principal |
| :--- | :--- | :--- |
| **`1_Extracción/`** | Adquisición de datos | `Send_Accel_Giro_BLE/` (`.ino` a 119 Hz por BLE) y `captura_bici.html` (app web móvil para etiquetar y guardar `.csv`). |
| **`2_Análisis/`** | Dataset y evaluación | `Datos/` (`Datos_entrenamiento_modelo`, `Pruebas mias y bici de extraccion`, `Pruebas otro usuario y bici`), `Extracción Ruta Verde/`, `Diferencia_bicicletas.png` y `comp_bicis.pptx`. |
| **`3_Implementación_inferencia/`** | Inferencia final | `2Nets_v2/` (código final integrado), `Reconoce_Superficie_inferencing.zip` (librería exportada de Edge Impulse) y `biciia_live_ciclocomputador_ble_v4.html` (interfaz web en tiempo real). |

---

## 🔄 Flujo General del Pipeline

```mermaid
flowchart LR
    A[1_Extracción<br/>Send_Accel_Giro_BLE.ino<br/>IMU LSM9DS1 a 119 Hz] -->|BLE Nordic UART<br/>5 muestras/paquete| B[captura_bici.html<br/>Etiquetado + Descarte 3 s<br/>Archivos .csv]
    B --> C[2_Análisis<br/>Reetiquetado en 2 modelos<br/>Superficie e Inclinación]
    C --> D[Edge Impulse<br/>Entrenamiento y<br/>exportación .ZIP]
    D --> E[3_Implementación_inferencia<br/>2Nets_v2 +<br/>biciia_live_ciclocomputador_ble_v4.html]