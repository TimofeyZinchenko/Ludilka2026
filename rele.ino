const int relayPin = 27;  // Подключено к GPIO 27

void setup() {
  Serial.begin(115200);
  pinMode(relayPin, OUTPUT);

  // Начальное состояние: реле выключено (контакт разомкнут)
  digitalWrite(relayPin, LOW);
}

void loop() {
  // Включаем реле: подаём HIGH для NC-контакта
  digitalWrite(relayPin, HIGH);
  Serial.println("Relay ON (NC contact closed)");
  delay(5000);  // Держим 5 секунд

  // Выключаем реле: подаём LOW для NC-контакта
  digitalWrite(relayPin, LOW);
  Serial.println("Relay OFF (NC contact open)");
  delay(5000);  // Пауза 5 секунд
}
