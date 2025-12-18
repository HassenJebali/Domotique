#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <SoftwareSerial.h>
#include <SD.h>
#include <SPI.h>

// --------- SoftwareSerial ---------
SoftwareSerial mySerial(2, 3);  // RX, TX

// --------- LCD 16x2 I2C ---------
LiquidCrystal_I2C lcd(0x27, 16, 2);

const int ledPin = 5;
const int ledPin0 = 6;
const int chipSelect = 10;     // Pin CS du module SD (ajuster selon ton câblage)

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

  // ------ SD Init ------
  if (!SD.begin(chipSelect)) {
    lcd.clear();
    lcd.print("SD Init FAIL");
    Serial.println("ERREUR SD Init !");
  } else {
    lcd.clear();
    lcd.print("SD Ok");
    Serial.println("SD OK !");
  }
  delay(1000);
  lcd.clear();
}

void saveToSD(String str) {
  dataFile = SD.open("data.txt", FILE_WRITE);
  if (dataFile) {
    dataFile.println(str);
    dataFile.close();
    Serial.println("Sauvegarde SD OK");
  } else {
    Serial.println("Erreur ecriture SD !");
  }
}

void loop() {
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
