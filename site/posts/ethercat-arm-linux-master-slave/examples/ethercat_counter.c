#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <inttypes.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "soem/soem.h"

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

static int run_counter_test(ec_slavet *station, int expected_wkc)
{
    const uint32_t triggers[] = {0, 1, 0};
    int64_t max_wakeup_ns = 0;
    int64_t max_exchange_ns = 0;
    struct timespec deadline;
    if (clock_gettime(CLOCK_MONOTONIC, &deadline) != 0) {
        perror("clock_gettime");
        return EXIT_FAILURE;
    }

    for (unsigned int phase = 0; phase < sizeof(triggers) / sizeof(triggers[0]); ++phase) {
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
            store_le32(station->outputs, triggers[phase]);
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
            uint32_t counter = load_le32(station->inputs);
            if (cycle == SETTLE_CYCLES) {
                first = counter;
            } else if (counter != last) {
                ++changes;
            }
            last = counter;
            if (triggers[phase] == 0 && counter != 0) {
                fprintf(stderr, "phase=%u Trigger=0 but Counter=%" PRIu32 "\n", phase + 1, counter);
                return EXIT_FAILURE;
            }
        }

        printf("phase=%u Trigger=%" PRIu32 " Counter=%" PRIu32 "..%" PRIu32
               " changes=%u valid=%d WKC=%d\n",
               phase + 1, triggers[phase], first, last, changes,
               PHASE_CYCLES - SETTLE_CYCLES, expected_wkc);
        if (triggers[phase] != 0 && changes == 0) {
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
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <dedicated-ethercat-interface>\n", argv[0]);
        return EXIT_FAILURE;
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
    if (station->eep_man != MICROCHIP_VENDOR || station->eep_id != LAN9252_DEMO_PRODUCT
        || station->eep_rev != LAN9252_DEMO_REVISION) {
        fprintf(stderr, "Unexpected identity %08" PRIx32 ":%08" PRIx32 ":%08" PRIx32 "\n",
                station->eep_man, station->eep_id, station->eep_rev);
        goto close_bus;
    }

    int mapped = ecx_config_map_group(&bus, process_image, 0);
    if (mapped != 8 || station->Obits != 32 || station->Ibits != 32
        || station->Ostartbit != 0 || station->Istartbit != 0
        || !station->outputs || !station->inputs) {
        fprintf(stderr, "PDO mapping differs from the fixed Trigger/Counter demo\n");
        goto close_bus;
    }
    output_mapped = 1;
    int expected_wkc = 2 * bus.grouplist[0].outputsWKC + bus.grouplist[0].inputsWKC;
    if (expected_wkc <= 0 || ecx_statecheck(&bus, 1, EC_STATE_SAFE_OP, EC_TIMEOUTSTATE) != EC_STATE_SAFE_OP) {
        goto close_bus;
    }

    store_le32(station->outputs, 0);
    exchange_process_data();
    station->state = EC_STATE_OPERATIONAL;
    ecx_writestate(&bus, 1);
    for (unsigned int attempt = 0; attempt < 100 && !stop_requested; ++attempt) {
        if (exchange_process_data() == expected_wkc
            && ecx_statecheck(&bus, 1, EC_STATE_OPERATIONAL, 5000) == EC_STATE_OPERATIONAL) {
            printf("OP Trigger=0x7010:01 Counter=0x6000:01 expected_wkc=%d\n", expected_wkc);
            result = run_counter_test(station, expected_wkc);
            break;
        }
    }

close_bus:
    if (output_mapped) {
        store_le32(station->outputs, 0);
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
