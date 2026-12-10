#include <Keypad.h>   //keypad library
#include <Servo.h>    //Servo library

const byte ROWS = 4;  //Define number of rows on keypad
const byte COLS = 4;  //Define number of columns on keypad

char keys[ROWS][COLS] = {   //Declare 4x4 array for keypad keys
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

byte rowPins[ROWS] = {9, 8, 7, 6};  //Define keypad pin connections
byte colPins[COLS] = {5, 4, 3, 2};

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);  //keypad object declaration
Servo lockServo;    //lockServo object declaration

const String correctPin = "1234";   //Define the authentication PIN
String enteredPin;             //Declare variable for the PIN entered

const byte servoPin = 10;   //Define the servo control pin

void setup() {    //Configure the system at startup
  lockServo.attach(servoPin);   //Associate servo with Arduino pin
  lockServo.write(0);   //Set servo to 0 degree position
}

void loop() {     //Detect keypad input
  char key = keypad.getKey();

  if (key != '\0') {
    enteredPin += key;

    if (enteredPin.length() == 4){
      if (enteredPin == correctPin) {     //Correct PIN entry
        lockServo.write(90);
        delay(5000);
        lockServo.write(0);
      } else {                            //Incorrect PIN entry
        lockServo.write(0);
      }
      enteredPin = "";      //Reset PIN entry
    }
  }
}
