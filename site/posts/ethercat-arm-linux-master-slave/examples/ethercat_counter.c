#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <inttypes.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "soem/soem.h"
#include "ethercat_io.h"

enum {
    PERIOD_NS = 10000000,
    RX_TIMEOUT_US = 2000,
    PHASE_CYCLES = 200,
    SETTLE_CYCLES = 10,
    MICROCHIP_VENDOR = 0x000004d8,
    LAN9252_DEMO_PRODUCT = 0x00009252,
    LAN9252_DEMO_REVISION = 1,
};

static ecx_contextt bus;
static uint8_t process_image[4096];
static volatile sig_atomic_t stop_requested;
static uint16_t io_sequence;

static void request_stop(int signal_number)
{
    (void)signal_number;
    stop_requested = 1;
}

static void store_le32(uint8_t *bytes, uint32_t value)
{
    for (unsigned int offset = 0; offset < 4; ++offset) {
        bytes[offset] = (uint8_t)(value >> (8 * offset));
    }
}

static uint32_t load_le32(const uint8_t *bytes)
{
    uint32_t value = 0;
    for (unsigned int offset = 0; offset < 4; ++offset) {
        value |= (uint32_t)bytes[offset] << (8 * offset);
    }
    return value;
}

static int64_t elapsed_ns(struct timespec end, struct timespec start)
{
    return ((int64_t)end.tv_sec - (int64_t)start.tv_sec) * INT64_C(1000000000)
        + end.tv_nsec - start.tv_nsec;
}

static void advance_deadline(struct timespec *deadline)
{
    deadline->tv_nsec += PERIOD_NS;
    if (deadline->tv_nsec >= 1000000000L) {
        ++deadline->tv_sec;
        deadline->tv_nsec -= 1000000000L;
    }
}

static int exchange_process_data(void)
{
    if (ecx_send_processdata(&bus) <= 0) {
        return EC_NOFRAME;
    }
    return ecx_receive_processdata(&bus, RX_TIMEOUT_US);
}

static void print_station_state(void)
{
    ecx_readstate(&bus);
    fprintf(stderr, "station state=0x%02x AL=0x%04x (%s)\n",
            (unsigned int)bus.slavelist[1].state,
            (unsigned int)bus.slavelist[1].ALstatuscode,
            ec_ALstatuscode2string(bus.slavelist[1].ALstatuscode));
}

static void write_output(ec_slavet *station, bool io_mode, uint16_t setting)
{
    if (!io_mode) {
        store_le32(station->outputs, setting);
        return;
    }
    io_write16(station->outputs, setting ? IO_CONTROL_ENABLE : 0);
    io_write16(station->outputs + 2, setting);
    io_write16(station->outputs + 4, ++io_sequence);
}

static bool sdo_equals(uint16_t index, uint8_t subindex, int size, uint32_t expected)
{
    uint8_t data[4] = {0};
    int length = size;
    return ecx_SDOread(&bus, 1, index, subindex, FALSE, &length, data, EC_TIMEOUTRXM) > 0
        && length == size && load_le32(data) == expected;
}

static bool io_mapping_matches(void)
{
    const uint32_t rx_entries[] = {0x70100110, 0x70100210, 0x70100310};
    const uint32_t tx_entries[] = {0x60000110, 0x60000210, 0x60000310, 0x60000410};
    if (!sdo_equals(0x1c12, 0, 1, 1) || !sdo_equals(0x1c12, 1, 2, 0x1600)
        || !sdo_equals(0x1c13, 0, 1, 1) || !sdo_equals(0x1c13, 1, 2, 0x1a00)
        || !sdo_equals(0x1600, 0, 1, 3) || !sdo_equals(0x1a00, 0, 1, 4)) {
        return false;
    }
    for (size_t entry = 0; entry < 3; ++entry) {
        if (!sdo_equals(0x1600, (uint8_t)(entry + 1), 4, rx_entries[entry])) {
            return false;
        }
    }
    for (size_t entry = 0; entry < 4; ++entry) {
        if (!sdo_equals(0x1a00, (uint8_t)(entry + 1), 4, tx_entries[entry])) {
            return false;
        }
    }
    return true;
}

static bool io_feedback_valid(const uint8_t *inputs, uint16_t setting)
{
    const uint16_t status = io_read16(inputs);
    const uint16_t adc = io_read16(inputs + 2);
    const uint16_t applied = io_read16(inputs + 4);
    const uint16_t echo = io_read16(inputs + 6);
    const uint16_t lag = (uint16_t)(io_sequence - echo);
    const uint16_t wanted = IO_STATUS_ARMED | IO_STATUS_ADC_VALID
        | (setting ? IO_STATUS_ACTIVE : 0);
    if (status == wanted && applied == setting && adc <= 4095 && lag <= 3) {
        return true;
    }
    fprintf(stderr, "I/O mismatch duty=%u applied=%u status=0x%04x ADC=%u echo_lag=%u\n",
            (unsigned int)setting, (unsigned int)applied, (unsigned int)status,
            (unsigned int)adc, (unsigned int)lag);
    return false;
}

static int run_test(ec_slavet *station, int expected_wkc, bool io_mode)
{
    const uint16_t counter_settings[] = {0, 1, 0};
    const uint16_t io_settings[] = {0, 250, 500, 0};
    const uint16_t *settings = io_mode ? io_settings : counter_settings;
    const unsigned int phases = io_mode ? 4 : 3;
    int64_t max_wakeup_ns = 0;
    int64_t max_exchange_ns = 0;
    struct timespec deadline;
    if (clock_gettime(CLOCK_MONOTONIC, &deadline) != 0) {
        perror("clock_gettime");
        return EXIT_FAILURE;
    }

    for (unsigned int phase = 0; phase < phases; ++phase) {
        uint32_t first = 0;
        uint32_t last = 0;
        unsigned int changes = 0;

        for (unsigned int cycle = 0; cycle < PHASE_CYCLES; ++cycle) {
            struct timespec woke;
            struct timespec finished;
            advance_deadline(&deadline);
            int sleep_status = clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &deadline, NULL);
            if (stop_requested) {
                return 130;
            }
            if (sleep_status != 0) {
                errno = sleep_status;
                perror("clock_nanosleep");
                return EXIT_FAILURE;
            }
            if (clock_gettime(CLOCK_MONOTONIC, &woke) != 0) {
                perror("clock_gettime");
                return EXIT_FAILURE;
            }
            write_output(station, io_mode, settings[phase]);
            int wkc = exchange_process_data();
            if (wkc != expected_wkc) {
                fprintf(stderr, "phase=%u cycle=%u WKC=%d expected=%d\n",
                        phase + 1, cycle + 1, wkc, expected_wkc);
                return EXIT_FAILURE;
            }
            if (clock_gettime(CLOCK_MONOTONIC, &finished) != 0) {
                perror("clock_gettime");
                return EXIT_FAILURE;
            }
            int64_t wakeup_ns = elapsed_ns(woke, deadline);
            int64_t exchange_ns = elapsed_ns(finished, woke);
            if (elapsed_ns(finished, deadline) >= PERIOD_NS) {
                fprintf(stderr, "phase=%u cycle=%u missed 10 ms deadline\n", phase + 1, cycle + 1);
                return EXIT_FAILURE;
            }
            if (wakeup_ns > max_wakeup_ns) {
                max_wakeup_ns = wakeup_ns;
            }
            if (exchange_ns > max_exchange_ns) {
                max_exchange_ns = exchange_ns;
            }
            if (cycle < SETTLE_CYCLES) {
                continue;
            }
            if (io_mode) {
                if (!io_feedback_valid(station->inputs, settings[phase])) {
                    return EXIT_FAILURE;
                }
                const uint32_t adc = io_read16(station->inputs + 2);
                if (cycle == SETTLE_CYCLES) {
                    first = adc;
                }
                last = adc;
                continue;
            }
            uint32_t counter = load_le32(station->inputs);
            if (cycle == SETTLE_CYCLES) {
                first = counter;
            } else if (counter != last) {
                ++changes;
            }
            last = counter;
            if (settings[phase] == 0 && counter != 0) {
                fprintf(stderr, "phase=%u Trigger=0 but Counter=%" PRIu32 "\n", phase + 1, counter);
                return EXIT_FAILURE;
            }
        }

        if (io_mode) {
            printf("phase=%u duty_permille=%u ADC_first=%" PRIu32 " ADC_last=%" PRIu32
                   " valid=%d WKC=%d\n", phase + 1, (unsigned int)settings[phase], first,
                   last, PHASE_CYCLES - SETTLE_CYCLES, expected_wkc);
            continue;
        }
        printf("phase=%u Trigger=%u Counter=%" PRIu32 "..%" PRIu32
               " changes=%u valid=%d WKC=%d\n",
               phase + 1, (unsigned int)settings[phase], first, last, changes,
               PHASE_CYCLES - SETTLE_CYCLES, expected_wkc);
        if (settings[phase] != 0 && changes == 0) {
            fprintf(stderr, "Counter did not change with Trigger=1\n");
            return EXIT_FAILURE;
        }
    }

    printf("PASS max_wakeup_us=%.1f max_exchange_us=%.1f\n",
           max_wakeup_ns / 1000.0, max_exchange_ns / 1000.0);
    return EXIT_SUCCESS;
}

int main(int argc, char **argv)
{
    const bool io_mode = argc == 6 && strcmp(argv[2], "--io") == 0;
    uint32_t identity[] = {MICROCHIP_VENDOR, LAN9252_DEMO_PRODUCT, LAN9252_DEMO_REVISION};
    if (argc != 2 && !io_mode) {
        fprintf(stderr, "Usage: %s <interface> [--io <vendor> <product> <revision>]\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (io_mode) {
        for (size_t field = 0; field < 3; ++field) {
            char *end = NULL;
            const char *text = argv[3 + field];
            errno = 0;
            const uintmax_t value = strtoumax(text, &end, 0);
            if (text[0] < '0' || text[0] > '9' || end == text || *end != '\0'
                || errno || value > UINT32_MAX) {
                fprintf(stderr, "Invalid identity field: %s\n", text);
                return EXIT_FAILURE;
            }
            identity[field] = (uint32_t)value;
        }
    }

    struct sigaction action = {.sa_handler = request_stop};
    if (sigemptyset(&action.sa_mask) != 0 || sigaction(SIGINT, &action, NULL) != 0
        || sigaction(SIGTERM, &action, NULL) != 0) {
        perror("sigaction");
        return EXIT_FAILURE;
    }
    if (!ecx_init(&bus, argv[1])) {
        fprintf(stderr, "Cannot open EtherCAT interface %s\n", argv[1]);
        return EXIT_FAILURE;
    }

    int result = EXIT_FAILURE;
    int stations = ecx_config_init(&bus);
    int output_mapped = 0;
    ec_slavet *station = &bus.slavelist[1];
    if (stations != 1) {
        fprintf(stderr, "Expected one station, found %d\n", stations > 0 ? stations : 0);
        goto close_bus;
    }
    if (station->eep_man != identity[0] || station->eep_id != identity[1]
        || station->eep_rev != identity[2]) {
        fprintf(stderr, "Unexpected identity %08" PRIx32 ":%08" PRIx32 ":%08" PRIx32 "\n",
                station->eep_man, station->eep_id, station->eep_rev);
        goto close_bus;
    }
    if (io_mode && (ecx_statecheck(&bus, 1, EC_STATE_PRE_OP, EC_TIMEOUTSTATE) != EC_STATE_PRE_OP
                    || !io_mapping_matches())) {
        fprintf(stderr, "I/O CoE mapping does not match the fixed RxPDO/TxPDO contract\n");
        goto close_bus;
    }

    int mapped = ecx_config_map_group(&bus, process_image, 0);
    if (mapped != (io_mode ? IO_RX_BYTES + IO_TX_BYTES : 8)
        || station->Obits != (io_mode ? 8 * IO_RX_BYTES : 32)
        || station->Ibits != (io_mode ? 8 * IO_TX_BYTES : 32)
        || station->Ostartbit != 0 || station->Istartbit != 0
        || !station->outputs || !station->inputs) {
        fprintf(stderr, "Unexpected mapped PDO size or offset\n");
        goto close_bus;
    }
    output_mapped = 1;
    int expected_wkc = 2 * bus.grouplist[0].outputsWKC + bus.grouplist[0].inputsWKC;
    if (expected_wkc <= 0 || ecx_statecheck(&bus, 1, EC_STATE_SAFE_OP, EC_TIMEOUTSTATE) != EC_STATE_SAFE_OP) {
        goto close_bus;
    }

    write_output(station, io_mode, 0);
    exchange_process_data();
    station->state = EC_STATE_OPERATIONAL;
    ecx_writestate(&bus, 1);
    for (unsigned int attempt = 0; attempt < 100 && !stop_requested; ++attempt) {
        write_output(station, io_mode, 0);
        if (exchange_process_data() == expected_wkc
            && ecx_statecheck(&bus, 1, EC_STATE_OPERATIONAL, 5000) == EC_STATE_OPERATIONAL) {
            printf("OP %s expected_wkc=%d\n",
                   io_mode ? "ADC/PWM" : "Trigger=0x7010:01 Counter=0x6000:01", expected_wkc);
            result = run_test(station, expected_wkc, io_mode);
            break;
        }
    }

close_bus:
    if (output_mapped) {
        write_output(station, io_mode, 0);
        exchange_process_data();
    }
    if (stations == 1) {
        if (result == EXIT_FAILURE) {
            print_station_state();
        }
        station->state = EC_STATE_INIT;
        ecx_writestate(&bus, 1);
    }
    ecx_close(&bus);
    return stop_requested ? 130 : result;
}
