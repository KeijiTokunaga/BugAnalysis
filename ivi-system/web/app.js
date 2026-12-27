const SCENARIOS = [
  ["01", "通話中にナビ音声が重複"],
  ["02", "トンネル内CarPlay自車位置停止"],
  ["03", "50m付近で到着終了・再探索反復"],
  ["04", "USB再挿入で先頭曲リセット"],
  ["05", "後席スマホへBT優先接続"],
  ["06", "走行中の音声誤認識で即変更"],
  ["07", "連続トンネルで輝度急変"],
  ["08", "リバース後2秒前画面残留"],
  ["09", "OTA後に登録機器・履歴初期化"],
  ["10", "通話中IGN OFFで通話切断"],
  ["11", "交通情報頻発で音声案内途切れ"],
  ["12", "リバース中に着信画面割り込み"],
  ["13", "音量＋押下で音量が下がる"],
  ["14", "車速0xFFで走行判定不定"],
  ["15", "IGN ON直後にホーム300ms表示"],
  ["16", "Android Auto抜挿後黒画面固着"],
  ["17", "GearPosition CAN途絶で戻れない"],
  ["18", "地図スクロール中設定タッチ無反応"],
  ["19", "警告音中にナビ割り込み途切れ"],
  ["20", "OTA中電源遮断でロールバック不能"],
  ["21", "走行中別キーでプロファイル急変"],
  ["22", "低電圧リセットで時計・ラジオ初期化"],
  ["23", "長時間連続走行でメモリ未解放"],
  ["24", "バックカメラ予測ガイド線ズレ"],
  ["25", "着信拒否後BTオーディオ遅延・音飛び"],
];

let latestState = null;
let autoDriveTimer = null;

async function apiGet(path) {
  const res = await fetch(path, { cache: "no-store" });
  if (!res.ok) throw new Error(await res.text());
  return res.json();
}

async function apiPost(path, payload) {
  const res = await fetch(path, {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(payload),
  });
  if (!res.ok) throw new Error(await res.text());
  return res.json();
}

function stopAutoDrive() {
  if (autoDriveTimer !== null) {
    clearInterval(autoDriveTimer);
    autoDriveTimer = null;
  }
  const btn = document.getElementById("btn-auto-drive");
  if (btn) {
    btn.textContent = "自動走行: OFF";
    btn.classList.remove("auto-on");
  }
}

function toggleAutoDrive() {
  const btn = document.getElementById("btn-auto-drive");
  if (autoDriveTimer !== null) {
    stopAutoDrive();
    return;
  }
  btn.textContent = "自動走行: ON";
  btn.classList.add("auto-on");
  autoDriveTimer = setInterval(async () => {
    try {
      const st = await apiPost("/api/action", { action: "navi_step" });
      render(st);
      if (st.navi.distM <= 10 || (!st.navi.guidanceActive && st.navi.distM <= st.navi.arrivalRadiusM)) {
        stopAutoDrive();
      }
    } catch {
      stopAutoDrive();
    }
  }, 650);
}

function buildScenarioButtons() {
  const container = document.getElementById("scenario-list");
  container.innerHTML = "";
  for (const [id, title] of SCENARIOS) {
    const btn = document.createElement("button");
    btn.className = "sc-btn";
    btn.dataset.scenario = id;
    btn.innerHTML = `<span class="sc-id">#${id}</span><span>${title}</span>`;
    btn.addEventListener("click", async () => {
      stopAutoDrive();
      const state = await apiPost("/api/scenario", { id });
      render(state);
    });
    container.appendChild(btn);
  }
}

function updateNaviMap(state) {
  const navi = state.navi;
  const cameraActive =
    state.camera.reverseGear ||
    state.display.showingFallback ||
    state.display.showingStaleFrame;
  const showMap =
    !cameraActive &&
    (state.hmi.currentScreen === "Navi" || state.hmi.currentScreen === "PhoneLink");

  const stage = document.getElementById("navi-map-stage");
  stage.classList.toggle("hidden", !showMap);
  if (!showMap) return;

  // Turn-by-turn guidance bar
  document.getElementById("tbt-text").textContent = navi.nextTurnText || "経路案内待機";
  document.getElementById("tbt-dist").textContent = `残 ${navi.distM}m`;
  document.getElementById("tbt-reroute").classList.toggle("hidden", !navi.rerouting);
  document.getElementById("tbt-voice").classList.toggle("hidden", !navi.voiceGuidancePlaying);
  const cacheEl = document.getElementById("tbt-cache");
  cacheEl.textContent = `Cache ${navi.routeCacheSize}/${navi.routeCacheMax}`;
  cacheEl.className = `badge ${navi.routeCacheSize > navi.routeCacheMax ? "danger" : ""}`;

  // Apply zoom and pan around center (500, 300)
  const z = navi.zoom || 1.0;
  const px = navi.panX || 0;
  const py = navi.panY || 0;
  const world = document.getElementById("map-world");
  world.setAttribute(
    "transform",
    `translate(${500 + px},${300 + py}) scale(${z}) translate(-500,-300)`
  );

  // Route polyline
  const pts = (navi.routePoints || []).map((p) => `${p.x},${p.y}`).join(" ");
  document.getElementById("map-route-glow").setAttribute("points", pts);
  document.getElementById("map-route-line").setAttribute("points", pts);

  // Arrival 50m circle & destination pin
  const circle = document.getElementById("map-arrival-circle");
  circle.setAttribute("cx", String(navi.destX));
  circle.setAttribute("cy", String(navi.destY));
  circle.setAttribute("r", String(navi.arrivalRadiusM));
  document
    .getElementById("map-dest-pin")
    .setAttribute("transform", `translate(${navi.destX},${navi.destY})`);
  document.getElementById("map-dest-label").textContent = `${navi.destination || "目的地"} (50m圏)`;

  // Ego vehicle icon
  document
    .getElementById("map-ego")
    .setAttribute("transform", `translate(${navi.egoX},${navi.egoY}) rotate(${navi.heading})`);

  // Real vehicle GPS ghost marker (shown when GPS stalled / drifted)
  const drift =
    navi.gpsStalled ||
    navi.egoX !== navi.vehicleGpsX ||
    navi.egoY !== navi.vehicleGpsY;
  const ghost = document.getElementById("map-vehicle-gps");
  const driftLine = document.getElementById("map-gps-drift");
  ghost.classList.toggle("hidden", !drift);
  driftLine.classList.toggle("hidden", !drift);
  if (drift) {
    ghost.setAttribute("transform", `translate(${navi.vehicleGpsX},${navi.vehicleGpsY})`);
    driftLine.setAttribute("x1", String(navi.egoX));
    driftLine.setAttribute("y1", String(navi.egoY));
    driftLine.setAttribute("x2", String(navi.vehicleGpsX));
    driftLine.setAttribute("y2", String(navi.vehicleGpsY));
  }

  document.getElementById("map-coords-hint").textContent =
    `zoom ${Math.round(z * 100)}% | ego(${navi.egoX},${navi.egoY}) | クリック:目的地 / ドラッグ:パン`;
}

function updateCameraSvg(camera, display) {
  const stage = document.getElementById("camera-stage");
  const show = camera.reverseGear || display.showingFallback || display.showingStaleFrame;
  stage.classList.toggle("hidden", !show);
  if (!show) return;

  const g = camera.guideline;
  const leftPath = document.getElementById("guide-left");
  const rightPath = document.getElementById("guide-right");
  const dot = document.getElementById("guide-center-dot");
  const txt = document.getElementById("camera-overlay-text");

  if (g.valid) {
    leftPath.style.display = "";
    rightPath.style.display = "";
    dot.style.display = "";
    const midLeft = Math.round((380 + g.leftX) / 2);
    const midRight = Math.round((900 + g.rightX) / 2);
    leftPath.setAttribute("d", `M 380 540 Q ${midLeft} 340 ${g.leftX} 160`);
    rightPath.setAttribute("d", `M 900 540 Q ${midRight} 340 ${g.rightX} 160`);
    dot.setAttribute("cx", String(g.centerX));
    txt.textContent = `REAR CAMERA | STEER ${camera.steeringDeg}deg | CENTER X=${g.centerX}`;
  } else {
    leftPath.style.display = "none";
    rightPath.style.display = "none";
    dot.style.display = "none";
    txt.textContent = "REAR CAMERA | STEER INVALID (0x7FFF) - GUIDELINE HIDDEN";
  }

  const statusOverlay = document.getElementById("camera-status-overlay");
  if (display.showingFallback) {
    statusOverlay.classList.remove("hidden");
    statusOverlay.textContent = "カメラ映像準備中 / 途絶フォールバック表示（安全通知）";
  } else if (display.showingStaleFrame) {
    statusOverlay.classList.remove("hidden");
    statusOverlay.textContent = "映像遅延中：前画面が残留 (Baseline 異常)";
  } else {
    statusOverlay.classList.add("hidden");
  }
}

function renderLogs(logs) {
  const filter = document.getElementById("log-filter").value;
  const filtered = filter === "ALL" ? logs : logs.filter((e) => e.component === filter);
  document.getElementById("log-count").textContent = `${filtered.length} / ${logs.length} entries`;
  const box = document.getElementById("log-console");
  box.innerHTML = "";
  for (const e of filtered) {
    const row = document.createElement("div");
    row.className = "log-line";
    const ts = `${(e.tsMs / 1000).toFixed(3)}s`;
    row.innerHTML =
      `<span class="log-ts">${ts}</span>` +
      `<span class="log-lv ${e.level}">${e.level}</span>` +
      `<span class="log-comp">${e.component}</span>` +
      `<span class="log-ev">${e.event}</span>` +
      `<span class="log-det">${e.detail || ""}</span>`;
    box.appendChild(row);
  }
  box.scrollTop = box.scrollHeight;
}

function render(state) {
  latestState = state;

  // Mode buttons
  document.querySelectorAll(".seg-btn").forEach((b) => {
    b.classList.toggle("active", b.dataset.mode === state.mode);
  });

  // Screen tabs
  document.querySelectorAll(".hu-tab").forEach((t) => {
    const active =
      t.dataset.screen === state.hmi.currentScreen ||
      (t.dataset.screen === "Phone" && state.hmi.currentScreen === "PhoneIncoming") ||
      (t.dataset.screen === "Navi" && state.hmi.currentScreen === "PhoneLink");
    t.classList.toggle("active", active);
  });

  // Active scenario pill & button highlight
  const pill = document.getElementById("scenario-pill");
  pill.textContent = state.activeScenario
    ? `シナリオ: 票#${state.activeScenario}`
    : "シナリオ: 個別操作";
  document.querySelectorAll(".sc-btn").forEach((b) => {
    b.classList.toggle("active", b.dataset.scenario === state.activeScenario);
  });

  // Status bar
  document.getElementById("st-clock").textContent = state.ota.clockIso.slice(11, 16) || "09:00";
  const gearEl = document.getElementById("st-gear");
  gearEl.textContent = `GEAR ${state.vehicle.gear}${state.vehicle.gearTimedOut ? "(TO)" : ""}`;
  gearEl.className = `badge ${state.vehicle.gearTimedOut ? "danger" : state.vehicle.gear === "R" ? "warn" : ""}`;

  const spdEl = document.getElementById("st-speed");
  spdEl.textContent =
    state.vehicle.speedKmh === 255
      ? "0xFF (INVALID)"
      : `${state.vehicle.speedKmh} km/h`;
  spdEl.className = `badge ${state.vehicle.speedKmh === 255 ? "danger" : state.vehicle.driving ? "info" : ""}`;

  const ignEl = document.getElementById("st-ign");
  ignEl.textContent = state.vehicle.ignitionOn
    ? state.vehicle.lowVoltage
      ? "IGN ON / LOW-V"
      : "IGN ON"
    : state.vehicle.sleepRequested
    ? "SLEEPING"
    : "IGN OFF (待機)";
  ignEl.className = `badge ${state.vehicle.lowVoltage || state.vehicle.sleepRequested ? "warn" : "ok"}`;

  document.getElementById("st-bt").textContent = `BT: ${state.phone.connectedDeviceId || "-"}`;
  document.getElementById("st-prof").textContent = `${state.profile.activeName}${state.profile.hasPendingSwitch ? "(保留)" : ""}`;
  document.getElementById("st-bright").textContent = `輝度 ${state.display.brightness}%`;
  document.getElementById("st-vol").textContent = `VOL ${state.audio.volume}`;

  // Sliders sync
  const speedSlider = document.getElementById("slider-speed");
  if (state.vehicle.speedKmh <= 160) {
    speedSlider.value = String(state.vehicle.speedKmh);
    document.getElementById("lbl-speed").textContent = String(state.vehicle.speedKmh);
  }
  const steerSlider = document.getElementById("slider-steer");
  steerSlider.value = String(state.camera.steeringDeg);
  document.getElementById("lbl-steer").textContent = String(state.camera.steeringDeg);

  // Viewport brightness & freeze effects
  const vp = document.getElementById("hu-viewport");
  const visualBright = Math.max(0.35, Math.min(1.15, 0.35 + (state.display.brightness / 100) * 0.8));
  vp.style.filter = `brightness(${visualBright.toFixed(2)})`;
  document.getElementById("freeze-overlay").classList.toggle("hidden", state.hmi.lastTouchLatencyMs < 1000);
  document.getElementById("hu-boot-flash").classList.toggle("hidden", !state.hmi.homeFlashedOnBoot);
  document.getElementById("hu-tunnel-badge").classList.toggle("hidden", !state.display.inTunnel);
  document.getElementById("hu-scroll-badge").classList.toggle("hidden", !state.navi.scrolling);
  document.getElementById("call-banner").classList.toggle(
    "hidden",
    !(state.phone.callActive || state.hmi.currentScreen === "PhoneIncoming")
  );
  document.getElementById("voice-dialog").classList.toggle("hidden", !state.voice.pendingConfirmation);

  document.getElementById("hu-screen-name").textContent = `画面: ${state.hmi.currentScreen}`;

  const alertEl = document.getElementById("hu-alert");
  alertEl.textContent = state.lastAlert || "稼働中";
  alertEl.className = `alert-strip ${state.mode === "Baseline" ? "baseline-warn" : ""}`;

  // Audio Focus Chips
  const chips = document.getElementById("audio-focus-chips");
  chips.innerHTML = "";
  for (const s of state.audio.playing) {
    chips.innerHTML += `<span class="badge ok">▶ ${s}</span>`;
  }
  for (const s of state.audio.paused) {
    chips.innerHTML += `<span class="badge warn">⏸ ${s}</span>`;
  }
  for (const s of state.audio.ducked) {
    chips.innerHTML += `<span class="badge info">🔉 ${s}</span>`;
  }

  // Interactive Navi Map & Camera SVG
  updateNaviMap(state);
  updateCameraSvg(state.camera, state.display);

  // Telemetry cards
  document.getElementById("t-navi").textContent =
    `案内: ${state.navi.guidanceActive ? "案内中" : "終了/待機"} (${state.navi.destination || "-"}) 残${state.navi.distM}m\n` +
    `自車(${state.navi.egoX},${state.navi.egoY}) 実GPS(${state.navi.vehicleGpsX},${state.navi.vehicleGpsY})\n` +
    `到着: ${state.navi.arrivalEvents} / 再探索: ${state.navi.rerouteCount} / 案内中断: ${state.navi.interruptedPrompts} / Cache: ${state.navi.routeCacheSize}件`;

  document.getElementById("t-phonelink").textContent =
    `方式: ${state.phoneLink.protocol} / セッション: ${state.phoneLink.sessionActive ? "有効" : "切断"}\n` +
    `黒画面固着: ${state.phoneLink.blackScreenStuck ? "発生" : "なし"}\n` +
    `GPSソース: ${state.phoneLink.lastGpsSource}`;

  document.getElementById("t-media").textContent =
    `USB: ${state.media.mounted ? "接続" : "未接続"} (${state.media.trackId || "-"} @${state.media.offsetSec}s)\n` +
    `A2DP: ${state.phone.a2dp.playing ? "再生中" : "停止"} / 遅延 ${state.phone.a2dp.latencyMs}ms\n` +
    `パケット欠落: ${state.phone.a2dp.droppedPackets} / 再同期: ${state.phone.a2dp.bufferResynced ? "済" : "未"}`;

  document.getElementById("t-ota").textContent =
    `Ver: ${state.ota.activeVersion} / 更新中: ${state.ota.inProgress ? "YES" : "NO"} / 起動: ${state.ota.lastBootState}\n` +
    `Schema: v${state.ota.schemaVersion} / 登録機器: ${state.ota.pairedDevicesCount} / 履歴: ${state.ota.destinationHistoryCount}\n` +
    `時計: ${state.ota.clockIso} / ラジオ: ${state.ota.radioPresetsCount}件`;

  document.getElementById("t-profile").textContent =
    `Active: #${state.profile.activeId} ${state.profile.activeName} (保留: ${state.profile.hasPendingSwitch ? "あり" : "なし"})\n` +
    `シート: ${state.profile.seatPosition} / ミラー: ${state.profile.mirrorAngle} / 基準音量: ${state.profile.volumeLevel}\n` +
    `音声目的地: ${state.voice.activeDestination}`;

  document.getElementById("t-vehicle").textContent =
    `走行判定: ${state.vehicle.driving ? "走行中" : "停車"} / 照度: ${state.vehicle.ambientLux} lux\n` +
    `タッチ応答: ${state.hmi.lastTouchLatencyMs}ms / スリープ要求: ${state.vehicle.sleepRequested ? "YES" : "NO"}\n` +
    `ガイド中心X: ${state.camera.guideline.valid ? state.camera.guideline.centerX : "非表示"}`;

  renderLogs(state.logs);
}

function bindMapInteractions() {
  const svg = document.getElementById("navi-svg");
  let dragging = false;
  let moved = false;
  let startX = 0;
  let startY = 0;

  svg.addEventListener("pointerdown", (ev) => {
    dragging = true;
    moved = false;
    startX = ev.clientX;
    startY = ev.clientY;
    svg.setPointerCapture(ev.pointerId);
  });

  svg.addEventListener("pointermove", (ev) => {
    if (!dragging) return;
    if (Math.hypot(ev.clientX - startX, ev.clientY - startY) >= 6) {
      moved = true;
    }
  });

  svg.addEventListener("pointerup", async (ev) => {
    if (!dragging) return;
    dragging = false;
    const rect = svg.getBoundingClientRect();
    const scaleX = 1000 / rect.width;
    const scaleY = 600 / rect.height;

    if (moved) {
      const dx = Math.round((ev.clientX - startX) * scaleX);
      const dy = Math.round((ev.clientY - startY) * scaleY);
      const state = await apiPost("/api/action", {
        action: "map_pan",
        dx,
        dy,
        scrolling: true,
      });
      render(state);
    } else {
      // Convert viewport click into world coordinates (inverting zoom & pan)
      const svgX = (ev.clientX - rect.left) * scaleX;
      const svgY = (ev.clientY - rect.top) * scaleY;
      const z = latestState?.navi?.zoom || 1.0;
      const px = latestState?.navi?.panX || 0;
      const py = latestState?.navi?.panY || 0;
      const worldX = Math.round((svgX - 500 - px) / z + 500);
      const worldY = Math.round((svgY - 300 - py) / z + 300);
      const state = await apiPost("/api/action", {
        action: "map_set_destination",
        x: worldX,
        y: worldY,
        name: `指定地点(${worldX},${worldY})`,
      });
      render(state);
    }
  });
}

function bindEvents() {
  document.querySelectorAll(".seg-btn").forEach((btn) => {
    btn.addEventListener("click", async () => {
      stopAutoDrive();
      const state = await apiPost("/api/mode", { mode: btn.dataset.mode, reset: true });
      render(state);
    });
  });

  document.getElementById("btn-reset").addEventListener("click", async () => {
    stopAutoDrive();
    const mode = latestState ? latestState.mode : "Guarded";
    const state = await apiPost("/api/mode", { mode, reset: true });
    render(state);
  });

  document.querySelectorAll(".hu-tab").forEach((tab) => {
    tab.addEventListener("click", async () => {
      const state = await apiPost("/api/action", {
        action: "screen_select",
        screen: tab.dataset.screen,
      });
      render(state);
    });
  });

  document.getElementById("btn-auto-drive").addEventListener("click", toggleAutoDrive);

  document.querySelectorAll("[data-action]").forEach((btn) => {
    btn.addEventListener("click", async () => {
      const state = await apiPost("/api/action", { action: btn.dataset.action });
      render(state);
    });
  });

  const speedSlider = document.getElementById("slider-speed");
  speedSlider.addEventListener("input", () => {
    document.getElementById("lbl-speed").textContent = speedSlider.value;
  });
  speedSlider.addEventListener("change", async () => {
    const state = await apiPost("/api/action", {
      action: "speed_set",
      value: Number(speedSlider.value),
    });
    render(state);
  });

  const steerSlider = document.getElementById("slider-steer");
  steerSlider.addEventListener("input", () => {
    document.getElementById("lbl-steer").textContent = steerSlider.value;
  });
  steerSlider.addEventListener("change", async () => {
    const state = await apiPost("/api/action", {
      action: "steer_set",
      value: Number(steerSlider.value),
    });
    render(state);
  });

  document.getElementById("log-filter").addEventListener("change", () => {
    if (latestState) renderLogs(latestState.logs);
  });

  bindMapInteractions();
}

(async function init() {
  buildScenarioButtons();
  bindEvents();
  const state = await apiGet("/api/state");
  render(state);
})();
