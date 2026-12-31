# 3. Figuras

Esta carpeta recopila el material gráfico utilizado en la documentación del repositorio (`README.md`), en el artículo científico y en la presentación final del proyecto **BiciIA_Live**.

## Contenido

| Archivo | Descripción | Uso principal |
| :--- | :--- | :--- |
| **`3_FigurasMontaje_2.jpg`** | Fotografía del montaje físico del Arduino Nano 33 BLE Rev1 y la batería sobre el tubo superior de la bicicleta. | `1_Extracción/README.md`, artículo y presentación |
| **`Imagen_explicacion_proceso.jpeg`** | Diagrama visual general del proceso de detección de superficie y pendiente. | `README.md` principal, artículo y presentación |
| **`Captura_Extrac_ini.png`** | Pantalla inicial de la aplicación web de adquisición de datos (`captura_bici.html`). | `1_Extracción/README.md` |
| **`Captura_Extrac_ini_carretera_llano.png`** | Selección de clase (*carretera_llano*) antes de iniciar la grabación en `captura_bici.html`. | `1_Extracción/README.md` |
| **`Captura_Extrac_capturando.png`** | Captura durante la grabación activa de muestras vía Web Bluetooth. | `1_Extracción/README.md` |
| **`Terreno_carretera.jpg`** | Fotografía de referencia de un tramo de **carretera**. | Documentación, artículo y presentación |
| **`Terreno_Grava.jpg`** | Fotografía de referencia de un tramo de **grava**. | Documentación, artículo y presentación |
| **`Terreno_Sendero.jpg`** | Fotografía de referencia de un tramo de **sendero**. | Documentación, artículo y presentación |
| **`Captura_Compu.png`** | Inferencia en tiempo real: **Carretera** (100%) / **Llano** (99%) — `C,100,0,0,28\|L,0,99,0,0`. | `3_Implementación_inferencia/README.md` |
| **`Captura_Compu_2.png`** | Inferencia en tiempo real: **Sendero** (99%) / **Bajada** (83%) — `S,1,0,99,28\|B,83,11,5,7`. | `3_Implementación_inferencia/README.md` |
| **`Captura_Compu_Compensacion.png`** | Interfaz web tras aplicar `CAL LLANO` (`OFFSET PITCH: +9.4°`). | `3_Implementación_inferencia/README.md` |
| **`telemteria.png`** | Perfil de altitud TCX con clasificación de inclinación del Arduino y *boxplot* de pendiente real (%) por clase (salida 2026-12-27). | `2_Análisis/README.md`, artículo (`Fig. 2`) y presentación |
| **`comp arduino y real.png`** | Comparativa espacial de superficie real frente a superficie predicha por el Arduino sobre el perfil altimétrico (24,46 km). | `2_Análisis/README.md`, artículo (`Fig. 3`) y presentación |
| **`Matriz de confusion inc.png`** | Matriz de confusión de inclinación (Arduino vs. TCX real; umbrales ±1,5 %, exactitud global **54,3 %**, `n = 878`). | `2_Análisis/README.md`, artículo (`Fig. 5`) y presentación |
```[cite: 11, 12, 13, 14]

