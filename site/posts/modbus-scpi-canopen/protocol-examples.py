import socket
import struct


READ_REQUEST = bytes.fromhex("03 00 00 00 02")
READ_RESPONSE = bytes.fromhex("03 04 12 34 56 78")


def modbus_crc(data):
    value = 0xFFFF
    for octet in data:
        value ^= octet
        for _bit_index in range(8):
            value = (value >> 1) ^ (0xA001 if value & 1 else 0)
    return value.to_bytes(2, "little")


def rtu_frame(unit, pdu):
    body = bytes([unit]) + pdu
    return body + modbus_crc(body)


def tcp_frame(transaction, unit, pdu):
    if not 1 <= len(pdu) <= 253:
        raise ValueError("invalid Modbus PDU length")
    return struct.pack(">HHHB", transaction, 0, len(pdu) + 1, unit) + pdu


def recv_exact(stream, length):
    data = bytearray()
    while len(data) < length:
        chunk = stream.recv(length - len(data))
        if not chunk:
            raise EOFError("TCP stream closed before the ADU was complete")
        data.extend(chunk)
    return bytes(data)


def recv_adu(stream):
    transaction, protocol, length = struct.unpack(">HHH", recv_exact(stream, 6))
    if protocol != 0 or not 2 <= length <= 254:
        raise ValueError("invalid Modbus TCP header")
    body = recv_exact(stream, length)
    return transaction, body[0], body[1:]


def modbus_loopback():
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as listener:
        listener.settimeout(2)
        listener.bind(("127.0.0.1", 0))
        listener.listen(1)
        with socket.create_connection(listener.getsockname(), timeout=2) as client:
            server, _peer = listener.accept()
            with server:
                server.settimeout(2)
                client.sendall(tcp_frame(1, 1, READ_REQUEST))
                transaction, unit, pdu = recv_adu(server)
                if (transaction, unit, pdu) != (1, 1, READ_REQUEST):
                    raise ValueError("unexpected teaching request")
                response = tcp_frame(transaction, unit, READ_RESPONSE)
                server.sendall(response[:3])
                server.sendall(response[3:])
                response_id, response_unit, response_pdu = recv_adu(client)
                if (response_id, response_unit) != (1, 1):
                    raise ValueError("response does not match transaction")
                if len(response_pdu) != 6 or response_pdu[:2] != b"\x03\x04":
                    raise ValueError("unexpected teaching response")
                return struct.unpack(">HH", response_pdu[2:])


def scpi_definite_block(block):
    if len(block) < 2 or block[:1] != b"#" or not b"1" <= block[1:2] <= b"9":
        raise ValueError("expected a definite-length block, #1 through #9")
    length_end = 2 + int(block[1:2])
    length_field = block[2:length_end]
    if len(block) < length_end or not length_field.isdigit():
        raise ValueError("missing or invalid block length")
    data_end = length_end + int(length_field)
    if len(block) < data_end:
        raise ValueError("incomplete binary block")
    return block[length_end:data_end], block[data_end:]


def device_type_sdo(can_id, data, node_id):
    if can_id != 0x580 + node_id or len(data) != 8 or data[1:4] != b"\x00\x10\x00":
        raise ValueError("unexpected CANopen Device Type response")
    value = int.from_bytes(data[4:8], "little")
    if data[0] == 0x80:
        raise ValueError(f"SDO abort: 0x{value:08X}")
    if data[0] != 0x43:
        raise ValueError("expected a four-byte expedited upload response")
    return value


def main():
    request = rtu_frame(1, READ_REQUEST)
    response = rtu_frame(1, READ_RESPONSE)
    if request != bytes.fromhex("01 03 00 00 00 02 C4 0B"):
        raise ValueError("request CRC does not match the article")
    if response != bytes.fromhex("01 03 04 12 34 56 78 81 07"):
        raise ValueError("response CRC does not match the article")
    print(f"Modbus RTU CRC OK: {request.hex(' ').upper()} / {response.hex(' ').upper()}")

    registers = modbus_loopback()
    print("Modbus TCP loopback:", ", ".join(f"0x{value:04X}" for value in registers))

    payload, suffix = scpi_definite_block(b"#210" + b"0123\n56789" + b"\n")
    print(f"SCPI block: {len(payload)} bytes, embedded LF={bytes([10]) in payload}, suffix={suffix!r}")

    device_type = device_type_sdo(0x585, bytes.fromhex("43 00 10 00 91 01 00 00"), 5)
    print(f"CANopen SDO 0x1000:00 = 0x{device_type:08X}")


if __name__ == "__main__":
    main()
