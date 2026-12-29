#include <Arduino.h>
#include "waterheaterSerial.h"

const int WaterHeaterSerial::TX_BITNUM = 1;                                                           // PORTC: D15, A1 on Pro Mini
const int WaterHeaterSerial::RX_BITNUM = 2;                                                           // PROTC: D16, A2 on Pro Mini
static_assert(8000000LL == 8000000L, "long datatype must hold F_CPU");
const unsigned WaterHeaterSerial::BIT_PERIOD = -1 + static_cast<unsigned>(417LL * F_CPU / 8000000L); // bit period (417 µs @ 8 MHz)
const unsigned WaterHeaterSerial::BIT_PERIOD_IRDA = -1 + static_cast<unsigned>(0.5f + (BIT_PERIOD + 1) * 3.f / 16.f);
const uint16_t WaterHeaterSerial::STOP_TX = 1;  // stopping pattern. right shift until see this
const uint16_t WaterHeaterSerial::PRESET_TX = 0b110u /* left->right: stopping pattern, one stop bit, initial parity bit*/
            << 8; 
const int WaterHeaterSerial::PRE_HOLD_TX_HIGH_MSEC = 250;


volatile uint16_t WaterHeaterSerial::gTxChar = WaterHeaterSerial::STOP_TX;

WaterHeaterSerial gWaterHeaterSerial;

WaterHeaterSerial::WaterHeaterSerial()
    : m_State(STATE_IDLE), m_txWritePos(0), m_txReadPos(0)
    , m_rxWritePos(0), m_rxReadPos(0), m_rxBitCount(0), m_rxChar(0)
{
}

void WaterHeaterSerial::begin()
{ // assert output pins and set to output LOW
    PORTC &= ~(1 << TX_BITNUM);
    DDRC |= 1 << TX_BITNUM;    // OUTPUT
    DDRC &= ~(1 << RX_BITNUM); // INPUT
}

void WaterHeaterSerial::end()
{
    changeState(STATE_IDLE);
    // Revert output pins to input
    PORTC &= ~(1 << TX_BITNUM);
}

void WaterHeaterSerial::setIrdaDirection(Dir_t v)
{
    if (v == TX)
        changeState(STATE_TX);
    else if (v == RX)
        changeState(STATE_RX);
    else if (v == IDLE)
        changeState(STATE_IDLE);
}

void WaterHeaterSerial::changeState(State_t s)
{
    cli();
    auto old = m_State;
    m_State = STATE_IDLE;
    sei();
    if (s != old)
    {
        stopTimer1DualIRQ();
        rxIRDASetupOff();
        m_txWritePos = 0;
        m_txReadPos = 0;
        m_rxWritePos = 0;
        m_rxReadPos = 0;
        m_rxBitCount = 0;
        switch (s)
        {
        case STATE_IDLE:
            PORTC &= ~(1 << TX_BITNUM); // OUTPUT IDLE is LOW
            break;

        case STATE_RX: // Retains TX_BITNUM output from prior state
            rxIRDASetupOn();
            break;

        case STATE_TX:
            PORTC |= 1 << TX_BITNUM; // OUTPUT IDLES HIGH IN TX MODE
            delay(PRE_HOLD_TX_HIGH_MSEC);               // hold ON for a moment before shifting bits
            startTimer1DualIRQ();
            break;
        }
    }
    m_State = s;
}

// write
bool WaterHeaterSerial::write(const uint8_t *p, int c)
{
    if (m_State != STATE_TX)
        return false;

    for (; c > 0; c -= 1)
    {
        auto txWritePos = m_txWritePos;
        auto nextTxWritePos = txWritePos + 1;
        if (nextTxWritePos >= BUFFER_MAX)
            nextTxWritePos = 0;
        m_txRxBuffer[txWritePos] = nextTxChar(*p++);
        while (nextTxWritePos == m_txReadPos) // buffer is full
            ;   // wait for interrupt to run
        m_txWritePos = nextTxWritePos;
    }
    return true;
}

uint8_t WaterHeaterSerial::parity(uint8_t c)
{
    uint8_t parity(0); // even parity
    for (uint8_t i = 0; i < 8; i++)
    {
        parity ^= c & 1;
        c >>= 1;
    }
    return parity;
}

uint16_t WaterHeaterSerial::nextTxChar(uint8_t next)
{
    uint16_t txChar = next;
    auto par = parity(next);
    txChar |= static_cast<uint16_t>(par) << 8;
    txChar |= PRESET_TX; // STOP bit(s) and stopping pattern
    txChar <<= 1; // start bit is LSB and is zero
    return txChar;
}

bool WaterHeaterSerial::flush() // wait for end
{
    if (m_State != STATE_TX)
        return false;
    auto txWritePos = m_txWritePos;
    while (txWritePos != m_txReadPos);
    while (gTxChar != STOP_TX);
    return true;
}

// read
bool WaterHeaterSerial::available()
{
    return (m_State == STATE_RX) && (m_rxWritePos != m_rxReadPos);
}

uint16_t WaterHeaterSerial::read()
{   // caller's responsibility to call available() beforehand
    auto ret = m_txRxBuffer[m_rxReadPos++];
    if (m_rxReadPos >= BUFFER_MAX)
        m_rxReadPos = 0;
    auto par = parity(ret);
    return ret ^ static_cast<uint16_t>(par) << 8;
}

void WaterHeaterSerial::onCOMPA() // at interrupt level!
{                                 // 2400 baud primary
    if (m_State == STATE_TX)
    {
        auto txChar = gTxChar;
        if (txChar == STOP_TX)
        {
            auto txReadPos = m_txReadPos;
            auto txWritePos = m_txWritePos;
            if (txReadPos == txWritePos)
                return; // buffer empty
            txChar = m_txRxBuffer[txReadPos++];
            if (txReadPos >= BUFFER_MAX)
                txReadPos = 0;
            m_txReadPos = txReadPos;
        }
        if (txChar != STOP_TX)
        {
            if (txChar & 1)
                PORTC |= 1 << TX_BITNUM; // drive TX HIGH
            else
                PORTC &= !(1 << TX_BITNUM); // drive TX LOW
            txChar >>= 1;
            gTxChar = txChar;
        }
    }
    else if (m_State == STATE_RX)
    {
        if (m_rxBitCount < 10)
        {
            auto p = PINC;
            m_rxChar >>= 1;
            if (p & (1 << RX_BITNUM))
                m_rxChar &= ~0x8000; // opposite polarity of txChar above....
            else
                m_rxChar |= 0x8000; // ...cuz the water heater controller inverts TX only
            m_rxBitCount++;
        }
        if (m_rxBitCount == 10)
        {   // There were 11 reads of PINC. The zeroth was the start bit
            auto rxWritePos = m_rxWritePos;
            m_txRxBuffer[rxWritePos++] = m_rxChar >> 6;
            if (rxWritePos >= BUFFER_MAX)
                rxWritePos = 0;
            m_rxWritePos = rxWritePos;
            stopTimer1DualIRQatInt();
            rxIRDASetupOn();
        }
    }
}

void WaterHeaterSerial::onCOMB() // at interrupt level!
{                                // 3/16 of pulse width later
    if (m_State == STATE_TX)
        PORTC |= (1 << TX_BITNUM); // drive TX HIGH (no pulse)
}

void WaterHeaterSerial::onPINC() // at interrupt leve!
{
    if (m_State == STATE_RX)
    {
        m_rxBitCount = 0;
        m_rxChar = 0;
        rxIRDASetupOff();
        startTimer1DualIRQatInt();
    }
}

ISR(TIMER1_COMPA_vect)
{
    // fires every 417 µs (bit-period boundary)
    gWaterHeaterSerial.onCOMPA();
}

ISR(TIMER1_COMPB_vect)
{
    // fires 78 µs after each COMPA (3/16 of the bit period)
    gWaterHeaterSerial.onCOMB();
}

ISR(PCINT1_vect)
{
    // Read the pin to determine edge direction
    if (0 != PINC & (1 << WaterHeaterSerial::RX_BITNUM))
    {
        // Pin is HIGH → rising edge → this is our pulse
        gWaterHeaterSerial.onPINC();
    }
}