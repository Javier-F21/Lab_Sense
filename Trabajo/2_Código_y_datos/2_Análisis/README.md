# 2. Análisis de Datos, Rutas de Prueba y Comparativa entre Bicicletas

Esta carpeta recoge los **registros inerciales en crudo (`.csv`)** capturados en distintas rutas reales, la **validación cruzada en campo** (misma bicicleta y bicicleta diferente) y la **reestructuración de etiquetas** realizada para entrenar los dos modelos independientes de **TinyML** en **Edge Impulse**.

---

## 📂 Contenido de la carpeta

| Archivo / Carpeta | Descripción |
| :--- | :--- |
| **`Datos/Datos_entrenamiento_modelo/`** | Registros `.csv` seleccionados y reetiquetados para el entrenamiento final de los modelos de **Superficie** e **Inclinación**. |
| **`Datos/Pruebas mias y bici de extraccion/`** | Capturas originales y pruebas de campo realizadas con la bicicleta principal y el ciclista de referencia. |
| **`Datos/Pruebas otro usuario y bici/`** | Pruebas adicionales realizadas con otro ciclista y una bicicleta distinta para evaluar la generalización del modelo. |
| **`Extracción Ruta Verde/`** | Registros completos obtenidos durante la sesión de extracción inicial. |
| **`Diferencia_bicicletas.png`** | Imagen superpuesta que muestra la diferencia geométrica y de inclinación del tubo superior (donde se fija el sensor) entre ambas bicicletas. |
| **`comp_bicis.pptx`** | Presentación con las imágenes comparativas de ambas bicicletas (Scott de referencia vs. segunda bicicleta de prueba). |

---

## 🗺️ Campañas de Extracción y Rutas de Prueba (Siempre Rutas Distintas)

Para evitar que los modelos memorizasen un recorrido concreto y asegurar una validación realista, **tanto el entrenamiento como todas las pruebas se realizaron en rutas completamente diferentes**:

| Fecha | Fase | Ruta / Ubicación | Bicicleta / Usuario |
| :--- | :--- | :--- | :--- |
| **3 de diciembre** | Extracción de datos (Entrenamiento) | **El Verde** → **Torrecilla de Valmadrid** | Bicicleta principal (referencia) |
| **8 de diciembre** | Test en campo | **Juslibol – Monzalbarba** | Bicicleta principal (referencia) |
| **19 de diciembre** | Test en campo | **Las Planas** | Bicicleta principal (referencia) |
| **25 y 27 de diciembre** | Test de generalización (otro usuario/bici) | **Las Navas del Marqués (Ávila)** | Segunda bicicleta (otro usuario) |

---

## 🔄 De 9 categorías combinadas a 2 modelos independientes

Durante la fase de extracción en campo (`../1_Extracción/`) se grabaron **9 clases combinadas** (superficie + pendiente):

* **Carretera:** `carretera_llano`, `carretera_subida`, `carretera_bajada`
* **Grava:** `grava_llano`, `grava_subida`, `grava_bajada`
* **Sendero:** `sendero_llano`, `sendero_subida`, `sendero_bajada`

Para optimizar el aprendizaje y el rendimiento en el **Arduino Nano 33 BLE**, en esta fase de análisis los archivos `.csv` se **separaron en dos problemas de clasificación independientes**:

1. **Modelo de Superficie (3 clases):** `carretera`, `grava`, `sendero` (se centra en las vibraciones e impactos de alta frecuencia).
2. **Modelo de Inclinación / Pendiente (3 clases):** `llano`, `subida`, `bajada` (se centra en la inclinación y componente gravitatoria de baja frecuencia).

> Esta separación evita el desequilibrio de datos al no tener que cubrir todas las combinaciones posibles de $3 \times 3$ clases y permite ajustar el procesado de señal de cada red en Edge Impulse de forma óptima.

---

## 📈 Qué datos se registraban para validar el sistema (Telemetría en campo)

Para comprobar de forma objetiva si los modelos funcionaban correctamente en rutas reales, la aplicación web exportaba un registro `.csv` en cada salida (por ejemplo, **`ruta_telemetria_2026-12-19.csv`** en Las Planas, con **397 tramos** registrados entre las `10:19:34` y las `11:54:52`).

Posteriormente, estos registros se cruzaban temporalmente con la **referencia real (GPX / TCX / CSV del Polar V650)** —que aporta coordenadas GPS, altitud barométrica, distancia y velocidad— para calcular la pendiente real ($\Delta\text{altitud}/\Delta\text{distancia}$) y generar matrices de confusión y métricas de precisión.

### Estructura del archivo de telemetría (`ruta_telemetria_*.csv`)

```csv
Tramo,Hora,Superficie,Inclinacion,Confianza,Prob_Carretera,Prob_Grava,Prob_Sendero,Prob_Bajada,Prob_Llano,Prob_Subida,Tipo
1,10:19:34,CARRETERA,LLANO,100/58%,100,0,0,19,58,23,AUTO
2,10:19:48,CARRETERA,BAJADA,100/42%,100,0,0,42,41,17,AUTO
...
395,11:54:39,GRAVA,BAJADA,57/60%,31,57,11,60,39,1,AUTO
396,11:54:41,CARRETERA,BAJADA,71/47%,71,24,5,47,52,1,AUTO
397,11:54:52,CARRETERA,LLANO,99/83%,99,0,0,17,83,0,AUTO
```

| Columna | Descripción |
| :--- | :--- |
| **`Tramo` / `Hora`** | Identificador secuencial del segmento y marca de tiempo (`HH:MM:SS`) para sincronizar con el track GPX/TCX. |
| **`Superficie` / `Inclinacion`** | Clase final asignada en tiempo real por cada modelo (`CARRETERA`, `GRAVA`, `SENDERO` y `BAJADA`, `LLANO`, `SUBIDA`). |
| **`Confianza`** | Probabilidad máxima reportada por cada red en formato `SUP%/INC%` (p. ej. `100/58%`). |
| **`Prob_Carretera`, `Prob_Grava`, `Prob_Sendero`** | Distribución completa de probabilidades (%) de la red de **Superficie** en bruto. |
| **`Prob_Bajada`, `Prob_Llano`, `Prob_Subida`** | Distribución completa de probabilidades (%) de la red de **Inclinación** en bruto. |
| **`Tipo`** | Modo de registro (`AUTO` cuando la clasificación es emitida automáticamente por el sistema). |

### Resumen estadístico de las probabilidades en Las Planas ($n = 397$)

| Clase | Media (%) | Mediana (%) | Desv. Est. (%) | Mín. – Máx. (%) |
| :--- | :---: | :---: | :---: | :---: |
| `Prob_Carretera` | 67.82 | 77.00 | 35.12 | 0 – 100 |
| `Prob_Grava` | 6.26 | 1.00 | 11.60 | 0 – 68 |
| `Prob_Sendero` | 25.80 | 13.00 | 30.11 | 0 – 99 |
| `Prob_Bajada` | 19.96 | 12.00 | 22.16 | 0 – 99 |
| `Prob_Llano` | 38.93 | 41.00 | 24.08 | 0 – 99 |
| `Prob_Subida` | 40.98 | 36.00 | 32.68 | 0 – 100 |

> **¿Por qué se guardaban las 6 probabilidades en bruto?**
> Conservar `Prob_*` además de la etiqueta final permite auditar si los errores proceden de la red neuronal en sí (`argmax` en bruto) o de los umbrales y filtros temporales aplicados posteriormente en el código C++ (histéresis/suavizado). Por ejemplo, en la ruta de **Las Planas**, frente a la pendiente real del GPX con umbral $\pm 1.5\%$, la precisión en inclinación fue del **53.8 %** en bruto y **56.2 %** en el CSV original (subiendo al **60.4 %** con umbral $\pm 3.0\%$).

---

## 📊 Reto Principal: Diferencia de Geometría entre Bicicletas ($\approx 9^\circ$)

<p align="center">
  <img src="Diferencia_bicicletas.png" width="700" alt="Superposición de las dos bicicletas mostrando la diferencia de ángulo en el tubo superior donde va montado el sensor">
</p>

*(Las imágenes individuales de ambos cuadros se encuentran en [`comp_bicis.pptx`](comp_bicis.pptx)).*

### 1. Qué ocurrió al cambiar de bicicleta (Las Navas del Marqués, 25 y 27 de diciembre)

Al probar el sistema con **otra bicicleta y otro usuario** (para validar que el modelo no dependía de un único ciclista ni de una sola ruta), se observaron dos comportamientos muy distintos:

* **Modelo de Superficie (funcionó correctamente):** La clasificación de *carretera / grava / sendero* depende principalmente de las **vibraciones dinámicas** (frecuencia y energía en acelerómetro y giroscopio). Como esas vibraciones apenas cambian al girar unos grados el sensor, el modelo siguió diferenciando bien el asfalto limpio, la grava y los tramos rotos de sendero.
* **Modelo de Inclinación (sesgo sistemático hacia `SUBIDA`):** En la imagen superpuesta se observa claramente la diferencia entre ambas geometrías:
  * **Línea roja:** bicicleta principal con la que se tomaron los datos de entrenamiento.
  * **Línea amarilla:** segunda bicicleta utilizada en las pruebas de Ávila.
  * **Bloque azul:** caja con el Arduino Nano 33 BLE y la batería fijados sobre el tubo superior en la misma posición relativa.

La red neuronal de inclinación lee la **proyección estática del vector gravedad** en los ejes del acelerómetro. Como el tubo superior de la segunda bicicleta (amarilla) está **casi $9^\circ$ más inclinado hacia arriba** respecto al cuadro de referencia (rojo), en llano la IMU ya mide la misma componente longitudinal de gravedad que la bicicleta original en una cuesta arriba. No se trata de un fallo de aprendizaje, sino de un **sesgo de ángulo de montaje (*mounting-angle bias*)** que provocaba que casi toda la ruta se clasificase como **`SUBIDA`**, salvo en bajadas con una pendiente lo bastante pronunciada como para compensar esos $9^\circ$.

### 2. Cómo se solucionó sin reentrenar la red (Calibración en llano)

Para que el sistema funcione en **cualquier bicicleta y para cualquier usuario** sin necesidad de reentrenar los modelos en Edge Impulse, se añadió en la implementación final (`../3_Implementación_inferencia/`) un mecanismo de **autocalibración en llano (`CAL LLANO`)**:

1. **Medición del vector de gravedad en parado:** Antes de iniciar la ruta, con la bicicleta apoyada en terreno llano durante 1–2 segundos, se calcula el promedio de $(a_x, a_y, a_z)$.
2. **Cálculo del desfase de cabeceo (*pitch*):** Se determina el ángulo de inclinación del cuadro actual respecto al plano de referencia de la bicicleta de entrenamiento.
3. **Rotación 2D de cada muestra:** Antes de introducir los datos en el buffer del modelo de **inclinación**, se aplica una matriz de rotación 2D sobre $(a_x, a_z)$ para llevar virtualmente la señal al plano de la bicicleta roja original.

> *Nota bibliográfica:* Esta misma necesidad de trasladar los datos de bicicletas con distintos ángulos de montaje a un sistema de coordenadas común mediante calibración respecto a la gravedad está documentada en la literatura de clasificación de vías con bicicletas.

---

## 🚀 Siguiente paso

Los modelos resultantes tras este análisis y entrenamiento en Edge Impulse se exportaron como librería C++ cuantizada (`Reconoce_Superficie_inferencing.zip`) para su ejecución en tiempo real en el microcontrolador dentro de [`../3_Implementación_inferencia/`](../3_Implementación_inferencia/).