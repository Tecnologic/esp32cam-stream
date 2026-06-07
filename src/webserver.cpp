#include "webserver.hpp"
#include "config.hpp"
#include <ArduinoJson.h>
#include <ArduinoOTA.h>
#include <esp_log.h>

static const char* TAG = "WebServer";

// ---------------------------------------------------------------------------
// Embedded UI  (served from RAM — no LittleFS dependency)
// ---------------------------------------------------------------------------
static const char kIndexHtml[] PROGMEM = R"rawhtml(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8"/>
<meta name="viewport" content="width=device-width,initial-scale=1"/>
<title>ESP32-CAM</title>
<style>
  @import url('https://fonts.googleapis.com/css2?family=Share+Tech+Mono&family=Barlow:wght@300;600&display=swap');

  :root {
    --bg: #0a0a0a;
    --surface: #111;
    --border: #2a2a2a;
    --accent: #00e5ff;
    --accent2: #ff4444;
    --text: #c8c8c8;
    --dim: #555;
  }

  *, *::before, *::after { box-sizing: border-box; margin: 0; padding: 0; }

  body {
    background: var(--bg);
    color: var(--text);
    font-family: 'Barlow', sans-serif;
    font-weight: 300;
    min-height: 100dvh;
    display: flex;
    flex-direction: column;
  }

  header {
    display: flex;
    align-items: center;
    justify-content: space-between;
    padding: 12px 20px;
    border-bottom: 1px solid var(--border);
    background: var(--surface);
    flex-shrink: 0;
  }

  .logo {
    font-family: 'Share Tech Mono', monospace;
    font-size: 1rem;
    color: var(--accent);
    letter-spacing: 0.15em;
    text-transform: uppercase;
  }

  .status-badge {
    font-family: 'Share Tech Mono', monospace;
    font-size: 0.7rem;
    letter-spacing: 0.1em;
    padding: 3px 10px;
    border-radius: 2px;
    background: #0a2a1a;
    color: #00ff88;
    border: 1px solid #00ff8840;
  }
  .status-badge.offline { background: #2a0a0a; color: var(--accent2); border-color: #ff444440; }

  main {
    flex: 1;
    display: grid;
    grid-template-columns: 1fr 300px;
    gap: 0;
    overflow: hidden;
  }

  /* ── Stream ── */
  .stream-wrap {
    position: relative;
    background: #000;
    overflow: hidden;
    display: flex;
    align-items: center;
    justify-content: center;
  }

  #stream {
    max-width: 100%;
    max-height: 100%;
    object-fit: contain;
    display: block;
  }

  .stream-wrap.fullscreen-active {
    position: fixed;
    inset: 0;
    z-index: 100;
    background: #000;
  }
  .stream-wrap.fullscreen-active #stream {
    width: 100vw;
    height: 100vh;
    max-width: none;
    max-height: none;
    object-fit: contain;
  }

  .fs-btn {
    position: absolute;
    bottom: 14px;
    right: 14px;
    background: rgba(0,0,0,0.6);
    border: 1px solid var(--border);
    color: var(--text);
    padding: 6px 10px;
    cursor: pointer;
    font-family: 'Share Tech Mono', monospace;
    font-size: 0.75rem;
    letter-spacing: 0.08em;
    border-radius: 3px;
    transition: border-color 0.2s, color 0.2s;
    z-index: 10;
  }
  .fs-btn:hover { border-color: var(--accent); color: var(--accent); }

  .fs-btn.exit { display: none; }
  .stream-wrap.fullscreen-active .fs-btn.enter { display: none; }
  .stream-wrap.fullscreen-active .fs-btn.exit   { display: block; }

  .no-signal {
    position: absolute;
    inset: 0;
    display: flex;
    flex-direction: column;
    align-items: center;
    justify-content: center;
    gap: 12px;
    color: var(--dim);
    font-family: 'Share Tech Mono', monospace;
    font-size: 0.8rem;
    letter-spacing: 0.15em;
  }
  .no-signal svg { opacity: 0.3; }

  /* ── Sidebar ── */
  aside {
    border-left: 1px solid var(--border);
    background: var(--surface);
    display: flex;
    flex-direction: column;
    overflow-y: auto;
  }

  .panel {
    padding: 20px;
    border-bottom: 1px solid var(--border);
  }

  .panel-title {
    font-family: 'Share Tech Mono', monospace;
    font-size: 0.65rem;
    letter-spacing: 0.2em;
    color: var(--dim);
    text-transform: uppercase;
    margin-bottom: 16px;
  }

  .stat-row {
    display: flex;
    justify-content: space-between;
    align-items: baseline;
    margin-bottom: 8px;
    font-size: 0.85rem;
  }
  .stat-label { color: var(--dim); font-size: 0.75rem; }
  .stat-val   { font-family: 'Share Tech Mono', monospace; color: var(--accent); font-size: 0.85rem; }

  /* ── Form ── */
  .field { margin-bottom: 14px; }

  label {
    display: block;
    font-size: 0.7rem;
    letter-spacing: 0.1em;
    color: var(--dim);
    text-transform: uppercase;
    margin-bottom: 5px;
  }

  input[type=text],
  input[type=password] {
    width: 100%;
    background: var(--bg);
    border: 1px solid var(--border);
    color: var(--text);
    padding: 8px 10px;
    font-family: 'Share Tech Mono', monospace;
    font-size: 0.8rem;
    border-radius: 2px;
    outline: none;
    transition: border-color 0.2s;
  }
  input:focus { border-color: var(--accent); }

  .btn {
    width: 100%;
    padding: 9px;
    background: transparent;
    border: 1px solid var(--accent);
    color: var(--accent);
    font-family: 'Share Tech Mono', monospace;
    font-size: 0.75rem;
    letter-spacing: 0.12em;
    text-transform: uppercase;
    cursor: pointer;
    border-radius: 2px;
    transition: background 0.2s, color 0.2s;
    margin-top: 4px;
  }
  .btn:hover { background: var(--accent); color: #000; }
  .btn.danger { border-color: var(--accent2); color: var(--accent2); }
  .btn.danger:hover { background: var(--accent2); color: #fff; }

  .toast {
    position: fixed;
    bottom: 24px;
    left: 50%;
    transform: translateX(-50%) translateY(60px);
    background: var(--surface);
    border: 1px solid var(--accent);
    color: var(--accent);
    font-family: 'Share Tech Mono', monospace;
    font-size: 0.75rem;
    letter-spacing: 0.1em;
    padding: 10px 24px;
    border-radius: 3px;
    transition: transform 0.3s ease;
    z-index: 200;
  }
  .toast.show { transform: translateX(-50%) translateY(0); }
  .toast.err  { border-color: var(--accent2); color: var(--accent2); }

  @media (max-width: 640px) {
    main { grid-template-columns: 1fr; grid-template-rows: auto 1fr; }
    aside { border-left: none; border-top: 1px solid var(--border); max-height: 50vh; }
  }
</style>
</head>
<body>

<header>
  <span class="logo">&#9632; ESP32&#8209;CAM</span>
  <span class="status-badge" id="badge">CONNECTING</span>
</header>

<main>
  <div class="stream-wrap" id="swrap">
    <div class="no-signal" id="nosig">
      <svg width="48" height="48" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.2">
        <path d="M2 8.5C5.5 5 10 3 12 3s6.5 2 10 5.5"/>
        <path d="M5 11.5C7.5 9.5 10 8.5 12 8.5s4.5 1 7 3"/>
        <path d="M8 14.5c1.2-1 2.5-1.5 4-1.5s2.8.5 4 1.5"/>
        <circle cx="12" cy="18" r="1.5" fill="currentColor"/>
        <line x1="2" y1="2" x2="22" y2="22"/>
      </svg>
      NO SIGNAL
    </div>
    <img id="stream" alt="stream" style="display:none"/>
    <button class="fs-btn enter" onclick="enterFS()">&#x26F6; FULLSCREEN</button>
    <button class="fs-btn exit"  onclick="exitFS()">&#x2715; EXIT</button>
  </div>

  <aside>
    <div class="panel">
      <div class="panel-title">Status</div>
      <div class="stat-row"><span class="stat-label">Mode</span>   <span class="stat-val" id="s-mode">—</span></div>
      <div class="stat-row"><span class="stat-label">IP</span>     <span class="stat-val" id="s-ip">—</span></div>
      <div class="stat-row"><span class="stat-label">Uptime</span> <span class="stat-val" id="s-uptime">—</span></div>
      <div class="stat-row"><span class="stat-label">Free RAM</span><span class="stat-val" id="s-ram">—</span></div>
    </div>

    <div class="panel">
      <div class="panel-title">WiFi Settings</div>
      <div class="field">
        <label>SSID</label>
        <input type="text" id="ssid" placeholder="Network name" maxlength="32"/>
      </div>
      <div class="field">
        <label>Password</label>
        <input type="password" id="pass" placeholder="Leave blank for open"/>
      </div>
      <button class="btn" onclick="saveWifi()">SAVE &amp; REBOOT</button>
    </div>

    <div class="panel">
      <div class="panel-title">OTA Update</div>
      <p style="font-size:0.75rem;color:var(--dim);line-height:1.6;margin-bottom:12px;">
        Upload firmware via PlatformIO:<br>
        <span style="color:var(--accent);font-family:'Share Tech Mono',monospace">
          pio run -e esp32cam_ota -t upload
        </span>
      </p>
      <div class="stat-row">
        <span class="stat-label">OTA host</span>
        <span class="stat-val" id="s-ota">—</span>
      </div>
    </div>
  </aside>
</main>

<div class="toast" id="toast"></div>

<script>
  const STREAM_URL = `http://${location.hostname}:81/stream`;
  const img = document.getElementById('stream');
  const nosig = document.getElementById('nosig');
  const badge = document.getElementById('badge');

  function startStream() {
    img.src = STREAM_URL;
    img.onload = () => {
      nosig.style.display = 'none';
      img.style.display = 'block';
      badge.textContent = 'LIVE';
      badge.classList.remove('offline');
    };
    img.onerror = () => {
      nosig.style.display = '';
      img.style.display = 'none';
      badge.textContent = 'OFFLINE';
      badge.classList.add('offline');
      setTimeout(startStream, 3000);
    };
  }

  function enterFS() {
    const w = document.getElementById('swrap');
    if (w.requestFullscreen) {
      w.requestFullscreen();
    } else {
      w.classList.add('fullscreen-active');
    }
  }

  function exitFS() {
    if (document.fullscreenElement) {
      document.exitFullscreen();
    } else {
      document.getElementById('swrap').classList.remove('fullscreen-active');
    }
  }

  document.addEventListener('fullscreenchange', () => {
    document.getElementById('swrap').classList.toggle(
      'fullscreen-active', !!document.fullscreenElement
    );
  });

  function toast(msg, err = false) {
    const t = document.getElementById('toast');
    t.textContent = msg;
    t.className = 'toast show' + (err ? ' err' : '');
    setTimeout(() => t.classList.remove('show'), 3000);
  }

  async function saveWifi() {
    const ssid = document.getElementById('ssid').value.trim();
    if (!ssid) { toast('SSID required', true); return; }
    const r = await fetch('/api/settings', {
      method: 'POST',
      headers: {'Content-Type': 'application/json'},
      body: JSON.stringify({ ssid, password: document.getElementById('pass').value })
    });
    if (r.ok) {
      toast('Saved — rebooting…');
    } else {
      toast('Save failed', true);
    }
  }

  async function pollStatus() {
    try {
      const r = await fetch('/api/status');
      const d = await r.json();
      document.getElementById('s-mode').textContent   = d.mode;
      document.getElementById('s-ip').textContent     = d.ip;
      document.getElementById('s-uptime').textContent = fmt(d.uptime_s);
      document.getElementById('s-ram').textContent    = (d.free_heap / 1024).toFixed(1) + ' kB';
      document.getElementById('s-ota').textContent    = d.ip + ':3232';
    } catch {}
    setTimeout(pollStatus, 5000);
  }

  function fmt(s) {
    const h = Math.floor(s / 3600), m = Math.floor((s % 3600) / 60), ss = s % 60;
    return `${String(h).padStart(2,'0')}:${String(m).padStart(2,'0')}:${String(ss).padStart(2,'0')}`;
  }

  startStream();
  pollStatus();
</script>
</body>
</html>
)rawhtml";

// ---------------------------------------------------------------------------

WebServer::WebServer(Camera& cam, Settings& settings, WiFiConn& network)
    : cam_(cam), settings_(settings), network_(network) {}

void WebServer::begin() {
    // OTA
    ArduinoOTA.setPassword(Config::kOtaPassword);
    ArduinoOTA.setHostname(Config::kHostname);
    ArduinoOTA.onStart([]()  { ESP_LOGI(TAG, "OTA start"); });
    ArduinoOTA.onEnd([]()    { ESP_LOGI(TAG, "OTA done"); });
    ArduinoOTA.onError([](ota_error_t e) { ESP_LOGE(TAG, "OTA error %u", e); });
    ArduinoOTA.onProgress([](unsigned done, unsigned total) {
        ESP_LOGD(TAG, "OTA %u%%", done * 100 / total);
    });
    ArduinoOTA.begin();
    ESP_LOGI(TAG, "OTA ready");

    // UI routes
    ui_.on("/", HTTP_GET, [this](AsyncWebServerRequest* r){ handleIndex(r); });
    ui_.on("/api/status", HTTP_GET, [this](AsyncWebServerRequest* r){ handleStatus(r); });
    ui_.on("/api/settings", HTTP_POST,
        [](AsyncWebServerRequest*){},
        nullptr,
        [this](AsyncWebServerRequest* r, uint8_t* d, size_t l, size_t i, size_t t){
            handleSaveSettings(r, d, l, i, t);
        }
    );
    ui_.onNotFound([](AsyncWebServerRequest* r){
        r->send(404, "text/plain", "Not found");
    });
    ui_.begin();

    // Stream route
    stream_.on("/stream", HTTP_GET, [this](AsyncWebServerRequest* r){ handleStream(r); });
    stream_.begin();

    ESP_LOGI(TAG, "HTTP on :80, stream on :81");
}

void WebServer::handleIndex(AsyncWebServerRequest* req) {
    req->send(200, "text/html", kIndexHtml);
}

void WebServer::handleStatus(AsyncWebServerRequest* req) {
    JsonDocument doc;
    doc["mode"]      = (network_.currentMode() == WiFiConn::Mode::STA) ? "STA" : "AP";
    doc["ip"]        = network_.localIP();
    doc["uptime_s"]  = millis() / 1000;
    doc["free_heap"] = ESP.getFreeHeap();

    String out;
    serializeJson(doc, out);
    req->send(200, "application/json", out);
}

void WebServer::handleSaveSettings(AsyncWebServerRequest* req,
                                   uint8_t* data, size_t len,
                                   size_t /*index*/, size_t /*total*/) {
    JsonDocument doc;
    if (deserializeJson(doc, data, len)) {
        req->send(400, "application/json", R"({"error":"invalid json"})");
        return;
    }

    const char* ssid = doc["ssid"] | "";
    const char* pass = doc["password"] | "";

    if (!settings_.saveWifiCreds(ssid, pass)) {
        req->send(400, "application/json", R"({"error":"invalid ssid"})");
        return;
    }

    req->send(200, "application/json", R"({"ok":true})");
    delay(500);
    ESP.restart();
}

void WebServer::handleStream(AsyncWebServerRequest* req) {
    if (!cam_.isReady()) {
        req->send(503, "text/plain", "Camera not ready");
        return;
    }

    AsyncWebServerResponse* resp = req->beginChunkedResponse(
        "multipart/x-mixed-replace; boundary=frame",
        [this](uint8_t* buf, size_t maxLen, size_t /*index*/) -> size_t {
            camera_fb_t* fb = cam_.capture();
            if (!fb) return 0;

            // Build MIME boundary + headers
            char hdr[64];
            int hdrLen = snprintf(hdr, sizeof(hdr),
                "--frame\r\nContent-Type: image/jpeg\r\nContent-Length: %zu\r\n\r\n",
                fb->len);

            size_t total = hdrLen + fb->len + 2; // +2 for trailing \r\n
            if (total > maxLen) {
                cam_.returnFrame(fb);
                return RESPONSE_TRY_AGAIN;
            }

            memcpy(buf, hdr, hdrLen);
            memcpy(buf + hdrLen, fb->buf, fb->len);
            buf[hdrLen + fb->len]     = '\r';
            buf[hdrLen + fb->len + 1] = '\n';

            cam_.returnFrame(fb);
            return total;
        }
    );

    resp->addHeader("Access-Control-Allow-Origin", "*");
    resp->addHeader("Cache-Control", "no-cache");
    req->send(resp);
}
