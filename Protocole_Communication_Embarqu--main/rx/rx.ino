#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <SoftwareSerial.h>
#include <SD.h>
#include <SPI.h>

// --------- SoftwareSerial ---------
SoftwareSerial mySerial(2, 3);  // RX, TX

// --------- LCD 16x2 I2C ---------
LiquidCrystal_I2C lcd(0x27, 16, 2);


// ----- Variables pour moyennes -----
float sumTempDS = 0;
float sumTempBM = 0;
float sumPressure = 0;

int sampleCount = 0;
const int maxSamples = 10;  // moyenne sur 10 mesures


const int ledPin = 5;
const int ledPin0 = 6;
const int chipSelect = 4;     // Pin CS du module SD (ajuster selon ton câblage)

String receivedData;
float previousPressure = 0;
float airflowThreshold = 0.1;  // ΔP en hPa pour détecter le courant d'air
float tempThreshold = 22.0;

File dataFile;

void setup() {
  Serial.begin(9600);
  mySerial.begin(9600);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0,0);
  lcd.print("Init SD...");

  pinMode(ledPin, OUTPUT);
  pinMode(ledPin0, OUTPUT);
  pinMode(chipSelect, OUTPUT);
  digitalWrite(chipSelect, HIGH);

  Serial.println("Test SD - CS forcee (pin 4 )");

  delay(500);

  // ------ SD Init ------
  if (!SD.begin(chipSelect)) {
    lcd.clear();
    lcd.print("SD Init FAIL");
    Serial.println(" Carte SD non détectée !");
    while(true);
  } else {
    lcd.clear();
    lcd.print("SD Ok");
    Serial.println("Carte SD détectée !");
    delay(1000);
  }
  delay(1000);
  lcd.clear();
}

void saveToSD(String str) {
  dataFile = SD.open("data.txt", FILE_WRITE);
  if (dataFile) {
    dataFile.println(str);
    dataFile.close();
    delay(50);
    Serial.println("Sauvegarde SD OK");
  } else {
    Serial.println("Erreur ecriture SD !");
  }
}

void readAndComputeAverages() {
  File file = SD.open("data.txt", FILE_READ);

  if (!file) {
    Serial.println("❌ Impossible d'ouvrir data.txt");
    lcd.clear();
    lcd.print("Erreur SD");
    return;
  }

  float sumDS = 0;
  float sumBM = 0;
  float sumP  = 0;
  int count = 0;

  while (file.available()) {
    String line = file.readStringUntil('\n');
    line.trim();

    int dsIndex = line.indexOf("DS:");
    int bmIndex = line.indexOf(",BM:");
    int pIndex  = line.indexOf(",P:");

    if (dsIndex != -1 && bmIndex != -1 && pIndex != -1) {
      float ds = line.substring(dsIndex + 3, bmIndex).toFloat();
      float bm = line.substring(bmIndex + 4, pIndex).toFloat();
      float p  = line.substring(pIndex + 3).toFloat();

      sumDS += ds;
      sumBM += bm;
      sumP  += p;
      count++;
    }
  }

  file.close();

  if (count == 0) {
    Serial.println("⚠️ Aucune donnée valide");
    lcd.clear();
    lcd.print("Pas de data");
    return;
  }

  // ✅ DÉCLARATION DES MOYENNES (OBLIGATOIRE AVANT UTILISATION)
  float avgDS = sumDS / count;
  float avgBM = sumBM / count;
  float avgP  = sumP  / count;

  // ======== SERIAL ========
  Serial.println("📊 MOYENNES DES DONNÉES SD");

  Serial.print("DS moyen : ");
  Serial.print(avgDS, 2);
  Serial.println(" °C");

  Serial.print("BM moyen : ");
  Serial.print(avgBM, 2);
  Serial.println(" °C");

  Serial.print("Pression moyenne : ");
  Serial.print(avgP, 2);
  Serial.println(" hPa");

  Serial.println("--------------------------");

  // ======== LCD ========
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Lecture de la:");
  lcd.setCursor(0, 1);
  lcd.print("Carte SD");
  delay(3000);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("DS:");
  lcd.print(avgDS, 2);
  lcd.print((char)223);
  lcd.print("C");

  lcd.setCursor(0, 1);
  lcd.print("BM:");
  lcd.print(avgBM, 2);
  lcd.print((char)223);
  lcd.print("C");

  delay(3000);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Pression:");
  lcd.setCursor(0, 1);
  lcd.print(avgP, 2);
  lcd.print(" hPa");

  delay(3000);
}



void loop() {
  // ---- 1️⃣ Commandes utilisateur sur le moniteur série en ecrit m ----
  if (Serial.available()) {
    char cmd = Serial.read();
    if (cmd == 'm') {
      readAndComputeAverages();
    }
  }

  if (mySerial.available()) {
    String receivedData = mySerial.readStringUntil('\n');
    receivedData.trim();

    Serial.println("Recu: " + receivedData);

    // Format : "DS:val,BM:val,P:val"
    int dsIndex = receivedData.indexOf("DS:");
    int bmIndex = receivedData.indexOf(",BM:");
    int pIndex  = receivedData.indexOf(",P:");

    if (dsIndex != -1 && bmIndex != -1 && pIndex != -1) {
      String dsVal = receivedData.substring(dsIndex + 3, bmIndex);
      String bmVal = receivedData.substring(bmIndex + 4, pIndex);
      String pVal  = receivedData.substring(pIndex + 3);

      float pressure = pVal.toFloat();
      float tempDS = dsVal.toFloat();

      // ------ Sauvegarde SD ------
      saveToSD(receivedData);

      // ------ Detection Courant d'air ------
      if (previousPressure != 0 && abs(previousPressure - pressure) >= airflowThreshold) {
        lcd.clear();
        lcd.setCursor(0,0);
        lcd.print("Courant d'air !");
        digitalWrite(ledPin, HIGH);
        delay(5000);
        digitalWrite(ledPin, LOW);
        lcd.clear();
      }
      previousPressure = pressure;

      // ------ Temp trop haute ------
      if (tempDS > tempThreshold) {
        lcd.clear();
        lcd.setCursor(0,0);
        lcd.print("HIGH TEMP!");
        lcd.setCursor(0,1);
        lcd.print(tempDS, 1);
        digitalWrite(ledPin0, HIGH);
        delay(1500);
        digitalWrite(ledPin0, LOW);
        lcd.clear();
      }

      // ------ Affichage LCD ------
      lcd.setCursor(0,0);
      lcd.print("DS:" + dsVal + " C");
      lcd.setCursor(0,1);
      lcd.print("BM:" + bmVal + " C");
      delay(2000);

      lcd.clear();
      lcd.print("P:" + pVal + " hPa");
      delay(2000);

      lcd.clear();
    }
  }
}


