#include "webserver.hpp"
#include "config.hpp"
#include <ArduinoJson.h>
#include <ArduinoOTA.h>
#include <esp_log.h>

static const char *TAG = "CamServer";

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
  :root {
    --bg: #0c0f14;
    --panel: #121824;
    --line: #263042;
    --accent: #38d9ff;
    --accent2: #ff5b6e;
    --text: #d7dde7;
    --muted: #7b8596;
  }

  * { box-sizing: border-box; }
  html, body { margin: 0; min-height: 100%; }
  body {
    background: radial-gradient(circle at top, #182131 0, var(--bg) 50%);
    color: var(--text);
    font-family: 'Segoe UI', system-ui, -apple-system, BlinkMacSystemFont, sans-serif;
  }

  header, aside, .panel, .btn, .toast, .badge, label, .kpi, .mono {
    font-family: 'Consolas', 'Courier New', monospace;
  }

  header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    padding: 14px 18px;
    border-bottom: 1px solid var(--line);
    background: rgba(18, 24, 36, 0.9);
    position: sticky;
    top: 0;
    backdrop-filter: blur(8px);
  }

  .logo { color: var(--accent); letter-spacing: 0.16em; text-transform: uppercase; }
  .badge {
    padding: 3px 10px;
    border: 1px solid #2bdc8a55;
    border-radius: 999px;
    color: #2bdc8a;
    background: #0f251b;
    letter-spacing: 0.08em;
    font-size: 0.72rem;
  }
  .badge.offline { border-color: #ff5b6e55; color: var(--accent2); background: #2a1016; }

  main {
    display: grid;
    grid-template-columns: minmax(0, 1fr) 320px;
    min-height: calc(100vh - 58px);
  }

  .stream-wrap {
    position: relative;
    background: #000;
    min-height: 50vh;
    display: flex;
    align-items: center;
    justify-content: center;
    overflow: hidden;
  }

  #stream {
    width: 100%;
    height: 100%;
    object-fit: contain;
    display: none;
  }

  .no-signal {
    position: absolute;
    inset: 0;
    display: flex;
    flex-direction: column;
    gap: 12px;
    align-items: center;
    justify-content: center;
    color: var(--muted);
    letter-spacing: 0.14em;
    font-size: 0.78rem;
    text-transform: uppercase;
  }

  .fs-btn {
    position: absolute;
    right: 14px;
    bottom: 14px;
    background: rgba(8, 11, 18, 0.75);
    color: var(--text);
    border: 1px solid var(--line);
    border-radius: 3px;
    padding: 7px 10px;
    cursor: pointer;
    letter-spacing: 0.08em;
  }

  .fs-btn:hover, .btn:hover { border-color: var(--accent); color: var(--accent); }

  aside {
    border-left: 1px solid var(--line);
    background: rgba(18, 24, 36, 0.9);
    padding: 16px;
    overflow-y: auto;
  }

  .panel {
    padding: 16px;
    border: 1px solid var(--line);
    border-radius: 10px;
    background: rgba(10, 14, 22, 0.9);
    margin-bottom: 14px;
  }

  .title { color: var(--muted); letter-spacing: 0.18em; text-transform: uppercase; font-size: 0.68rem; margin-bottom: 14px; }
  .row { display: flex; justify-content: space-between; gap: 12px; margin: 8px 0; font-size: 0.9rem; }
  .kpi { color: var(--accent); }

  label { display: block; color: var(--muted); font-size: 0.68rem; letter-spacing: 0.12em; text-transform: uppercase; margin: 10px 0 6px; }
  input {
    width: 100%;
    border: 1px solid var(--line);
    border-radius: 6px;
    background: #0b1018;
    color: var(--text);
    padding: 10px 12px;
    outline: none;
  }

  .btn {
    width: 100%;
    margin-top: 12px;
    padding: 10px 12px;
    border: 1px solid var(--accent);
    color: var(--accent);
    background: transparent;
    border-radius: 6px;
    cursor: pointer;
    letter-spacing: 0.1em;
    text-transform: uppercase;
  }

  .toast {
    position: fixed;
    left: 50%;
    bottom: 20px;
    transform: translate(-50%, 64px);
    background: #121824;
    color: var(--accent);
    border: 1px solid var(--accent);
    border-radius: 6px;
    padding: 10px 14px;
    transition: transform 0.2s ease;
    z-index: 1000;
  }
  .toast.show { transform: translate(-50%, 0); }
  .toast.err { color: var(--accent2); border-color: var(--accent2); }

  @media (max-width: 820px) {
    main { grid-template-columns: 1fr; }
    aside { border-left: 0; border-top: 1px solid var(--line); }
    .stream-wrap { min-height: 54vh; }
  }
</style>
</head>
<body>
<header>
  <div class="logo">ESP32-CAM</div>
  <div class="badge" id="badge">CONNECTING</div>
</header>

<main>
  <section class="stream-wrap" id="swrap">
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
    <img id="stream" alt="Camera stream" />
    <button class="fs-btn" onclick="toggleFS()">FULLSCREEN</button>
  </section>

  <aside>
    <div class="panel">
      <div class="title">Status</div>
      <div class="row"><span>Mode</span><span class="kpi" id="s-mode">—</span></div>
      <div class="row"><span>IP</span><span class="kpi" id="s-ip">—</span></div>
      <div class="row"><span>Uptime</span><span class="kpi" id="s-uptime">—</span></div>
      <div class="row"><span>Free RAM</span><span class="kpi" id="s-ram">—</span></div>
      <div class="row"><span>OTA host</span><span class="kpi" id="s-ota">—</span></div>
    </div>

    <div class="panel">
      <div class="title">WiFi Settings</div>
      <label for="ssid">SSID</label>
      <input type="text" id="ssid" maxlength="32" placeholder="Network name" />
      <label for="pass">Password</label>
      <input type="password" id="pass" placeholder="Leave blank for open" />
      <button class="btn" onclick="saveWifi()">Save and reboot</button>
    </div>

    <div class="panel">
      <div class="title">OTA Update</div>
      <div style="color:var(--muted);font-size:0.78rem;line-height:1.6">
        Upload via PlatformIO:
        <div class="kpi" style="margin-top:8px;word-break:break-word">pio run -e esp32cam_ota -t upload</div>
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

  function toggleFS() {
    const wrap = document.getElementById('swrap');
    if (document.fullscreenElement) {
      document.exitFullscreen();
    } else if (wrap.requestFullscreen) {
      wrap.requestFullscreen();
    }
  }

  function toast(msg, err = false) {
    const t = document.getElementById('toast');
    t.textContent = msg;
    t.className = 'toast show' + (err ? ' err' : '');
    setTimeout(() => t.classList.remove('show'), 2500);
  }

  async function saveWifi() {
    const ssid = document.getElementById('ssid').value.trim();
    if (!ssid) { toast('SSID required', true); return; }
    const r = await fetch('/api/settings', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ ssid, password: document.getElementById('pass').value })
    });
    toast(r.ok ? 'Saved, rebooting' : 'Save failed', !r.ok);
  }

  async function pollStatus() {
    try {
      const r = await fetch('/api/status');
      const d = await r.json();
      document.getElementById('s-mode').textContent = d.mode;
      document.getElementById('s-ip').textContent = d.ip;
      document.getElementById('s-uptime').textContent = fmt(d.uptime_s);
      document.getElementById('s-ram').textContent = (d.free_heap / 1024).toFixed(1) + ' kB';
      document.getElementById('s-ota').textContent = d.ip + ':3232';
    } catch {}
    setTimeout(pollStatus, 5000);
  }

  function fmt(s) {
    const h = Math.floor(s / 3600);
    const m = Math.floor((s % 3600) / 60);
    const ss = s % 60;
    return `${String(h).padStart(2, '0')}:${String(m).padStart(2, '0')}:${String(ss).padStart(2, '0')}`;
  }

  document.addEventListener('fullscreenchange', () => {
    document.getElementById('swrap').classList.toggle('fullscreen-active', !!document.fullscreenElement);
  });

  startStream();
  pollStatus();
</script>
</body>
</html>
)rawhtml";

CamServer::CamServer(Camera &cam, Settings &settings, WiFiConn &network)
    : cam_(cam), settings_(settings), network_(network)
{
}

void CamServer::begin()
{
  // OTA
  ArduinoOTA.setPassword(Config::kOtaPassword);
  ArduinoOTA.setHostname(Config::kHostname);
  ArduinoOTA.onStart([]()
                     { ESP_LOGI(TAG, "OTA start"); });
  ArduinoOTA.onEnd([]()
                   { ESP_LOGI(TAG, "OTA done"); });
  ArduinoOTA.onError([](ota_error_t e)
                     { ESP_LOGE(TAG, "OTA error %u", e); });
  ArduinoOTA.onProgress([](unsigned done, unsigned total)
                        { ESP_LOGD(TAG, "OTA %u%%", done * 100 / total); });
  ArduinoOTA.begin();
  ESP_LOGI(TAG, "OTA ready");

  // UI routes
  ui_.on("/", HTTP_GET, [this](AsyncWebServerRequest *r)
         { handleIndex(r); });
  ui_.on("/api/status", HTTP_GET, [this](AsyncWebServerRequest *r)
         { handleStatus(r); });
  ui_.on("/api/settings", HTTP_POST, [](AsyncWebServerRequest *) {}, nullptr, [this](AsyncWebServerRequest *r, uint8_t *d, size_t l, size_t i, size_t t)
         { handleSaveSettings(r, d, l, i, t); });
  ui_.onNotFound([](AsyncWebServerRequest *r)
                 { r->send(404, "text/plain", "Not found"); });
  ui_.begin();

  // Stream route
  stream_.on("/stream", HTTP_GET, [this](AsyncWebServerRequest *r)
             { handleStream(r); });
  stream_.begin();

  ESP_LOGI(TAG, "HTTP on :80, stream on :81");
}

void CamServer::handleIndex(AsyncWebServerRequest *req)
{
  req->send(200, "text/html", kIndexHtml);
}

void CamServer::handleStatus(AsyncWebServerRequest *req)
{
  JsonDocument doc;
  doc["mode"] = (network_.currentMode() == WiFiConn::Mode::STA) ? "STA" : "AP";
  doc["ip"] = network_.localIP();
  doc["uptime_s"] = millis() / 1000;
  doc["free_heap"] = ESP.getFreeHeap();

  String out;
  serializeJson(doc, out);
  req->send(200, "application/json", out);
}

void CamServer::handleSaveSettings(AsyncWebServerRequest *req,
                                   uint8_t *data, size_t len,
                                   size_t /*index*/, size_t /*total*/)
{
  JsonDocument doc;
  if (deserializeJson(doc, data, len))
  {
    req->send(400, "application/json", R"({"error":"invalid json"})");
    return;
  }

  const char *ssid = doc["ssid"] | "";
  const char *pass = doc["password"] | "";

  if (!settings_.saveWifiCreds(ssid, pass))
  {
    req->send(400, "application/json", R"({"error":"invalid ssid"})");
    return;
  }

  req->send(200, "application/json", R"({"ok":true})");
  delay(500);
  ESP.restart();
}

void CamServer::handleStream(AsyncWebServerRequest *req)
{
  if (!cam_.isReady())
  {
    req->send(503, "text/plain", "Camera not ready");
    return;
  }

  struct StreamState
  {
    explicit StreamState(Camera &camera) : cam(&camera) {}

    ~StreamState()
    {
      if (fb)
      {
        cam->returnFrame(fb);
      }
    }

    Camera *cam;
    camera_fb_t *fb{nullptr};
    size_t offset{0};
    char header[80]{};
    size_t headerLen{0};
    size_t headerOffset{0};
    bool footerPending{false};
  };

  auto state = std::make_shared<StreamState>(cam_);

  AsyncWebServerResponse *resp = req->beginChunkedResponse(
      "multipart/x-mixed-replace; boundary=frame",
      [state](uint8_t *buf, size_t maxLen, size_t /*index*/) -> size_t
      {
        size_t written = 0;

        while (written < maxLen)
        {
          if (state->fb == nullptr)
          {
            state->fb = state->cam->capture();
            if (!state->fb)
            {
              return written;
            }

            state->offset = 0;
            state->headerOffset = 0;
            state->footerPending = false;
            state->headerLen = static_cast<size_t>(snprintf(
                state->header, sizeof(state->header),
                "--frame\r\nContent-Type: image/jpeg\r\nContent-Length: %zu\r\n\r\n",
                state->fb->len));
          }

          if (state->headerOffset < state->headerLen)
          {
            const size_t remaining = state->headerLen - state->headerOffset;
            const size_t copyLen = (maxLen - written < remaining) ? (maxLen - written) : remaining;
            memcpy(buf + written, state->header + state->headerOffset, copyLen);
            state->headerOffset += copyLen;
            written += copyLen;
            continue;
          }

          if (state->offset < state->fb->len)
          {
            const size_t remaining = state->fb->len - state->offset;
            const size_t copyLen = (maxLen - written < remaining) ? (maxLen - written) : remaining;
            memcpy(buf + written, state->fb->buf + state->offset, copyLen);
            state->offset += copyLen;
            written += copyLen;
            continue;
          }

          if (!state->footerPending)
          {
            state->footerPending = true;
            state->offset = 0;
          }

          static constexpr char kFooter[] = "\r\n";
          const size_t remaining = sizeof(kFooter) - 1 - state->offset;
          const size_t copyLen = (maxLen - written < remaining) ? (maxLen - written) : remaining;
          memcpy(buf + written, kFooter + state->offset, copyLen);
          state->offset += copyLen;
          written += copyLen;

          if (state->offset >= sizeof(kFooter) - 1)
          {
            state->cam->returnFrame(state->fb);
            state->fb = nullptr;
            state->offset = 0;
            state->headerLen = 0;
            state->headerOffset = 0;
            state->footerPending = false;
          }

          if (copyLen == 0)
          {
            break;
          }
        }

        return written;
      });

  resp->addHeader("Access-Control-Allow-Origin", "*");
  resp->addHeader("Cache-Control", "no-cache");
  req->send(resp);
}
