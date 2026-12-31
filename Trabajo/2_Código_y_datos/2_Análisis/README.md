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

> Esta separación evita el desequilibrio de datos al no tener que cubrir todas las combinaciones posibles de 3 × 3 clases y permite ajustar el procesado de señal de cada red en Edge Impulse de forma óptima.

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