#!/usr/bin/env python3
import argparse
import sys
import time

TYPES = ("WRONG_SLOT", "MISSED_DOSE", "DOSE_TAKEN", "HEARTBEAT", "BOOT")
ACK_TIMEOUT_S = 0.5
RETRIES = 3


def checksum(body: str) -> int:
    cs = 0
    for ch in body.encode("ascii"):
        cs ^= ch
    return cs


def frame(body: str) -> str:
    return "$%s*%02X\n" % (body, checksum(body))


def mbox(kind: str, slot: int, hhmm: str, seq: int) -> str:
    return frame("MBOX,%s,%d,%s,%d" % (kind, slot, hhmm, seq))


def parse(line: str):
    line = line.strip()
    if not line.startswith("$") or "*" not in line:
        return None
    body, _, cs = line[1:].rpartition("*")
    try:
        if int(cs[:2], 16) != checksum(body):
            return None
    except ValueError:
        return None
    return body.split(",")


def open_port(port: str, baud: int):
    try:
        import serial
    except ImportError:
        sys.exit("pyserial missing: python -m pip install pyserial")
    return serial.Serial(port, baud, timeout=0.05)


def read_lines(ser, buf: bytearray):
    data = ser.read(256)
    if data:
        buf.extend(data)
    out = []
    while b"\n" in buf:
        line, _, rest = bytes(buf).partition(b"\n")
        buf[:] = rest
        out.append(line.decode("ascii", "replace"))
    return out


def run_selftest() -> int:
    failures = 0
    vectors = ["MBOX,MISSED_DOSE,3,08:00,7", "ACK,7", "WIFI,UP", "WIFI,DOWN"]
    for body in vectors:
        f = frame(body)
        p = parse(f)
        ok = p is not None and ",".join(p) == body and f.endswith("\n")
        print("%-34s %s %s" % (body, f.strip(), "OK" if ok else "FAIL"))
        failures += 0 if ok else 1
    bad = "$ACK,7*00\n"
    if parse(bad) is not None:
        print("corrupted frame accepted: FAIL")
        failures += 1
    else:
        print("corrupted frame rejected: OK")
    for kind in TYPES:
        f = mbox(kind, 0 if kind in ("HEARTBEAT", "BOOT") else 9, "23:59", 65535)
        if len(f) > 63:
            print("frame too long for STM32 buffer: %s FAIL" % f.strip())
            failures += 1
        if parse(f) is None:
            failures += 1
    print("selftest:", "PASS" if failures == 0 else "FAIL (%d)" % failures)
    return 0 if failures == 0 else 1


def run_esp(args) -> int:
    ser = open_port(args.port, args.baud)
    buf = bytearray()
    drop = args.drop_acks
    last_wifi = 0.0
    print("acting as ESP32 on", args.port)
    while True:
        now = time.time()
        if now - last_wifi >= args.wifi_period:
            ser.write(frame("WIFI,%s" % args.wifi).encode())
            last_wifi = now
        for line in read_lines(ser, buf):
            p = parse(line)
            stamp = time.strftime("%H:%M:%S")
            if p is None:
                print(stamp, "BAD", line)
                continue
            print(stamp, "RX", ",".join(p))
            if p[0] == "MBOX" and len(p) == 5:
                if drop > 0:
                    drop -= 1
                    print(stamp, "ACK dropped on purpose")
                    continue
                ser.write(frame("ACK,%s" % p[4]).encode())


def run_stm(args) -> int:
    ser = open_port(args.port, args.baud)
    buf = bytearray()
    f = mbox(args.type, args.slot, args.time, args.seq)
    for attempt in range(RETRIES + 1):
        t0 = time.time()
        ser.write(f.encode())
        print("TX", f.strip(), "attempt", attempt + 1)
        while time.time() - t0 < ACK_TIMEOUT_S:
            for line in read_lines(ser, buf):
                p = parse(line)
                if p and p[0] == "ACK" and p[1] == str(args.seq):
                    print("ACK after %.0f ms" % ((time.time() - t0) * 1000))
                    return 0
                if p and p[0] == "WIFI":
                    print("WIFI", p[1])
    print("no ACK after %d attempts" % (RETRIES + 1))
    return 1


def main() -> int:
    ap = argparse.ArgumentParser(description="DoseSense UART protocol simulator")
    sub = ap.add_subparsers(dest="cmd", required=True)

    sub.add_parser("selftest")

    fr = sub.add_parser("frame")
    fr.add_argument("type", choices=TYPES)
    fr.add_argument("slot", type=int)
    fr.add_argument("time")
    fr.add_argument("seq", type=int)

    esp = sub.add_parser("esp")
    esp.add_argument("--port", required=True)
    esp.add_argument("--baud", type=int, default=115200)
    esp.add_argument("--wifi", choices=("UP", "DOWN"), default="UP")
    esp.add_argument("--wifi-period", type=float, default=30.0)
    esp.add_argument("--drop-acks", type=int, default=0)

    stm = sub.add_parser("stm")
    stm.add_argument("--port", required=True)
    stm.add_argument("--baud", type=int, default=115200)
    stm.add_argument("--type", choices=TYPES, default="MISSED_DOSE")
    stm.add_argument("--slot", type=int, default=3)
    stm.add_argument("--time", default="08:00")
    stm.add_argument("--seq", type=int, default=1)

    args = ap.parse_args()
    if args.cmd == "selftest":
        return run_selftest()
    if args.cmd == "frame":
        sys.stdout.write(mbox(args.type, args.slot, args.time, args.seq))
        return 0
    if args.cmd == "esp":
        return run_esp(args)
    return run_stm(args)


if __name__ == "__main__":
    sys.exit(main())
