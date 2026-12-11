// Farm kit: Waveshare ESP32-S3 8-relay board (relays via TCA9554, RS485 on board) + PR-3002 air/light sensor +
// 3-in-1 soil probe, valve and pump on two relays, controlled from ThingsBoard.
// The board only measures, switches and keeps itself safe; every watering decision is made in ThingsBoard
// (rule chain "Kit control", course/README.md). Protocol and wiring: firmware/farm-kit/README.md.
// Hardware code follows the course labs LAB07 (Modbus sensors) and LAB08 (TCA9554 relays).
//
// Libraries (Arduino Library Manager): PubSubClient (Nick O'Leary) 2.8, ArduinoJson 7.x.
// Board: esp32 core 3.x, "ESP32S3 Dev Module", USB CDC On Boot: Enabled.

// กำหนดขาเซนเซอร์ฝุ่น
const int measurePin = A0; // ขาอ่านค่า Analog จากเซนเซอร์
const int ledPower = 12;   // ขาควบคุมหลอด IR ในเซนเซอร์

// กำหนดขา LED แสดงสถานะ 4 สี
const int ledGreen = 2;    // ปกติ
const int ledBlue = 3;     // เริ่มมีฝุ่น
const int ledYellow = 4;   // เริ่มอันตราย
const int ledRed = 5;      // อันตรายมาก

// ตัวแปรสำหรับเวลาในการอ่านค่าเซนเซอร์ (ตามสเปกของ Sharp GP2Y1014AU0F)
const int samplingTime = 280;
const int deltaTime = 40;
const int sleepTime = 9680;

float voMeasured = 0;
float calcVoltage = 0;
float dustDensity = 0;

void setup() {
  Serial.begin(9600);
 
  // ตั้งค่าโหมดของขาเซนเซอร์และ LED
  pinMode(ledPower, OUTPUT);
  pinMode(ledGreen, OUTPUT);
  pinMode(ledBlue, OUTPUT);
  pinMode(ledYellow, OUTPUT);
  pinMode(ledRed, OUTPUT);
}

void loop() {
  // 1. กระบวนการยิงแสง IR และอ่านค่า
  digitalWrite(ledPower, LOW); // เปิดหลอด IR
  delayMicroseconds(samplingTime); // รอ 280 us

  voMeasured = analogRead(measurePin); // อ่านค่าสัญญาณฝุ่น

  delayMicroseconds(deltaTime); // รอ 40 us
  digitalWrite(ledPower, HIGH); // ปิดหลอด IR
  delayMicroseconds(sleepTime); // พัก 9680 us

  // 2. คำนวณค่าเป็นโวลต์ (0-5V)
  calcVoltage = voMeasured * (5.0 / 1024.0);

  // 3. แปลงโวลต์เป็นความหนาแน่นของฝุ่น (หน่วย ug/m3)
  dustDensity = (0.17 * calcVoltage - 0.1) * 1000;

  // ป้องกันค่าติดลบเมื่ออากาศสะอาดมาก
  if (dustDensity < 0) {
    dustDensity = 0;
  }

  Serial.print("Dust Density: ");
  Serial.print(dustDensity);
  Serial.println(" ug/m3");

  // 4. รีเซ็ตไฟ LED ทุกดวงให้ดับก่อน
  digitalWrite(ledGreen, LOW);
  digitalWrite(ledBlue, LOW);
  digitalWrite(ledYellow, LOW);
  digitalWrite(ledRed, LOW);

  // 5. เงื่อนไขการเปิด LED ตามระดับฝุ่น (ปรับตัวเลขเกณฑ์ได้ตามต้องการ)
  if (dustDensity <= 35.0) {
    // ระดับ 1: ปกติ (0 - 35 ug/m3) -> ไฟเขียวติด
    digitalWrite(ledGreen, HIGH);
    Serial.println("Status: Normal (Green)");
  }
  else if (dustDensity > 35.0 && dustDensity <= 75.0) {
    // ระดับ 2: เริ่มมีฝุ่น (36 - 75 ug/m3) -> ไฟฟ้าติด
    digitalWrite(ledBlue, HIGH);
    Serial.println("Status: Starting to have dust (Blue)");
  }
  else if (dustDensity > 75.0 && dustDensity <= 150.0) {
    // ระดับ 3: เริ่มอันตราย (76 - 150 ug/m3) -> ไฟเหลืองติด
    digitalWrite(ledYellow, HIGH);
    Serial.println("Status: Dangerous (Yellow)");
  }
  else {
    // ระดับ 4: อันตรายมาก (มากกว่า 150 ug/m3) -> ไฟแดงติด
    digitalWrite(ledRed, HIGH);
    Serial.println("Status: VERY DANGEROUS! (Red)");
  }
 
  Serial.println("-------------------------");
 
  // หน่วงเวลา 1 วินาทีก่อนอ่านค่ารอบต่อไป
  delay(1000);
}
