#define _GNU_SOURCE
#include <ctype.h>
#include <errno.h>
#include <linux/if_xdp.h>
#include <net/if.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <unistd.h>

enum { CHUNK_SIZE = 2048, RING_SIZE = 256, UMEM_SIZE = CHUNK_SIZE * RING_SIZE };

static void fail(const char *operation)
{
    int error = errno;
    fprintf(stderr, "%s: %s (errno=%d)\n", operation, strerror(error), error);
    exit(EXIT_FAILURE);
}

static void configure_ring(int fd, int option, const char *name)
{
    uint32_t entries = RING_SIZE;
    if (setsockopt(fd, SOL_XDP, option, &entries, sizeof(entries)) < 0)
        fail(name);
}

int main(int argc, char **argv)
{
    if (argc != 4) {
        fprintf(stderr, "usage: %s IFACE QUEUE auto|copy|zero-copy\n", argv[0]);
        return EXIT_FAILURE;
    }

    unsigned int ifindex = if_nametoindex(argv[1]);
    if (ifindex == 0)
        fail("if_nametoindex");
    char *queue_end;
    errno = 0;
    unsigned long queue = strtoul(argv[2], &queue_end, 10);
    if (!isdigit((unsigned char)argv[2][0]) || *queue_end || errno || queue > UINT32_MAX) {
        fprintf(stderr, "invalid queue: %s\n", argv[2]);
        return EXIT_FAILURE;
    }
    uint16_t flags;
    if (strcmp(argv[3], "copy") == 0)
        flags = XDP_COPY;
    else if (strcmp(argv[3], "zero-copy") == 0)
        flags = XDP_ZEROCOPY;
    else if (strcmp(argv[3], "auto") == 0)
        flags = 0;
    else {
        fprintf(stderr, "invalid mode: %s\n", argv[3]);
        return EXIT_FAILURE;
    }

    int fd = socket(AF_XDP, SOCK_RAW | SOCK_CLOEXEC, 0);
    if (fd < 0)
        fail("socket(AF_XDP)");
    void *area = mmap(NULL, UMEM_SIZE, PROT_READ | PROT_WRITE,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (area == MAP_FAILED)
        fail("mmap(UMEM)");
    struct xdp_umem_reg registration = {
        .addr = (uintptr_t)area,
        .len = UMEM_SIZE,
        .chunk_size = CHUNK_SIZE,
    };
    if (setsockopt(fd, SOL_XDP, XDP_UMEM_REG, &registration, sizeof(registration)) < 0)
        fail("XDP_UMEM_REG");
    configure_ring(fd, XDP_UMEM_FILL_RING, "XDP_UMEM_FILL_RING");
    configure_ring(fd, XDP_UMEM_COMPLETION_RING, "XDP_UMEM_COMPLETION_RING");
    configure_ring(fd, XDP_RX_RING, "XDP_RX_RING");
    configure_ring(fd, XDP_TX_RING, "XDP_TX_RING");

    struct sockaddr_xdp address = {
        .sxdp_family = AF_XDP,
        .sxdp_flags = flags,
        .sxdp_ifindex = ifindex,
        .sxdp_queue_id = (uint32_t)queue,
    };
    if (bind(fd, (struct sockaddr *)&address, sizeof(address)) < 0)
        fail("bind(AF_XDP)");

    struct xdp_options options = {0};
    socklen_t length = sizeof(options);
    if (getsockopt(fd, SOL_XDP, XDP_OPTIONS, &options, &length) < 0)
        fail("getsockopt(XDP_OPTIONS)");
    printf("interface=%s ifindex=%u queue=%lu requested=%s actual=%s\n",
           argv[1], ifindex, queue, argv[3],
           options.flags & XDP_OPTIONS_ZEROCOPY ? "zero-copy" : "copy");

    close(fd);
    if (munmap(area, UMEM_SIZE) < 0)
        fail("munmap(UMEM)");
    return EXIT_SUCCESS;
}
