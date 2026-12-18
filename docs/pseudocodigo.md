# Pseudocódigo — Microsumo XS1 (Versión V2)

Algoritmo de control del firmware final para placa **XMotion (ATmega32U4)** con temporización no bloqueante mediante `millis()`.

## Configuración inicial (`setup`)

```text
INICIO

  DECLARAR pines de entrada:
    botonIzq (D12), botonDer (D8) -> INPUT_PULLUP
    sensorIzq (A2), sensorFrente (A1), sensorDer (A0) -> INPUT (digital)
    sensorLinea (A3) -> INPUT (analógico)

  DECLARAR pines de salida:
    dirDer (D13), velDer (D5), dirIzq (D10), velIzq (D9)
    ledIzq (D6), ledDer (D4)

  DEFINIR constantes:
    umbralLinea = 45          // Lectura < 45 indica línea blanca
    esperaInicio = 5000       // 5 segundos reglamentarios
    velParado, velBusqueda, velMax   // En XMotion: PWM_invertido = 255 - PWM_normal

  INICIALIZAR variables de estado:
    estrategia = 1
    pasoWoodpecker = 0
    tiempoAnterior = 0
    evadiendoBorde = 0
    tiempoBorde = 0

  // Enceramiento: asegurar motores detenidos y LEDs apagados al encender
  APAGAR motores (velParado)
  APAGAR ledIzq y ledDer

  // Espera activa hasta que el operador elija estrategia
  MIENTRAS (botonIzq == ALTO) Y (botonDer == ALTO) HACER
    ESPERAR
  FIN MIENTRAS

  SI (botonIzq == BAJO) ENTONCES
    estrategia = 1            // Tornado
    ENCENDER ledIzq
  SINO
    estrategia = 2            // Woodpecker
    ENCENDER ledDer
  FIN SI

  // Espera de seguridad reglamentaria con motores detenidos
  ESPERAR 5000 ms (delay)

  APAGAR ledIzq y ledDer

FIN CONFIGURACIÓN
```

## Ciclo principal de combate (`loop`)

```text
REPETIR INDEFINIDAMENTE

  // 1. Lectura continua de los 4 sensores (polling)
  linea  = LEER_ANALOGICO(sensorLinea)
  frente = LEER_DIGITAL(sensorFrente)
  izq    = LEER_DIGITAL(sensorIzq)
  der    = LEER_DIGITAL(sensorDer)

  // Detección de línea blanca: activa/reinicia la maniobra de evasión V2
  SI (linea < umbralLinea) ENTONCES
    evadiendoBorde = 1
    tiempoBorde = TIEMPO_ACTUAL_MS()
  FIN SI

  // PRIORIDAD 1: Evasión de borde temporizada en dos fases (sin delay)
  SI (evadiendoBorde == 1) ENTONCES
    APAGAR ledIzq y ledDer

    SI (TIEMPO_ACTUAL_MS() - tiempoBorde < 350) ENTONCES
      // Fase A (0 a 350 ms): retroceso hacia el interior del dohyo
      MOVER motores ATRÁS a velMax
    SINO SI (TIEMPO_ACTUAL_MS() - tiempoBorde < 550) ENTONCES
      // Fase B (350 a 550 ms): giro de 200 ms para desviar sensores del borde
      GIRAR sobre su eje (Der ATRÁS, Izq ADELANTE) a velBusqueda
    SINO
      // Fin de la maniobra: retomar evaluación normal
      evadiendoBorde = 0
    FIN SI

  // PRIORIDAD 2: Ataque frontal
  SINO SI (frente == ALTO) ENTONCES
    ENCENDER ledIzq y ledDer
    MOVER motores ADELANTE a velMax

  // PRIORIDAD 3: Flanqueo izquierdo
  SINO SI (izq == ALTO) ENTONCES
    ENCENDER ledIzq, APAGAR ledDer
    GIRAR a la izquierda (Der ADELANTE, Izq ATRÁS) a velMax

  // PRIORIDAD 4: Flanqueo derecho
  SINO SI (der == ALTO) ENTONCES
    APAGAR ledIzq, ENCENDER ledDer
    GIRAR a la derecha (Der ATRÁS, Izq ADELANTE) a velMax

  // PRIORIDAD 5: Búsqueda sin detección
  SINO
    APAGAR ledIzq y ledDer

    SI (estrategia == 1) ENTONCES
      // Estrategia Tornado: barrido continuo de 360° sobre su eje
      GIRAR sobre su eje (Der ATRÁS, Izq ADELANTE) a velBusqueda
    SINO
      // Estrategia Woodpecker: alterna avance y giro cada 600 ms
      SI (TIEMPO_ACTUAL_MS() - tiempoAnterior >= 600) ENTONCES
        tiempoAnterior = TIEMPO_ACTUAL_MS()
        ALTERNAR pasoWoodpecker (0 <-> 1)
      FIN SI

      SI (pasoWoodpecker == 0) ENTONCES
        MOVER motores ADELANTE a velBusqueda
      SINO
        GIRAR sobre su eje (Der ATRÁS, Izq ADELANTE) a velBusqueda
      FIN SI
    FIN SI
  FIN SI

FIN REPETIR
```