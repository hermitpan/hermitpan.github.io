#define _GNU_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <linux/if_packet.h>
#include <net/ethernet.h>
#include <net/if.h>
#include <net/if_arp.h>
#include <netinet/ether.h>
#include <poll.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

enum { DEMO_TYPE = 0x88b5, FRAME_COUNT = 8, LISTEN_MS = 4000 };

static void fail(const char *operation)
{
    perror(operation);
    exit(EXIT_FAILURE);
}

static int64_t monotonic_ms(void)
{
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
        fail("clock_gettime");
    return (int64_t)now.tv_sec * 1000 + now.tv_nsec / 1000000;
}

static void show_frame(const unsigned char *frame, size_t captured, size_t original)
{
    uint16_t type;
    uint32_t sequence;
    if (captured < ETH_HLEN + sizeof(sequence))
        return;
    memcpy(&type, frame + 2 * ETH_ALEN, sizeof(type));
    if (ntohs(type) != DEMO_TYPE)
        return;
    memcpy(&sequence, frame + ETH_HLEN, sizeof(sequence));
    printf("seq=%u len=%zu captured=%zu\n", (unsigned)ntohl(sequence),
           original, captured);
}

static void send_frames(int fd, const char *ifname, struct sockaddr_ll addr,
                        const char *destination)
{
    struct ifreq request = {0};
    struct ether_addr target;
    if (!ether_aton_r(destination, &target)) {
        fprintf(stderr, "invalid destination MAC: %s\n", destination);
        exit(EXIT_FAILURE);
    }
    snprintf(request.ifr_name, sizeof(request.ifr_name), "%s", ifname);
    if (ioctl(fd, SIOCGIFHWADDR, &request) < 0)
        fail("SIOCGIFHWADDR");
    if (request.ifr_hwaddr.sa_family != ARPHRD_ETHER) {
        fprintf(stderr, "expected an Ethernet interface\n");
        exit(EXIT_FAILURE);
    }
    unsigned char frame[ETH_ZLEN] = {0};
    uint16_t type = htons(DEMO_TYPE);
    memcpy(frame, target.ether_addr_octet, ETH_ALEN);
    memcpy(frame + ETH_ALEN, request.ifr_hwaddr.sa_data, ETH_ALEN);
    memcpy(frame + 2 * ETH_ALEN, &type, sizeof(type));
    addr.sll_halen = ETH_ALEN;
    memcpy(addr.sll_addr, target.ether_addr_octet, ETH_ALEN);

    for (uint32_t sequence = 1; sequence <= FRAME_COUNT; ++sequence) {
        uint32_t payload = htonl(sequence);
        memcpy(frame + ETH_HLEN, &payload, sizeof(payload));
        ssize_t sent = sendto(fd, frame, sizeof(frame), 0,
                              (struct sockaddr *)&addr, sizeof(addr));
        if (sent < 0)
            fail("sendto");
        if ((size_t)sent != sizeof(frame)) {
            fprintf(stderr, "short send: %zd\n", sent);
            exit(EXIT_FAILURE);
        }
    }
}

static void receive_msg(int fd)
{
    unsigned char frame[2048];
    struct iovec buffer = { .iov_base = frame, .iov_len = sizeof(frame) };
    struct msghdr message = { .msg_iov = &buffer, .msg_iovlen = 1 };
    ssize_t received = recvmsg(fd, &message, MSG_TRUNC | MSG_DONTWAIT);
    if (received < 0) {
        if (errno != EAGAIN && errno != EINTR)
            fail("recvmsg");
        return;
    }
    size_t captured = (size_t)received < sizeof(frame) ? (size_t)received : sizeof(frame);
    show_frame(frame, captured, (size_t)received);
}

static bool receive_block(struct tpacket_block_desc *block)
{
    struct tpacket_hdr_v1 *header = &block->hdr.bh1;
    if (!(__atomic_load_n(&header->block_status, __ATOMIC_ACQUIRE) & TP_STATUS_USER))
        return false;

    unsigned char *base = (unsigned char *)block;
    size_t offset = header->offset_to_first_pkt;
    for (uint32_t index = 0; index < header->num_pkts; ++index) {
        struct tpacket3_hdr *packet = (struct tpacket3_hdr *)(base + offset);
        show_frame((unsigned char *)packet + packet->tp_mac,
                   packet->tp_snaplen, packet->tp_len);
        offset += packet->tp_next_offset;
    }
    __atomic_store_n(&header->block_status, TP_STATUS_KERNEL, __ATOMIC_RELEASE);
    return true;
}

static void listen_for_frames(int fd, struct sockaddr_ll addr, bool use_ring)
{
    struct tpacket_req3 request = {
        .tp_block_size = 1U << 18,
        .tp_block_nr = 8,
        .tp_frame_size = 2048,
        .tp_retire_blk_tov = 20,
    };
    request.tp_frame_nr = (request.tp_block_size / request.tp_frame_size) * request.tp_block_nr;
    size_t mapped_size = (size_t)request.tp_block_size * request.tp_block_nr;
    unsigned char *ring = NULL;
    if (use_ring) {
        int version = TPACKET_V3;
        if (setsockopt(fd, SOL_PACKET, PACKET_VERSION, &version, sizeof(version)) < 0)
            fail("PACKET_VERSION");
        if (setsockopt(fd, SOL_PACKET, PACKET_RX_RING, &request, sizeof(request)) < 0)
            fail("PACKET_RX_RING");
        ring = mmap(NULL, mapped_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        if (ring == MAP_FAILED)
            fail("mmap");
    }
    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0)
        fail("bind");

    printf("listening with %s\n", use_ring ? "TPACKET_V3" : "recvmsg");
    fflush(stdout);
    int64_t deadline = monotonic_ms() + LISTEN_MS;
    struct pollfd wait = { .fd = fd, .events = POLLIN };
    unsigned int block_index = 0;
    for (;;) {
        int64_t remaining = deadline - monotonic_ms();
        if (remaining <= 0)
            break;
        if (use_ring && receive_block((struct tpacket_block_desc *)
                         (ring + (size_t)block_index * request.tp_block_size))) {
            block_index = (block_index + 1) % request.tp_block_nr;
            continue;
        }
        int ready = poll(&wait, 1, (int)remaining);
        if (ready < 0 && errno != EINTR)
            fail("poll");
        if (ready > 0 && (wait.revents & (POLLERR | POLLHUP | POLLNVAL))) {
            fprintf(stderr, "poll revents=0x%x\n", (unsigned)wait.revents);
            exit(EXIT_FAILURE);
        }
        if (ready > 0 && !use_ring && (wait.revents & POLLIN))
            receive_msg(fd);
    }

    struct tpacket_stats_v3 stats = {0};
    socklen_t length = sizeof(stats);
    if (getsockopt(fd, SOL_PACKET, PACKET_STATISTICS, &stats, &length) < 0)
        fail("PACKET_STATISTICS");
    printf("socket packets=%u drops=%u", stats.tp_packets, stats.tp_drops);
    if (use_ring) {
        printf(" queue_freezes=%u", stats.tp_freeze_q_cnt);
        if (munmap(ring, mapped_size) < 0)
            fail("munmap");
    }
    putchar('\n');
}

int main(int argc, char **argv)
{
    bool send_mode = argc == 4 && strcmp(argv[1], "send") == 0;
    bool ring_mode = argc == 3 && strcmp(argv[1], "ring") == 0;
    bool msg_mode = argc == 3 && strcmp(argv[1], "recvmsg") == 0;
    if (!send_mode && !ring_mode && !msg_mode) {
        fprintf(stderr, "usage: %s send IFACE DST_MAC | recvmsg IFACE | ring IFACE\n",
                argv[0]);
        return EXIT_FAILURE;
    }

    unsigned int ifindex = if_nametoindex(argv[2]);
    if (ifindex == 0)
        fail("if_nametoindex");
    struct sockaddr_ll addr = {
        .sll_family = AF_PACKET,
        .sll_protocol = htons(DEMO_TYPE),
        .sll_ifindex = (int)ifindex,
    };
    int fd = socket(AF_PACKET, SOCK_RAW | SOCK_CLOEXEC, 0);
    if (fd < 0)
        fail("socket(AF_PACKET)");
    if (send_mode)
        send_frames(fd, argv[2], addr, argv[3]);
    else
        listen_for_frames(fd, addr, ring_mode);
    close(fd);
    return EXIT_SUCCESS;
}
