# Detección de Superficie y Perfil de Pendiente en Bicicletas mediante IMU y TinyML

**Autor:** Javier (`Javier-F21`)  
**Asignatura:** Laboratorio de Sensores  
**Plataforma hardware:** Arduino Nano 33 BLE Sense (IMU 6-DOF + BLE)  
**Manuscrito del estudio de la cuestión:** [Ver artículo completo](5_Artículo/articulo_edc_imu_tinyml_bicicletas.html) *(o enlace al `.pdf` en `5_Artículo/`)*  
**Fecha:** Diciembre 2026  

---

## 📌 Introducción y Especificación del Proyecto

Este proyecto desarrolla y valida un sistema embebido de bajo coste capaz de **clasificar en tiempo real el tipo de superficie** (*carretera, grava, sendero*) y el **perfil de pendiente** (*subida, llano, bajada*) durante la práctica del ciclismo, utilizando únicamente la unidad inercial (**IMU**) integrada en un **Arduino Nano 33 BLE** y ejecutando inferencia ligera en el borde (*TinyML*) con transmisión inalámbrica por **BLE** hacia una interfaz en el smartphone.

El trabajo se estructura en dos bloques complementarios:
1. **Estudio de la cuestión (Revisión sistemática PRISMA):** Análisis de la literatura previa sobre el uso de sensores IMU en bicicletas para detección de comportamiento, caídas y calidad de superficie (ver `1_Revisión_Sistematica/` y `5_Artículo/`).
2. **Validación experimental:** Adquisición de datos en ruta real, entrenamiento y evaluación de modelos, y despliegue final embebido con visualización en tiempo real en el manillar.

---

## 🚲 Montaje en la Bicicleta

![Montaje del sistema en la bicicleta](3_Figuras/Imagen_explicacion_proceso.jpg)

* **Nodo de captura e inferencia:** Arduino Nano 33 BLE montado sobre una protoboard fijada al tubo superior del cuadro y alimentado por batería externa USB.
* **Referencia de ruta:** Ciclocomputador Polar V650 en la potencia para el registro de sesión.
* **Interfaz de usuario (HMI):** Smartphone acoplado al manillar que recibe las predicciones por **BLE** y muestra en tiempo real la superficie detectada, el perfil de pendiente, el nivel de confianza y el historial de la sesión (con opción de exportar a CSV).

---

## 🔄 Arquitectura General del Sistema

```mermaid
flowchart LR
    A[1. Montaje en bici<br/>Arduino Nano 33 BLE<br/>IMU en cuadro] --> B[2. Extracción de datos<br/>Muestreo acelerómetro<br/>y giroscopio]
    B --> C[3. Análisis y dataset<br/>CSV en crudo, filtrado<br/>y pruebas ML]
    C --> D[4. Implementación final<br/>Muestreo + Inferencia<br/>embebida en placa]
    D --> E[5. Visualización BLE<br/>Superficie + Pendiente<br/>en app del manillar]