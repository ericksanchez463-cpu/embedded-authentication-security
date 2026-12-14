# embedded-authentication-security

## Project Overview:

In this lab, I built a PIN-operated deadbolt locking mechanism inside of a Wokwi simmulation environment. The system is comprised of a 4x4 alphanumerical keypad, an Arduino Uno development board with an ATmega328P microcontroller, and a servo motor. I wrote the firmware source code in iterations starting with basic functionality to include an unlock function triggered by a correct user PIN entry and automatic re-lock after a 5-second delay. After testing basic functionality, I identified security weaknesses which I would then address in my next iteration.

## System Architecture:

Arduino Uno, 4x4 keypad, servo motor, C++ firmware

## Security Findings:

The initial source code included several security vulnerabilities. In this state, the digital lock allowed for unlimited PIN attempts and, with its short 4 digit PIN, would have been easy to brute force. Once a solution was implemented, I had to address the ease of bypassing security measures through rebooting the system. The plaintext PIN was also being stored in the source code, allowing easy access if an attacker were to extract it from the firmware.

## Security Hardening:

To address the unlimited PIN attempts, I implemented a lockout feature that disables user authentication for 30 seconds after 3 incorrect PIN attempts and another 30 seconds after each subsequent incorrect attempt up to 10. Upon the 10th failed attempt, an admin lockout is triggered which would require administrator credentials to clear. Upon an incorrect admin PIN attempt, the system locks for 60 seconds after which another attempt can be made. At this point, an attacker could simply reboot the system to bypass the lockout mechanism and continue attempting the user PIN. To address this issue, I implemented a persistence feature using nonvolatile memory. This feature writes the failed attempt count and administrator retry status to their respective EEPROM memory addresses and, upon startup, would read from those addresses and restore the applicable lockout status. I then addressed the issue of the plaintext credentials being stored in the source code. At this point, if an attacker were to gain access to the firmware, they would see both the user and admin PIN numbers. Using the SHA-256 algorithm, I hashed the entered PIN number, converted that hash value to hexadecimal, replaced the plaintext PINs with their respective hashes, and compared the entered PIN hash to the stored hash.
