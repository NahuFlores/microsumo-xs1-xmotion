// Version: robot real (XMotion)

// Declaracion de pines 
int botonDer = 8; // Pulsador derecho (Estrategia 2)
int botonIzq = 12; // Pulsador izquierdo (Estrategia 1)
int dirDer = 13; // Direccion motor derecho
int velDer = 5; // Velocidad PWM motor derecho
int dirIzq = 10; // Direccion motor izquierdo
int velIzq = 9; // Velocidad PWM motor izquierdo
int sensorIzq = A2; // Sensor JS40F izquierdo
int sensorFrente = A1; // Sensor JS40F frontal
int sensorDer = A0; // Sensor JS40F derecho
int sensorLinea = A3; // Sensor ML1 de linea blanca
int ledIzq = 6; // Led 2 de la placa (D6) indicador izquierdo
int ledDer = 4; // Led 1 de la placa (D4) indicador derecho

// Niveles de PWM invertido 
int velMax = 51; // 255 - 204 = 80% de potencia (ataque controlado)
int velBusqueda = 55; // 255 - 200 = 80% de potencia (busqueda)
int velParado = 255; // 255 - 0 = motores parados

// Sentido de giro de los motores
int adelante = HIGH;
int atras = LOW;

// Umbral analogico: menor a 45 indica deteccion de linea blanca (borde del dohyo)
int umbralLinea = 45;

// Reglamento: 5 segundos obligatorios de espera antes de iniciar el combate
int esperaInicio = 5000;

// Variable para recordar la estrategia elegida
int estrategia = 1;

// Variables de tiempo para alternar movimientos 
int tiempoAnterior = 0;
int pasoWoodpecker = 0;
int evadiendoBorde = 0;
int tiempoBorde = 0;

void setup() {
  // Configuracion de pines de entrada y salida
  pinMode(botonDer, INPUT_PULLUP);
  pinMode(botonIzq, INPUT_PULLUP);
  pinMode(sensorIzq, INPUT);
  pinMode(sensorFrente, INPUT);
  pinMode(sensorDer, INPUT);
  pinMode(sensorLinea, INPUT);
  pinMode(dirDer, OUTPUT);
  pinMode(velDer, OUTPUT);
  pinMode(dirIzq, OUTPUT);
  pinMode(velIzq, OUTPUT);
  pinMode(ledIzq, OUTPUT);
  pinMode(ledDer, OUTPUT);

  // Enceramiento: motores y LEDs apagados al energizar el robot
  digitalWrite(dirDer, LOW);
  digitalWrite(dirIzq, LOW);
  analogWrite(velDer, velParado);
  analogWrite(velIzq, velParado);
  digitalWrite(ledIzq, LOW);
  digitalWrite(ledDer, LOW);

  // Bucle de espera hasta que el operador presione un pulsador (devuelven LOW al presionar)
  while (digitalRead(botonIzq) == HIGH && digitalRead(botonDer) == HIGH) {
  }

  // Guardamos que estrategia eligio el operador segun el boton presionado
  if (digitalRead(botonIzq) == LOW) {
    estrategia = 1;
    digitalWrite(ledIzq, HIGH); // Prende LED izquierdo para confirmar Estrategia 1
  } else {
    estrategia = 2;
    digitalWrite(ledDer, HIGH); // Prende LED derecho para confirmar Estrategia 2
  }

  // Reglamento: tiempo de seguridad de 5 segundos con los motores parados
  delay(esperaInicio);

  // Apagamos LEDs tras la espera y arrancamos el combate
  digitalWrite(ledIzq, LOW);
  digitalWrite(ledDer, LOW);
}

void loop() {
  // Lectura de los 4 sensores al inicio de cada ciclo
  int linea = analogRead(sensorLinea);
  int frente = digitalRead(sensorFrente);
  int izq = digitalRead(sensorIzq);
  int der = digitalRead(sensorDer);

  // Si toca la linea blanca, activa la maniobra de evasion y reinicia el cronometro
  if (linea < umbralLinea) {
    evadiendoBorde = 1;
    tiempoBorde = millis();
  }

  // 1. Maniobra de evasion de borde (retrocede 350 ms y gira 200 ms para no apuntar afuera)
  if (evadiendoBorde == 1) {
    digitalWrite(ledIzq, LOW);
    digitalWrite(ledDer, LOW);

    if (millis() - tiempoBorde < 350) {
      // Fase A: Retrocede hacia el centro del ring
      digitalWrite(dirDer, atras);
      digitalWrite(dirIzq, atras);
      analogWrite(velDer, velMax);
      analogWrite(velIzq, velMax);
    } else if (millis() - tiempoBorde < 550) {
      // Fase B: Gira sobre su eje para desviar la vista del borde
      digitalWrite(dirDer, atras);
      digitalWrite(dirIzq, adelante);
      analogWrite(velDer, velBusqueda);
      analogWrite(velIzq, velBusqueda);
    } else {
      // Termino la evasion, vuelve a evaluar sensores normalmente
      evadiendoBorde = 0;
    }
  } else if (frente == HIGH) {
    // 2. Si detecta al oponente de frente, enciende ambos LEDs y ataca
    digitalWrite(ledIzq, HIGH);
    digitalWrite(ledDer, HIGH);
    digitalWrite(dirDer, adelante);
    digitalWrite(dirIzq, adelante);
    analogWrite(velDer, velMax);
    analogWrite(velIzq, velMax);
  } else if (izq == HIGH) {
    // 3. Si detecta al oponente a la izquierda, gira a la izquierda
    digitalWrite(ledIzq, HIGH);
    digitalWrite(ledDer, LOW);
    digitalWrite(dirDer, adelante);
    digitalWrite(dirIzq, atras);
    analogWrite(velDer, velMax);
    analogWrite(velIzq, velMax);
  } else if (der == HIGH) {
    // 4. Si detecta al oponente a la derecha, gira a la derecha
    digitalWrite(ledIzq, LOW);
    digitalWrite(ledDer, HIGH);
    digitalWrite(dirDer, atras);
    digitalWrite(dirIzq, adelante);
    analogWrite(velDer, velMax);
    analogWrite(velIzq, velMax);
  } else {
    // 5. Si no detecta nada, busca al oponente segun la estrategia elegida
    digitalWrite(ledIzq, LOW);
    digitalWrite(ledDer, LOW);

    if (estrategia == 1) {
      // Estrategia 1 (Tornado): Giro continuo sobre su eje al 80% de potencia
      digitalWrite(dirDer, atras);
      digitalWrite(dirIzq, adelante);
      analogWrite(velDer, velBusqueda);
      analogWrite(velIzq, velBusqueda);
    } else {
      // Estrategia 2 (Woodpecker): Alterna avance corto y giro de barrido cada 600 ms sin usar delay
      if (millis() - tiempoAnterior >= 600) {
        tiempoAnterior = millis();
        if (pasoWoodpecker == 0) {
          pasoWoodpecker = 1;
        } else {
          pasoWoodpecker = 0;
        }
      }
      if (pasoWoodpecker == 0) {
        // Paso A: Avanza un instante hacia el centro del dohyo
        digitalWrite(dirDer, adelante);
        digitalWrite(dirIzq, adelante);
        analogWrite(velDer, velBusqueda);
        analogWrite(velIzq, velBusqueda);
      } else {
        // Paso B: Gira sobre su eje escaneando con los 3 sensores JS40F
        digitalWrite(dirDer, atras);
        digitalWrite(dirIzq, adelante);
        analogWrite(velDer, velBusqueda);
        analogWrite(velIzq, velBusqueda);
      }
    }
  }
}
