#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/net/socket.h>
#include <zephyr/sys/printk.h>

enum {
	PORT = 5001,
	PACKET_SIZE = 8,
	SET = 0x01,
	GET = 0x02,
	STATE = 0x81,
	LEASE_MS = 3000,
	POLL_MS = 25,
};

static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_NODELABEL(t1s_led), gpios);

int main(void)
{
	struct sockaddr_in local = { .sin_family = AF_INET, .sin_port = htons(PORT) };
	struct in_addr controller;
	bool led_on = false;
	int64_t expires = 0;

	if (!gpio_is_ready_dt(&led) || gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE) < 0) {
		printk("LED GPIO init failed\n");
		return 1;
	}
	if (zsock_inet_pton(AF_INET, "192.0.2.10", &controller) != 1 ||
	    zsock_inet_pton(AF_INET, "192.0.2.20", &local.sin_addr) != 1) {
		return 1;
	}
	int socket_fd = zsock_socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (socket_fd < 0) {
		printk("UDP socket open failed\n");
		return 1;
	}
	if (zsock_bind(socket_fd, (struct sockaddr *)&local, sizeof(local)) < 0) {
		printk("UDP bind failed; check IPv4 and LAN8651 init\n");
		zsock_close(socket_fd);
		return 1;
	}
	printk("UDP LED ready on port %d\n", PORT);

	struct zsock_pollfd poll_fd = { .fd = socket_fd, .events = ZSOCK_POLLIN };
	for (;;) {
		int ready = zsock_poll(&poll_fd, 1, POLL_MS);
		if (led_on && k_uptime_get() >= expires) {
			if (gpio_pin_set_dt(&led, 0) < 0) {
				printk("LED timeout: GPIO write failed\n");
				break;
			}
			led_on = false;
			printk("LED lease expired\n");
		}
		if (ready < 0 || (poll_fd.revents & (ZSOCK_POLLERR | ZSOCK_POLLHUP | ZSOCK_POLLNVAL))) {
			printk("UDP poll failed\n");
			break;
		}
		if (ready == 0 || !(poll_fd.revents & ZSOCK_POLLIN)) {
			continue;
		}

		struct sockaddr_in peer = { 0 };
		socklen_t peer_len = sizeof(peer);
		uint8_t packet[PACKET_SIZE + 1];
		int received = zsock_recvfrom(socket_fd, packet, sizeof(packet), ZSOCK_MSG_DONTWAIT,
					      (struct sockaddr *)&peer, &peer_len);
		if (received != PACKET_SIZE || peer.sin_family != AF_INET ||
		    memcmp(&peer.sin_addr, &controller, sizeof(controller)) != 0 ||
		    packet[0] != 'T' || packet[1] != '1') {
			continue;
		}
		if (packet[2] == SET && packet[3] <= 1) {
			if (gpio_pin_set_dt(&led, packet[3]) < 0) {
				printk("LED command: GPIO write failed\n");
				break;
			}
			led_on = packet[3] != 0;
			expires = led_on ? k_uptime_get() + LEASE_MS : 0;
		} else if (packet[2] != GET || packet[3] != 0) {
			continue;
		}
		packet[2] = STATE;
		packet[3] = led_on;
		if (zsock_sendto(socket_fd, packet, PACKET_SIZE, ZSOCK_MSG_DONTWAIT,
				 (struct sockaddr *)&peer, peer_len) != PACKET_SIZE) {
			printk("STATE reply not queued\n");
		}
	}
	(void)gpio_pin_set_dt(&led, 0);
	zsock_close(socket_fd);
	return 1;
}
