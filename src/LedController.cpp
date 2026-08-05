#include "LedController.h"
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <FastLED.h>


#define FRAMES_PER_SECOND 120
#define COLOR_ORDER  GRB
#define DATA_PIN  2

uint8_t currentEffect = 1;
constexpr uint8_t NUM_EFFECTS = 8;
const char* EFFECT_NAMES[NUM_EFFECTS] = {
  "Solid", "Rainbow", "Glitter", "Confetti", "Sinelon", "Fire", "Theater Chase", "Twinkle"
};

struct TwinkleState {
  CHSV  color;       // current hue/sat, value (brightness) is animated
  int   brightness;  // 0-255
  uint8_t speed;      // how fast this LED fades (higher = faster)
  bool  fadingIn;    // true = fading up, false = fading down
};

TwinkleState twinkles[NUM_LEDS];

const uint8_t RELIGHT_CHANCE = 40;

CHSV randomTwinkleColor() {
  // Full random hue, high saturation, full value — vivid "bulb" colors
  return CHSV(random8(), 180 + random8(76), 255);
}


// start on rainbow
uint8_t brightness = 80;
CRGB solidColor = CRGB::Red;
bool autoCycle = false;
uint32_t lastCycleTime = 0;
const uint16_t cycleIntervalMs = 10000;
uint8_t gHue = 0;
CRGB leds[NUM_LEDS];

LedController::LedController() : server(80), ledState(false) {}

const char INDEX_HTML[] PROGMEM = R"HTMLPAGE(
<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>LED Strip Controller</title>
<style>
  :root { color-scheme: dark; }
  body {
    font-family: -apple-system, Segoe UI, Roboto, sans-serif;
    background: #111318; color: #f0f0f0;
    margin: 0; padding: 24px 16px 60px;
    display: flex; justify-content: center;
  }
  .card {
    width: 100%; max-width: 420px;
  }
  h1 { font-size: 1.3rem; margin-bottom: 4px; }
  .sub { color: #9aa0ab; font-size: 0.85rem; margin-bottom: 20px; }
  h2 { font-size: 0.85rem; text-transform: uppercase; letter-spacing: .05em;
       color: #9aa0ab; margin: 24px 0 10px; }
  .grid { display: grid; grid-template-columns: repeat(2, 1fr); gap: 8px; }
  button {
    background: #1d2029; color: #f0f0f0; border: 1px solid #2c303c;
    border-radius: 10px; padding: 12px 10px; font-size: 0.95rem;
    cursor: pointer; transition: background .15s, border-color .15s;
  }
  button:hover { border-color: #4a90ff; }
  button.active { background: #2b3d66; border-color: #4a90ff; }
  .colors { display: grid; grid-template-columns: repeat(7, 1fr); gap: 8px; }
  .swatch {
    width: 100%; aspect-ratio: 1; border-radius: 50%; border: 2px solid #2c303c;
    cursor: pointer; padding: 0;
  }
  .slider-row { display: flex; align-items: center; gap: 12px; }
  input[type=range] { flex: 1; accent-color: #4a90ff; }
  #brightVal { width: 40px; text-align: right; font-variant-numeric: tabular-nums; }
  .toggle-row { display: flex; align-items: center; justify-content: space-between;
    background: #1d2029; border: 1px solid #2c303c; border-radius: 10px; padding: 12px 14px; }
  .switch { position: relative; width: 46px; height: 26px; }
  .switch input { opacity: 0; width: 0; height: 0; }
  .slider-bg { position: absolute; inset: 0; background: #2c303c; border-radius: 999px; transition: .15s; }
  .slider-bg:before { content: ""; position: absolute; height: 20px; width: 20px; left: 3px; top: 3px;
    background: white; border-radius: 50%; transition: .15s; }
  input:checked + .slider-bg { background: #4a90ff; }
  input:checked + .slider-bg:before { transform: translateX(20px); }
  footer { margin-top: 24px; font-size: 0.75rem; color: #5c6270; text-align: center; }
</style>
</head>
<body>
<div class="card">
  <h1>LED Strip Controller</h1>
  <div class="sub" id="statusLine">connecting…</div>

  <h2>Effect</h2>
  <div class="grid" id="effectGrid"></div>

  <h2>Brightness</h2>
  <div class="slider-row">
    <input type="range" id="brightSlider" min="0" max="255" value="80">
    <span id="brightVal">80</span>
  </div>

  <h2>Solid Color</h2>
  <div class="colors" id="colorRow"></div>

  <h2>Auto-cycle</h2>
  <div class="toggle-row">
    <span>Cycle through effects every 10s</span>
    <label class="switch">
      <input type="checkbox" id="cycleToggle">
      <span class="slider-bg"></span>
    </label>
  </div>

  <footer>ESP32 · FastLED · PlatformIO</footer>
</div>

<script>
const effects = ["Solid","Rainbow","Glitter","Confetti","Sinelon","Fire","Theater Chase","Twinkle"];
const colors  = [
  ["red","#e5433f"], ["green","#3fbf5e"], ["blue","#3f7fe5"], ["white","#f5f5f5"],
  ["purple","#9a4fe0"], ["orange","#f0923a"], ["yellow","#f0d63a"]
];

const effectGrid = document.getElementById('effectGrid');
effects.forEach((name, i) => {
  const b = document.createElement('button');
  b.textContent = name;
  b.dataset.index = i;
  b.onclick = () => setEffect(i);
  effectGrid.appendChild(b);
});

const colorRow = document.getElementById('colorRow');
colors.forEach(([name, hex]) => {
  const b = document.createElement('button');
  b.className = 'swatch';
  b.style.background = hex;
  b.title = name;
  b.onclick = () => setColor(name);
  colorRow.appendChild(b);
});

const brightSlider = document.getElementById('brightSlider');
const brightVal = document.getElementById('brightVal');
brightSlider.oninput = () => { brightVal.textContent = brightSlider.value; };
brightSlider.onchange = () => setBrightness(brightSlider.value);

const cycleToggle = document.getElementById('cycleToggle');
cycleToggle.onchange = () => setCycle(cycleToggle.checked);

function highlightEffect(idx) {
  [...effectGrid.children].forEach((b, i) => b.classList.toggle('active', i == idx));
}

function setEffect(i) {
  fetch('/effect?value=' + i).then(refresh);
}
function setBrightness(v) {
  fetch('/brightness?value=' + v).then(refresh);
}
function setColor(name) {
  fetch('/color?value=' + name).then(refresh);
}
function setCycle(on) {
  fetch('/cycle?value=' + (on ? 1 : 0)).then(refresh);
}

function refresh() {
  fetch('/status').then(r => r.json()).then(s => {
    highlightEffect(s.effect);
    brightSlider.value = s.brightness;
    brightVal.textContent = s.brightness;
    cycleToggle.checked = s.autoCycle;
    document.getElementById('statusLine').textContent =
      effects[s.effect] + ' · brightness ' + s.brightness + (s.autoCycle ? ' · auto-cycling' : '');
  }).catch(() => {
    document.getElementById('statusLine').textContent = 'connection lost…';
  });
}

refresh();
setInterval(refresh, 4000);
</script>
</body>
</html>
)HTMLPAGE";

bool LedController::start() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected");
    return false;
  }

  server.on("/", [this]() { this->handleRoot(); });
  server.on("/color", [this]() { this->handleSetColor(); });
  server.on("/status", [this]() { this->handleStatus(); });
  server.on("/effect", [this]() { this->handleSetEffect(); });
  server.on("/brightness", [this]() { this->handleSetBrightness(); });
  server.on("/cycle", [this]() { this->handleToggleCycle(); });

  FastLED.addLeds<LED_TYPE, DATA_PIN, COLOR_ORDER>(leds, NUM_LEDS)
           .setCorrection(TypicalLEDStrip);
  FastLED.setBrightness(brightness);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, 2000);
  server.begin();

  return true;
}

void LedController::handleLoop() {
  server.handleClient();
  runCurrentEffect();
  FastLED.show();
  FastLED.delay(1000 / FRAMES_PER_SECOND);

  EVERY_N_MILLISECONDS(20) { gHue++; } // slowly cycle base hue

  if (autoCycle && millis() - lastCycleTime > cycleIntervalMs) {
    lastCycleTime = millis();
    currentEffect = (currentEffect + 1) % NUM_EFFECTS;
  }
}

void LedController::handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void LedController::handleSetEffect() {
  if (server.hasArg("value")) {
    int v = server.arg("value").toInt();
    if (v >= 0 && v < NUM_EFFECTS) currentEffect = v;
  }
  handleStatus();
}

void LedController::handleSetBrightness() {
  if (server.hasArg("value")) {
    int v = server.arg("value").toInt();
    brightness = constrain(v, 0, 255);
    FastLED.setBrightness(brightness);
  }
  handleStatus();
}

void LedController::applyColorByName(String name) {
  currentEffect = 0;
  if (name == "red")         solidColor = CRGB::Red;
  else if (name == "green")  solidColor = CRGB::Green;
  else if (name == "blue")   solidColor = CRGB::Blue;
  else if (name == "white")  solidColor = CRGB::White;
  else if (name == "purple") solidColor = CRGB::Purple;
  else if (name == "orange") solidColor = CRGB::Orange;
  else if (name == "yellow") solidColor = CRGB::Yellow;
}

void LedController::handleToggleCycle() {
  if (server.hasArg("value")) {
    autoCycle = server.arg("value").toInt() != 0;
    lastCycleTime = millis();
  }
  handleStatus();
}

void LedController::handleStatus() {
  String json = "{";
  json += "\"effect\":" + String(currentEffect) + ",";
  json += "\"effectName\":\"" + String(EFFECT_NAMES[currentEffect]) + "\",";
  json += "\"brightness\":" + String(brightness) + ",";
  json += "\"autoCycle\":" + String(autoCycle ? "true" : "false");
  json += "}";
  server.send(200, "application/json", json);
}

void LedController::handleSetColor() {
  if (server.hasArg("value")) {
    applyColorByName(server.arg("value"));
  }
  handleStatus();
}

void LedController::effectSolid() {
  fill_solid(leds, NUM_LEDS, solidColor);
  FastLED.show();
}

void LedController::effectTheaterChase() {
  fadeToBlackBy(leds, NUM_LEDS, 64);
  int offset = (millis() / 100) % 3;
  for (int i = offset; i < NUM_LEDS; i += 3) {
    leds[i] = CHSV(gHue, 255, 255);
  }
}

void LedController::effectFire() {
  // Simple fire simulation (Fire2012 by Mark Kriegsman, adapted)
  static byte heat[NUM_LEDS];
  const uint8_t COOLING = 55;
  const uint8_t SPARKING = 120;

  for (int i = 0; i < NUM_LEDS; i++) {
    heat[i] = qsub8(heat[i], random8(0, ((COOLING * 10) / NUM_LEDS) + 2));
  }
  for (int k = NUM_LEDS - 1; k >= 2; k--) {
    heat[k] = (heat[k - 1] + heat[k - 2] + heat[k - 2]) / 3;
  }
  if (random8() < SPARKING) {
    int y = random8(7);
    heat[y] = qadd8(heat[y], random8(160, 255));
  }
  for (int j = 0; j < NUM_LEDS; j++) {
    leds[j] = HeatColor(heat[j]);
  }
}

void LedController::effectSinelon() {
  fadeToBlackBy(leds, NUM_LEDS, 20);
  int pos = beatsin16(13, 0, NUM_LEDS - 1);
  leds[pos] += CHSV(gHue, 255, 192);
}

void LedController::effectRainbow() {
  fill_rainbow(leds, NUM_LEDS, gHue, 7);
}

void LedController::effectRainbowGlitter() {
  effectRainbow();
  if (random8() < 80) {
    leds[random16(NUM_LEDS)] += CRGB::White;
  }
}

void LedController::effectConfetti() {
  fadeToBlackBy(leds, NUM_LEDS, 10);
  int pos = random16(NUM_LEDS);
  leds[pos] += CHSV(gHue + random8(64), 200, 255);
}

void LedController::runCurrentEffect() {
  switch (currentEffect) {
    case 0: this->effectSolid(); break;
    case 1: this->effectRainbow(); break;
    case 2: this->effectRainbowGlitter(); break;
    case 3: this->effectConfetti(); break;
    case 4: this->effectSinelon();  break;
    case 5: this->effectFire();  break;
    case 6: this->effectTheaterChase();  break;
    case 7: this->effectTwinkle(); break;
    default: this->effectRainbow();  break;
  }
}

void initTwinkles() {
  for (int i = 0; i < NUM_LEDS; i++) {
    twinkles[i].color      = randomTwinkleColor();
    twinkles[i].speed      = random8(2, 9);      // 2-8 brightness units per frame
    twinkles[i].brightness = random8(0, 255);    // stagger starting phases
    twinkles[i].fadingIn   = random8(2);         // randomly start up or down
  }
}

void updateTwinkles() {
  for (int i = 0; i < NUM_LEDS; i++) {
    TwinkleState &t = twinkles[i];

    if (t.fadingIn) {
      t.brightness += t.speed;
      if (t.brightness >= 255) {
        t.brightness = 255;
        t.fadingIn = false;   // reached peak, start fading down
      }
    } else {
      t.brightness -= t.speed;
      if (t.brightness <= 0) {
        t.brightness = 0;
        if (random8() < RELIGHT_CHANCE) {
          // Pick a fresh random color/speed and relight
          t.color = randomTwinkleColor();
          t.speed = random8(2, 9);
          t.fadingIn = true;
        }
        // else: stays dark this frame, may relight on a later frame
      }
    }

    CHSV c = t.color;
    c.v = t.brightness;
    leds[i] = c;
  }
}

void LedController::effectTwinkle() {
  initTwinkles();
  updateTwinkles();
}