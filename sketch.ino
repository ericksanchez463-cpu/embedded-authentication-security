#include <Keypad.h>   //keypad library
#include <Servo.h>    //Servo library
#include <EEPROM.h>   //Introdue nonvolatile memory
#include <SHA256.h>   //Introduce cryptographic hashing for storing PINs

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

SHA256 sha256;  //Create SHA 256 object
byte generatedHash[32];   //Allocate memory for the generated hash

const String correctPinHash = "03ac674216f3e15c761ee1a5e255f067953623c8b388b4459e13f978d7c846f4";
const String adminPinHash = "319160923318a7e63b49485c67db35f57f5f9bbeca749a2f656d44ccc3176316";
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

const int failedAttemptsAddress = 0;
const int adminRetryWaitAddress = 1;

void setup() {    //Configure the system at startup
  lockServo.attach(servoPin);   //Associate servo with Arduino pin
  lockServo.write(0);   //Set servo to 0 degree position

  failedAttempts = EEPROM.read(failedAttemptsAddress);

  if (failedAttempts == 255) {    //Set cleared failed attempts EEPROM address to 0
    failedAttempts = 0;
    EEPROM.update(failedAttemptsAddress, failedAttempts); //Restore failed attempts counter
  }

  if (failedAttempts >= totalMaxAttempts) {   //Admin lockout status restoration
    adminLockout = true;
  } else if (failedAttempts >= maxAttempts) {   //User lockout status restoration
    lockedOut = true;
    lockoutStart = millis();
  }

  if (EEPROM.read(adminRetryWaitAddress) == 255) { //Explicitly initialize EEPROM address for admin PIN retry wait period status
    EEPROM.update(adminRetryWaitAddress, 0);
  } else if (EEPROM.read(adminRetryWaitAddress) == 1) {
    adminRetryWait = true;
    adminRetryWaitStart = millis();
  }
  
}

void loop() {
  if (adminLockout == true) { 
    if (adminRetryWait == true){    //Handle incorrectly entered admin credentials
      if (millis() - adminRetryWaitStart >= adminRetryWaitDuration){  //End waiting period for incorrectly entered admin PIN after 60 sec
        adminRetryWait = false;
        EEPROM.update(adminRetryWaitAddress, 0);
      } else {
          return;
      }
    }
    char key = keypad.getKey();   //Detect keypad input

    if (key != '\0') {
      enteredPin += key;

      if (enteredPin.length() == 6) {
        sha256.reset();
        sha256.update(enteredPin.c_str(), enteredPin.length());
        sha256.finalize(generatedHash, 32);

        String generatedHashHex = "";

        for (byte i =  0; i < 32; i++){
          if (generatedHash[i] < 16) {
            generatedHashHex += "0";
          }
          generatedHashHex += String(generatedHash[i], HEX);
        }

        if (generatedHashHex == adminPinHash) {   //Handle correctly entered admin credentials
          adminLockout = false;
          failedAttempts = 0;
          EEPROM.update(failedAttemptsAddress, failedAttempts);
        } else {    //Handle incorrectly entered admin credentials
          adminRetryWait = true;
          adminRetryWaitStart = millis();   //Timestamp moment of incorrectly entered admin PIN
          EEPROM.update(adminRetryWaitAddress, 1);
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
      sha256.reset();
      sha256.update(enteredPin.c_str(), enteredPin.length());
      sha256.finalize(generatedHash, 32);

      String generatedHashHex = "";

      for (byte i = 0; i < 32; i++) {
        if (generatedHash[i] < 16) {
          generatedHashHex += "0";
        }
        generatedHashHex += String(generatedHash[i], HEX);
      }

      if (generatedHashHex == correctPinHash) {   //Handle correct PIN entry
        failedAttempts = 0;
        EEPROM.update(failedAttemptsAddress, failedAttempts);
        lockServo.write(90);
        delay(5000);
        lockServo.write(0);
      } else {     //Incorrect PIN entry
        lockServo.write(0);
        failedAttempts ++;    //If incorrect PIN, add one to # of failed attempts
        EEPROM.update(failedAttemptsAddress, failedAttempts);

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
