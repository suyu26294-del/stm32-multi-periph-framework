async function fetchJson(url, options) {
  const response = await fetch(url, options);
  if (!response.ok) {
    throw new Error(`request failed: ${response.status}`);
  }
  return response.json();
}

function setText(id, value) {
  document.getElementById(id).textContent = value;
}

function makeScenarioCard(item) {
  const targets = Object.entries(item.targets)
    .map(([name, pass]) => `<li class="${pass ? "ok" : "bad"}">${name}: ${pass ? "PASS" : "FAIL"}</li>`)
    .join("");
  return `
    <article class="card">
      <div class="scenario-head">
        <h3>${item.scenario}</h3>
        <span class="${item.pass ? "pill pass" : "pill fail"}">${item.pass ? "PASS" : "FAIL"}</span>
      </div>
      <p>board=${item.board} duration=${item.duration_ms}ms</p>
      <p>throughput_peak=${item.throughput_bps_peak.toFixed(1)} bps</p>
      <p>latency_p95=${item.latency_ms_p95.toFixed(3)} ms</p>
      <p>can_fps=${item.can_fps_est.toFixed(1)} oled_fps=${item.oled_fps_est.toFixed(1)}</p>
      <ul class="target-list">${targets}</ul>
    </article>
  `;
}

function drawLineChart(canvasId, rows, key, color) {
  const canvas = document.getElementById(canvasId);
  const ctx = canvas.getContext("2d");
  ctx.clearRect(0, 0, canvas.width, canvas.height);
  ctx.fillStyle = "#09131f";
  ctx.fillRect(0, 0, canvas.width, canvas.height);

  if (!rows.length) {
    ctx.fillStyle = "#9fb3c8";
    ctx.fillText("暂无数据", 20, 30);
    return;
  }

  const max = Math.max(...rows.map((row) => row[key]));
  const min = Math.min(...rows.map((row) => row[key]));
  const pad = 30;

  ctx.strokeStyle = "#2c3f55";
  ctx.lineWidth = 1;
  for (let i = 0; i < 4; i += 1) {
    const y = pad + ((canvas.height - pad * 2) / 3) * i;
    ctx.beginPath();
    ctx.moveTo(pad, y);
    ctx.lineTo(canvas.width - pad, y);
    ctx.stroke();
  }

  ctx.strokeStyle = color;
  ctx.lineWidth = 2;
  ctx.beginPath();
  rows.forEach((row, index) => {
    const x = pad + (index / Math.max(1, rows.length - 1)) * (canvas.width - pad * 2);
    const ratio = (row[key] - min) / Math.max(1e-6, max - min);
    const y = canvas.height - pad - ratio * (canvas.height - pad * 2);
    if (index === 0) {
      ctx.moveTo(x, y);
    } else {
      ctx.lineTo(x, y);
    }
  });
  ctx.stroke();

  ctx.fillStyle = "#dce7f3";
  ctx.fillText(`${key}: min=${min.toFixed(2)} max=${max.toFixed(2)}`, pad, 20);
}

async function refresh() {
  const [summary, timeline, status] = await Promise.all([
    fetchJson("/api/summary"),
    fetchJson("/api/timeline"),
    fetchJson("/api/status"),
  ]);

  setText("overallPass", summary.overall_pass ? "PASS" : "FAIL");
  setText("generatedAt", summary.generated_at || "尚无结果");
  setText("runnerState", status.state || "idle");

  const cards = summary.scenarios || [];
  document.getElementById("scenarioCards").innerHTML = cards.map(makeScenarioCard).join("");

  const body = document.getElementById("timelineBody");
  body.innerHTML = (timeline || []).slice(-12).reverse().map((row) => `
    <tr>
      <td>${row.timestamp}</td>
      <td>${row.scenario}</td>
      <td>${row.throughput_bps.toFixed(1)}</td>
      <td>${row.latency_ms.toFixed(3)}</td>
      <td>${row.error_count}</td>
      <td>${row.queue_depth}</td>
    </tr>
  `).join("");

  drawLineChart("throughputChart", timeline || [], "throughput_bps", "#58d6ff");
  drawLineChart("latencyChart", timeline || [], "latency_ms", "#ff9f68");
}

document.getElementById("runBench").addEventListener("click", async () => {
  await fetchJson("/api/run", { method: "POST" });
  setText("runnerState", "running");
  setTimeout(refresh, 1500);
});

refresh().catch((error) => {
  console.error(error);
});
setInterval(() => refresh().catch((error) => console.error(error)), 5000);
