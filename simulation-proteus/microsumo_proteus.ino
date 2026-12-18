// Version: Simulacion Proteus

// Declaracion de pines segun la tabla del enunciado
int botonDer = 8; // Pulsador derecho (Estrategia 2)
int botonIzq = 12; // Pulsador izquierdo (Estrategia 1)
int dirDer = 13; // Direccion motor derecho (IN3)
int velDer = 5; // Velocidad PWM motor derecho (ENB)
int dirIzq = 10; // Direccion motor izquierdo (IN1)
int velIzq = 9; // Velocidad PWM motor izquierdo (ENA)
int sensorIzq = A2; // Sensor JS40F izquierdo (PIR1)
int sensorFrente = A1; // Sensor JS40F frontal (PIR2)
int sensorDer = A0; // Sensor JS40F derecho (PIR3)
int sensorLinea = A3; // Sensor ML1 de linea blanca (IR)
int ledIzq = 6; // Led 1 indicador izquierdo
int ledDer = 4; // Led 2 indicador derecho

// Solo simulacion: el L298 necesita 2 pines de direccion por motor
int dirDer2 = 7; // siempre contraria a dirDer (IN4)
int dirIzq2 = 11; // siempre contraria a dirIzq (IN2)

// Niveles de PWM normal para L298 (0 = parado, 200 = 80% control, 255 = 100% ataque)
int velMax = 255;
int velBusqueda = 200;
int velParado = 0;

// Sentido de giro de los motores
int adelante = HIGH;
int atras = LOW;

// Umbral analogico: menor a 45 indica deteccion de linea blanca (borde del dohyo)
int umbralLinea = 45;

// Reglamento: 5 segundos obligatorios de espera antes de iniciar el combate
int esperaInicio = 5000;

// Variables para recordar la estrategia elegida y controlar la terminal virtual
int estrategia = 1;
int estadoAnterior = 0;

// Variable de tiempo para alternar movimiento en la Estrategia 2 
int tiempoAnterior = 0;
int pasoWoodpecker = 0;

void setup() {
  Serial.begin(9600); // Comunicacion con la Virtual Terminal a 9600 baudios

  // Configuracion de pines de entrada y salida
  pinMode(botonDer, INPUT_PULLUP);
  pinMode(botonIzq, INPUT_PULLUP);
  pinMode(sensorIzq, INPUT);
  pinMode(sensorFrente, INPUT);
  pinMode(sensorDer, INPUT);
  pinMode(sensorLinea, INPUT);
  pinMode(dirDer, OUTPUT);
  pinMode(dirDer2, OUTPUT);
  pinMode(velDer, OUTPUT);
  pinMode(dirIzq, OUTPUT);
  pinMode(dirIzq2, OUTPUT);
  pinMode(velIzq, OUTPUT);
  pinMode(ledIzq, OUTPUT);
  pinMode(ledDer, OUTPUT);

  // Enceramiento: motores y LEDs apagados al energizar el robot
  digitalWrite(dirDer, LOW);
  digitalWrite(dirDer2, LOW);
  digitalWrite(dirIzq, LOW);
  digitalWrite(dirIzq2, LOW);
  analogWrite(velDer, velParado);
  analogWrite(velIzq, velParado);
  digitalWrite(ledIzq, LOW);
  digitalWrite(ledDer, LOW);

  Serial.println("SISTEMA XS1 MICROSUMO ENCENDIDO - Motores parados.");
  Serial.println("Seleccione tactica: [Boton IZQ = Estrategia 1] o [Boton DER = Estrategia 2]");

  // Bucle de espera hasta que el operador presione un pulsador (devuelven LOW al presionar)
  while (digitalRead(botonIzq) == HIGH && digitalRead(botonDer) == HIGH) {
  }

  // Guardamos que estrategia eligio el operador segun el boton presionado
  if (digitalRead(botonIzq) == LOW) {
    estrategia = 1;
    digitalWrite(ledIzq, HIGH); // Prende LED izquierdo para confirmar Estrategia 1
    Serial.println(">> Boton IZQUIERDO: Estrategia 1 [Tornado]");
  } else {
    estrategia = 2;
    digitalWrite(ledDer, HIGH); // Prende LED derecho para confirmar Estrategia 2
    Serial.println(">> Boton DERECHO: Estrategia 2 [Woodpecker]");
  }

  Serial.println(">> Reglamento: Esperando 5 segundos de seguridad obligatorios...");
  delay(esperaInicio);

  // Apagamos LEDs tras la espera y arrancamos el combate
  digitalWrite(ledIzq, LOW);
  digitalWrite(ledDer, LOW);
  Serial.println(">> TIEMPO CUMPLIDO: Iniciando lectura en tiempo real de sensores.");
}

void loop() {
  // Lectura concurrente de los 4 sensores al inicio de cada ciclo (Polling)
  int linea = analogRead(sensorLinea);
  int frente = digitalRead(sensorFrente);
  int izq = digitalRead(sensorIzq);
  int der = digitalRead(sensorDer);

  // 1. (Critica): Sensor de piso ML1 detecta linea blanca (< 45)
  if (linea < umbralLinea) {
    if (estadoAnterior != 1) {
      Serial.println("[BORDE] Linea blanca: Evasion y retroceso de emergencia!");
      estadoAnterior = 1;
    }
    digitalWrite(ledIzq, LOW);
    digitalWrite(ledDer, LOW);
    digitalWrite(dirDer, atras);
    digitalWrite(dirDer2, adelante);
    digitalWrite(dirIzq, atras);
    digitalWrite(dirIzq2, adelante);
    analogWrite(velDer, velMax);
    analogWrite(velIzq, velMax);
  } else if (frente == HIGH) {
    // 2. (Ofensiva): Sensor frontal JS40F detecta al oponente (0 a 40 cm)
    if (estadoAnterior != 2) {
      Serial.println("[ATAQUE FRONTAL] Oponente centrado: Embestida al 100% PWM (LEDs ON)");
      estadoAnterior = 2;
    }
    digitalWrite(ledIzq, HIGH);
    digitalWrite(ledDer, HIGH);
    digitalWrite(dirDer, adelante);
    digitalWrite(dirDer2, atras);
    digitalWrite(dirIzq, adelante);
    digitalWrite(dirIzq2, atras);
    analogWrite(velDer, velMax);
    analogWrite(velIzq, velMax);
  } else if (izq == HIGH) {
    // 3. (Flanqueo Izquierdo): Sensor izquierdo detecta al oponente
    if (estadoAnterior != 3) {
      Serial.println("[FLANQUEO IZQ] Rival a la izquierda: Rotando a la izquierda (LED Izq ON)");
      estadoAnterior = 3;
    }
    digitalWrite(ledIzq, HIGH);
    digitalWrite(ledDer, LOW);
    digitalWrite(dirDer, adelante);
    digitalWrite(dirDer2, atras);
    digitalWrite(dirIzq, atras);
    digitalWrite(dirIzq2, adelante);
    analogWrite(velDer, velMax);
    analogWrite(velIzq, velMax);
  } else if (der == HIGH) {
    // 4. (Flanqueo Derecho): Sensor derecho detecta al oponente
    if (estadoAnterior != 4) {
      Serial.println("[FLANQUEO DER] Rival a la derecha: Rotando a la derecha (LED Der ON)");
      estadoAnterior = 4;
    }
    digitalWrite(ledIzq, LOW);
    digitalWrite(ledDer, HIGH);
    digitalWrite(dirDer, atras);
    digitalWrite(dirDer2, adelante);
    digitalWrite(dirIzq, adelante);
    digitalWrite(dirIzq2, atras);
    analogWrite(velDer, velMax);
    analogWrite(velIzq, velMax);
  } else {
    // 5. (Busqueda sin deteccion): Ejecuta la tactica elegida al inicio
    digitalWrite(ledIzq, LOW);
    digitalWrite(ledDer, LOW);

    if (estrategia == 1) {
      // Estrategia 1 (Tornado): Giro continuo sobre su eje al 80% PWM (200)
      if (estadoAnterior != 5) {
        Serial.println("[BUSQUEDA TORNADO] Sin deteccion: Girando sobre su eje al 80% PWM (Ahorro bateria)");
        estadoAnterior = 5;
      }
      digitalWrite(dirDer, atras);
      digitalWrite(dirDer2, adelante);
      digitalWrite(dirIzq, adelante);
      digitalWrite(dirIzq2, atras);
      analogWrite(velDer, velBusqueda);
      analogWrite(velIzq, velBusqueda);
    } else {
      // Estrategia 2 (Woodpecker): Alterna avance corto al centro y giro de barrido cada 600 ms sin usar delay()
      if (estadoAnterior != 6) {
        Serial.println("[BUSQUEDA WOODPECKER] Sin deteccion: Barrido activo (Avance corto + Giro al 80% PWM)");
        estadoAnterior = 6;
      }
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
        digitalWrite(dirDer2, atras);
        digitalWrite(dirIzq, adelante);
        digitalWrite(dirIzq2, atras);
        analogWrite(velDer, velBusqueda);
        analogWrite(velIzq, velBusqueda);
      } else {
        // Paso B: Gira sobre su eje escaneando con los 3 sensores JS40F
        digitalWrite(dirDer, atras);
        digitalWrite(dirDer2, adelante);
        digitalWrite(dirIzq, adelante);
        digitalWrite(dirIzq2, atras);
        analogWrite(velDer, velBusqueda);
        analogWrite(velIzq, velBusqueda);
      }
    }
  }
}