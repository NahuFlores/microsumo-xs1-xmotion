# Microsumo XS1 — Firmware XMotion y Simulación en Proteus

Software de control autónomo para un robot de categoría **Microsumo** (5 × 5 × 5 cm, máx. 100 g) basado en la placa **XMotion Micro (ATmega32U4)**, desarrollado en Arduino IDE, verificado mediante simulación en **Proteus** y ajustado de forma iterativa sobre hardware físico hasta alcanzar una versión estable (**V2**).

## Características principales

* **Control no bloqueante en tiempo real:** Uso de `millis()` dentro del `loop()` para temporización de estrategias y maniobras de evasión sin congelar la lectura continua de sensores (*polling*).
* **Espera reglamentaria de seguridad:** Retardo inicial de 5 segundos tras la selección de estrategia con motores enclavados en estado detenido.
* **Dos estrategias de búsqueda seleccionables por pulsador:** **Tornado** (defensiva) y **Woodpecker** (exploración activa).
* **Adaptación completa a hardware real:** Migración desde puente H L298 (simulación) hacia la placa XMotion con un único pin de dirección por motor y lógica de **PWM invertido**.
* **Evasión de borde V2 validada físicamente:** Máquina de estados temporizada en dos fases (retroceso + giro) para evitar oscilaciones en la línea blanca al expulsar al oponente.

---

## Arquitectura de Hardware y Pinout

El sistema opera sobre un **dohyo circular de 38,5 cm** con borde blanco de 1,25 cm y utiliza tres sensores de proximidad **JS40F** (alcance de 40 cm), un sensor de piso analógico **ML1**, dos micromotores con caja reductora, dos pulsadores con `INPUT_PULLUP` y dos LEDs indicadores integrados en placa.

| Pin | Variable | Tipo | Función en XMotion (ATmega32U4) |
| :--- | :--- | :--- | :--- |
| `D13` | `dirDer` | Output Digital | Dirección motor derecho *(en Proteus usa `D13` y `D7`)* |
| `D5` | `velDer` | Output PWM | Velocidad motor derecho |
| `D10` | `dirIzq` | Output Digital | Dirección motor izquierdo *(en Proteus usa `D10` y `D11`)* |
| `D9` | `velIzq` | Output PWM | Velocidad motor izquierdo |
| `A2` | `sensorIzq` | Input Digital | Sensor de proximidad JS40F izquierdo |
| `A1` | `sensorFrente` | Input Digital | Sensor de proximidad JS40F frontal |
| `A0` | `sensorDer` | Input Digital | Sensor de proximidad JS40F derecho |
| `A3` | `sensorLinea` | Input Analógico | Sensor de línea ML1 (línea blanca `< 45`) |
| `D12` | `botonIzq` | Input Pull-up | Selección de Estrategia 1 (**Tornado**) |
| `D8` | `botonDer` | Input Pull-up | Selección de Estrategia 2 (**Woodpecker**) |
| `D6` | `ledIzq` | Output Digital | Indicador visual izquierdo (estrategia / flanqueo) |
| `D4` | `ledDer` | Output Digital | Indicador visual derecho (estrategia / flanqueo) |

---

## Lógica de Control y Estrategias

Al energizarse, el firmware ejecuta un **enceramiento** (motores y LEDs apagados), espera la pulsación de estrategia, confirma visualmente mediante el LED correspondiente y aplica los 5 segundos reglamentarios antes de entrar al ciclo de combate.

### Jerarquía de prioridades (`loop()`)

1. **Borde del dohyo (`ML1 < 45`):** Máxima prioridad. Interrumpe cualquier acción ofensiva o de búsqueda para ejecutar la maniobra de evasión.
2. **Detección frontal (`sensorFrente == HIGH`):** Embestida frontal con ambos LEDs encendidos.
3. **Detección izquierda (`sensorIzq == HIGH`):** Giro sobre el eje hacia la izquierda hasta centrar al rival.
4. **Detección derecha (`sensorDer == HIGH`):** Giro sobre el eje hacia la derecha hasta centrar al rival.
5. **Búsqueda activa (`else`):** Ejecuta la táctica elegida al inicio al 80% de potencia:
   * **Estrategia 1 — Tornado:** Rotación continua sobre su propio eje para barrer 360° sin acercarse a los bordes. Ideal frente a oponentes agresivos.
   * **Estrategia 2 — Woodpecker:** Alterna cada **600 ms** (gestionados con `millis()`) entre un avance corto y un giro de exploración para localizar rivales pasivos fuera del rango inicial de 40 cm.

![Diagrama de flujo V2](assets/diagrama_flujo_v2.jpg)

---

## Migración de Simulación (Proteus) a Hardware Real (XMotion)

Debido a la ausencia de librerías nativas de la placa XMotion y los sensores JS40F/ML1 en Proteus, se mantuvieron dos firmwares equivalentes en lógica adaptados a las diferencias eléctricas de cada entorno.

El puente H integrado de la XMotion trabaja con **PWM invertido** (`255` detiene el motor y `0` entrega potencia máxima), por lo que las velocidades se convierten mediante la relación `PWM_invertido = 255 - PWM_normal`. Además, en el firmware físico se limitó el ataque al **80%** (`51`) para preservar tracción y evitar pérdidas de estabilidad (*efecto caballito*) por el bajo peso del chasis.

| Parámetro / Función | Simulación Proteus (Arduino Uno + L298) | Robot Físico XS1 (XMotion / Leonardo) | Comportamiento |
| :--- | :--- | :--- | :--- |
| Pines de dirección (Der / Izq) | `13` y `7` / `10` y `11` | `13` / `10` | Control de avance, retroceso y giro |
| Velocidad detenida (`velParado`) | `0` (0% PWM) | `255` (`255 - 0`) | Motores detenidos |
| Velocidad búsqueda (`velBusqueda`) | `200` (~80% PWM) | `55` (`255 - 200`) | Giro Tornado y barrido Woodpecker |
| Velocidad ataque (`velMax`) | `255` (100% PWM) | `51` (`255 - 204`, 80%) | Embestida y retrocesos controlados |

---

## Validación Física y Mejora de Evasión (V2)

* **Problema detectado en pruebas físicas (V1):** Al empujar al rival fuera del ring, el sensor frontal JS40F (40 cm de alcance) continuaba detectándolo fuera del dohyo. Apenas el robot retrocedía unos milímetros y despejaba la línea blanca, volvía a embestir hacia adelante y quedaba oscilando sobre el borde.
* **Solución implementada (V2):** Se incorporó una maniobra de evasión en **dos fases temporizadas con `millis()`**:
  1. **Fase 1 — Retroceso (350 ms):** Despega el chasis del borde blanco hacia el interior del dohyo.
  2. **Fase 2 — Giro sobre el eje (200 ms):** Desvía la línea de visión de los sensores frontales respecto del oponente expulsado.
* **Criterio de calibración:** Los 550 ms totales contemplan el diámetro reducido del dohyo (38,5 cm) y la ausencia de un sensor de línea trasero, evitando retrocesos excesivos que arriesguen la salida por el borde opuesto.

---

## Simulación en Proteus

El circuito de simulación modela la lógica completa sobre un **Arduino Uno** con driver **L298**, sensores de presencia y piso simulados, y una **Virtual Terminal** (9600 baudios) que imprime cambios de estado sin saturar el puerto serie.

![Circuito en Proteus](assets/circuito_proteus.png)

![Pruebas en Virtual Terminal](assets/virtual_terminal.png)

---

## Estructura del Repositorio

```text
microsumo-xs1-xmotion/
├── README.md
├── .gitignore
├── firmware-xmotion/
│   └── microsumo_xmotion_v2.ino     # Firmware final para hardware físico (ATmega32U4)
├── simulation-proteus/
│   ├── microsumo_proteus.ino        # Código adaptado a Arduino Uno + L298 + Serial
│   ├── microsumo_proteus.pdsprj     # Proyecto de simulación en Proteus
│   └── build/
│       └── microsumo_proteus.ino.hex
├── docs/
│   └── pseudocodigo.md              # Algoritmo en pseudocódigo
└── assets/
    ├── diagrama_flujo_v2.jpg
    ├── circuito_proteus.png
    └── virtual_terminal.png
```

---

## Compilación y Uso

### 1. Hardware físico (Placa XMotion)
1. Abrir `firmware-xmotion/microsumo_xmotion_v2.ino` en **Arduino IDE**.
2. Seleccionar la placa **Arduino Leonardo** (`Herramientas > Placa > Arduino AVR Boards > Arduino Leonardo`).
3. Seleccionar el puerto COM correspondiente y subir el sketch.

### 2. Simulación en Proteus
1. Asegurarse de tener instaladas las librerías de **Arduino** y sensores **PIR/IR** en la carpeta `LIBRARY` de Proteus.
2. Abrir `simulation-proteus/microsumo_proteus.pdsprj`.
3. Hacer doble clic sobre el Arduino Uno y cargar el archivo `.hex` ubicado en `simulation-proteus/build/` *(o recompilar `microsumo_proteus.ino` seleccionando Arduino Uno y usando `Programa > Exportar binarios compilados`)*.
4. Ejecutar la simulación y monitorear las transiciones de estado en la **Virtual Terminal**.