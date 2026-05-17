#pragma one

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Smart Tile Dashboard</title>
  <style>
    :root {
      --bg: #0b0f19;
      --card-bg: rgba(20, 27, 45, 0.88);
      --card-border: rgba(56, 189, 248, 0.15);
      --accent: #38bdf8;
      --accent-glow: rgba(56, 189, 248, 0.25);
      --text-primary: #f8fafc;
      --text-secondary: #94a3b8;
      --success: #34d399;
      --danger: #f87171;
      --font: system-ui, -apple-system, 'Segoe UI', Roboto, Helvetica, Arial, sans-serif;
    }
    * { box-sizing: border-box; }
    body {
      margin: 0; padding: 24px 16px;
      background: radial-gradient(circle at top, #1e293b, var(--bg));
      color: var(--text-primary); font-family: var(--font);
      min-height: 100vh; text-align: center;
      -webkit-font-smoothing: antialiased;
    }
    .container { max-width: 560px; margin: 0 auto; }
    h1 {
      font-size: 1.8rem; margin: 0 0 28px; letter-spacing: 2px;
      background: linear-gradient(135deg, var(--accent), #818cf8);
      -webkit-background-clip: text; -webkit-text-fill-color: transparent;
      font-weight: 800;
    }
    .grid { display: grid; gap: 16px; margin-bottom: 20px; }
    .card {
      background: var(--card-bg); border: 1px solid var(--card-border);
      border-radius: 16px; padding: 20px;
      backdrop-filter: blur(12px); -webkit-backdrop-filter: blur(12px);
      box-shadow: 0 4px 20px rgba(0,0,0,0.4);
      transition: transform 0.2s ease, box-shadow 0.2s ease;
    }
    .card:hover { transform: translateY(-2px); box-shadow: 0 8px 28px rgba(0,0,0,0.5); }
    .card h3 { margin: 0 0 10px; font-size: 0.75rem; color: var(--text-secondary); text-transform: uppercase; letter-spacing: 1.5px; font-weight: 600; }
    .metric { font-size: 2.2rem; font-weight: 700; line-height: 1.1; transition: all 0.3s ease; }
    .metric.active { color: var(--accent); text-shadow: 0 0 15px var(--accent-glow); }
    .chart-container {
      background: #0f172a; border-radius: 14px; padding: 12px;
      border: 1px solid var(--card-border); position: relative; overflow: hidden;
    }
    canvas { width: 100%; height: 180px; display: block; border-radius: 8px; }
    .controls { display: flex; gap: 12px; justify-content: center; margin: 24px 0 16px; flex-wrap: wrap; }
    button {
      padding: 12px 24px; border: none; border-radius: 12px;
      background: linear-gradient(135deg, var(--accent), #0ea5e9);
      color: #0b0f19; font-weight: 600; cursor: pointer;
      transition: all 0.2s cubic-bezier(0.4, 0, 0.2, 1); font-size: 0.9rem;
      box-shadow: 0 4px 12px rgba(56, 189, 248, 0.25);
    }
    button:hover { transform: scale(1.04); box-shadow: 0 6px 18px var(--accent-glow); }
    button:active { transform: scale(0.97); }
    button.secondary {
      background: rgba(255,255,255,0.06); color: var(--text-primary);
      border: 1px solid var(--card-border); box-shadow: none;
    }
    button.secondary:hover { background: rgba(255,255,255,0.1); }
    .status-bar { margin-top: 12px; font-size: 0.8rem; color: var(--text-secondary); min-height: 1.4em; transition: color 0.3s; }
    .status-bar.error { color: var(--danger); }
    .status-bar.success { color: var(--success); }
    @keyframes pulse { 0%, 100% { opacity: 1; } 50% { opacity: 0.6; } }
    .loading { animation: pulse 1.5s infinite; }
  </style>
</head>
<body>
  <div class="container">
    <h1>SMART TILE</h1>
    <div class="grid">
      <div class="card">
        <h3>Status</h3>
        <div id="status" class="metric">RELEASED</div>
      </div>
      <div style="display:grid; grid-template-columns: 1fr 1fr; gap:16px;">
        <div class="card">
          <h3>Steps</h3>
          <div id="steps" class="metric">0</div>
        </div>
        <div class="card">
          <h3>Energy</h3>
          <div id="energy" class="metric">0.000 J</div>
        </div>
      </div>
      <div class="card">
        <h3>Live Activity</h3>
        <div class="chart-container">
          <canvas id="chart"></canvas>
        </div>
      </div>
    </div>
    <div class="controls">
      <button onclick="resetData()">Reset Data</button>
      <button class="secondary" onclick="rebootESP()">Reboot ESP</button>
    </div>
    <p id="info" class="status-bar loading">Initializing...</p>
  </div>

  <script>
    const canvas = document.getElementById('chart');
    const ctx = canvas.getContext('2d');
    let graphData = [];
    let lastStatus = 'RELEASED';

    function resizeCanvas() {
      const container = canvas.parentElement;
      canvas.width = container.clientWidth - 24;
      canvas.height = 180;
      drawGraph();
    }

    window.addEventListener('resize', resizeCanvas);

    function drawGraph() {
      ctx.clearRect(0, 0, canvas.width, canvas.height);
      if (graphData.length < 2) return;

      const pad = 8;
      const w = canvas.width - pad * 2;
      const h = canvas.height - pad * 2;
      const max = 200, min = 0;

      // Subtle grid
      ctx.strokeStyle = 'rgba(148, 163, 184, 0.08)';
      ctx.lineWidth = 1;
      for (let i = 0; i <= 4; i++) {
        const y = pad + (i / 4) * h;
        ctx.beginPath(); ctx.moveTo(pad, y); ctx.lineTo(canvas.width - pad, y); ctx.stroke();
      }

      // Data line
      ctx.beginPath();
      for (let i = 0; i < graphData.length; i++) {
        const x = pad + (i / (graphData.length - 1)) * w;
        const y = pad + h - ((graphData[i] - min) / (max - min)) * h;
        i === 0 ? ctx.moveTo(x, y) : ctx.lineTo(x, y);
      }
      ctx.strokeStyle = '#38bdf8';
      ctx.lineWidth = 3;
      ctx.lineJoin = 'round';
      ctx.lineCap = 'round';
      ctx.stroke();

      // Gradient fill
      ctx.lineTo(pad + w, pad + h);
      ctx.lineTo(pad, pad + h);
      ctx.closePath();
      const grad = ctx.createLinearGradient(0, pad, 0, pad + h);
      grad.addColorStop(0, 'rgba(56, 189, 248, 0.4)');
      grad.addColorStop(1, 'rgba(56, 189, 248, 0.0)');
      ctx.fillStyle = grad;
      ctx.fill();
    }

    async function updateData() {
      try {
        const res = await fetch('/data', { cache: 'no-store' });
        if (!res.ok) throw new Error('HTTP ' + res.status);
        const data = await res.json();

        document.getElementById('steps').textContent = (data.steps || 0).toLocaleString();
        document.getElementById('energy').textContent = (data.energyJ || 0).toFixed(4) + ' J';

        const statusEl = document.getElementById('status');
        const newStatus = data.pressed ? 'PRESSED' : 'RELEASED';
        if (newStatus !== lastStatus) {
          statusEl.textContent = newStatus;
          statusEl.classList.toggle('active', data.pressed);
          lastStatus = newStatus;
        }

        graphData.push(data.pressed ? 180 : 20);
        if (graphData.length > 30) graphData.shift();
        drawGraph();

        const info = document.getElementById('info');
        info.textContent = `IP: ${data.ip || 'N/A'} | Uptime: ${data.uptime || '0s'}`;
        info.className = 'status-bar success';
      } catch (err) {
        const info = document.getElementById('info');
        info.textContent = 'Connection Lost • Retrying...';
        info.className = 'status-bar error';
      }
    }

    function resetData() {
      fetch('/reset').then(() => {
        document.getElementById('steps').textContent = '0';
        document.getElementById('energy').textContent = '0.0000 J';
        graphData = [];
        drawGraph();
      });
    }

    function rebootESP() {
      if (confirm('Reboot the Smart Tile?')) {
        fetch('/reboot');
        document.getElementById('info').textContent = 'Rebooting...';
      }
    }

    // Init
    setTimeout(() => {
      resizeCanvas();
      updateData();
    }, 100);
    setInterval(updateData, 500);
  </script>
</body>
</html>
)rawliteral";