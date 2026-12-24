"""python3 tests/run_reliability.py <test_reliability binary>   (standard library only)"""
import base64
import hashlib
import os
import socket
import subprocess
import sys
import time


def read(conn, n):
    data = b""
    while len(data) < n:
        part = conn.recv(n - len(data))
        if not part:
            raise EOFError
        data += part
    return data


def frame(conn):
    head = read(conn, 2)
    size = head[1] & 127
    if size > 125:
        size = int.from_bytes(read(conn, 2 if size == 126 else 8), "big")
    mask = read(conn, 4)
    return bytes(b ^ mask[i % 4] for i, b in enumerate(read(conn, size))).decode()


probe = socket.socket()
probe.bind(("127.0.0.1", 0))
port = probe.getsockname()[1]
probe.close()

app = subprocess.Popen([sys.argv[1]], env=dict(os.environ, AIVORY_BACKEND_URL=f"ws://127.0.0.1:{port}/"))
time.sleep(1.5)  # the outage

server = socket.create_server(("127.0.0.1", port))
server.settimeout(30)
conn, _ = server.accept()
conn.settimeout(30)
request = b""
while b"\r\n\r\n" not in request:
    request += conn.recv(4096)
headers = dict(l.split(": ", 1) for l in request.decode().split("\r\n")[1:] if ": " in l)
headers = {k.lower(): v for k, v in headers.items()}
accept = base64.b64encode(hashlib.sha1((headers["sec-websocket-key"] + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11").encode()).digest()).decode()
protocol = headers.get("sec-websocket-protocol")
conn.sendall(("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
              f"Sec-WebSocket-Accept: {accept}\r\n" + (f"Sec-WebSocket-Protocol: {protocol}\r\n" if protocol else "") + "\r\n").encode())
frame(conn)  # register
reply = b'{"type":"registered","payload":{}}'
conn.sendall(bytes([0x81, len(reply)]) + reply)
event = frame(conn)
ok = "outage" in event and "hunter2" not in event
print(("PASS" if ok else "FAIL") + "  the event arrives after the outage, without the secret")
scope = "r-77" in event and "u-88" in event
print(("PASS" if scope else "FAIL") + "  the context and the user are sent")
ok = ok and scope
sys.exit(app.wait(timeout=60) or (0 if ok else 1))
