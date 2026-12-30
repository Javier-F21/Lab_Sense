# Revisión Sistemática — Estado de la Cuestión (PRISMA 2020)

Esta carpeta documenta de forma trazable y replicable todo el proceso de revisión sistemática de la literatura seguido para elaborar el Estado de la Cuestión sobre la **caracterización de superficies de rodadura e inclinación en bicicletas convencionales mediante IMU de 6 ejes y TinyML**.

---

## 📊 Diagrama de Flujo PRISMA 2020

![Diagrama PRISMA 2020](Figura_Prisma.png)

---

## 📂 Contenido de la carpeta

| Archivo | Paso / Función | Descripción |
| :--- | :--- | :--- |
| **`metodologia_EdC.docx`** | Guía metodológica | Metodología seguida para la realización del Estado de la Cuestión científico en 7 pasos. |
| **`Paso_1_Marco_PICOS.docx`** | Paso 1 — Marco PICOS | Contextualización, pregunta de investigación (RQ), tabla PICOS, criterios de inclusión/exclusión y términos clave. |
| **`Paso2_Cribado_PRISMA_40_Registros_12I...xlsx`** | Paso 2 — Cribado PRISMA | Registro completo del cribado en dos etapas (título/abstract y texto completo), duplicados y códigos de exclusión. |
| **`Paso3_Tabla_Maestra_13_Estudios_Sensor...xlsx`** | Paso 3 — Extracción | Tabla maestra comparativa con los 13 estudios primarios analizados (hardware, sensores, algoritmos y métricas). |
| **`Paso4_Evaluacion_Calidad_y_Sesgo_13_Es...xlsx`** | Paso 4 — Calidad y sesgo | Evaluación de la calidad metodológica y riesgo de sesgo de los 13 estudios incluidos. |
| **`Figura_Prisma.png`** | Visualización | Diagrama de flujo PRISMA 2020 con el resumen numérico del proceso de selección. |

---

## 🧭 Resumen del Proceso

1. **Definición del tema y marco PICOS (`Paso_1_Marco_PICOS.docx`):**
   * **P (Población / Problema):** Bicicleta convencional no motorizada en exteriores reales (asfalto, grava y sendero; llano, subida y bajada), con sensor fijado de forma rígida al cuadro u horquilla.
   * **I (Intervención):** IMU de 6-DOF (acelerómetro + giroscopio MEMS, `fs ≥ 50 Hz`) y modelos supervisados ligeros (*TinyML* / *Edge AI*).
   * **C (Comparador):** Comparación algorítmica frente a clasificadores base (SVM, Random Forest, KNN, LDA, árboles de decisión, etc.).
   * **O (Outcomes):** Exactitud (*Accuracy*), *F1-Score*, matriz de confusión y eficiencia embebida (latencia, memoria RAM/Flash).
   * **S (Diseño):** Estudios experimentales con datos inerciales reales.

2. **Búsqueda y cribado (`Paso2_Cribado_PRISMA_...xlsx`):** Identificación en bases de datos científicas, eliminación de duplicados y cribado sistemático según los criterios derivados de PICOS.

3. **Extracción y evaluación (`Paso3` y `Paso4`):** Síntesis técnica comparativa y evaluación de calidad/sesgo de los 13 estudios primarios que sustentan el [artículo final](../5_Artículo/articulo_edc_imu_tinyml_bicicletas.html).
```[cite: 13, 14]