# 4. Vídeos

Esta carpeta recopila las grabaciones de vídeo realizadas con las dos bicicletas utilizadas en el proyecto **BiciIA_Live**: la bicicleta de extracción/entrenamiento y la segunda bicicleta empleada para las pruebas reales de validación en campo.

## 📂 Contenido de la carpeta

| Carpeta | Descripción |
| :--- | :--- |
| **`Bicicleta_extracción_Scott_spark_740/`** | Vídeos de prueba y extracción de datos con la bicicleta principal (**Scott Spark 740**), usada para recolectar el dataset de entrenamiento. |
| **`Bicicleta_pruebas_Scott_spark_940/`** | Vídeos de pruebas reales en ruta con la segunda bicicleta (**Scott Spark 940**), empleada para validar el sistema en un cuadro diferente y comprobar la compensación de inclinación (`CAL LLANO`). |[cite: 6]

---

## 📦 Cómo ver los vídeos divididos (`.7z` en `Bicicleta_pruebas_Scott_spark_940`)

Algunos vídeos de la carpeta **`Bicicleta_pruebas_Scott_spark_940/`** superaban el límite de **100 MB por archivo de GitHub**, por lo que se comprimieron y dividieron en varias partes (`.7z.001`, `.7z.002`, etc.) para poder subirlos al repositorio.

Para reconstruir y reproducir cualquiera de estos vídeos:
1. Descarga **todas las partes** correspondientes al mismo vídeo en una misma carpeta (por ejemplo, `video.7z.001`, `video.7z.002`, ...).
2. Haz clic derecho únicamente sobre el primer archivo (**`.7z.001`**).
3. Selecciona **7-Zip → Extraer aquí** (o el equivalente en macOS/Linux con `7z x archivo.7z.001`).
4. El programa unirá automáticamente todas las partes y generará el vídeo completo listo para reproducir.