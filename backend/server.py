import asyncio, threading, time
from contextlib import asynccontextmanager
import serial
from fastapi import FastAPI, WebSocket, WebSocketDisconnect
from protocol import read_frame
import re

PORT, BAUD = "COM7", 115200                      # set your COM port
latest = None
port = None
stats = {"ok": 0, "crc_err": 0, "badlen": 0, "seq_gaps": 0}
stop = threading.Event()

def reader():
    global latest,port
    while not stop.is_set():
        try:
            with serial.Serial(PORT, BAUD, timeout=0.5) as ser:
                last_seq = None
                port = ser
                while not stop.is_set():
                    status, f = read_frame(ser)
                    if status == "ok":
                        stats["ok"] += 1
                        if last_seq is not None and f["seq"] != (last_seq + 1) & 0xFF:
                            stats["seq_gaps"] += 1
                        last_seq = f["seq"]
                        latest = {**f, **stats}
                    elif status in stats:
                        stats[status] += 1
        except serial.SerialException as e:
            print("serial:", e)
            time.sleep(2)                        # retry if unplugged or busy

@asynccontextmanager
async def lifespan(app):
    threading.Thread(target=reader, daemon=True).start()
    yield
    stop.set()

app = FastAPI(lifespan=lifespan)

@app.websocket("/ws")
async def ws(sock: WebSocket):
    await sock.accept()

    async def receive():
        while True:
            msg = await sock.receive_text()
            if re.fullmatch(r"[RLMF]\d{1,6}", msg) and port and port.is_open:
                port.write((msg + "\n").encode())

    task = asyncio.create_task(receive())
    sent = None
    try:
        while not task.done():
            f = latest
            if f is not None and f is not sent:
                await sock.send_json(f)
                sent = f
            await asyncio.sleep(0.05)
    except (WebSocketDisconnect, RuntimeError):
        pass
    finally:
        task.cancel()
# from pathlib import Path
# from fastapi.responses import FileResponse

# @app.get("/")
# def home():
#     return FileResponse(Path(__file__).parent / "index.html")