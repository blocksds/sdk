# SPDX-License-Identifier: CC0-1.0
#
# SPDX-FileContributor: Antonio Niño Díaz, 2026

# This is a TCP server that starts one thread for each client that connects to
# the server.
#
# Code adapted from:
#
#     https://docs.python.org/3/library/socketserver.html

import socket
import re
import time
import threading
import socketserver

class ThreadedTCPRequestHandler(socketserver.BaseRequestHandler):

    def handle(self):
        print(f'New connection from client {self.client_address}')

        while True:
            raw_data = self.request.recv(50)
            if len(raw_data) == 0:
                break

            data = str(raw_data, 'ascii')
            integers = re.findall(r"\d+", data)

            #print(f"{integers[0]}, {integers[1]}")
            calc = int(integers[0]) + int(integers[1])

            response = bytes("{} ".format(calc), 'ascii')
            self.request.sendall(response)

            time.sleep(1.0 / 1000.0)

        print(f'Client closed the connection: {self.client_address}')

class ThreadedTCPServer(socketserver.ThreadingMixIn, socketserver.TCPServer):
    pass

if __name__ == '__main__':
    # Port 0 means select an arbitrary unused port, but we need to use a fixed
    # number. Also, note that host 'localhost' isn't the same as host ''.
    HOST, PORT = '', 5000

    server = ThreadedTCPServer((HOST, PORT), ThreadedTCPRequestHandler)
    with server:
        ip, port = server.server_address

        print(f'Server loop running: {str(ip)} {str(port)}')

        # Start a thread with the server -- that thread will then start one
        # more thread for each request
        server_thread = threading.Thread(target=server.serve_forever)

        # Exit the server thread when the main thread terminates
        server_thread.daemon = True
        server_thread.start()
        print(f'Server loop running in thread: {server_thread.name}')

        print('Press RETURN to exit.')
        input()

        server.shutdown()
