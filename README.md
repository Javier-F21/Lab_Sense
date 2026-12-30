# Lab_Sense — Laboratorio de Sensores (2026–2027)

**Autor:** Javier Fernández (`Javier-F21`)  
**Asignatura:** Laboratorio de Sensores  
**Plataforma hardware:** Arduino Nano 33 BLE Sense  
**Curso:** 2026–2027  

Repositorio que recopila tanto las prácticas de aprendizaje automático embebido (*TinyML*) con **Edge Impulse** como el trabajo de investigación y validación experimental sobre comportamiento de conducción y clasificación de superficies en bicicletas mediante IMU.

---

## 📂 Estructura del Repositorio

| Carpeta | Descripción |
| :--- | :--- |
| **`Practicas/`** | Desarrollo de la **Práctica 1**: ML embebido con Edge Impulse en Arduino Nano 33 BLE (Tareas 2 y 3). |
| **`Trabajo/`** | Revisión sistemática (PRISMA), código/datos experimentales, figuras y artículo final del proyecto. |

---

## 🛠️ Prácticas (Edge Impulse)

### Tarea 2 — Reconocimiento de voz (Palabra clave)
* **Objetivo:** Entrenar un modelo en Edge Impulse capaz de reconocer una palabra elegida (nombre propio) y desplegarlo en el Arduino Nano 33 BLE para encender un LED al detectarla.
* **Contenido:** Código/modelo de inferencia.

### Tarea 3 — Reconocimiento de inclinaciones (Giros)
* **Objetivo:** Clasificar las diferentes inclinaciones del microcontrolador (usando IMU y, opcionalmente, EON Tuner) y reflejar cada orientación en el LED RGB integrado:
  * **Roll positivo:** Rojo | **Roll negativo:** Rosa
  * **Pitch positivo:** Verde | **Pitch negativo:** Amarillo
  * **Yaw positivo:** Azul | **Yaw negativo:** Morado
* **Contenido:** Código/modelo de inferencia.

---

## 🚴 Trabajo de Investigación: IMU y TinyML en Bicicletas

Trabajo centrado en la detección de comportamiento de conducción y clasificación de superficies en bicicletas mediante sensores inerciales (IMU) y modelos ligeros (*TinyML*):

Detección de tipo de superficie e inclinación:


![Diagrama del sistema](Trabajo/3_Figuras/Imagen_explicacion_proceso.jpg)

1. **Revisión sistemática (PRISMA 2020):** Búsqueda, cribado y evaluación de estudios primarios sobre reconocimiento de maniobras y superficies con IMU parecidos.
2. **Validación experimental:** Adquisición y prueba en ruta real con Arduino Nano 33 BLE.
3. **Artículo final:** Resultados, matrices de confusión, comparativas y conclusiones (`Trabajo/04_articulo_final/`).

> 💡 *Nota:* 