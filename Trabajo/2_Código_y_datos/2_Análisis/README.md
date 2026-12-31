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

> Esta separación evita el desequilibrio de datos al no tener que cubrir todas las combinaciones posibles de 3×3 clases y permite ajustar el procesado de señal de cada red en Edge Impulse de forma óptima.

---

## 📊 Reto Principal: Diferencia de Geometría entre Bicicletas ($\approx 9^\circ$)

<p align="center">
  <img src="Diferencia_bicicletas.png" width="700" alt="Superposición de las dos bicicletas mostrando la diferencia de ángulo en el tubo superior donde va montado el sensor">
</p>

*(Las imágenes individuales de ambos cuadros se encuentran en [`comp_bicis.pptx`](comp_bicis.pptx)).*

### ¿Qué ocurrió al cambiar de bicicleta en Ávila?
Al probar el modelo entrenado en la **segunda bicicleta** (rutas de Las Navas del Marqués, 25 y 27 de diciembre), se detectó un problema crítico en la **predicción de inclinación**:

* **Sobreajuste al ángulo del cuadro:** Como se aprecia en la superposición superior (línea amarilla vs. línea roja en el tubo donde se sujeta la caja del sensor), la geometría de ambos cuadros presenta una **diferencia de inclinación de casi $9^\circ$** entre una bicicleta y otra.
* **Sesgo sistemático hacia `SUBIDA`:** La red neuronal había aprendido implícitamente el ángulo estático de reposo de la bicicleta de extracción. Al montar la IMU en una bicicleta con el tubo $\approx 9^\circ$ más inclinado, el modelo interpretaba el llano con ese offset gravitatorio y **clasificaba casi todo el recorrido como `SUBIDA`**, salvo en bajadas con una pendiente lo suficientemente pronunciada como para compensar esos $9^\circ$.

### Solución adoptada en la implementación final
Este hallazgo motivó añadir en la fase de inferencia (`../3_Implementación_inferencia/`) un mecanismo de **compensación de inclinación / calibración en llano (`CAL LLANO`)** que mide el offset inicial de la bicicleta antes de iniciar la ruta y corrige la orientación de la señal de aceleración respecto a la gravedad, permitiendo que el modelo sea reutilizable en cuadros con distinta geometría.

---

## 🚀 Siguiente paso
Los modelos resultantes tras este análisis y entrenamiento en Edge Impulse se exportaron como librería C++ cuantizada (`Reconoce_Superficie_inferencing.zip`) para su ejecución en tiempo real en el microcontrolador dentro de [`../3_Implementación_inferencia/`](../3_Implementación_inferencia/).