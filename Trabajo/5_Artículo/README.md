# 5. Artículo

Esta carpeta contiene el manuscrito final del artículo académico del proyecto **BiciIA_Live**, redactado en formato **IEEE a dos columnas** para la asignatura **Laboratorio de Sensores / Redes de Sensores y TinyML** (EINA, Universidad de Zaragoza).

> **Estado:** Finalizado y listo para entrega en formato PDF.

## Contenido

| Archivo | Descripción |
| :--- | :--- |
| **`Articulo_IEEE_TinyML_IMU_Bicicleta_JFM_760152.pdf`** | Versión final del artículo en PDF lista para previsualización directa en GitHub y entrega. |
| **`Articulo_IEEE_TinyML_IMU_Bicicleta_JFM_760152-v2.docx`** | Documento fuente editable en Word (formato IEEE a dos columnas con figuras y tablas integradas). |

## Resumen del artículo
* **Título:** *Clasificación en Tiempo Real de Superficie de Rodadura e Inclinación en Bicicletas mediante IMU 6-DOF y TinyML: Revisión Sistemática y Validación Experimental Embebida*
* **Autor:** Javier Fernández (760152) — EINA, Universidad de Zaragoza

## Estructura del artículo
1. **I. Introducción:** motivación del uso de IMU 6-DOF frente a visión artificial y GPS/GNSS, planteamiento del nodo sensor autónomo (**Arduino Nano 33 BLE**, `LSM9DS1`) y pregunta de investigación (RQ).
2. **II. Metodología:** marco operativo **PICOS** (Tabla I), estrategia de búsqueda y cribado **PRISMA 2020** (Fig. 1: 40 registros identificados → 13 estudios primarios incluidos) y evaluación de calidad en cinco dominios (media global **7,23/10**).
3. **III. Síntesis del Estado de la Cuestión:** análisis por ejes técnicos (superficie e inclinación, maniobras/seguridad activa y montaje mecánico/frecuencia de muestreo) y tabla comparativa de los 13 estudios (Tabla II).
4. **IV. Validación Experimental del Prototipo:**
   * Pruebas en ruta real de montaña (**24,46 km**, 2 h 26 min, Las Navas del Marqués, Ávila) frente a referencia TCX (Garmin y Polar).
   * Resultados de clasificación, comparativa espacial y matrices de confusión en inclinación (**54,3 %**) y superficie (**55,7 %**, con **100,0 %** de sensibilidad en sendero y **74,8 %** en carretera), analizando la influencia de la baja velocidad en ascenso (< 10 km/h).
   * **A. Latencias de Inferencia Embebida (Tabla III):** comparativa entre estimación de Edge Impulse y medición real en placa (**20–30 ms** en superficie y **7–10 ms** en inclinación sobre ARM Cortex-M4F a 64 MHz, INT8).
5. **V. Discusión y Brechas Abiertas:** consolidación de las cinco brechas de investigación (`RG-1` a `RG-5`).
6. **VI. Conclusiones:** hallazgos principales y líneas de trabajo futuro (incorporación de velocidad instantánea y dataset multi-sujeto).
```[cite: 6, 7, 8, 9, 10]

¿Quieres que revisemos también algún otro `README.md` o pasamos ya a la presentación Pecha Kucha?