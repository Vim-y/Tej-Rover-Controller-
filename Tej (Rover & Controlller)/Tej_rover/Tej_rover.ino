#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>
#include <Servo.h>

RF24 radio(2, 4); // CE, CSN

const byte address[6] = "Tej01"; // Must match transmitter

struct DataPacket {
  int direction;
  int Accelerator;
  int steering;
};

DataPacket receivedData;

Servo myServo;

const int IN1 = 2;
const int IN2 = 4;
const int ENA = 3;
const int ENB = 5;
const int servoPin = 6;

unsigned long lastReceivedTime = 0;
const unsigned long failSafeTimeout = 500; // in milliseconds

void setup() {
  Serial.begin(9600);
  Serial.println("Car - Receiver Active");

  // Motor driver pins
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);

  // Attach servo
  myServo.attach(servoPin);

  // Set all motor outputs LOW initially
  stopCar();

  // Setup RF24
  if (!radio.begin()) {
    Serial.println("NRF24L01 failed to initialize");
    while (1); // Halt
  }

  radio.openReadingPipe(0, address);
  radio.setPALevel(RF24_PA_HIGH);
  radio.setDataRate(RF24_250KBPS);
  radio.startListening();

  lastReceivedTime = millis(); // initialize watchdog timer
}

void loop() {
  if (radio.available()) {
    radio.read(&receivedData, sizeof(receivedData));
    lastReceivedTime = millis(); // reset fail-safe timer

    // Map steering to servo angle (0–180 degrees)
    int angle = map(receivedData.steering, 0, 1023, 0, 180);
    myServo.write(angle);

    // Map acceleration to PWM (0-255)
    int speedPWM = map(receivedData.Accelerator, 0, 1023, 255, 0);

    // for deferential control

    int control_angle = angle - 90;
    int leftPWM, rightPWM;
    
    if (control_angle > 0) { // Left turn
      leftPWM = speedPWM - abs(control_angle) -1;
      rightPWM = speedPWM;
     
    } else if (control_angle < 0) { // Right turn
      leftPWM = speedPWM-1;
      rightPWM = speedPWM - abs(control_angle);

    } else {
      leftPWM = speedPWM-1;
      rightPWM = speedPWM;
    }

    analogWrite(ENA, constrain(leftPWM, 0, 255));
    analogWrite(ENB, constrain(rightPWM, 0, 255));

  


    // Set direction
    if (receivedData.direction == 1) {
      // Forward
      digitalWrite(IN1, HIGH);
      digitalWrite(IN2, LOW);
    } else if (receivedData.direction == -1) {
      // Backward
      digitalWrite(IN1, LOW);
      digitalWrite(IN2, HIGH);
    } else {
      // Stop
      digitalWrite(IN1, LOW);
      digitalWrite(IN2, LOW);
    }

    // Debug info
    Serial.print("Acceleration: ");
    Serial.print(receivedData.Accelerator);
    Serial.print(" | Steering: ");
    Serial.print(receivedData.steering);
    Serial.print(" | Direction: ");
    Serial.print(receivedData.direction);

    Serial.print(" | Left PWM: ");
    Serial.print(leftPWM);
    Serial.print(" | Right PWM: ");
    Serial.println(rightPWM);
 
  }

  // FAIL-SAFE CHECK
  if (millis() - lastReceivedTime > failSafeTimeout) {
    Serial.println("Signal lost! FAIL SAFE activated.");
    stopCar();
  }
}


void stopCar() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  myServo.write(90); // center position
}
