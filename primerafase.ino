#include <Arduino.h>
#include <FS.h>
#include <SD.h>
#include <SPI.h>
#include "driver/i2s.h"
#include "BluetoothSerial.h"

BluetoothSerial SerialBT;

// === Pines ===
#define SD_CS     5
#define I2S_BCLK  26
#define I2S_LRC   27
#define I2S_DOUT  25

#define VIB1 32
#define VIB2 33
#define VIB3 34
#define SW87 36   // 🔹 pin digital para DO del SW-87

#define MOTOR_PIN 14
#define LED_PIN   12

// === I2S ===
#define I2S_NUM         I2S_NUM_0
#define I2S_SAMPLE_RATE 44100
#define I2S_BUFFER_SIZE 2048

// === Audio ===
String currentFile = "/0001.wav";
File audioFile;
bool playingAudio = false;

// === Motor y LED ===
bool motorEnabled = false;
bool ledEnabled = false;
unsigned long motorStartTime = 0;
const unsigned long motorDuration = 10000; // 10s
unsigned long ledStartTime = 0;
const unsigned long ledDuration = 8000;   // 8s

// === Secuencia de acciones ===
enum Action { ACTION_NONE = 0, ACTION_AUDIO, ACTION_MOTOR, ACTION_LED };
Action currentAction = ACTION_NONE;
bool actionInProgress = false;

// === Sensores (antirebote) ===
int lastTotal = 0;
unsigned long lastTriggerMillis = 0;
const unsigned long triggerDebounce = 500; // 0.5s

// === Inicializar I2S ===
void i2sInit() {
  i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = I2S_SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = 0,
    .dma_buf_count = 8,
    .dma_buf_len = 1024,
    .use_apll = false,
    .tx_desc_auto_clear = true,
    .fixed_mclk = -1
  };

  i2s_pin_config_t pin_config = {
    .bck_io_num = I2S_BCLK,
    .ws_io_num = I2S_LRC,
    .data_out_num = I2S_DOUT,
    .data_in_num = I2S_PIN_NO_CHANGE
  };

  i2s_driver_uninstall(I2S_NUM);
  i2s_driver_install(I2S_NUM, &i2s_config, 0, NULL);
  i2s_set_pin(I2S_NUM, &pin_config);
  i2s_set_clk(I2S_NUM, I2S_SAMPLE_RATE, I2S_BITS_PER_SAMPLE_16BIT, I2S_CHANNEL_STEREO);
}

// === Secuencia fija ===
Action getNextInSequence(Action a) {
  if (a == ACTION_NONE) return ACTION_AUDIO;
  if (a == ACTION_AUDIO) return ACTION_MOTOR;
  if (a == ACTION_MOTOR) return ACTION_LED;
  return ACTION_AUDIO; // vuelve al audio
}

// === Audio ===
void playWavFromSD(String filename) {
  if (filename[0] != '/') filename = "/" + filename;
  if (!filename.endsWith(".wav")) filename += ".wav";

  if (!SD.exists(filename)) {
    SerialBT.println("ERROR:NOTFOUND");
    actionInProgress = false;
    return;
  }

  if (audioFile) audioFile.close();
  audioFile = SD.open(filename);
  if (!audioFile) {
    SerialBT.println("ERROR:OPEN");
    actionInProgress = false;
    return;
  }

  if (audioFile.size() > 44) audioFile.seek(44);

  playingAudio = true;
  currentAction = ACTION_AUDIO;
  actionInProgress = true;
  SerialBT.println("PLAYING:" + filename);
}

void stopAudio() {
  if (audioFile) { audioFile.close(); audioFile = File(); }
  playingAudio = false;
  actionInProgress = false;
  SerialBT.println("AUDIO_DONE");
}

// === Motor ===
void startMotor() {
  motorEnabled = true;
  motorStartTime = millis();
  digitalWrite(MOTOR_PIN, HIGH);
  currentAction = ACTION_MOTOR;
  actionInProgress = true;
  SerialBT.println("MOTOR_ON");
}

void updateMotor() {
  if (motorEnabled && millis() - motorStartTime >= motorDuration) {
    motorEnabled = false;
    digitalWrite(MOTOR_PIN, LOW);
    actionInProgress = false;
    SerialBT.println("MOTOR_DONE");
  }
}

// === LED ===
void startLED() {
  ledEnabled = true;
  ledStartTime = millis();
  digitalWrite(LED_PIN, HIGH);
  currentAction = ACTION_LED;
  actionInProgress = true;
  SerialBT.println("LED_ON");
}

void updateLED() {
  if (ledEnabled && millis() - ledStartTime >= ledDuration) {
    ledEnabled = false;
    digitalWrite(LED_PIN, LOW);
    actionInProgress = false;
    SerialBT.println("LED_DONE");
  }
}

// === Bluetooth Commands ===
void handleBluetooth() {
  if (!SerialBT.available()) return;
  String cmd = SerialBT.readStringUntil('\n');
  cmd.trim();

    if (cmd.startsWith("PLAY:")) {
    playWavFromSD(cmd.substring(5));
  } else if (cmd == "STOP") {
    stopAudio();
  } else if (cmd == "MOTOR_ON") {>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>zzzzzzzzzzzzzzzzzzzzzzzz                                                                                                                                                                                                                                                                                                                                                                                                                                                                                          VCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCBBXFFFFFFFFFFWE
    startMotor();
  } else if (cmd == "MOTOR_OFF") {
    motorEnabled = false;
    digitalWrite(MOTOR_PIN, LOW);
    actionInProgress = false;
    SerialBT.println("MOTOR_OFF");
  } else if (cmd == "LED_ON") {
    startLED();
  } else if (cmd == "LED_OFF") {
    ledEnabled = false;
    digitalWrite(LED_PIN, LOW);
    actionInProgress = false;
    SerialBT.println("LED_OFF");
  } else if (cmd == "LIST") {
    SerialBT.println("FILES:0001.wav,Azul1.wav,Azul2.wav,Rosa1.wav,Rosa2.wav,Verde1.wav,Verde2.wav");
  }
}


// === Sensores ===
void checkSensors() {
  int s1 = digitalRead(VIB1);
  int s2 = digitalRead(VIB2);
  int s3 = digitalRead(VIB3);
  int sw87_state = digitalRead(SW87);   // lectura digital del SW-87
  int total = s1 + s2 + s3;

  unsigned long now = millis();
  bool triggered = false;
  if (total > 0 && lastTotal == 0 && (now - lastTriggerMillis) > triggerDebounce) {
    triggered = true;
    lastTriggerMillis = now;
  }
  lastTotal = total;

  if (triggered && !actionInProgress) {
    Action nextAction = getNextInSequence(currentAction);
    if (nextAction == ACTION_AUDIO) playWavFromSD(currentFile);
    else if (nextAction == ACTION_MOTOR) startMotor();
    else if (nextAction == ACTION_LED) startLED();
  }

  // enviar estados a Flutter
  SerialBT.printf("SENSORS:%d,%d,%d,SW87:%d\n", s1, s2, s3, sw87_state);
}

// === Setup ===
void setup() {
  Serial.begin(115200);
  SerialBT.begin("PelucheSensorial");

  pinMode(VIB1, INPUT);
  pinMode(VIB2, INPUT);
  pinMode(VIB3, INPUT);
  pinMode(SW87, INPUT);

  pinMode(MOTOR_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);

  if (!SD.begin(SD_CS)) {
    Serial.println("⚠️ Error al iniciar SD");
    while (true) delay(1000);
  }

  i2sInit();
  Serial.println("Sistema listo");
}

// === Loop ===
void loop() {
  handleBluetooth();
  checkSensors();

  // Audio
  if (playingAudio && audioFile) {
    static uint8_t buffer[I2S_BUFFER_SIZE];
    size_t bytesRead = audioFile.read(buffer, I2S_BUFFER_SIZE);
    if (bytesRead > 0) {
      size_t bytesWritten;
      i2s_write(I2S_NUM, buffer, bytesRead, &bytesWritten, portMAX_DELAY);
    } else {
      stopAudio();
    }
  }

  // Motor
  if (currentAction == ACTION_MOTOR && actionInProgress) {
    updateMotor();
  }

  // LED
  if (currentAction == ACTION_LED && actionInProgress) {
    updateLED();
  }

  delay(10);
}







