/*
  ============================================
  WOMMATE — Prototype final combine
  ============================================
  Composants integres :
    - HC-SR04       : detection d'obstacles
    - Buzzer        : alerte sonore (obstacle + chute)
    - MPU-6050      : detection de chute (chute libre + impact)
    - SIM908        : envoi SMS d'urgence (fonction prete,
                      reseau en cours de validation)

  IMPORTANT - LIMITATION MATERIELLE DU SHIELD SIM908 :
  Ce shield communique via les broches D0/D1 (Serial
  materiel) quand S2 est sur "Arduino". Cela signifie
  qu'on NE PEUT PAS a la fois :
    - Envoyer des commandes AT au SIM908
    - ET afficher du debug sur le moniteur serie USB
  en meme temps, avec ce cablage. C'est pourquoi la
  fonction envoyerAlerteSMS() est isolee et n'est
  appelee que lors d'une VRAIE detection de chute -
  pas en continu.

  Branchement :
    HC-SR04  Trig -> D7   | Echo -> D12
    Buzzer         -> D11
    MPU-6050 (I2C) : SDA->A4  SCL->A5
    SIM908 : VIN, GND, D3, D4, D5, RX->TX(D1), TX->RX(D0)
             (debrancher RX/TX pour chaque upload de code)
*/

#include <Wire.h>

// ---------- HC-SR04 ----------
const int TRIG_PIN = 7;
const int ECHO_PIN = 12;
const int DISTANCE_MAX = 100;
const int DISTANCE_MIN = 5;

// ---------- Buzzer ----------
const int BUZZER_PIN = 11;

// ---------- MPU-6050 ----------
const int MPU_ADDR = 0x68;
int16_t accX, accY, accZ;

// Seuils de detection de chute (a affiner selon tests reels)
const long SEUIL_CHUTE_LIBRE = 4000;   // magnitude faible = chute libre
const long SEUIL_IMPACT      = 20000;  // magnitude forte = impact
const unsigned long FENETRE_CHUTE_MS = 1000; // delai max entre chute libre et impact

bool enChuteLibre = false;
unsigned long tChuteLibre = 0;
bool chuteDetectee = false;
unsigned long tChuteDetectee = 0;
const unsigned long DUREE_ALERTE_CHUTE = 5000;

// ==============================================
// HC-SR04
// ==============================================
float lireDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return -1;
  return (duration * 0.0343) / 2;
}

void gererObstacle(float distance) {
  if (distance < 0 || distance > DISTANCE_MAX) {
    noTone(BUZZER_PIN);
    return;
  }
  if (distance < DISTANCE_MIN) distance = DISTANCE_MIN;
  int delaiAlerte = map(distance, DISTANCE_MIN, DISTANCE_MAX, 50, 600);
  tone(BUZZER_PIN, 2700, 80);
  delay(delaiAlerte);
}

// ==============================================
// MPU-6050
// ==============================================
void lireMPU() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 6, true);
  accX = Wire.read() << 8 | Wire.read();
  accY = Wire.read() << 8 | Wire.read();
  accZ = Wire.read() << 8 | Wire.read();
}

long magnitudeAcceleration() {
  // Approximation de la norme du vecteur acceleration
  // (evite sqrt() pour rester leger sur l'UNO)
  long mx = abs((long)accX);
  long my = abs((long)accY);
  long mz = abs((long)accZ);
  return mx + my + mz;  // approximation suffisante pour un seuil
}

void detecterChute() {
  long magnitude = magnitudeAcceleration();

  // Etape 1 : detecter une phase de chute libre (magnitude tres faible)
  if (!enChuteLibre && magnitude < SEUIL_CHUTE_LIBRE) {
    enChuteLibre = true;
    tChuteLibre = millis();
  }

  // Etape 2 : si un impact fort survient peu apres la chute libre -> chute confirmee
  if (enChuteLibre && magnitude > SEUIL_IMPACT) {
    if (millis() - tChuteLibre < FENETRE_CHUTE_MS) {
      chuteDetectee = true;
      tChuteDetectee = millis();
      Serial.println(">>> CHUTE DETECTEE <<<");
      envoyerAlerteSMS();  // fonction isolee, voir plus bas
    }
    enChuteLibre = false;
  }

  // Reinitialise si trop de temps s'est ecoule sans impact
  if (enChuteLibre && millis() - tChuteLibre > FENETRE_CHUTE_MS) {
    enChuteLibre = false;
  }
}

void gererAlerteChute() {
  if (!chuteDetectee) return;

  if (millis() - tChuteDetectee > DUREE_ALERTE_CHUTE) {
    chuteDetectee = false;
    return;
  }

  // Alerte sonore distincte de l'alerte obstacle (frequence plus grave, continue)
  tone(BUZZER_PIN, 1500);
}

// ==============================================
// SIM908 - Envoi SMS (fonction isolee)
// ==============================================
// NOTE : cette fonction utilise Serial (D0/D1) pour parler
// au SIM908, en supposant S1=Comm, S2=Arduino, S3=GSM et
// le reseau deja enregistre (LED NET stable). Le reseau
// n'etant pas encore valide, cette fonction est prete mais
// son resultat reel n'est pas encore confirme.
void envoyerAlerteSMS() {
  Serial.println("AT+CMGF=1");
  delay(500);
  Serial.println("AT+CMGS=\"774629779\"");  // <-- numero a completer
  delay(500);
  Serial.print("Wommate - ALERTE CHUTE detectee.");
  delay(500);
  Serial.write(26);  // Ctrl+Z : termine et envoie le SMS
}

// ==============================================
// SETUP / LOOP
// ==============================================
void setup() {
  Serial.begin(9600);
  Wire.begin();

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(TRIG_PIN, LOW);
  noTone(BUZZER_PIN);

  // Reveille le MPU-6050
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission(true);

  Serial.println("=========================================");
  Serial.println("  WOMMATE - Prototype final pret");
  Serial.println("  (HC-SR04 + Buzzer + MPU-6050 + SIM908)");
  Serial.println("=========================================");
  delay(500);
}

void loop() {
  lireMPU();
  detecterChute();

  if (chuteDetectee) {
    gererAlerteChute();
  } else {
    float distance = lireDistance();
    gererObstacle(distance);
  }
}
