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
  if (0 == strcmp(pCmd, "ReadServerID"))
  {
    gWhModBus.readServerID(gWaterHeaterSerial);
    return true;
  }
  else if (0 == strcmp(pCmd, "ReadBank3"))
  {
    gWhModBus.readBank3(gWaterHeaterSerial);
    return true;
  }
  else if (0 == strcmp(pCmd, "ReadBank0"))
  {
    gWhModBus.readBank0(gWaterHeaterSerial);
    return true;
  }
  return false;
}

void loop()
{
  static char serialBuffer[62];
  static int serialBufferLength = 0;
  auto now = millis();

  if (Serial.available() > 0)
  {
    char input = Serial.read();
    bool eol = (input == '\r') || (input == '\n');
    if (!eol) // not a carriage return
    {
      serialBuffer[serialBufferLength] = input;
      serialBufferLength++;
    }
    // If the input is a carriage return, or the buffer is full:
    if (eol || (serialBufferLength == sizeof(serialBuffer) - 1)) // CR or buffer full
    {
      serialBuffer[serialBufferLength] = 0;
      if (processCommand(serialBuffer))
      {
        Serial.print(serialBuffer);
        Serial.println(" command accepted.");
      }
      Serial.println("ready");
      serialBufferLength = 0; // reset the packet
    }
  }

  static auto changed = millis();
  if (now - changed > 1000)
  {
    digitalWrite(LED_BUILTIN, digitalRead(LED_BUILTIN) == LOW ? HIGH : LOW);
    changed = now;
  }
}