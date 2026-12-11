#include <DFPlayerMini_Fast.h>

HardwareSerial mySerial(2);
DFPlayerMini_Fast myDFPlayer;

void setup() {
  Serial.begin(115200);
  delay(1500);

  mySerial.begin(9600, SERIAL_8N1, 17, 16);   // RX=17, TX=16
  myDFPlayer.begin(mySerial, false);

  delay(300);
  for (int i = 0; i < 3; i++) {               // трижды — чтобы точно дошло
    myDFPlayer.volume(30);
    delay(150);
  }

  Serial.println("Ready: введите 2 цифры — папка + трек");
  Serial.println("  пример: 23 = папка 02, трек 003.mp3");
}

void loop() {
  // Ждём первую цифру (папка)
  if (!Serial.available()) return;
  char c1 = Serial.read();
  if (c1 < '1' || c1 > '9') return;

  // Ждём вторую цифру (трек) — до 2 секунд
  unsigned long t = millis();
  while (!Serial.available()) {
    if (millis() - t > 2000) {
      Serial.println("таймаут: нужна вторая цифра");
      return;
    }
  }
  char c2 = Serial.read();
  if (c2 < '1' || c2 > '9') {
    Serial.println("вторая цифра должна быть 1..9");
    return;
  }

  uint8_t folder = c1 - '0';
  uint8_t track  = c2 - '0';

  myDFPlayer.volume(30);
  delay(30);
  myDFPlayer.playFolder(folder, track);       // папка 0X, файл 00Y.mp3

  Serial.print(">> PLAY 0");
  Serial.print(folder);
  Serial.print("/00");
  Serial.println(track);
}