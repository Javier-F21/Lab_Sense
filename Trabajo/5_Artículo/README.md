# 5. Artículo

Esta carpeta contiene el manuscrito del artículo académico del proyecto **BiciIA_Live**, redactado para la asignatura **Laboratorio de Sensores**.

> **Estado:** En desarrollo / pendiente de versión final en PDF.

## Contenido previsto

| Archivo | Descripción |
| :--- | :--- |
| **`articulo_edc_imu_tinyml_bicicletas.html`** | Borrador/versión web del artículo con la revisión sistemática PRISMA (13 estudios primarios), tablas de calidad/sesgos y validación experimental con Arduino Nano 33 BLE. |
| **`articulo_edc_imu_tinyml_bicicletas.pdf`** *(pendiente)* | Exportación final en PDF lista para su entrega y previsualización directa en GitHub. |

## Estructura del artículo
1. **Introducción y estado de la cuestión:** brechas de investigación identificadas (clasificación conjunta superficie × pendiente, falta de perfilado TinyML en MCU, sesgo de sujeto único, confusión velocidad-firme y ausencia de matrices de confusión).
2. **Metodología (Revisión sistemática PRISMA 2020):** criterios de inclusión/exclusión, cribado y evaluación de calidad de los 13 estudios primarios.
3. **Hardware y adquisición de datos:** prototipo con **Arduino Nano 33 BLE Rev1** (`LSM9DS1`), montaje sobre el cuadro y app Web Bluetooth.
4. **Implementación TinyML en tiempo real:** convivencia de dos modelos (*superficie* e *inclinación*), suavizado EMA, transmisión BLE y autocalibración de *pitch* (`CAL LLANO`).
5. **Validación experimental en campo:** resultados en ruta real, matrices de confusión y comparativa entre bicicletas (**Scott Spark 740** y **Scott Spark 940**).
6. **Conclusiones y trabajo futuro.**
```[cite: 7, 8]

---


