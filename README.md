# Tenis distribuido en C++ y Linux

Juego de tenis para dos jugadores con arquitectura cliente-servidor. El servidor calcula la partida y cada cliente la muestra en su ventana, comunicados por sockets TCP. Un proceso aparte registra los puntos y un bot puede jugar en lugar de una persona.

Lo desarrollé en las prácticas de **Sistemas Informáticos Industriales** (ETSIDI, Universidad Politécnica de Madrid, curso 2026-2027), a partir del código base de la asignatura.

## Arquitectura

```mermaid
flowchart LR
    C1[Cliente 1] <-->|Socket TCP| S[Servidor]
    C2[Cliente 2] <-->|Socket TCP| S
    S -->|FIFO| L[Logger]
    B[Bot] <-->|Memoria compartida| C1
```
| Programa | Qué hace |
|---|---|
| `servidor` | Mueve la pelota y las raquetas, lleva el marcador y envía el estado a los clientes |
| `cliente` | Dibuja la partida con OpenGL/GLUT y envía las teclas al servidor |
| `logger` | Muestra cada punto que recibe por una tubería con nombre |
| `bot` | Lee la posición de la pelota y decide hacia dónde mover la raqueta |

## Qué implementé

- **Sockets TCP:** el servidor admite dos jugadores, asigna una raqueta a cada uno y rechaza al resto.
- **Hilos (pthreads):** un hilo acepta conexiones y otro atiende las teclas de cada jugador, para que la partida no se detenga mientras espera.
- **Mutex:** protege la lista de conexiones, que usan a la vez el juego y el hilo que acepta jugadores.
- **FIFO:** envía cada punto del servidor al logger.
- **Memoria compartida (`mmap`):** el cliente y el bot intercambian la posición de la pelota, la raqueta y la acción.

## Cómo ejecutarlo

Necesitas Linux, CMake, un compilador de C++ y FreeGLUT. En Ubuntu:

```bash
sudo apt install build-essential cmake freeglut3-dev
git clone https://github.com/SergioDP-03/sii-56343.git
cd sii-56343/workspace
mkdir -p build && cd build
cmake .. && make
```

Abre cada programa en una terminal, en este orden:

```bash
./logger      # primero: crea la FIFO
./servidor
./cliente     # jugador 1
./cliente     # jugador 2
./bot         # opcional
```

Cada cliente pide un nombre y se conecta al servidor en `127.0.0.1:12000`. El jugador 1 usa `W` y `S`; el jugador 2 puede usar `O` y `L`. Gana quien llega antes a 3 puntos.

## Evolución

| Etiqueta | Contenido |
|---|---|
| `v1.1` | Movimiento de la pelota y las raquetas |
| `v2.1` | Logger con FIFO |
| `v3.1` | Bot con memoria compartida |
| `v4.1` | Separación en cliente y servidor, con hilos |
| `v5.1` | Sockets TCP y partida de dos jugadores |

## Créditos

Código base y guiones: [Sistemas Informáticos Industriales](https://github.com/raquelcedazo/sistemas-informaticos-industriales), de Raquel Cedazo y el profesorado de la asignatura (ETSIDI-UPM).
