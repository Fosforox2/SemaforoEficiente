#include <Arduino.h>

#define VerdeC          40
#define AmarilloC       39
#define RojoC           38
#define VerdeP          37
#define RojoP           36
#define BOOT_Emergencia 0

const int ciclosMinimos = 6;
const int ciclosMaximos = 30;
const float dt = 0.5;
const float tasaPeatones = 7.0;
const float tasaCoches = 5.0;
const float pasoPeaton = 0.7;
const float pasoCoche  = 0.7;

const unsigned long tiempoParpadeo = 500;
const unsigned long debounceTime = 200;
unsigned long ultimoCambio = 0;

bool ultimoEstadoBoton = HIGH;

int pLeft = 0;
int pRight = 0;
int c1 = 0;
int c2 = 0;

volatile bool emergenciaActiva = false;
volatile bool flagCambioEmergencia = false;  

enum Estado {
    cochesVerde,
    peatonesVerde,
    emergencia,
    modoReposo
};

Estado estadoActual = cochesVerde;
int ciclosDesdeCambio = 0;

void IRAM_ATTR isrBotonEmergencia() {
  flagCambioEmergencia = true;  
}

void setup() {
  pinMode(VerdeC, OUTPUT);
  pinMode(AmarilloC, OUTPUT);
  pinMode(RojoC, OUTPUT);
  pinMode(RojoP, OUTPUT);
  pinMode(VerdeP, OUTPUT);
  pinMode(BOOT_Emergencia, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BOOT_Emergencia), isrBotonEmergencia, FALLING);

  Serial.begin(115200);
  SemCoches("verde");
  SemPeatones("rojo");
}

void loop() {
  mBoton();

  if (emergenciaActiva) {
    manejarEmergencia();
    estadoActual = cochesVerde;
    return;
  }

  simularDatosUrbanos();
  pPersCoche();
  gestCamb();
  apagarIndicadoresIntermedios();

  delay(500);
}

//FUNCIONES EXTERNAS

//AUXILIARES DEL MAIN
void mBoton() {
  if (flagCambioEmergencia) {
    unsigned long ahora = millis();
    if (ahora - ultimoCambio > debounceTime) {
      estadoActual = emergencia;
      emergenciaActiva = !emergenciaActiva;
      Serial.print("Emergencia activa = ");
      Serial.println(emergenciaActiva ? "TRUE" : "FALSE");
      ultimoCambio = ahora;
    }
    flagCambioEmergencia = false;
  }
}

void manejarEmergencia() {
  if (estadoActual == emergencia) {
    SemCoches("verde");
    parpadearEmer();
    Serial.println("Paso libre para vehículos de emergencia");
    emergenciaActiva = false;
  }
}

void pPersCoche() {
  int totalPersonas = pLeft + pRight;
  int totalCoches = c1 + c2;

  if (estadoActual == peatonesVerde) {

    int maxPasar = (int)((tasaPeatones * dt) * pasoPeaton);

    if (totalPersonas > 0) {
      int cruzanLeft  = min((maxPasar * pLeft)  / totalPersonas, pLeft);
      int cruzanRight = min((maxPasar * pRight) / totalPersonas, pRight);

      pLeft  -= cruzanLeft;
      pRight -= cruzanRight;
    }

  } else if (estadoActual == cochesVerde) {

    int maxPasar = (int)((tasaCoches * dt) * pasoCoche);

    int descargan1 = min(maxPasar, c1);
    int descargan2 = min(maxPasar, c2);

    c1 -= descargan1;
    c2 -= descargan2;
  }

  totalPersonas = pLeft + pRight;
  totalCoches   = c1 + c2;

  Serial.print("Total personas: "); Serial.println(totalPersonas);
  Serial.print("Total coches: ");   Serial.println(totalCoches);

  if (totalPersonas == 0 && totalCoches == 0) {
    manejarModoReposo();
  }
}
void gestCamb() {
  int totalPersonas = pLeft + pRight;
  int totalCoches   = c1 + c2;

  ciclosDesdeCambio++;

  if (ciclosDesdeCambio >= ciclosMinimos) {
    gestCambioGente(totalPersonas, totalCoches);
  }

  if (ciclosDesdeCambio >= ciclosMaximos) {
    gestCiclos(totalPersonas, totalCoches);
  }
}
void gestCambioGente(int totalPersonas, int totalCoches) {
  if (totalCoches > totalPersonas * 1.2 && estadoActual == peatonesVerde) {
    Serial.println("Cambio a COCHES VERDE (más coches que personas)");
    parpadear(3, VerdeP);
    SemPeatones("rojo");
    SemCoches("verde");
    estadoActual = cochesVerde;
    ciclosDesdeCambio = 0;

  } else if (totalPersonas > totalCoches * 1.2 && estadoActual == cochesVerde) {
    Serial.println("Cambio a PEATONES VERDE (más personas que coches)");
    parpadear(3, AmarilloC);
    SemCoches("rojo");
    SemPeatones("verde");
    estadoActual = peatonesVerde;
    ciclosDesdeCambio = 0;

  } else {
    Serial.println(ciclosDesdeCambio);
  }
}
void gestCiclos(int totalPersonas, int totalCoches) {
  if (estadoActual == cochesVerde && totalPersonas > 0) {
    Serial.println("tiempo máximo alcanzado para los coches");
    parpadear(3, AmarilloC);
    SemCoches("rojo");
    SemPeatones("verde");
    estadoActual = peatonesVerde;
    ciclosDesdeCambio = 0;

  } else if (estadoActual == peatonesVerde && totalCoches > 0) {
    Serial.println("tiempo máximo alcanzado para los peatones");
    parpadear(3, VerdeP);
    SemPeatones("rojo");
    SemCoches("verde");
    estadoActual = cochesVerde;
    ciclosDesdeCambio = 0;
  }
}



//GESTION DE SEMAFOROS
void SemCoches(String color) {
  digitalWrite(VerdeC, LOW);
  digitalWrite(AmarilloC, LOW);
  digitalWrite(RojoC, LOW);
  if (color == "verde") digitalWrite(VerdeC, HIGH);
  else if (color == "amarillo") digitalWrite(AmarilloC, HIGH);
  else if (color == "rojo") digitalWrite(RojoC, HIGH);}
void SemPeatones(String color) {
  digitalWrite(RojoP, LOW);
  digitalWrite(VerdeP, LOW);
  if (color == "verde") digitalWrite(VerdeP, HIGH);
  else digitalWrite(RojoP, HIGH);}


void parpadear(int veces, int led) {
  if (led == AmarilloC) {
    digitalWrite(VerdeC, LOW);
    digitalWrite(RojoC, LOW);
  } else if (led == VerdeP) {
    digitalWrite(RojoP, LOW);
  }

  for (int i = 0; i < veces; i++) {
    digitalWrite(led, HIGH);
    delay(tiempoParpadeo);
    digitalWrite(led, LOW);
    delay(tiempoParpadeo);
  }

  digitalWrite(led, LOW);}


void parpadearEmer() {
  digitalWrite(VerdeP, LOW);

  for (int i = 0; i < 45; i++) {
    digitalWrite(RojoP, HIGH);
    delay(200);
    digitalWrite(RojoP, LOW);
    delay(200);
  }

  digitalWrite(RojoP, HIGH);}

void manejarModoReposo() {
  if (estadoActual != modoReposo) {
    SemPeatones("verde");
    parpadear(6, AmarilloC);
    estadoActual = modoReposo;
    ciclosDesdeCambio = 0;
  }

  delay(500);
  return;}

  


void apagarIndicadoresIntermedios() {
  digitalWrite(AmarilloC, LOW);
}


//GENERAR DATOS
int poisson(double lambda) {
  int k = 0;
  double p = 1.0;
  double L = exp(-lambda);
  do {
    k++;
    p *= ((double)random(1, 10001) / 10000.0);
  } while (p > L);
  return k - 1;}
void simularDatosUrbanos() {
  if (estadoActual == peatonesVerde) {
    pLeft  += poisson(tasaPeatones * 0.15 * dt);
    pRight += poisson(tasaPeatones * 0.15 * dt);
  } else {
    pLeft  += poisson(tasaPeatones * dt);
    pRight += poisson(tasaPeatones * dt);
  }

  if (estadoActual == cochesVerde) {
    c1 += poisson(tasaCoches * 0.15 * dt);
    c2 += poisson(tasaCoches * 0.15 * dt);
  } else {
    c1 += poisson(tasaCoches * dt);
    c2 += poisson(tasaCoches * dt);
  }}