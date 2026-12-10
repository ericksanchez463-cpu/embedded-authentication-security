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
const String adminPin = "839271";   //Define admin PIN
String enteredPin;       //Declare variable to store the entered PIN

const byte servoPin = 10;   //Define the servo control pin on Arduino controller

const byte maxAttempts = 3;  //Attempts that will trigger 30 sec lockout
const byte totalMaxAttempts = 10; //Attempts that will trigger indefinite lockout req admin intervention
byte failedAttempts = 0;    //Counter to track # of failed attempts

const unsigned long lockoutDuration = 30000;   //Define lockout duration for incorrect PIN 30 sec
unsigned long lockoutStart;   //Store the lockout start time 
bool lockedOut = false;   //Indicate status of 30 sec lockout
bool adminLockout = false;  //Indefinite lockout requiring admin intervention

const unsigned long adminRetryWaitDuration = 60000;   //Define lockout duration for incorrect admin PIN attempt
unsigned long adminRetryWaitStart;    //Store timestamp for incorrectly entered admin PIN
bool adminRetryWait = false;

void setup() {    //Configure the system at startup
  lockServo.attach(servoPin);   //Associate servo with Arduino pin
  lockServo.write(0);   //Set servo to 0 degree position
}

void loop() {
  if (adminLockout == true) { 
    if (adminRetryWait == true){    //Handle incorrectly entered admin credentials
      if (millis() - adminRetryWaitStart >= adminRetryWaitDuration){  //End waiting period for incorrectly entered admin PIN after 60 sec
        adminRetryWait = false;
      } else {
          return;
      }
    }
    char key = keypad.getKey();   //Detect keypad input

    if (key != '\0') {
      enteredPin += key;

      if (enteredPin.length() == adminPin.length()) {
        if (enteredPin == adminPin) {   //Handle correctly entered admin credentials
          adminLockout = false;
          failedAttempts = 0;
        } else {    //Handle incorrectly entered admin credentials
          adminRetryWait = true;
          adminRetryWaitStart = millis();   //Timestamp moment of incorrectly entered admin PIN
        }
        enteredPin = "";
      }
    }
    return;
  }
  if (lockedOut == true) {
    if (millis() - lockoutStart >= lockoutDuration) {
      lockedOut = false;
    } else {
        return;
      }
  }

  char key = keypad.getKey(); //Detect keypad input

  if (key != '\0') {
    enteredPin += key;

    if (enteredPin.length() == 4){
      if (enteredPin == correctPin) {   //Handle correct PIN entry
        failedAttempts = 0;
        lockServo.write(90);
        delay(5000);
        lockServo.write(0);
      } else {     //Incorrect PIN entry
        lockServo.write(0);
        failedAttempts ++;    //If incorrect PIN, add one to # of failed attempts

        if (failedAttempts >= totalMaxAttempts) {    //Trigger admin lockout
          adminLockout = true;    
        } else if (failedAttempts >= maxAttempts) {   //Trigger 30 sec lockout
          lockedOut = true;
          lockoutStart = millis();
        }
      }
      enteredPin = "";      //Reset PIN entry
    }
  }
}
