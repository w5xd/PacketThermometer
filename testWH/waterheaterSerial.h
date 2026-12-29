#pragma once

struct WaterHeaterSerial
{   // inspired by
    // https://github.com/RoussLabs/ESPHomeWaterHeaterReader
    static const int TX_BITNUM;
    static const int RX_BITNUM;
    static const int TX_BITNUM_DUPE;
    static const unsigned BIT_PERIOD;
    static const unsigned BIT_PERIOD_IRDA;

    enum Dir_t
    {
        TX,
        RX,
        IDLE
    };
    WaterHeaterSerial();
    void begin();
    void end();
    void setIrdaDirection(Dir_t);

    // write
    bool write(const uint8_t *, int);
    bool flush();

    // read
    bool available();
    uint16_t read();

    void onCOMPA(); // at interrupt level!
    void onCOMB();  // at interrupt level!
    void onPINC();  // at interrupt leve!

protected:
    static const uint16_t STOP_TX;
    static const uint16_t PRESET_TX;
    static const int PRE_HOLD_TX_HIGH_MSEC;
    enum State_t
    {
        STATE_IDLE,
        STATE_TX,
        STATE_RX
    };
    enum    { BUFFER_MAX = 64 };
    State_t m_State;
    volatile uint16_t m_txRxBuffer[BUFFER_MAX]; // indexed by uint8_t, so no larger than 255

    // buffer EMPTY is when m_txWritePos == m_txReadPos
    // buffer FULL is when m_txWritePos + 1 == m_txReadPos
    uint8_t m_txWritePos;
    volatile uint8_t m_txReadPos;
    static volatile uint16_t gTxChar;

    volatile uint8_t m_rxWritePos;
    uint8_t m_rxReadPos;
    volatile uint16_t m_rxChar;
    uint8_t m_rxBitCount;

    void changeState(State_t v);

    uint16_t nextTxChar(uint8_t);

    // Start free-running dual-interrupt sequence.
    // First COMPA occurs 417 µs after this call; COMPB follows 78 µs later, then repeats.
    static void startTimer1DualIRQatInt()
    {               // only call this from interrupt routine
        TCCR1A = 0; // normal port operation, WGM bits cleared
        TCCR1B = 0; // stop timer, clear WGM/CS
        TCNT1 = 0;  // start from BOTTOM

        OCR1A = BIT_PERIOD;
        OCR1B = BIT_PERIOD_IRDA;    // 3/16 period defined by IRDA

        TIFR1 = (1 << OCF1A) | (1 << OCF1B);    // clear any pending flags
        TIMSK1 = (1 << OCIE1A) | (1 << OCIE1B); // enable both compare-match IRQs

        TCCR1B = (1 << WGM12) | (1 << CS11); // CTC mode 4, prescaler /8 → start
    }

    static uint8_t parity(uint8_t);

    static void startTimer1DualIRQ()
    {
        cli(); // atomic setup
        startTimer1DualIRQatInt();
        sei();
    }

    // Stop the sequence cleanly.
    static void stopTimer1DualIRQatInt()
    {
        TIMSK1 = 0;                          // disable both IRQs
        TCCR1B = 0;                          // stop timer (CS = 0)
        TIFR1 = (1 << OCF1A) | (1 << OCF1B); // clear flags
    }

    static void stopTimer1DualIRQ()
    {
        cli();
        stopTimer1DualIRQatInt();
        sei();
    }

    static void rxIRDASetupOn()
    {
        PCMSK1 |= (1 << RX_BITNUM); // enable RX_BITNUM in the pin change interrupt
        PCICR |= (1 << PCIE1);      // PORTC input mask enable
    }

    static void rxIRDASetupOff()
    {
        PCICR &= ~(1 << PCIE1);
        PCMSK1 &= ~(1 << RX_BITNUM);
    }
};

extern WaterHeaterSerial gWaterHeaterSerial;

