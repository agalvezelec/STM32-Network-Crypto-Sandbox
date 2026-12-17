#!/usr/bin/env python3
"""Interactive Modbus TCP-over-TLS console for the F439 TLS slave.

A curses TUI to watch holding registers and toggle the LED coils that the
slave exposes. Pure standard library, no extra dependencies.

Keys:
  up/down, j/k   move the coil cursor
  space          toggle the selected coil (local, until written)
  enter, x       write the selected coil (FC05) and log the frame
  w              write all coils to the slave (FC15) and log the frame
  r              read coils + holding registers (FC01 + FC03), log frames
  a / n          all coils on / off (local)
  l              clear the log
  t              toggle auto-refresh
  c              reconnect
  q              quit

If the connection drops the console reconnects automatically every few
seconds and keeps the log, so a flaky link does not end the session.
"""

import argparse
import curses
import os
import socket
import ssl
import struct
import time

HERE = os.path.dirname(os.path.abspath(__file__))

DEFAULT_HOST = os.environ.get("MB_HOST") or os.environ.get("HOST") or "192.168.7.2"
DEFAULT_PORT = int(os.environ.get("MB_PORT") or os.environ.get("PORT") or 502)
DEFAULT_UNIT = 1
DEFAULT_CAFILE = os.path.join(HERE, "server.crt")
DEFAULT_SERVER_NAME = "modbus-slave.local"

NUM_COILS = 16
NUM_REGS = 16
REFRESH_S = 1.0

COIL_LABELS = {
    0: "LD1 green",
    1: "LD2 blue",
    2: "LD3 red",
}

# Function codes
FC_READ_COILS = 1
FC_READ_REGS = 3
FC_WRITE_COIL = 5
FC_WRITE_COILS = 15


class ModbusError(Exception):
    """Raised on a Modbus exception response or transport error."""


class ModbusTlsClient:
    """Minimal Modbus/TCP client over TLS (own MBAP framing)."""

    def __init__(self, host, port, cafile, server_name,
                 unit_id=DEFAULT_UNIT, timeout=5.0):
        self.host = host
        self.port = port
        self.cafile = cafile
        self.server_name = server_name
        self.unit_id = unit_id
        self.timeout = timeout
        self.sock = None
        self.tls_version = "-"
        self._txid = 0
        self.last_tx = b""
        self.last_rx = b""

    # -- transport ---------------------------------------------------------
    def connect(self):
        self.close()
        raw = socket.create_connection((self.host, self.port), timeout=self.timeout)
        ctx = ssl.create_default_context(cafile=self.cafile)
        ctx.minimum_version = ssl.TLSVersion.TLSv1_2
        ctx.maximum_version = ssl.TLSVersion.TLSv1_2
        self.sock = ctx.wrap_socket(raw, server_hostname=self.server_name)
        self.sock.settimeout(self.timeout)
        self.tls_version = self.sock.version() or "-"

    def close(self):
        if self.sock is None:
            return
        try:
            self.sock.settimeout(2.0)
            self.sock.unwrap()
        except (ssl.SSLError, OSError, ValueError):
            pass
        try:
            self.sock.close()
        except OSError:
            pass
        self.sock = None

    @property
    def connected(self):
        return self.sock is not None

    def _next_txid(self):
        self._txid = (self._txid + 1) & 0xFFFF
        return self._txid

    def _recv_exact(self, size):
        data = b""
        while len(data) < size:
            chunk = self.sock.recv(size - len(data))
            if not chunk:
                raise ModbusError("connection closed by peer")
            data += chunk
        return data

    def _request(self, pdu):
        txid = self._next_txid()
        frame = struct.pack(">HHHB", txid, 0, len(pdu) + 1, self.unit_id) + pdu
        self.last_tx = frame
        self.sock.sendall(frame)

        header = self._recv_exact(7)
        length = struct.unpack(">H", header[4:6])[0]
        response = header + self._recv_exact(length - 1)
        self.last_rx = response

        func = response[7]
        if func & 0x80:
            code = response[8] if len(response) > 8 else "?"
            raise ModbusError(f"Modbus exception {code:#04x} on FC{func & 0x7f}")
        return func, response

    # -- operations --------------------------------------------------------
    def read_coils(self, address, count):
        func, resp = self._request(struct.pack(">BHH", FC_READ_COILS, address, count))
        bytecount = resp[8]
        data = resp[9:9 + bytecount]
        return [bool(data[i // 8] & (1 << (i % 8))) for i in range(count)]

    def read_holding(self, address, count):
        func, resp = self._request(struct.pack(">BHH", FC_READ_REGS, address, count))
        bytecount = resp[8]
        data = resp[9:9 + bytecount]
        return list(struct.unpack(f">{bytecount // 2}H", data))

    def write_single_coil(self, address, value):
        self._request(struct.pack(">BHH", FC_WRITE_COIL, address,
                                  0xFF00 if value else 0x0000))

    def write_coils(self, address, values):
        count = len(values)
        bytecount = (count + 7) // 8
        packed = bytearray(bytecount)
        for i, value in enumerate(values):
            if value:
                packed[i // 8] |= 1 << (i % 8)
        pdu = struct.pack(">BHHB", FC_WRITE_COILS, address, count, bytecount)
        self._request(pdu + bytes(packed))


class ModbusTui:
    def __init__(self, stdscr, args):
        self.stdscr = stdscr
        self.args = args
        self.client = ModbusTlsClient(
            args.host, args.port, args.cafile, args.server_name,
            unit_id=args.unit, timeout=args.timeout,
        )
        self.coils = [False] * NUM_COILS
        self.dirty = set()
        self.regs = [0] * NUM_REGS
        self.cursor = 0
        self.log = []
        self.status = "connecting..."
        self.auto_refresh = True
        self.last_refresh = 0.0
        self.reconnect_interval = 3.0
        self.last_connect_attempt = 0.0
        self._last_conn_err = None

    # -- helpers -----------------------------------------------------------
    def log_line(self, text):
        stamp = time.strftime("%H:%M:%S")
        self.log.append(f"[{stamp}] {text}")
        del self.log[:-200]

    @staticmethod
    def hexs(data):
        return data.hex(" ") if data else "-"

    def log_frames(self, label):
        self.log_line(f"{label} TX {self.hexs(self.client.last_tx)}")
        self.log_line(f"{label} RX {self.hexs(self.client.last_rx)}")

    @staticmethod
    def coils_word(values):
        word = 0
        for i, v in enumerate(values):
            if v:
                word |= 1 << i
        return f"0x{word:04X}"

    def connect(self):
        self.last_connect_attempt = time.monotonic()
        try:
            self.client.connect()
            self._last_conn_err = None
            self.status = f"connected to {self.client.host}:{self.client.port} ({self.client.tls_version})"
            self.log_line(f"TLS established: {self.client.tls_version}")
            self.refresh(quiet=True)
        except (OSError, ssl.SSLError, ModbusError) as exc:
            self.status = f"connection failed: {exc}"
            if str(exc) != self._last_conn_err:
                self._last_conn_err = str(exc)
                self.log_line(f"connection failed: {exc} "
                              f"(retrying every {self.reconnect_interval:g}s)")

    def refresh(self, quiet=False):
        if not self.client.connected:
            return
        try:
            self.coils = self.client.read_coils(0, NUM_COILS)
            if not quiet:
                self.log_line(f"FC01 read coils 0..{NUM_COILS - 1}")
                self.log_frames("FC01")
            self.dirty.clear()
            self.regs = self.client.read_holding(0, NUM_REGS)
            if not quiet:
                self.log_line(f"FC03 read holding 0..{NUM_REGS - 1}")
                self.log_frames("FC03")
            self.last_refresh = time.monotonic()
        except (OSError, ssl.SSLError, ModbusError) as exc:
            self.status = f"refresh failed: {exc}"
            self.log_line(f"refresh failed: {exc}")
            self.client.close()

    def write(self):
        if not self.client.connected:
            self.log_line("not connected")
            return
        try:
            self.client.write_coils(0, self.coils)
            self.log_line(f"FC15 write coils 0..{NUM_COILS - 1} = "
                          f"{self.coils_word(self.coils)}")
            self.log_frames("FC15")
            self.dirty.clear()
            self.refresh(quiet=True)
        except (OSError, ssl.SSLError, ModbusError) as exc:
            self.status = f"write failed: {exc}"
            self.log_line(f"write failed: {exc}")
            self.client.close()

    def write_selected(self):
        if not self.client.connected:
            self.log_line("not connected")
            return
        value = self.coils[self.cursor]
        try:
            self.client.write_single_coil(self.cursor, value)
            self.log_line(f"FC05 write coil {self.cursor} "
                          f"({'ON' if value else 'OFF'})")
            self.log_frames("FC05")
            self.dirty.discard(self.cursor)
        except (OSError, ssl.SSLError, ModbusError) as exc:
            self.status = f"write failed: {exc}"
            self.log_line(f"write failed: {exc}")
            self.client.close()

    # -- drawing -----------------------------------------------------------
    def put(self, y, x, text, attr=0, maxw=None):
        h, w = self.stdscr.getmaxyx()
        if maxw is not None:
            text = text[:maxw]
        if y < 0 or y >= h or x >= w:
            return
        text = text[: max(0, w - x - 1)]
        try:
            self.stdscr.addstr(y, x, text, attr)
        except curses.error:
            pass

    def frame(self, top, left, height, width, title):
        self.put(top, left, "┌" + "─" * (width - 2) + "┐")
        label = f" {title} "
        self.put(top, left + 2, label, curses.A_BOLD)
        for y in range(top + 1, top + height - 1):
            self.put(y, left, "│")
            self.put(y, left + width - 1, "│")
        self.put(top + height - 1, left, "└" + "─" * (width - 2) + "┘")

    def draw(self):
        s = self.stdscr
        s.erase()
        h, w = s.getmaxyx()

        title = " Modbus TLS console "
        status = f"{self.client.host}:{self.client.port}  unit {self.args.unit}  " \
                 f"TLS {self.client.tls_version}  " \
                 f"{'auto' if self.auto_refresh else 'manual'} "
        self.put(0, 0, title, curses.A_BOLD | curses.A_REVERSE)
        self.put(0, max(0, w - len(status) - 1), status)

        left_w = max(28, w // 2)
        right_x = left_w
        right_w = w - right_x
        log_h = max(7, h // 3)
        main_top = 2
        main_h = h - main_top - log_h - 2
        if main_h < 6:
            main_h = 6

        # coils panel
        self.frame(main_top, 0, main_h, left_w, "Coils  FC01 / FC05 / FC15")
        for i in range(NUM_COILS):
            row = main_top + 1 + i
            if row >= main_top + main_h - 1:
                break
            label = COIL_LABELS.get(i, "")
            state = "ON " if self.coils[i] else "off"
            mark = "*" if i in self.dirty else " "
            line = f"{mark}{i:>3}  {label:<10} [{state}]"
            attr = 0
            if self.coils[i]:
                attr |= curses.color_pair(2)
            if i == self.cursor:
                attr |= curses.A_REVERSE
            self.put(row, 2, line, attr, left_w - 3)

        # registers panel
        self.frame(main_top, right_x, main_h, right_w, "Holding registers  FC03")
        rows = (main_h - 2 + 1) // 2
        for i in range(NUM_REGS):
            col = i // rows
            row = main_top + 1 + (i % rows)
            if row >= main_top + main_h - 1:
                break
            x = right_x + 2 + col * max(12, (right_w - 4) // 2)
            self.put(row, x, f"{i:>3}: {self.regs[i]:<7}", maxw=14)

        # log panel
        log_top = main_top + main_h
        self.frame(log_top, 0, log_h, w, "Log")
        visible = self.log[-(log_h - 2):]
        for i, line in enumerate(visible):
            self.put(log_top + 1 + i, 2, line, maxw=w - 4)

        # status + help
        self.put(h - 2, 2, self.status, curses.color_pair(1), maxw=w - 4)
        help_msg = "up/down move  space toggle  enter/x write coil  w write all  " \
                   "r read  a/n all on/off  l clear  t autorefresh  c reconnect  q quit"
        self.put(h - 1, 0, help_msg, curses.A_DIM, maxw=w - 1)
        s.refresh()

    # -- main loop ---------------------------------------------------------
    def run(self):
        curses.curs_set(0)
        self.stdscr.nodelay(True)
        self.stdscr.keypad(True)
        curses.start_color()
        curses.use_default_colors()
        curses.init_pair(1, curses.COLOR_YELLOW, -1)
        curses.init_pair(2, curses.COLOR_GREEN, -1)
        curses.init_pair(3, curses.COLOR_CYAN, -1)

        self.log_line("Modbus TLS console ready")
        self.connect()

        while True:
            self.draw()
            try:
                key = self.stdscr.getch()
            except curses.error:
                key = -1

            if key == -1:
                now = time.monotonic()
                if not self.client.connected and \
                        (now - self.last_connect_attempt) >= self.reconnect_interval:
                    self.connect()
                elif self.auto_refresh and self.client.connected and \
                        (now - self.last_refresh) >= REFRESH_S and not self.dirty:
                    self.refresh(quiet=True)
                time.sleep(0.05)
                continue

            if key in (ord("q"), 27):
                self.client.close()
                return
            elif key in (curses.KEY_UP, ord("k")):
                self.cursor = (self.cursor - 1) % NUM_COILS
            elif key in (curses.KEY_DOWN, ord("j")):
                self.cursor = (self.cursor + 1) % NUM_COILS
            elif key == ord(" "):
                self.coils[self.cursor] = not self.coils[self.cursor]
                self.dirty.add(self.cursor)
            elif key == ord("w"):
                self.write()
            elif key in (curses.KEY_ENTER, 10, 13, ord("x")):
                self.write_selected()
            elif key == ord("r"):
                self.refresh()
            elif key == ord("l"):
                self.log.clear()
            elif key == ord("a"):
                self.coils = [True] * NUM_COILS
                self.dirty = set(range(NUM_COILS))
            elif key == ord("n"):
                self.coils = [False] * NUM_COILS
                self.dirty = set(range(NUM_COILS))
            elif key == ord("t"):
                self.auto_refresh = not self.auto_refresh
            elif key == ord("c"):
                self.connect()
            elif key == curses.KEY_RESIZE:
                pass


def parse_args():
    parser = argparse.ArgumentParser(
        description="Interactive Modbus TCP-over-TLS console for the F439 TLS slave.")
    parser.add_argument("-H", "--host", default=DEFAULT_HOST,
                        help=f"slave IPv4 address (default {DEFAULT_HOST})")
    parser.add_argument("-p", "--port", type=int, default=DEFAULT_PORT,
                        help=f"slave TCP port (default {DEFAULT_PORT})")
    parser.add_argument("-u", "--unit", type=int, default=DEFAULT_UNIT,
                        help=f"Modbus unit id (default {DEFAULT_UNIT})")
    parser.add_argument("--cafile", default=DEFAULT_CAFILE,
                        help=f"CA certificate (default {DEFAULT_CAFILE})")
    parser.add_argument("--server-name", default=DEFAULT_SERVER_NAME,
                        help=f"TLS server name (default {DEFAULT_SERVER_NAME})")
    parser.add_argument("--timeout", type=float, default=5.0,
                        help="socket timeout in seconds")
    return parser.parse_args()


def main():
    args = parse_args()
    if not os.path.exists(args.cafile):
        raise SystemExit(f"CA file not found: {args.cafile}")
    curses.wrapper(lambda stdscr: ModbusTui(stdscr, args).run())


if __name__ == "__main__":
    main()
