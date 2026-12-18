#ifndef ETHERCAT_IO_H
#define ETHERCAT_IO_H

#include <stdbool.h>
#include <stdint.h>

enum {
    IO_RX_BYTES = 6,
    IO_TX_BYTES = 8,
    IO_CONTROL_ENABLE = 1u << 0,
    IO_STATUS_ARMED = 1u << 0,
    IO_STATUS_ACTIVE = 1u << 1,
    IO_STATUS_ADC_VALID = 1u << 2,
    IO_STATUS_TIMEOUT = 1u << 3,
    IO_STATUS_FAULT = 1u << 4,
    IO_MAX_DUTY = 800,
    IO_WATCHDOG_MS = 50,
};

typedef struct {
    uint32_t received_ms;
    uint16_t sequence;
    uint16_t requested;
    bool op;
    bool seen;
    bool armed;
    bool timed_out;
    bool healthy;
} io_slave_t;

static inline uint16_t io_read16(const uint8_t *bytes)
{
    return (uint16_t)(bytes[0] | ((uint16_t)bytes[1] << 8));
}

static inline void io_write16(uint8_t *bytes, uint16_t value)
{
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)(value >> 8);
}

void io_slave_set_op(io_slave_t *slave, bool op);
void io_slave_receive(io_slave_t *slave, const uint8_t *rx, uint32_t now_ms);
uint16_t io_slave_step(io_slave_t *slave, uint8_t *tx, uint32_t now_ms,
                       uint16_t adc, bool adc_valid, bool fault_ok);

#endif
