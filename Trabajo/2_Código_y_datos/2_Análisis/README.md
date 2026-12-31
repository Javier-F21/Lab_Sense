# 2. An谩lisis de Datos, Rutas de Prueba y Comparativa entre Bicicletas

Esta carpeta recoge los **registros inerciales en crudo (`.csv`)** capturados en distintas rutas reales, la **validaci贸n cruzada en campo** (misma bicicleta y bicicleta diferente) y la **reestructuraci贸n de etiquetas** realizada para entrenar los dos modelos independientes de **TinyML** en **Edge Impulse**.

---

## 馃搨 Contenido de la carpeta

| Archivo / Carpeta | Descripci贸n |
| :--- | :--- |
| **`Datos/Datos_entrenamiento_modelo/`** | Registros `.csv` seleccionados y reetiquetados para el entrenamiento final de los modelos de **Superficie** e **Inclinaci贸n**. |
| **`Datos/Pruebas mias y bici de extraccion/`** | Capturas originales y pruebas de campo realizadas con la bicicleta principal y el ciclista de referencia. |
| **`Datos/Pruebas otro usuario y bici/`** | Pruebas adicionales realizadas con otro ciclista y una bicicleta distinta para evaluar la generalizaci贸n del modelo. |
| **`Extracci贸n Ruta Verde/`** | Registros completos obtenidos durante la sesi贸n de extracci贸n inicial. |
| **`Diferencia_bicicletas.png`** | Imagen superpuesta que muestra la diferencia geom茅trica y de inclinaci贸n del tubo superior (donde se fija el sensor) entre ambas bicicletas. |
| **`comp_bicis.pptx`** | Presentaci贸n con las im谩genes comparativas de ambas bicicletas (Scott de referencia vs. segunda bicicleta de prueba). |

---

## 馃椇锔?Campa帽as de Extracci贸n y Rutas de Prueba (Siempre Rutas Distintas)

Para evitar que los modelos memorizasen un recorrido concreto y asegurar una validaci贸n realista, **tanto el entrenamiento como todas las pruebas se realizaron en rutas completamente diferentes**:

| Fecha | Fase | Ruta / Ubicaci贸n | Bicicleta / Usuario |
| :--- | :--- | :--- | :--- |
| **3 de diciembre** | Extracci贸n de datos (Entrenamiento) | **El Verde** 鈫?**Torrecilla de Valmadrid** | Bicicleta principal (referencia) |
| **8 de diciembre** | Test en campo | **Juslibol 鈥?Monzalbarba** | Bicicleta principal (referencia) |
| **19 de diciembre** | Test en campo | **Las Planas** | Bicicleta principal (referencia) |
| **25 y 27 de diciembre** | Test de generalizaci贸n (otro usuario/bici) | **Las Navas del Marqu茅s (脕vila)** | Segunda bicicleta (otro usuario) |

---

## 馃攧 De 9 categor铆as combinadas a 2 modelos independientes

Durante la fase de extracci贸n en campo (`../1_Extracci贸n/`) se grabaron **9 clases combinadas** (superficie + pendiente):
* **Carretera:** `carretera_llano`, `carretera_subida`, `carretera_bajada`
* **Grava:** `grava_llano`, `grava_subida`, `grava_bajada`
* **Sendero:** `sendero_llano`, `sendero_subida`, `sendero_bajada`

Para optimizar el aprendizaje y el rendimiento en el **Arduino Nano 33 BLE**, en esta fase de an谩lisis los archivos `.csv` se **separaron en dos problemas de clasificaci贸n independientes**:

1. **Modelo de Superficie (3 clases):** `carretera`, `grava`, `sendero` (se centra en las vibraciones e impactos de alta frecuencia).
2. **Modelo de Inclinaci贸n / Pendiente (3 clases):** `llano`, `subida`, `bajada` (se centra en la inclinaci贸n y componente gravitatoria de baja frecuencia).

> Esta separaci贸n evita el desequilibrio de datos al no tener que cubrir todas las combinaciones posibles de 3脳3 clases y permite ajustar el procesado de se帽al de cada red en Edge Impulse de forma 贸ptima.

---
## ?? Qué datos se registraban para validar el sistema (Telemetría en campo)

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

---

## 馃搳 Reto Principal: Diferencia de Geometr铆a entre Bicicletas ($\approx 9^\circ$)

<p align="center">
  <img src="Diferencia_bicicletas.png" width="700" alt="Superposici贸n de las dos bicicletas mostrando la diferencia de 谩ngulo en el tubo superior donde va montado el sensor">
</p>

*(Las im谩genes individuales de ambos cuadros se encuentran en [`comp_bicis.pptx`](comp_bicis.pptx)).*

### 驴Qu茅 ocurri贸 al cambiar de bicicleta en 脕vila?
Al probar el modelo entrenado en la **segunda bicicleta** (rutas de Las Navas del Marqu茅s, 25 y 27 de diciembre), se detect贸 un problema cr铆tico en la **predicci贸n de inclinaci贸n**:

* **Sobreajuste al 谩ngulo del cuadro:** Como se aprecia en la superposici贸n superior (l铆nea amarilla vs. l铆nea roja en el tubo donde se sujeta la caja del sensor), la geometr铆a de ambos cuadros presenta una **diferencia de inclinaci贸n de casi $9^\circ$** entre una bicicleta y otra.
* **Sesgo sistem谩tico hacia `SUBIDA`:** La red neuronal hab铆a aprendido impl铆citamente el 谩ngulo est谩tico de reposo de la bicicleta de extracci贸n. Al montar la IMU en una bicicleta con el tubo $\approx 9^\circ$ m谩s inclinado, el modelo interpretaba el llano con ese offset gravitatorio y **clasificaba casi todo el recorrido como `SUBIDA`**, salvo en bajadas con una pendiente lo suficientemente pronunciada como para compensar esos $9^\circ$.

### Soluci贸n adoptada en la implementaci贸n final
Este hallazgo motiv贸 a帽adir en la fase de inferencia (`../3_Implementaci贸n_inferencia/`) un mecanismo de **compensaci贸n de inclinaci贸n / calibraci贸n en llano (`CAL LLANO`)** que mide el offset inicial de la bicicleta antes de iniciar la ruta y corrige la orientaci贸n de la se帽al de aceleraci贸n respecto a la gravedad, permitiendo que el modelo sea reutilizable en cuadros con distinta geometr铆a.

---

## 馃殌 Siguiente paso
Los modelos resultantes tras este an谩lisis y entrenamiento en Edge Impulse se exportaron como librer铆a C++ cuantizada (`Reconoce_Superficie_inferencing.zip`) para su ejecuci贸n en tiempo real en el microcontrolador dentro de [`../3_Implementaci贸n_inferencia/`](../3_Implementaci贸n_inferencia/).