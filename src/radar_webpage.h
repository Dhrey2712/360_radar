#ifndef RADAR_WEBPAGE_H
#define RADAR_WEBPAGE_H

#include <Arduino.h>

const char RADAR_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>ESP32 360° Ultrasonic Radar</title>
<style>
  :root {
    --bg: #06100c;
    --panel: #0b1c14;
    --border: #17422e;
    --green: #00ff88;
    --cyan: #00d4ff;
    --red: #ff3b5c;
    --amber: #ffb800;
    --text: #d4f5e5;
    --muted: #6ca388;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; }
  body {
    background: var(--bg);
    color: var(--text);
    font-family: 'Consolas', 'Courier New', monospace;
    display: flex;
    flex-direction: column;
    min-height: 100vh;
  }
  header {
    background: var(--panel);
    border-bottom: 1px solid var(--border);
    padding: 12px 20px;
    display: flex;
    justify-content: space-between;
    align-items: center;
    flex-wrap: wrap;
    gap: 10px;
  }
  header h1 { font-size: 1.15rem; color: var(--green); letter-spacing: 1px; }
  .badge {
    padding: 4px 10px;
    border-radius: 4px;
    font-size: 0.8rem;
    font-weight: bold;
    border: 1px solid var(--border);
  }
  .badge.online { background: rgba(0,255,136,0.15); color: var(--green); border-color: var(--green); }
  .badge.offline { background: rgba(255,59,92,0.2); color: var(--red); border-color: var(--red); }
  main {
    display: grid;
    grid-template-columns: 1fr 340px;
    gap: 16px;
    padding: 16px;
    flex: 1;
    align-items: center;
    justify-items: center;
  }
  @media (max-width: 900px) {
    main { grid-template-columns: 1fr; }
  }
  #canvas-wrap {
    position: relative;
    width: min(76vh, 88vw);
    height: min(76vh, 88vw);
    max-width: 680px;
    max-height: 680px;
  }
  canvas {
    width: 100%;
    height: 100%;
    border-radius: 50%;
    box-shadow: 0 0 30px rgba(0, 255, 136, 0.12);
    background: radial-gradient(circle, #0b2217 0%, #050d09 100%);
  }
  .sidebar {
    width: 100%;
    display: flex;
    flex-direction: column;
    gap: 12px;
  }
  .card {
    background: var(--panel);
    border: 1px solid var(--border);
    border-radius: 6px;
    padding: 12px 14px;
  }
  .card h2 {
    font-size: 0.85rem;
    color: var(--muted);
    text-transform: uppercase;
    margin-bottom: 10px;
    border-bottom: 1px solid var(--border);
    padding-bottom: 4px;
  }
  .stat-row {
    display: flex;
    justify-content: space-between;
    padding: 4px 0;
    font-size: 0.9rem;
  }
  .val-s1 { color: var(--green); font-weight: bold; }
  .val-s2 { color: var(--cyan); font-weight: bold; }
  .val-warn { color: var(--amber); font-weight: bold; }
  .val-err { color: var(--red); font-weight: bold; }
  label {
    display: flex;
    justify-content: space-between;
    font-size: 0.82rem;
    margin-top: 8px;
    color: var(--muted);
  }
  input[type=range], input[type=number] {
    width: 100%;
    margin-top: 4px;
    accent-color: var(--green);
    background: #050d09;
    color: var(--text);
    border: 1px solid var(--border);
    padding: 4px;
  }
  button {
    width: 100%;
    margin-top: 10px;
    padding: 8px;
    background: rgba(0,255,136,0.12);
    color: var(--green);
    border: 1px solid var(--green);
    border-radius: 4px;
    cursor: pointer;
    font-family: inherit;
    font-weight: bold;
  }
  button:hover { background: rgba(0,255,136,0.25); }
</style>
</head>
<body>
<header>
  <h1>ESP32 AUTONOMOUS 360° ULTRASONIC RADAR</h1>
  <div style="display:flex; gap:10px; align-items:center;">
    <span id="wifi-info" class="badge">IP: Connecting...</span>
    <span id="ws-status" class="badge offline">WS DISCONNECTED</span>
  </div>
</header>

<main>
  <div id="canvas-wrap">
    <canvas id="radar" width="700" height="700"></canvas>
  </div>

  <div class="sidebar">
    <div class="card">
      <h2>Live Telemetry</h2>
      <div class="stat-row"><span>Sequence #:</span><span id="seq">0</span></div>
      <div class="stat-row"><span>ESP32 Uptime:</span><span id="uptime">0.0 s</span></div>
      <div class="stat-row"><span>Mechanical Servo:</span><span id="servo-ang">0°</span></div>
      <div class="stat-row"><span>Wi-Fi RSSI / Clients:</span><span id="net-stat">--</span></div>
    </div>

    <div class="card">
      <h2>Sensor 1 (Front - Green)</h2>
      <div class="stat-row"><span>Radar Angle:</span><span id="a1" class="val-s1">0°</span></div>
      <div class="stat-row"><span>Distance:</span><span id="d1" class="val-s1">-- cm</span></div>
      <div class="stat-row"><span>Status:</span><span id="st1">--</span></div>
    </div>

    <div class="card">
      <h2>Sensor 2 (Back - Cyan)</h2>
      <div class="stat-row"><span>Radar Angle:</span><span id="a2" class="val-s2">180°</span></div>
      <div class="stat-row"><span>Distance:</span><span id="d2" class="val-s2">-- cm</span></div>
      <div class="stat-row"><span>Status:</span><span id="st2">--</span></div>
    </div>

    <div class="card">
      <h2>Calibration & Range Controls</h2>
      <label><span>Max Display Range (cm):</span><span id="lbl-range">200 cm</span></label>
      <input type="range" id="ctrl-range" min="50" max="400" step="25" value="200">

      <label><span>Sensor 1 Offset (°):</span><span id="lbl-off1">0°</span></label>
      <input type="range" id="ctrl-off1" min="-45" max="45" step="1" value="0">

      <label><span>Sensor 2 Offset (°):</span><span id="lbl-off2">180°</span></label>
      <input type="range" id="ctrl-off2" min="135" max="225" step="1" value="180">

      <button id="btn-clear">Clear Radar History</button>
    </div>
  </div>
</main>

<script>
const canvas = document.getElementById('radar');
const ctx = canvas.getContext('2d');
const W = canvas.width, H = canvas.height;
const CX = W / 2, CY = H / 2;
const R = (W / 2) - 38;

let maxRangeCm = 200;
let offset1 = 0;
let offset2 = 180;
let servoMin = 5, servoMax = 175;

let currentA1 = 0, currentA2 = 180;
const detections = new Map(); // key: degree (0..359), val: {dist, valid, sensor, ts}

const ctrlRange = document.getElementById('ctrl-range');
const ctrlOff1  = document.getElementById('ctrl-off1');
const ctrlOff2  = document.getElementById('ctrl-off2');

ctrlRange.oninput = () => {
  maxRangeCm = parseInt(ctrlRange.value);
  document.getElementById('lbl-range').textContent = maxRangeCm + ' cm';
};
ctrlOff1.oninput = () => {
  offset1 = parseInt(ctrlOff1.value);
  document.getElementById('lbl-off1').textContent = offset1 + '°';
};
ctrlOff2.oninput = () => {
  offset2 = parseInt(ctrlOff2.value);
  document.getElementById('lbl-off2').textContent = offset2 + '°';
};
document.getElementById('btn-clear').onclick = () => detections.clear();

let ws = null;
function connectWS() {
  const host = window.location.hostname || '192.168.4.1';
  const wsUrl = `ws://${host}:81/`;
  document.getElementById('wifi-info').textContent = `ESP32: ${host}`;

  ws = new WebSocket(wsUrl);
  const badge = document.getElementById('ws-status');

  ws.onopen = () => {
    badge.textContent = 'LIVE STREAMING';
    badge.className = 'badge online';
  };

  ws.onclose = () => {
    badge.textContent = 'RECONNECTING...';
    badge.className = 'badge offline';
    setTimeout(connectWS, 1500);
  };

  ws.onerror = () => ws.close();

  ws.onmessage = (evt) => {
    try {
      const d = JSON.parse(evt.data);
      const now = performance.now();

      servoMin = d.sMin ?? 5;
      servoMax = d.sMax ?? 175;

      // Apply user calibration offsets in real time
      const a1 = (d.servo + offset1 + 360) % 360;
      const a2 = (d.servo + offset2 + 360) % 360;
      currentA1 = a1;
      currentA2 = a2;

      detections.set(a1, { dist: d.d1, valid: d.v1 === 1, sensor: 1, ts: now });
      detections.set(a2, { dist: d.d2, valid: d.v2 === 1, sensor: 2, ts: now });

      document.getElementById('seq').textContent = d.seq;
      document.getElementById('uptime').textContent = (d.ms / 1000).toFixed(1) + ' s';
      document.getElementById('servo-ang').textContent = d.servo + '°';
      document.getElementById('net-stat').textContent = `${d.rssi} dBm | ${d.clients} client(s)`;

      document.getElementById('a1').textContent = a1 + '°';
      document.getElementById('d1').textContent = d.v1 ? `${d.d1} cm` : 'OUT OF RANGE';
      const st1 = document.getElementById('st1');
      st1.textContent = d.v1 ? 'VALID ECHO' : 'NO ECHO / >MAX';
      st1.className = d.v1 ? 'val-s1' : 'val-warn';

      document.getElementById('a2').textContent = a2 + '°';
      document.getElementById('d2').textContent = d.v2 ? `${d.d2} cm` : 'OUT OF RANGE';
      const st2 = document.getElementById('st2');
      st2.textContent = d.v2 ? 'VALID ECHO' : 'NO ECHO / >MAX';
      st2.className = d.v2 ? 'val-s2' : 'val-warn';
    } catch (e) {}
  };
}

function degToRad(deg) {
  return -deg * Math.PI / 180; // Standard counter-clockwise polar angle
}

function polarToXY(deg, radiusPx) {
  const rad = degToRad(deg);
  return [CX + radiusPx * Math.cos(rad), CY + radiusPx * Math.sin(rad)];
}

function drawRadar() {
  ctx.clearRect(0, 0, W, H);

  // 1. Draw Range Rings
  ctx.lineWidth = 1;
  for (let i = 1; i <= 4; i++) {
    const rPx = (R / 4) * i;
    ctx.strokeStyle = 'rgba(0, 255, 136, 0.22)';
    ctx.beginPath();
    ctx.arc(CX, CY, rPx, 0, Math.PI * 2);
    ctx.stroke();

    const ringCm = Math.round((maxRangeCm / 4) * i);
    ctx.fillStyle = 'rgba(0, 255, 136, 0.65)';
    ctx.font = '12px Consolas';
    ctx.fillText(`${ringCm}cm`, CX + 6, CY - rPx + 14);
  }

  // 2. Draw Degree Spokes & Labels every 30 deg
  for (let deg = 0; deg < 360; deg += 30) {
    const [x, y] = polarToXY(deg, R);
    ctx.strokeStyle = 'rgba(0, 255, 136, 0.18)';
    ctx.beginPath();
    ctx.moveTo(CX, CY);
    ctx.lineTo(x, y);
    ctx.stroke();

    const [lx, ly] = polarToXY(deg, R + 20);
    ctx.fillStyle = '#6ca388';
    ctx.font = '12px Consolas';
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(`${deg}°`, lx, ly);
  }
  ctx.textAlign = 'left';

  // 3. Draw Sweep Beams (Sensor 1 = Green, Sensor 2 = Cyan)
  const [bx1, by1] = polarToXY(currentA1, R);
  ctx.strokeStyle = '#00ff88';
  ctx.lineWidth = 2.5;
  ctx.beginPath();
  ctx.moveTo(CX, CY);
  ctx.lineTo(bx1, by1);
  ctx.stroke();

  const [bx2, by2] = polarToXY(currentA2, R);
  ctx.strokeStyle = '#00d4ff';
  ctx.lineWidth = 2.5;
  ctx.beginPath();
  ctx.moveTo(CX, CY);
  ctx.lineTo(bx2, by2);
  ctx.stroke();

  // 4. Draw Detected Targets with Phosphor Decay
  const now = performance.now();
  detections.forEach((pt, deg) => {
    const ageMs = now - pt.ts;
    if (ageMs > 14000) {
      detections.delete(deg);
      return;
    }
    const alpha = Math.max(0.15, 1 - ageMs / 14000);
    if (pt.valid && pt.dist > 0 && pt.dist <= maxRangeCm) {
      const rPx = (pt.dist / maxRangeCm) * R;
      const [px, py] = polarToXY(deg, rPx);
      ctx.fillStyle = pt.sensor === 1
        ? `rgba(0, 255, 136, ${alpha})`
        : `rgba(0, 212, 255, ${alpha})`;
      ctx.beginPath();
      ctx.arc(px, py, 5, 0, Math.PI * 2);
      ctx.fill();

      ctx.strokeStyle = `rgba(255, 59, 92, ${alpha * 0.85})`;
      ctx.lineWidth = 1.5;
      ctx.beginPath();
      ctx.arc(px, py, 7, 0, Math.PI * 2);
      ctx.stroke();
    }
  });

  requestAnimationFrame(drawRadar);
}

connectWS();
requestAnimationFrame(drawRadar);
</script>
</body>
</html>
)rawliteral";

#endif