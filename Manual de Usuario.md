# Manual de Usuario — Juego 8-Puzzle (SFML 3)

## 1. Descripción General
Este programa es una implementación gráfica e interactiva del clásico rompecabezas deslizante **8-Puzzle** desarrollado en C++ con la biblioteca **SFML 3.1.0**. El objetivo del juego es ordenar las 8 fichas numeradas del `1` al `8` dentro de una cuadrícula de $3 \times 3$, dejando el espacio vacío (`0`) en la esquina inferior derecha:

[1] [2] [3]
[4] [5] [6]
[7] [8] [ ]

## 2. Inicio de la Aplicación
1. Ejecuta el programa desde la consola (`Proyectazo.exe` en Windows o `./Proyectazo` en Linux).
2. En la terminal aparecerá el mensaje de bienvenida solicitando tu identificador de jugador:

Ingresa tu alias para la partida:

3. Escribe tu alias (sin espacios) y presiona **Enter**.
4. Se abrirá automáticamente la ventana gráfica (`480 × 530` píxeles) con el título `8-Puzzle SFML 3 - <tu_alias>` y un tablero inicial mezclado aleatoriamente (garantizado con solución).

## 3. Interfaz Gráfica del Programa
La ventana principal está dividida en tres secciones:
- **Panel Superior (Información de Partida):** Muestra el alias del jugador activo y el contador en tiempo real de movimientos realizados (`Jugador: <alias> | Movs: 0`).
- **Panel Central (Tablero 3 × 3):**
  - **Fichas azules (`1` a `8`):** Piezas móviles del rompecabezas.
  - **Casilla gris oscuro:** Espacio vacío disponible para deslizar una ficha adyacente.
  - **Ficha amarilla/dorada:** Pieza resaltada cuando solicitas una pista mediante el algoritmo A*.
- **Panel Inferior (Barra de Controles):** Contiene tres botones interactivos:
  - **Pista A\*** (botón verde)
  - **Resolver A\*** (botón morado)
  - **Mezclar** (botón naranja)

## 4. Guía de Controles y Modos de Uso

### A. Modo Manual (Mover fichas con el ratón)
1. Ubica una ficha numerada que se encuentre inmediatamente arriba, abajo, a la izquierda o a la derecha del espacio vacío.
2. Haz **clic izquierdo** sobre dicha ficha.
3. Si el movimiento es válido, la ficha se deslizará hacia el espacio libre, el contador de movimientos aumentará en `1` y en la consola se mostrará el progreso junto con la **Distancia Manhattan** restante hacia la solución:

Movimientos: 1 | Manhattan: 11

4. Los clics sobre fichas no adyacentes, sobre el espacio vacío o fuera del tablero son ignorados automáticamente.
5. Al ordenar todas las fichas de `1` a `8`, la consola notificará que completaste el rompecabezas junto con el total de movimientos empleados.

### B. Solicitar Sugerencia de Jugada (Pista A*)
1. Haz **clic izquierdo** sobre el botón verde **Pista A\***.
2. El algoritmo de búsqueda informada A* evaluará los estados alcanzables desde la posición actual (hasta una profundidad de 14 niveles usando la heurística de Distancia Manhattan).
3. La ficha recomendada para mover se iluminará en **color amarillo/dorado** dentro del tablero y su índice aparecerá en la consola.
4. Haz clic sobre la ficha iluminada para realizar el movimiento sugerido.

### C. Modo Inteligente / Resolución Automática (Resolver A*)
1. Haz **clic izquierdo** sobre el botón morado **Resolver A\***.
2. El motor A* calculará la trayectoria óptima (menor número de movimientos posibles) desde la configuración actual hasta el tablero ordenado.
3. El programa bloqueará temporalmente los clics manuales sobre el tablero y ejecutará automáticamente cada movimiento paso a paso cada `0.45 segundos`, actualizando la pantalla y el contador hasta resolver el juego por completo.

### D. Reiniciar y Generar Nuevo Tablero (Mezclar)
1. Haz **clic izquierdo** sobre el botón naranja **Mezclar** en cualquier momento de la partida.
2. El sistema generará una nueva configuración aleatoria resoluble (aplicando 18 movimientos válidos sin retroceso desde el estado meta), reiniciará el contador `Movs` a `0` y detendrá cualquier animación o pista activa.

## 5. Cierre del Programa
Para salir del juego, haz clic en el botón de cerrar (`X`) en la esquina superior derecha de la ventana gráfica.
