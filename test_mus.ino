#include <DFPlayerMini_Fast.h>
#include <SoftwareSerial.h>

SoftwareSerial dfSerial(10, 11); // DFP TX -> D10, DFP RX -> D11 (через 1 кОм)
DFPlayerMini_Fast df;

bool pingDF() {
  df.volume(15); delay(200);
  if (df.currentVolume() == 15) return true;
  df.volume(20); delay(200);
  return df.currentVolume() == 20;
}

void fullReport() {
  Serial.println(F("--------- REPORT ---------"));

  Serial.print(F("[1] ping (vol set->read) : "));
  bool p = pingDF();
  Serial.println(p ? F("OK") : F("NO REPLY"));
  if (!p) {
    Serial.println(F("    ^^^ UART не отвечает. Проверь питание, TX/RX и резистор 1 кОм."));
    return;
  }

  Serial.print(F("[2] current volume      : "));
  Serial.println(df.currentVolume());

  Serial.print(F("[3] is playing?         : "));
  Serial.println(df.isPlaying() ? F("YES") : F("NO"));

  Serial.print(F("[3b] current mode       : "));
  Serial.println(df.currentMode()); // 1=SD, 2=USB, и т.д.

  uint16_t files   = df.numSdTracks();
  uint16_t folders = df.numFolders();
  Serial.print(F("[4] total tracks on SD  : "));
  Serial.println(files);
  Serial.print(F("[5] total folders on SD : "));
  Serial.println(folders);
  if (files == 0) {
    Serial.println(F("    ^^^ SD пустая / нет / не FAT32 / файлы не .mp3"));
  }

  // Пробуем проиграть папку 01 трек 001
  Serial.print(F("[6] playFolder(1,1)     : "));
  df.volume(15);
  delay(100);
  df.playFolder(1, 1);
  delay(1500);
  Serial.print(F("isPlaying="));
  Serial.print(df.isPlaying() ? F("YES") : F("NO"));
  Serial.print(F("  mode="));
  Serial.println(df.currentMode());

  if (df.isPlaying()) {
    Serial.println(F("    ^^^ OK — играет. Если тишина -> проверь динамик (SPK1/SPK2)"));
  } else if (files > 0) {
    Serial.println(F("    ^^^ Не заиграло. Возможно, нет папки 01/001.mp3"));
  }

  Serial.println(F("--------------------------"));
}

void setup() {
  Serial.begin(9600);
  delay(500);
  Serial.println(F("\n=== DFPlayer Mini Diagnostic (Fast lib) ==="));

  dfSerial.begin(9600);
  delay(2000); // DFP долго стартует

  Serial.print(F("begin()... "));
  bool ok = df.begin(dfSerial, true);
  Serial.println(ok ? F("OK") : F("FAIL"));

  delay(500);
  df.volume(15);
  delay(200);
  fullReport();
}

void loop() {
  // ... (остальной код цикла можно оставить как есть, заменив readState() на isPlaying())
}