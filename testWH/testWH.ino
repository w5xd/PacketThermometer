#include "waterheaterSerial.h"
#include "waterheaterModbus.h"

static WaterHeaterModBus<WaterHeaterSerial> gWhModBus;

void setup()
{
  Serial.begin(9600);
  Serial.println("testWH");
  pinMode(LED_BUILTIN, OUTPUT);
  gWaterHeaterSerial.begin();
}


bool processCommand(const char *pCmd)
{
  if (strcmp(pCmd, "ReadServerID"))
  {
    gWhModBus.readServerID(gWaterHeaterSerial);
    return true;
  }
  else if (strcmp(pCmd, "ReadBank3"))
  {
    gWhModBus.readBank3(gWaterHeaterSerial);
    return true;
  }
  return false;
}

void loop()
{

  static char sendbuffer[62];
  static int sendlength = 0;
  auto now = millis();

  if (Serial.available() > 0)
  {
    char input = Serial.read();

    if (input != '\r') // not a carriage return
    {
      sendbuffer[sendlength] = input;
      sendlength++;
    }

    // If the input is a carriage return, or the buffer is full:
    bool eol = (input == '\r') || (input == '\n');

    if (eol || (sendlength == sizeof(sendbuffer) - 1)) // CR or buffer full
    {
      sendbuffer[sendlength] = 0;
      if (processCommand(sendbuffer))
      {
        Serial.print(sendbuffer);
        Serial.println(" command accepted.");
      }
      Serial.println("ready");
      sendlength = 0; // reset the packet
    }
  }

  static auto changed = millis();
  if (now - changed > 1000)
  {
    digitalWrite(LED_BUILTIN, digitalRead(LED_BUILTIN) == LOW ? HIGH : LOW);
    changed = now;
  }
}