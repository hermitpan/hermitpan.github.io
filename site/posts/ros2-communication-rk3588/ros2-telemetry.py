import argparse
from itertools import count

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from rclpy.qos import DurabilityPolicy, HistoryPolicy, QoSProfile, ReliabilityPolicy
from std_msgs.msg import UInt64


TOPIC = "/lab/telemetry"
RELIABILITY = {
    "best_effort": ReliabilityPolicy.BEST_EFFORT,
    "reliable": ReliabilityPolicy.RELIABLE,
}


def start_publisher(node, qos):
    publisher = node.create_publisher(UInt64, TOPIC, qos)
    sequence = count(1)

    def publish():
        publisher.publish(UInt64(data=next(sequence)))

    node.create_timer(0.1, publish)


def start_subscriber(node, qos):
    received = 0
    gaps = 0
    highest = None

    def receive(message):
        nonlocal received, gaps, highest
        sequence = message.data
        received += 1
        if highest is None:
            highest = sequence
        elif sequence > highest:
            gaps += sequence - highest - 1
            highest = sequence
        if received == 1 or received % 10 == 0:
            node.get_logger().info(f"seq={sequence} received={received} gaps={gaps}")

    node.create_subscription(UInt64, TOPIC, receive, qos)


def main():
    parser = argparse.ArgumentParser(description="ROS 2 Jazzy telemetry and QoS matching demo")
    parser.add_argument("role", choices=("pub", "sub"))
    parser.add_argument("--reliability", choices=RELIABILITY, default="best_effort")
    args = parser.parse_args()
    qos = QoSProfile(
        history=HistoryPolicy.KEEP_LAST,
        depth=5,
        reliability=RELIABILITY[args.reliability],
        durability=DurabilityPolicy.VOLATILE,
    )

    node = None
    rclpy.init(args=[])
    try:
        node = Node(f"rk3588_telemetry_{args.role}")
        start = start_publisher if args.role == "pub" else start_subscriber
        start(node, qos)
        node.get_logger().info(f"{args.role} {TOPIC} reliability={args.reliability} depth=5")
        rclpy.spin(node)
    except (KeyboardInterrupt, ExternalShutdownException):
        pass
    finally:
        if node is not None:
            node.destroy_node()
        rclpy.try_shutdown()


if __name__ == "__main__":
    main()
