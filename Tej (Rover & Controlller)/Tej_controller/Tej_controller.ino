#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

RF24 radio(7, 8); // CE, CSN

const byte address[6] = "Tej01";

struct DataPacket {
  int direction;         
  int Accelerator;
  int steering;
};

DataPacket sendData;

void setup() {
  Serial.begin(9600);
  Serial.println("Controller - Transmitter Active");

  pinMode(A7, INPUT); // Acceleration
  pinMode(A6, INPUT); // Steering

  pinMode(A5, INPUT); // Extra pin (not in use)

  pinMode(2, INPUT_PULLUP); // forward Direction
  pinMode(4, INPUT_PULLUP); // backward Direction

  pinMode(A4, OUTPUT); // Green LED
  digitalWrite(A4, LOW);

  if (!radio.begin()) {
    Serial.println("NRF24L01 failed to initialize");
    while (1) {
     digitalWrite(A4, HIGH);
     delay(400);
     digitalWrite(A4, LOW);
     delay(400);
    }; // halt
  }
  radio.openWritingPipe(address);
  radio.setPALevel(RF24_PA_HIGH);
  radio.setDataRate(RF24_250KBPS);
  radio.stopListening();
}


void loop() {
  // Controlller values

  // ======= direction ======= 
  if (digitalRead(2)== LOW) {
    sendData.direction = 1; // fordard
  }else if (digitalRead(4)== LOW) {
    sendData.direction = -1; // backward
  }else {
    sendData.direction = 0; // neutral
  }
  sendData.Accelerator = analogRead(A7); // Read value from A7 for speed
  sendData.steering = analogRead(A6); // Read value from A6 for angle


  // Send the data
  bool success = radio.write(&sendData, sizeof(sendData));

  // Debugging output
  if (success) {
    Serial.print("Data Sent -> ");
    Serial.print("Acceleration: ");
    Serial.print(sendData.Accelerator);
    Serial.print(" | steering: ");
    Serial.println(sendData.steering);
    Serial.print(" | direction: ");
    Serial.println(sendData.direction);

    digitalWrite(A4,HIGH);
  } else {
    Serial.println("Failed to Send Data");
    digitalWrite(A4,LOW);
  }

}
