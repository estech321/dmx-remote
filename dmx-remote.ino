/* 
ERIC SMITH 2026 with help from GitHub Copilot on Claude Haiku 4.5
IR remote-controlled DMX transmitter using Raspberry Pi Pico 2
This program is for uploading to a Raspberry Pi Pico 2 to control RGB LED PARs over DMX using a cheap IR remote designed for RGB LED strips or similar devices
Great for putting a PAR in setpieces like TVs in stage productions where you want light hitting actors' faces from a "TV screen". Why use this instead of connecting it to the light board? 
To allow actors to "change channels" with an actually operational remote, making the effect much more realistic. This setup also saves trouble of running DMX cables to a moving setpiece or using unreliable wireless DMX interfaces.
DMX is transmitted using TTL on GPIO 0. You'd then use a MAX485 TTL to RS232 converter chip in transmit mode to turn GPIO 0's TTL signal to a differential signal.
Uses Pico-DMX library: https://github.com/jostlowe/Pico-DMX
*/

#include <Arduino.h>
#include <DmxOutput.h>
#include <IRremote.h>

#define DMX_PIN 0
#define IR_RECEIVER_PIN 2  // GPIO 2 for IR receiver
#define UNIVERSE_LENGTH 6

DmxOutput DmxOut;
IRrecv irrecv(IR_RECEIVER_PIN);
decode_results results;

// Color presets for IR remote codes
const uint8_t RED[3] = {255, 0, 0};
const uint8_t GREEN[3] = {0, 255, 0};
const uint8_t BLUE[3] = {0, 0, 255};
const uint8_t WHITE[3] = {255, 255, 255};
const uint8_t CYAN[3] = {0, 255, 255};
const uint8_t MAGENTA[3] = {255, 0, 255};
const uint8_t YELLOW[3] = {255, 255, 0};
const uint8_t ORANGE[3] = {255, 140, 0};
const uint8_t BLACK[3] = {0, 0, 0};

uint8_t universe[UNIVERSE_LENGTH + 1];
uint8_t currentRed = 0;
uint8_t currentGreen = 0;
uint8_t currentBlue = 0;
unsigned long lastIRTime = 0;
const unsigned long IR_DEBOUNCE = 100;  // Debounce 100ms

void setup() {
  Serial.begin(9600);
  delay(500);
  Serial.println("IR DMX Transmitter Starting");
  
  DmxOut.begin(DMX_PIN);
  
  // Start IR receiver
  IrReceiver.begin(IR_RECEIVER_PIN, ENABLE_LED_FEEDBACK);
  Serial.print("IR Receiver enabled on pin ");
  Serial.println(IR_RECEIVER_PIN);
}

void setColor(uint8_t red, uint8_t green, uint8_t blue) {
  currentRed = red;
  currentGreen = green;
  currentBlue = blue;
}

void handleIRCode(uint16_t command, uint8_t protocol) {
  // Map IR remote codes to colors
  // Adjust these values based on your remote's actual command codes
  
  switch(command) {
    case 0x2:  // On button (NEC protocol)
      setColor(WHITE[0], WHITE[1], WHITE[2]);
      Serial.println("On");
      break;
    case 0x3:  // Off button
      setColor(BLACK[0], BLACK[1], BLACK[2]);
      Serial.println("Off");
      break;
    case 0x4:  // Red button
      setColor(RED[0], RED[1], RED[2]);
      Serial.println("Red");
      break;
    case 0x5:  // Green button
      setColor(GREEN[0], GREEN[1], GREEN[2]);
      Serial.println("Green");
      break;
    case 0x6:  // Blue button
      setColor(BLUE[0], BLUE[1], BLUE[2]);
      Serial.println("Blue");
      break;
    case 0x7:  // White button
      setColor(WHITE[0], WHITE[1], WHITE[2]);
      Serial.println("White");
      break;
    case 0x8:  // Orange button
    setColor(ORANGE[0], ORANGE[1], ORANGE[2]);
    Serial.println("Orange");
    break;
    case 0x9:  // Yellow button
      setColor(YELLOW[0], YELLOW[1], YELLOW[2]);
      Serial.println("Yello");
      break;
    case 0xA:  // Cyan button
      setColor(CYAN[0], CYAN[1], CYAN[2]);
      Serial.println("Cyan");
      break;
    case 0xB:  // Purple/Magenta button
      setColor(MAGENTA[0], MAGENTA[1], MAGENTA[2]);
      Serial.println("Purple or Magenta");
      break;
  }
}

void loop() {
  // Check for IR signal
  if (IrReceiver.decode()) {
    unsigned long currentTime = millis();
    
    // Debounce: ignore if received within 100ms of last signal
    if (currentTime - lastIRTime > IR_DEBOUNCE) {
      uint16_t command = IrReceiver.decodedIRData.command;
      uint8_t protocol = IrReceiver.decodedIRData.protocol;
      
      Serial.print("Protocol: ");
      Serial.print(protocol);
      Serial.print(" | Command: 0x");
      Serial.println(command, HEX);
      
      handleIRCode(command, protocol);
      lastIRTime = currentTime;
    }
    
    IrReceiver.resume();  // Ready to receive next code
  }
  
  // Update DMX universe with current color
  universe[1] = 255;           // DIMMER (full brightness)
  universe[2] = currentRed;    // RED
  universe[3] = currentGreen;  // GREEN
  universe[4] = currentBlue;   // BLUE
  universe[5] = 0;             // STROBE (disabled)
  universe[6] = 0;             // CONTROL (disabled)
  
  DmxOut.write(universe, UNIVERSE_LENGTH + 1);
  while (DmxOut.busy()) {
    // Wait for output to finish
  }
  delay(10);
}