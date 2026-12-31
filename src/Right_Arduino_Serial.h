/*
  Right_Arduino_Serial.h

  Common serial functions of the right Arduino (23_A.DCC_Interface, 23_A.Selectrix_Interface and 23_A.LNet_Interface)
  Author: Juergen Winkler

  26.12.26: - Send the version to the LED Arduino after a break from the PC
  27.12.26: - Identify the Arduino in the device selection of webMobaLedLib: "#?" or "~MLLINFO" received via USB is
              answered with "~MLLINFO type=<type> platform=Classic ver=<version>"

  The sketch has to define before the include:
    RA_TAG   three characters or less which are used in the version message: "DCC", "SX " or "LN "
    RA_TYPE  device type for webMobaLedLib: "DCC_INTERFACE", "SX_INTERFACE" or "LNET_INTERFACE"
    SKETCH_VERSION, SERIAL_BAUD, SERIAL_DISABLED, DisableSerial and BUF_GATE_PIN
*/
#ifndef RIGHT_ARDUINO_SERIAL_H
#define RIGHT_ARDUINO_SERIAL_H

#define BREAK_MIN_MS     20               // A normal character keeps the line low for less than 0.1 ms (115200 baud)
#define BREAK_MAX_MS     500              // The line is low for a longer time if the PC or the LED Arduino is switched off
bool     SendVersion = true;              // Announce the version also after the start of this Arduino
#ifndef RA_MODE
  #define RA_MODE " "                     // DCC only: variant of GEN_BUTTON_RELEASE_COM: "O" (off), "A" (automatic) or "N" (on)
#endif
#define VERSION_MSG  "!" RA_TAG RA_MODE SKETCH_VERSION "\n"
static_assert(sizeof(VERSION_MSG) == 11, "The LED Arduino expects exactly 9 characters and a newline");

//----------------
void Check_Break()
//----------------
// The TX pin of this Arduino, the RX pin of the LED Arduino and the TX line of its USB chip are connected together.
// If the transmitter is disabled the TX pin is an input => This Arduino could detect a break which is sent by the PC
// to request the version.
{
  static bool     IsLow = false;
  static uint32_t LowStart;
  if (DisableSerial != SERIAL_DISABLED) { IsLow = false; return; } // The TX pin is used as output
  bool Low = digitalRead(1) == 0;
  if (Low && !IsLow) LowStart = millis();
  if (!Low && IsLow)
     {
     uint32_t Duration = millis() - LowStart;
     if (Duration >= BREAK_MIN_MS && Duration <= BREAK_MAX_MS) SendVersion = true;
     }
  IsLow = Low;
}

//------------------
void Serial_Listen()
//------------------
// Enable the receiver only. The TX pin stays an input, so the LED Arduino could still be programmed.
// RX is only connected to the USB chip of this Arduino.
{
  Serial.begin(SERIAL_BAUD);
  UCSR0B &= ~_BV(TXEN0);
}

//------------------
void Poll_Identity()
//------------------
// Answer the question of the device selection in webMobaLedLib. Must be called in the loop() function
{
  static char    Line[10];
  static uint8_t Len = 0;
  while (Serial.available())
    {
    char c = Serial.read();
    if (c == '#' || c == '~') Len = 0;    // Start of a new command
    if (c != '\r' && c != '\n')
         {
         if (Len < sizeof(Line)) Line[Len++] = c;
         continue;
         }
    if ((Len == 2 && !strncmp(Line, "#?", Len)) || (Len == 8 && !strncmp(Line, "~MLLINFO", Len)))
       {
       if (DisableSerial == SERIAL_DISABLED)
          {
          digitalWrite(BUF_GATE_PIN, 0);  // enable the external buffer gate for the TX pin
          Serial.begin(SERIAL_BAUD);
          }
       Serial.print(F("~MLLINFO type=" RA_TYPE " platform=Classic ver=" SKETCH_VERSION "\n"));
       DisableSerial = millis() + 100;    // Disable the transmitter again after the line has been sent
       }
    Len = 0;
    }
}

#endif // RIGHT_ARDUINO_SERIAL_H
