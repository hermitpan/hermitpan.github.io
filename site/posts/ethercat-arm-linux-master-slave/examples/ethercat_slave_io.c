#include "ethercat_io.h"

static void disarm(io_slave_t *slave)
{
    slave->armed = false;
    slave->requested = 0;
}

static void expire(io_slave_t *slave, uint32_t now_ms)
{
    if (slave->seen && (uint32_t)(now_ms - slave->received_ms) >= IO_WATCHDOG_MS) {
        slave->timed_out = true;
        disarm(slave);
    }
}

void io_slave_set_op(io_slave_t *slave, bool op)
{
    disarm(slave);
    slave->op = op;
}

void io_slave_receive(io_slave_t *slave, const uint8_t *rx, uint32_t now_ms)
{
    const uint16_t control = io_read16(rx);
    const uint16_t duty = io_read16(rx + 2);
    const uint16_t sequence = io_read16(rx + 4);

    expire(slave, now_ms);
    if (!slave->op || !slave->healthy || control > IO_CONTROL_ENABLE || duty > IO_MAX_DUTY
        || (control == 0 && duty != 0)) {
        disarm(slave);
        return;
    }
    if (slave->seen && sequence == slave->sequence) {
        if (control == 0 && slave->requested != 0) {
            disarm(slave);
        }
        return;
    }

    slave->seen = true;
    slave->received_ms = now_ms;
    slave->sequence = sequence;
    slave->timed_out = false;
    if (control == 0) {
        slave->armed = true;
        slave->requested = 0;
    } else if (slave->armed) {
        slave->requested = duty;
    }
}

uint16_t io_slave_step(io_slave_t *slave, uint8_t *tx, uint32_t now_ms,
                       uint16_t adc, bool adc_valid, bool fault_ok)
{
    expire(slave, now_ms);
    adc_valid = adc_valid && adc <= 4095;
    slave->healthy = adc_valid && fault_ok;
    if (!slave->op || !slave->healthy) {
        disarm(slave);
    }

    uint16_t status = 0;
    if (slave->armed) {
        status |= IO_STATUS_ARMED;
    }
    if (slave->requested != 0) {
        status |= IO_STATUS_ACTIVE;
    }
    if (adc_valid) {
        status |= IO_STATUS_ADC_VALID;
    }
    if (slave->timed_out) {
        status |= IO_STATUS_TIMEOUT;
    }
    if (!fault_ok) {
        status |= IO_STATUS_FAULT;
    }

    io_write16(tx, status);
    io_write16(tx + 2, adc_valid ? adc : 0);
    io_write16(tx + 4, slave->requested);
    io_write16(tx + 6, slave->sequence);
    return slave->requested;
}
