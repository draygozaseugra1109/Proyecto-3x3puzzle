# Alcance y Reglas de Operación — Juego 8-Puzzle (SFML 3)

## 1. Propósito del Documento
Este documento define el alcance funcional, las reglas del juego y el modo de operación programado para el proyecto **8-Puzzle** desarrollado en C++ con **SFML 3.1.0** para la materia de **Estructuras de Datos II** (Universidad Autónoma de Aguascalientes).

## 2. Objetivo del Juego y Tablero
El **8-Puzzle** consiste en una cuadrícula de $3 \times 3$ con 8 piezas numeradas del `1` al `8` y un espacio vacío (`0`). El objetivo es ordenar las piezas de `1` a `8` mediante desplazamientos hacia el espacio vacío adyacente hasta alcanzar el estado meta:

[1] [2] [3]
[4] [5] [6]
[7] [8] [ ]

## 3. Reglas de Operación del Sistema
- **Desplazamiento válido:** Solo puede moverse una ficha ubicada ortogonalmente junto al espacio vacío (arriba, abajo, izquierda o derecha). Cualquier clic fuera del tablero, sobre el espacio vacío o sobre fichas no adyacentes se ignora sin interrumpir la ejecución.
- **Resolubilidad garantizada:** Los tableros aleatorios se generan a partir del estado meta aplicando movimientos válidos sin retroceso inmediato y validando la paridad de inversiones respecto a la meta, asegurando que siempre exista solución.
- **Algoritmo de búsqueda informada A*:** El sistema evalúa los estados mediante $f(n) = g(n) + h(n)$, donde $g(n)$ es el número de movimientos realizados desde el estado actual y $h(n)$ es la **Distancia Manhattan** total de cada ficha a su posición objetivo.
- **Estructuras de datos:** Se emplean arreglos fijos (`std::array`), vectores (`std::vector`), una cola de prioridad (`std::priority_queue`) ordenada por menor $f(n)$ (desempatando por menor $h(n)$) y una tabla hash (`std::unordered_map`) para almacenar el mejor costo $g(n)$ por estado codificado y evitar expansiones redundantes.

## 4. Alcance por Modo y Nivel de Operación
- **Nivel 1 — Modo Manual Asistido:**
  - El jugador desplaza las fichas manualmente haciendo clic izquierdo sobre piezas adyacentes al espacio vacío.
  - Puede generar una nueva partida aleatoria resoluble mediante el botón **Mezclar** (reiniciando el contador de movimientos a `0`).
  - Puede solicitar una sugerencia de movimiento mediante el botón **Pista A\***, que explora el árbol de estados hasta una profundidad máxima de `14` movimientos (límite de `35,000` nodos) con heurística de Distancia Manhattan y resalta en amarillo/dorado la ficha recomendada.
- **Nivel 2 — Modo Inteligente (Resolución Paso a Paso):**
  - Toma el estado actual del tablero como punto de partida hacia el estado meta y ejecuta la búsqueda A* (hasta `250,000` nodos expandidos) para obtener la secuencia de solución.
  - Desactiva temporalmente los movimientos manuales mientras anima automáticamente cada paso de la traza cada `0.45 segundos` hasta completar el rompecabezas.

## 5. Fuera del Alcance Actual del Código
- Registro y acumulación persistente de puntuaciones en archivo con ordenamiento de ranking.
- Efectos de sonido o música de fondo dentro del programa.
- Selección de estado meta personalizado en tiempo de ejecución desde la interfaz gráfica (actualmente opera sobre el estado meta ordenado estándar `[1..8, 0]`).
