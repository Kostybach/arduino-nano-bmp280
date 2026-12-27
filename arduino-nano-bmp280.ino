#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP280.h>
#include <Adafruit_AHTX0.h>

// BMP280: температура, давление, высота (I2C, адрес 0x76 или 0x77)
Adafruit_BMP280 bmp;
// AHT20: температура, влажность (I2C, адрес 0x38)
Adafruit_AHTX0 aht;

// Давление на уровне моря (гПа), для расчёта высоты
const float SEA_LEVEL_HPA = 1013.25;

bool bmpOk = false;
bool ahtOk = false;

void setup() {
  Serial.begin(9600);
  Serial.println("Старт: BMP280 + AHT20");

  Wire.begin();

  // --- BMP280 (пробуем 0x76 и 0x77) ---
  bmpOk = bmp.begin(0x76);
  if (!bmpOk) bmpOk = bmp.begin(0x77);

  if (bmpOk) {
    bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,      // режим работы
                    Adafruit_BMP280::SAMPLING_X2,      // оверсемплинг температуры
                    Adafruit_BMP280::SAMPLING_X16,     // оверсемплинг давления
                    Adafruit_BMP280::FILTER_X16,       // фильтр
                    Adafruit_BMP280::STANDBY_MS_500);  // пауза между измерениями
    Serial.println("BMP280: OK");
  } else {
    Serial.println("BMP280: не найден (проверьте адрес 0x76/0x77, провода, питание)");
  }

  // --- AHT20 (адрес 0x38) ---
  ahtOk = aht.begin();
  if (ahtOk) {
    Serial.println("AHT20: OK");
  } else {
    Serial.println("AHT20: не найден (проверьте адрес 0x38, провода, питание)");
  }
}

void loop() {
  // AHT20 опрашиваем не чаще 1 раза в секунду
  sensors_event_t humidityEvent, tempEvent;
  bool gotAht = false;
  if (ahtOk) {
    gotAht = aht.getEvent(&humidityEvent, &tempEvent);
  }

  // Снимаем значения один раз за цикл
  float tBmp = bmpOk ? bmp.readTemperature() : NAN;
  float pBmp = bmpOk ? bmp.readPressure() / 100.0f : NAN;
  float altBmp = bmpOk ? bmp.readAltitude(SEA_LEVEL_HPA) : NAN;
  float tAht = gotAht ? tempEvent.temperature : NAN;
  float rhAht = gotAht ? humidityEvent.relative_humidity : NAN;

  // --- Читаемый вывод для Монитора порта ---
  Serial.println("--------------------");

  if (bmpOk) {
    Serial.print("BMP280 | T: "); Serial.print(tBmp, 2); Serial.print(" C");
    Serial.print(" | P: "); Serial.print(pBmp, 2); Serial.print(" гПа");
    Serial.print(" | H: "); Serial.print(altBmp, 2); Serial.println(" м");
  } else {
    Serial.println("BMP280 | нет данных");
  }

  if (gotAht) {
    Serial.print("AHT20  | T: "); Serial.print(tAht, 2); Serial.print(" C");
    Serial.print(" | Влажность: "); Serial.print(rhAht, 1); Serial.println(" %");
  } else {
    Serial.println("AHT20  | нет данных");
  }

  // --- Машиночитаемая строка для Windows-приложения ---
  Serial.print("DATA|T_BMP="); Serial.print(tBmp, 2);
  Serial.print(";P=");         Serial.print(pBmp, 2);
  Serial.print(";ALT=");       Serial.print(altBmp, 2);
  Serial.print(";T_AHT=");     Serial.print(tAht, 2);
  Serial.print(";RH=");        Serial.print(rhAht, 1);
  Serial.println();

  delay(1000);
}
