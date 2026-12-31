## 6. Presentación (Pecha Kucha)

Esta carpeta contiene la presentación final del proyecto **BiciIA_Live** en formato **Pecha Kucha**, cumpliendo el requisito de exposición oral de la asignatura **Laboratorio de Sensores**:
* **Duración total:** 4 minutos.
* **Formato:** avance automático de diapositivas (adaptado al contenido, sin obligación de mantener estrictamente 20 s por *slide*).
* **Cierre:** turno de preguntas de los compañeros.

## Contenido

| Archivo | Descripción |
| :--- | :--- |
| **`presentacion_pechakucha.pptx`** *(ajustar nombre)* | Archivo editable de la presentación con temporización automática de diapositivas. |
| **`presentacion_pechakucha.pdf`** *(opcional)* | Exportación en PDF para previsualización rápida desde GitHub. |

## Guion de la presentación (4 min)
1. **Planteamiento del problema:** por qué clasificar simultáneamente **superficie** e **inclinación** en bicicleta con una sola IMU.
2. **Revisión sistemática (PRISMA 2020):** principales hallazgos y brechas detectadas en el estado del arte.
3. **Hardware y extracción de datos:** montaje del **Arduino Nano 33 BLE Rev1**, batería y captura por Web Bluetooth.
4. **Análisis y modelado en Edge Impulse:** separación en dos redes independientes (*superficie* e *inclinación*).
5. **Implementación en tiempo real (`BiciIA_Live`):** buffer compartido, `namespaces`, suavizado EMA y envío BLE a la app móvil.
6. **Validación en campo y reto geométrico (~9°):** cambio de bicicleta (**Scott Spark 740 → 940**) y solución mediante **`CAL LLANO`**.
7. **Conclusiones.**
```[cite: 8]

Cuando tengas los nombres exactos de los archivos finales en `5_Artículo/` y `6_Presentación/`, o el PDF listo, dime y te ajusto las tablas en un momento.