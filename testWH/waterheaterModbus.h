#pragma once

struct WaterHeaterModBusConstants
{
    static const uint8_t MODBUS_ADDR;
    static const uint8_t FC_READ_INPUT;
    static const uint8_t FC_REPORT_SERVER_ID;
    static const uint16_t BANK0_START;
    static const uint16_t BANK0_COUNT;
    static const uint16_t BANK3_START;
    static const uint16_t BANK3_COUNT;
    static const unsigned RX_TIMEOUT_MSEC;

    /* modbus CRc and parity:
    ** Notation	Parity	              Stop bits	Total bits
    ** 8E1	   Even (required default)	1	         11
    */
    static uint16_t modbusCrc(const uint8_t *data, uint16_t len)
    {
        uint16_t crc = 0xFFFF;
        for (uint16_t i = 0; i < len; i++)
        {
            crc ^= data[i];
            for (uint8_t j = 0; j < 8; j++)
                crc = (crc & 1) ? (crc >> 1) ^ 0xA001 : crc >> 1;
        }
        return crc;
    }
};

// template saves the embarrassment of having this header depend directly on serial header.
template <typename SERIALWH>
struct WaterHeaterModBus : public WaterHeaterModBusConstants
{
    void readServerID(SERIALWH &whSerial)
    {
        // Build request
        uint8_t req[4];
        req[0] = MODBUS_ADDR;
        req[1] = FC_REPORT_SERVER_ID;
        uint16_t crc = modbusCrc(req, 2);
        req[2] = crc & 0xFF;
        req[3] = (crc >> 8) & 0xFF;
        for (int i = 0; i < 2; i++) // try twice
        {   // TX
            whSerial.setIrdaDirection(SERIALWH::TX);
            whSerial.write(req, sizeof(req));
            whSerial.flush();
            // RX
            whSerial.setIrdaDirection(SERIALWH::RX);
            uint8_t resp[14]; // FIXME.
            int len = 0;
            auto start = millis();
            while (millis() - start <= RX_TIMEOUT_MSEC && len < sizeof(resp))
                while (whSerial.available())
                    resp[len++] = whSerial.read();
            Serial.println("SERVER ID:");
            for (int i = 0; i < len; i++)
            {
                if (i != 0)
                    Serial.print(" ");
                Serial.print("0x");
                Serial.print((int)resp[i], HEX);
            }
            if (len > 0)
                break;
            
        }
        whSerial.setIrdaDirection(SERIALWH::IDLE);
        Serial.println(" water heater read complete");
    }

    void readBank3(SERIALWH &whSerial)
    { // Build request
        uint8_t req[8];
        req[0] = MODBUS_ADDR;
        req[1] = FC_READ_INPUT;
        req[2] = (BANK3_START >> 8) & 0xFF;
        req[3] = BANK3_START & 0xFF;
        req[4] = (BANK3_COUNT >> 8) & 0xFF;
        req[5] = BANK3_COUNT & 0xFF;
        uint16_t crc = modbusCrc(req, 6);
        req[6] = crc & 0xFF;
        req[7] = (crc >> 8) & 0xFF;
        // TX
        whSerial.setIrdaDirection(SERIALWH::TX);
        whSerial.write(req, sizeof(req));
        whSerial.flush();
        // RX
        whSerial.setIrdaDirection(SERIALWH::RX);
        uint8_t resp[30]; // FIXME
        int len = 0;
        auto start = millis();
        while (millis() - start <= RX_TIMEOUT_MSEC && len < sizeof(resp))
            while (whSerial.available())
                resp[len++] = whSerial.read();
        Serial.println("BANK 3:");
        for (int i = 0; i < len; i++)
        {
            if (i != 0)
                Serial.print(" ");
            Serial.print("0x");
            Serial.print((int)resp[i], HEX);
        }
        whSerial.setIrdaDirection(SERIALWH::IDLE);
        Serial.println(" water heater read complete");
    }

    void readBank0(SERIALWH &whSerial)
    {
        uint8_t req[8];
        req[0] = MODBUS_ADDR;
        req[1] = FC_READ_INPUT;
        req[2] = (BANK0_START >> 8) & 0xFF;
        req[3] = BANK0_START & 0xFF;
        req[4] = (BANK0_COUNT >> 8) & 0xFF;
        req[5] = BANK0_COUNT & 0xFF;
        uint16_t crc = modbusCrc(req, 6);
        req[6] = crc & 0xFF;
        req[7] = (crc >> 8) & 0xFF;
        // TX
        whSerial.setIrdaDirection(SERIALWH::TX);
        whSerial.write(req, sizeof(req));
        whSerial.flush();
        // RX
        whSerial.setIrdaDirection(SERIALWH::RX);
        uint8_t resp[40]; // FIXME
        int len = 0;
        auto start = millis();
        while (millis() - start <= RX_TIMEOUT_MSEC && len < sizeof(resp))
            while (whSerial.available())
                resp[len++] = whSerial.read();
        Serial.println("BANK 0:");
        for (int i = 0; i < len; i++)
        {
            if (i != 0)
                Serial.print(" ");
            Serial.print("0x");
            Serial.print((int)resp[i], HEX);
        }
        whSerial.setIrdaDirection(SERIALWH::IDLE);
        Serial.println(" water heater read complete");
    }
};
