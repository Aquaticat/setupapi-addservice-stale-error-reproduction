#!/usr/bin/env python3
"""Take one screenshot from a QEMU QMP socket into a PPM file."""

import json
import socket
import sys


def read_response(reader):
    while True:
        line = reader.readline()
        if not line:
            raise SystemExit("QMP connection closed")
        message = json.loads(line)
        if "return" in message or "error" in message:
            return message


def main():
    socket_path = sys.argv[1]
    output_path = sys.argv[2]
    connection = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    connection.settimeout(10)
    connection.connect(socket_path)
    reader = connection.makefile("rb")
    reader.readline()
    for command in (
        {"execute": "qmp_capabilities"},
        {"execute": "screendump", "arguments": {"filename": output_path}},
    ):
        connection.sendall((json.dumps(command) + "\n").encode())
        response = read_response(reader)
        if "error" in response:
            raise SystemExit(json.dumps(response))
    connection.close()


if __name__ == "__main__":
    main()
