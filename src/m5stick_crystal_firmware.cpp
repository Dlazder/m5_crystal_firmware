#include "./system/globals.h"
#include "./system/utils.h"
#include "./system/serialCommandHandler.h"
#include "./system/functions.h"
#include "./system/switcher.h"

void setup() {
  deviceInit();
  hasImu = (DEVICE.Imu.getType() != m5::imu_none);
  Serial.begin(115200);
  Serial.printf("[DEBUG] Detected board: %d (14=M5Cardputer, 24=M5CardputerADV)\n", (int)DEVICE.getBoard());
  Serial.printf("[DEBUG] SDA=%d  SCL=%d\n", SDA, SCL);
  preferences.begin("storage", false);
  Settings::load();

  // GPIO UART — also accepts serial commands (in addition to USB Serial).
  Serial2.begin(UartCfg::baud, SERIAL_8N1, UartCfg::rx, UartCfg::tx);
  Serial2.setTimeout(50);

  // Put display sprites in PSRAM when the board has it (e.g. M5StickC Plus2):
  // frees ~45 KB of internal RAM for WiFi/BLE/speaker without any runtime
  // memory juggling. M5GFX falls back to internal RAM if PSRAM is absent.
  bool usePsram = psramFound();
  if (usePsram) {
    canvas.setPsram(true);
    statusBarCanvas.setPsram(true);
  }
  Serial.printf("[DEBUG] PSRAM: %s, free=%u, heap=%u\n",
    usePsram ? "yes" : "no", (unsigned)ESP.getFreePsram(), (unsigned)ESP.getFreeHeap());

  // RGB332 sprite keeps the buffer at half size (see canvasColorDepth in globals.h).
  canvas.setColorDepth(canvasColorDepth);
  canvas.createSprite(DISP.width(), DISP.height() - getStatusBarHeight());
  canvas.setTextColor(FGCOLOR, BGCOLOR);
  canvas.setTextSize(MEDIUM_TEXT);
  canvas.setTextWrap(false);

  statusBarCanvas.createSprite(DISP.width(), 20);
  statusBarCanvas.setTextColor(FGCOLOR, BGCOLOR);

  DEVICE.Speaker.begin();
  drawStartupScreen();
  Wire.setClock(10000);
  Wire.setTimeout(100);
  delay(500);
  // When starting the firmware, the state of the pressed btnPWR is stuck, which is why the menu scrolls. We update the state of the buttons to avoid this.
  DEVICE.update();

  soundStartup();

  // Warm up speaker DMA buffers before WiFi takes memory.
  DEVICE.Speaker.begin();
  DEVICE.Speaker.end();

  // Initialize WiFi driver once at boot so its memory is allocated before BLE.
  // This prevents ESP_ERR_NO_MEM when switching between WiFi and BLE at runtime.
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(false);

  DISP.clear();
}

void loop() {
  globalTimer = millis();
  deviceUpdate();

  dimmerUpdate();

  if (statusBar) {
    statusBarLoop();
  }

  // Serial command handlers — skipped while the terminal is active, since the
  // terminal reads both USB and GPIO UART itself (and runs commands from them).
  // Must run right before switcher(): /up /down /select /back emulate button
  // presses via one-shot flags, and dimmerUpdate() above also consumes those
  // flags, so running it after dimmerUpdate() would make the flag a no-op.
  if (process != PID::UART_TERMINAL) {
    handleSerialCommands(Serial);
    handleSerialCommands(Serial2);
  }

  /* global process functions switcher */
  switcher();

  // If webDataRequested = true, this means that the process function has not yet updated the response variable.
  // Once the value is updated, the variable will become false. Until this happens, we do not process requests so as not to send outdated information to the client.
  if (isWebInterfaceEnabled && !webDataRequested) {
    webServer.handleClient();
  }

  // Yields the CPU for 1 tick so FreeRTOS can run the idle task between
  // iterations — without this, loop() never blocks and the scheduler never
  // sees idle time, which keeps automatic frequency scaling / light sleep
  // from engaging even when nothing is happening (button polling, etc.).
  delay(1);
}