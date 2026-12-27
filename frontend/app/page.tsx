"use client";
import { useEffect, useRef, useState } from "react";

type Frame = {
  fs: number; vpp: number; freq: number; mean: number; trig: number; ov: number;
  samples: number[]; ok: number; crc_err: number; badlen: number; seq_gaps: number;
};

const W = 1000, H = 400, FULL = 3.3;

export default function Page() {
  const canvas = useRef<HTMLCanvasElement>(null);
  const paused = useRef(false);
  const sock = useRef<WebSocket | null>(null);
  const [frame, setFrame] = useState<Frame | null>(null);
  const [isPaused, setIsPaused] = useState(false);
  const [online, setOnline] = useState(false);

  const send = (cmd: string) => {
    if (sock.current?.readyState === WebSocket.OPEN) sock.current.send(cmd);
  };

  useEffect(() => {
    const ws = new WebSocket("ws://localhost:8000/ws");
    sock.current = ws;
    ws.onopen = () => setOnline(true);
    ws.onclose = () => setOnline(false);
    ws.onmessage = (e) => { if (!paused.current) setFrame(JSON.parse(e.data)); };
    return () => ws.close();
  }, []);

  useEffect(() => {
    const g = canvas.current?.getContext("2d");
    if (!g) return;
    g.fillStyle = "#08130c";
    g.fillRect(0, 0, W, H);
    g.strokeStyle = "#1f3a29";
    g.beginPath();
    for (let i = 0; i <= 10; i++) { g.moveTo((i * W) / 10, 0); g.lineTo((i * W) / 10, H); }
    for (let j = 0; j <= 8; j++) { g.moveTo(0, (j * H) / 8); g.lineTo(W, (j * H) / 8); }
    g.stroke();
    if (!frame) return;
    g.strokeStyle = "#3dff7a";
    g.lineWidth = 2;
    g.beginPath();
    frame.samples.forEach((v, i) => {
      const x = (i / (frame.samples.length - 1)) * W;
      const y = H - (v / 4095) * H;
      if (i === 0) g.moveTo(x, y); else g.lineTo(x, y);
    });
    g.stroke();
    g.lineWidth = 1;
  }, [frame]);

  const saveCsv = () => {
    if (!frame) return;
    const rows = frame.samples.map((v, i) =>
      `${((i / frame.fs) * 1000).toFixed(3)},${((v / 4095) * FULL).toFixed(4)}`);
    const a = document.createElement("a");
    a.href = URL.createObjectURL(new Blob(["time_ms,volts\n" + rows.join("\n")]));
    a.download = "capture.csv";
    a.click();
  };

  return (
    <main style={{ padding: 16, fontFamily: "monospace" }}>
      <h1>STM32 Mini Oscilloscope {online ? "🟢" : "🔴"}</h1>
      <canvas ref={canvas} width={W} height={H} style={{ width: "100%", maxWidth: W }} />

      {frame && (
        <>
          <p>
            f = {frame.freq} Hz | Vpp = {frame.vpp} mV | mean = {frame.mean} mV |
            trig = {frame.trig ? "yes" : "no"} | {(512 / frame.fs * 100).toFixed(2)} ms/div |
            {" "}{(FULL / 8).toFixed(2)} V/div
          </p>
          <p>
            ok {frame.ok} | CRC errors {frame.crc_err} | bad length {frame.badlen} |
            seq gaps {frame.seq_gaps} | MCU overruns {frame.ov}
          </p>
        </>
      )}

      <p>
        Rate:{" "}
        {[1000, 5000, 20000, 50000].map((r) => (
          <button key={r} onClick={() => send(`R${r}`)}>{r / 1000}k </button>
        ))}
      </p>
      <p>
        Signal:{" "}
        {[100, 500, 900, 2000].map((f) => (
          <button key={f} onClick={() => send(`F${f}`)}>{f} Hz </button>
        ))}
      </p>
      <p>
        Trigger:{" "}
        <button onClick={() => send("M0")}>Auto</button>{" "}
        <button onClick={() => send("M1")}>Normal</button>{" "}
        level (mV){" "}
        <input
          type="number"
          defaultValue={1650}
          min={0}
          max={3300}
          onKeyDown={(e) => { if (e.key === "Enter") send(`L${e.currentTarget.value}`); }}
        />
      </p>

      <button onClick={() => { paused.current = !paused.current; setIsPaused(paused.current); }}>
        {isPaused ? "Resume" : "Pause"}
      </button>{" "}
      <button onClick={saveCsv}>Save CSV</button>
    </main>
  );
}