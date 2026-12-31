# Lab_Sense — Laboratorio de Sensores (2026–2027)

**Autor:** Javier Fernández (`Javier-F21`)  
**Asignatura:** Laboratorio de Sensores  
**Plataforma hardware:** Arduino Nano 33 BLE Sense  
**Curso:** 2026–2027  

Repositorio que recopila tanto las prácticas de aprendizaje automático embebido (*TinyML*) con **Edge Impulse** como el trabajo de investigación y validación experimental sobre comportamiento de conducción y clasificación de superficies en bicicletas mediante IMU.

---

## 📂 Estructura del Repositorio

| Carpeta | Descripción |
| :--- | :--- |
| **`Practicas/`** | Desarrollo de la **Práctica 1**: ML embebido con Edge Impulse en Arduino Nano 33 BLE (Tareas 2 y 3). |
| **`Trabajo/`** | Revisión sistemática (PRISMA), código/datos experimentales, figuras y artículo final del proyecto. |

---

## 🛠️ Prácticas (Edge Impulse)

### Tarea 2 — Reconocimiento de voz (Palabra clave)
* **Objetivo:** Entrenar un modelo en Edge Impulse capaz de reconocer una palabra elegida (nombre propio) y desplegarlo en el Arduino Nano 33 BLE para encender un LED al detectarla.
* **Contenido:** Código/modelo de inferencia.

### Tarea 3 — Reconocimiento de inclinaciones (Giros)
* **Objetivo:** Clasificar las diferentes inclinaciones del microcontrolador (usando IMU y, opcionalmente, EON Tuner) y reflejar cada orientación en el LED RGB integrado:
  * **Roll positivo:** Rojo | **Roll negativo:** Rosa
  * **Pitch positivo:** Verde | **Pitch negativo:** Amarillo
  * **Yaw positivo:** Azul | **Yaw negativo:** Morado
* **Contenido:** Código/modelo de inferencia.

---

## 🚴 Trabajo de Investigación: IMU y TinyML en Bicicletas

Trabajo centrado en la detección de comportamiento de conducción y clasificación de superficies en bicicletas mediante sensores inerciales (IMU) y modelos ligeros (*TinyML*):

Detección de tipo de superficie e inclinación:


1. **Revisión sistemática (PRISMA 2020):** Búsqueda, cribado y evaluación de estudios primarios sobre reconocimiento de maniobras y superficies con IMU parecidos.
2. **Validación experimental:** Adquisición y prueba en ruta real con Arduino Nano 33 BLE.
3. **Artículo final:** Resultados, matrices de confusión, comparativas y conclusiones (`Trabajo/04_articulo_final/`).

> 💡 *Nota:* 



## 📂 Estructura General del Repositorio

```text
Lab_Sense/
├── README.md                                  # Portada principal (este documento)
├── Practicas/                                 # Práctica 1: ML embebido con Edge Impulse
│   ├── README.md
│   ├── Tarea_2_reconocer_nombre/              # Reconocimiento de voz ("Javier") + LED
│   ├── Tarea_3_reconoce_giro/                 # Clasificación de inclinaciones (Roll, Pitch, Yaw)
│   ├── LabSense_reconocimiento_de_voz_inferencing.zip
│   └── LabSense_Giros_inferencing.zip
└── Trabajo/                                   # Proyecto principal: IMU + TinyML en bicicletas
    ├── README.md                              # Introducción y especificación
    ├── 0_Introducción/                        # Documentación introductoria del proyecto
    ├── 1_Revisión_Sistematica/                # Marco PICOS, cribado PRISMA y tablas maestras
    ├── 2_Código_y_datos/
    │   ├── 1_Extracción/                      # Send_Accel_Giro_BLE.ino + captura_bici.html
    │   ├── 2_Análisis/                        # Datos en crudo (CSV), ruta verde y comparativas
    │   └── 3_Implementación_inferencia/       # Código final (muestreo + inferencia + BLE)
    ├── 3_Figuras/                             # Diagrama del sistema, montaje real y terrenos
    ├── 4_Videos/                              # Vídeos demostrativos de las pruebas en campo
    ├── 5_Artículo/                            # Manuscrito final (.html / .pdf)
    └── 6_Presentación/                        # Diapositivas Pecha Kucha (4 min)


---

## ✅ Estado de la asignatura

- [x] Práctica 1 — Tarea 2: Reconocimiento de voz (palabra clave) y despliegue en Arduino Nano 33 BLE.
- [x] Práctica 1 — Tarea 3: Reconocimiento de inclinaciones (Sensor Fusion IMU) con LED RGB.
- [x] Revisión sistemática / estado de la cuestión (PRISMA 2020 y marco PICOS).
- [x] Montaje del Arduino Nano 33 BLE en el cuadro de la bicicleta.
- [x] Código de extracción de datos (Data Logger IMU por BLE a 119 Hz).
- [x] Captura de datos IMU en ruta real en formato CSV.
- [x] Análisis de datos y evaluación de modelos (superficie y pendiente).
- [x] Entrenamiento en Edge Impulse y optimización de modelos cuantizados (`int8`).
- [x] Despliegue (*Deployment*) como librería C++ para Arduino.
- [x] Código final de inferencia en placa integrado (muestreo + análisis + envío por BLE).
- [x] Transmisión inalámbrica por BLE y visualización en tiempo real en smartphone.
- [x] Validación experimental en campo y generación de gráficas/artículo final.
- [ ] Presentación Pecha Kucha (4 min, avance automático).

---