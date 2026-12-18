#include "definitions.h"
#include "ethercat_io.h"

enum {
    PWM_TICKS = 2400,
    ADC_MAX_AGE_MS = 3,
};

static io_slave_t slave;
static uint8_t feedback[IO_TX_BYTES];
static volatile uint32_t milliseconds;
static uint32_t adc_started_ms;
static uint32_t adc_result_ms;
static uint32_t watchdog_serviced_ms;
static uint16_t adc_raw;
static uint16_t buffered_duty;
static bool adc_pending;
static bool adc_sampled;

static void tick(uintptr_t context)
{
    (void)context;
    ++milliseconds;
}

static uint32_t lock_irq(void)
{
    uint32_t previous_mask = __get_PRIMASK();
    __disable_irq();
    return previous_mask;
}

void IO_BoardInit(void)
{
    DRIVE_EN_Clear();
    ADC0_Enable();
    TCC0_PWMStart();
    SYSTICK_TimerCallbackSet(tick, 0);
    SYSTICK_TimerStart();
}

void IO_BoardSetOp(bool op)
{
    const uint32_t irq_mask = lock_irq();
    DRIVE_EN_Clear();
    io_slave_set_op(&slave, op);
    __set_PRIMASK(irq_mask);
}

void IO_BoardReceive(const uint8_t *data)
{
    const uint32_t irq_mask = lock_irq();
    io_slave_receive(&slave, data, milliseconds);
    __set_PRIMASK(irq_mask);
}

void IO_BoardFeedback(uint8_t *data)
{
    const uint32_t irq_mask = lock_irq();
    for (unsigned int offset = 0; offset < IO_TX_BYTES; ++offset) {
        data[offset] = feedback[offset];
    }
    __set_PRIMASK(irq_mask);
}

static void service_adc(uint32_t now_ms)
{
    if (adc_pending && ADC0_ConversionStatusGet()) {
        adc_raw = ADC0_ConversionResultGet();
        adc_result_ms = adc_started_ms;
        adc_sampled = true;
        adc_pending = false;
    }
    if (!adc_pending && (!adc_sampled || now_ms != adc_started_ms)) {
        adc_started_ms = now_ms;
        ADC0_ConversionStart();
        adc_pending = true;
    }
}

static uint16_t apply_pwm(uint16_t requested)
{
    if (!requested || requested != buffered_duty) {
        DRIVE_EN_Clear();
    }
    if (requested != buffered_duty) {
        const uint32_t ticks = (PWM_TICKS * requested + 500u) / 1000u;
        if (TCC0_PWM24bitDutySet(TCC0_CHANNEL0, ticks)) {
            buffered_duty = requested;
        }
        return 0;
    }
    if (requested && (TCC0_REGS->TCC_STATUS & TCC_STATUS_CCBUFV0_Msk) == 0) {
        DRIVE_EN_Set();
        return requested;
    }
    return 0;
}

void IO_BoardTasks(void)
{
    service_adc(milliseconds);
    const uint32_t irq_mask = lock_irq();
    const uint32_t now_ms = milliseconds;
    const bool fresh = adc_sampled && (uint32_t)(now_ms - adc_result_ms) < ADC_MAX_AGE_MS;
    const uint16_t requested = io_slave_step(&slave, feedback, now_ms, adc_raw, fresh,
                                             FAULT_OK_Get() != 0);
    const uint16_t applied = apply_pwm(requested);
    if (!applied) {
        io_write16(feedback, io_read16(feedback) & ~IO_STATUS_ACTIVE);
    }
    io_write16(feedback + 4, applied);
    __set_PRIMASK(irq_mask);
    if (now_ms != watchdog_serviced_ms) {
        watchdog_serviced_ms = now_ms;
        WDT_Clear();
    }
}
