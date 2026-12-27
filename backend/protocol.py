import struct
import numpy as np

WIN = 512
HDR = 12
PAYLOAD = HDR + 2 * WIN

def crc16(data, crc=0xFFFF):
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc

def read_frame(ser):
    state = 0
    while True:                                  # resync on AA 55
        b = ser.read(1)
        if not b:
            return "timeout", None
        if state == 1 and b[0] == 0x55:
            break
        state = 1 if b[0] == 0xAA else 0
    head = ser.read(4)
    if len(head) < 4:
        return "timeout", None
    _, seq, length = struct.unpack("<BBH", head)
    if length != PAYLOAD:
        return "badlen", None
    body = ser.read(length + 2)
    if len(body) < length + 2:
        return "timeout", None
    if crc16(head + body[:-2]) != struct.unpack("<H", body[-2:])[0]:
        return "crc_err", None
    fs, vpp, freq, mean, flags, ov = struct.unpack("<IHHHBB", body[:HDR])
    samples = np.frombuffer(body[HDR:HDR + 2 * WIN], dtype="<u2").tolist()
    return "ok", dict(seq=seq, fs=fs, vpp=vpp, freq=freq, mean=mean,
                      trig=flags & 1, ov=ov, samples=samples)