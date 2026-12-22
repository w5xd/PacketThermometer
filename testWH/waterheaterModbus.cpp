#include <Arduino.h>
#include "waterheaterModbus.h"


const uint8_t WaterHeaterModBusConstants::MODBUS_ADDR = 0x7F;
const uint8_t WaterHeaterModBusConstants::FC_READ_INPUT = 0x04;
const uint8_t WaterHeaterModBusConstants::FC_REPORT_SERVER_ID = 0x11;
const uint16_t WaterHeaterModBusConstants::BANK3_START = 3; 
const uint16_t WaterHeaterModBusConstants::BANK3_COUNT = 8; // registers 0–7
