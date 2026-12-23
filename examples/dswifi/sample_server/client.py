# SPDX-License-Identifier: CC0-1.0
#
# SPDX-FileContributor: Antonio Niño Díaz, 2026

# This script starts a few threads that connect to a TCP server.

import random
import socket
import threading
import time

def client_thread(ip, port):
    print(f'Host info: {ip} {port}')

    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.connect((ip, port))
    except:
        print("Failed to connect to host")
        return

    while True:
        xx = random.randint(0, 256)
        yy = random.randint(0, 192)
        sock.sendall(bytes(f'({xx}, {yy})', 'ascii'))

        raw_data = sock.recv(1024)
        if len(raw_data) == 0:
            print("Connection closed by host")
            break
        elif len(raw_data) > 0:
            response = str(raw_data, 'ascii')
            print('Received: [{}]'.format(response))

    sock.close()

if __name__ == '__main__':

    print('Type host IP/name (leave empty for "localhost"): ')
    HOST = input()
    if len(HOST) == 0:
        HOST = 'localhost'
    PORT = 5000

    # Start a few threads that connect to the server
    threads = []
    for i in range(4):
        t = threading.Thread(target=client_thread, args=(HOST, PORT))
        threads.append(t)

    for t in threads:
        t.start()

    for t in threads:
        t.join()
