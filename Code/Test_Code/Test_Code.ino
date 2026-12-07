
// ESP32 - 9 IR Sensor Array

// Define ESP32 ADC pins
#define S0 36
#define S1 39
#define S2 34
#define S3 35
#define S4 32
#define S5 33
#define S6 25
#define S7 26
#define S8 27
#define L1 12        

int irPins[9] = {S0, S1, S2, S3, S4, S5, S6, S7, S8};
int sensorValues[9];

void setup() {
  Serial.begin(115200);

  // Set ADC resolution to 12-bit (0-4095)
  analogReadResolution(12);
  pinMode(L1,OUTPUT);
  // Configure sensor pins
  for (int i = 0; i < 9; i++) {
    pinMode(irPins[i], INPUT);
  }

  Serial.println("ESP32 9 IR Sensor Array Ready!");
}

void loop() {
  digitalWrite(12,HIGH);
  // Read all 9 sensors
  for (int i = 0; i < 9; i++) {
    sensorValues[i] = analogRead(irPins[i]);
  }

  // Display sensor values
  Serial.print("IR: ");

  for (int i = 0; i < 9; i++) {
    Serial.print(sensorValues[i]);

    if (i < 8) {
      Serial.print(",");
    }
  }

  Serial.println();

  delay(200);
}
