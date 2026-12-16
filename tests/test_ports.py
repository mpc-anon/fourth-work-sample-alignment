import socket
import unittest
from alignbench.run import ephemeral_port_range, free_ports


class ListenerPorts(unittest.TestCase):
    def test_listener_block_avoids_client_ephemeral_pool(self):
        low, high = ephemeral_port_range()
        base = free_ports(29)
        self.assertTrue(base + 28 < low or base > high)
        sockets = []
        try:
            for port in range(base, base + 29):
                sock = socket.socket()
                sockets.append(sock)
                sock.bind(("127.0.0.1", port))
        finally:
            for sock in sockets:
                sock.close()
