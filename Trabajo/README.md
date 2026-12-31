# Detección de Superficie y Perfil de Pendiente en Bicicletas mediante IMU y TinyML

**Autor:** Javier (`Javier-F21`)  
**Asignatura:** Laboratorio de Sensores  
**Plataforma hardware:** Arduino Nano 33 BLE Sense (IMU 6-DOF + BLE)  
**Manuscrito del estudio de la cuestión:** [Ver artículo completo](5_Artículo/articulo_edc_imu_tinyml_bicicletas.html) *(o versión PDF en `5_Artículo/`)*  
**Fecha:** Diciembre 2026  
Repositorio completo de la asignatura **Laboratorio de Sensores**, que recopila tanto las **prácticas de aprendizaje automático embebido (*TinyML*) con Edge Impulse** como el **proyecto de investigación y validación experimental** sobre detección de superficie y perfil de pendiente en bicicletas mediante IMU y *TinyML* (`BiciIA Live`).

---

## 📌 Resumen del Proyecto

Este proyecto desarrolla y valida un sistema embebido capaz de **clasificar en tiempo real el tipo de superficie** (*carretera*, *grava*, *sendero*) y el **perfil de pendiente** (*subida*, *llano*, *bajada*) durante la práctica del ciclismo. Todo el procesado y la inferencia se ejecutan de forma local (**TinyML**) sobre un **Arduino Nano 33 BLE** fijado al cuadro de la bicicleta, enviando los resultados de forma inalámbrica mediante **BLE** a una interfaz en el smartphone montado en el manillar.

---

## 🔄 Proceso y Funcionamiento del Sistema

![Diagrama del sistema](3_Figuras/Imagen_explicacion_proceso.jpeg)

El flujo de trabajo seguido en el proyecto consta de 6 fases:

1. **Montaje en la bicicleta:** Arduino Nano 33 BLE con IMU de 6 ejes (acelerómetro + giroscopio) fijado al tubo superior del cuadro y alimentado por batería externa USB.
2. **Extracción de datos:** Muestreo continuo de la IMU a 100 Hz en ruta real, etiquetando los distintos tramos y guardando los registros en archivos CSV en bruto.
3. **Dataset y análisis:** Filtrado y segmentación en ventanas de 1500 ms, análisis espectral/temporal, correlación y balanceo de clases (*superficie*: carretera, grava, sendero; *pendiente*: subida, llano, bajada).
4. **Entrenamiento en Edge Impulse:** Extracción de características (DSP), optimización con EON Tuner y generación de modelos cuantizados (`int8`) para microcontrolador.
5. **Despliegue (*Deployment*):** Exportación del modelo unificado como librería C++ optimizada en memoria RAM/Flash para el Arduino Nano 33 BLE.
6. **Inferencia en tiempo real:** Captura de ventanas IMU, inferencia continua en placa (<30 ms) y transmisión inalámbrica por **BLE** al smartphone en el manillar para visualizar la superficie y la pendiente detectadas.

---

## 🚲 Montaje Real y Terrenos Evaluados

| Montaje en bicicleta | Terreno: Carretera | Terreno: Grava | Terreno: Sendero |
| :---: | :---: | :---: | :---: |
| <img src="3_Figuras/3_FigurasMontaje_2.jpg" width="220" alt="Montaje"> | <img src="3_Figuras/Terreno_carretera.jpg" width="220" alt="Carretera"> | <img src="3_Figuras/Terreno_Grava.jpg" width="220" alt="Grava"> | <img src="3_Figuras/Terreno_Sendero.jpg" width="220" alt="Sendero"> |
---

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

## ✅ Estado del proyecto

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

