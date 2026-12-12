#include <Wire.h>
#include <ESP32Servo.h>
#include <math.h>

// Front Right
#define FR_IN1 26
#define FR_IN2 25

// Front Left
#define FL_IN1 19
#define FL_IN2 27

// Rear Right
#define RR_IN1 23
#define RR_IN2 12

// Rear Left
#define RL_IN1 0
#define RL_IN2 15

int motorPins[8] = {
    FR_IN1, FR_IN2,
    FL_IN1, FL_IN2,
    RR_IN1, RR_IN2,
    RL_IN1, RL_IN2
};

// 실제 전진 방향이 반대인 모터만 -1로 바꾼다
int motorDirection[4] = {1, 1, 1, 1};

#define SDA_PIN 21
#define SCL_PIN 22
#define MPU_ADDR 0x68

/*
 * Back  :    0°
 * Left  :   90°
 * Front :  180°
 * Right :  270°
*/

/*
 * Byte 0       : Header (0x54)
 * Byte 1       : VerLen (0x2C)
 * Byte 2~3     : 회전 속도
 * Byte 4~5     : 시작 각도
 * Byte 6~41    : 거리 측정값 12개
 *                각 측정점 = 3 byte
 *                distance 2 byte + confidence 1 byte
 * Byte 42~43   : 끝 각도
 * Byte 44~45   : timestamp
 * Byte 46      : CRC
*/

#define LIDAR_RX 16

uint8_t packet[47];
uint16_t distances[360] = {0};

#define SERVO_PIN 14

Servo myServo;

#define BUZZER_PIN 5

#define MOTOR_FREQ  1000   // 1000 Hz
#define BUZZER_FREQ 2000   // 2000 Hz
#define RESOLUTION  8      // 8-bit: duty 0~255

// 배터리 측정 회로를 연결한 경우 ADC 핀과 기준값(mV)을 설정한다
#define BATTERY_PIN -1
#define BATTERY_THRESHOLD_MV 0

#define BASE_SPEED 120
#define TURN_SPEED 110
#define DISTANCE_THRESHOLD 320  // mm
#define FRONT_ANGLE 180
#define FRONT_WIDTH 25
#define SCAN_TIME 150           // ms
#define REVERSE_TIME 350        // ms
#define TURN_TIMEOUT 3000       // ms
#define ANGLE_TOLERANCE 3.0f    // deg
#define GYRO_DIRECTION -1      // LiDAR는 오른쪽 회전이 양수

int scanAngles[6] = {-30, 30, -60, 60, -90, 90};
float gyroBias = 0.0f;


// LiDAR가 low byte, high byte 순서로 보낸 2바이트를 하나의 16비트 정수로 합친다
uint16_t readUInt16(uint8_t low, uint8_t high) {
    return low | (high << 8);
}


// 지난 데이터를 비우고 현재 방향에서 각도별 새 거리를 저장한다
void readDistances() {
    while (Serial2.available()) {
        Serial2.read();
    }
    for (int degree = 0; degree < 360; degree++) {
        distances[degree] = 0;
    }

    size_t packetIndex = 0;
    unsigned long startedAt = millis();

    while (millis() - startedAt < SCAN_TIME) {
        int data = Serial2.read();
        if (data < 0) {
            delay(1);
            continue;
        }

        // packet의 첫 byte는 항상 0x54
        if (packetIndex == 0 && data != 0x54) {
            continue;
        }

        // 두 번째 byte가 0x2C인지 확인
        if (packetIndex == 1 && data != 0x2C) {
            if (data != 0x54) {
                packetIndex = 0;
            }
            continue;
        }

        packet[packetIndex] = data;
        packetIndex++;
        if (packetIndex < sizeof(packet)) {
            continue;
        }
        packetIndex = 0;

        // 시작 각도와 끝 각도는 각각 2바이트
        uint16_t startRaw = readUInt16(packet[4], packet[5]);
        uint16_t endRaw = readUInt16(packet[42], packet[43]);

        // 각도값은 0.01도 단위로 들어오므로 100으로 나눈다
        float startAngle = startRaw / 100.0f;
        float endAngle = endRaw / 100.0f;

        if (endAngle < startAngle) {
            endAngle += 360.0f;
        }

        // 한 packet에는 12개 측정점이 있으므로 시작점과 끝점 사이를 11구간으로 나눈다
        float angleStep = (endAngle - startAngle) / 11.0f;

        for (int i = 0; i < 12; i++) {
            // 각 측정점은 distance 2바이트 + confidence 1바이트로 구성
            int index = 6 + i * 3;

            // 거리값 2바이트를 mm 단위 정수로 변환
            uint16_t distance = readUInt16(packet[index], packet[index + 1]);

            // 측정 각도를 가장 가까운 정수 각도로 반올림
            float angle = startAngle + angleStep * i;
            int degree = (int)(angle + 0.5f) % 360;

            // 같은 각도에서는 0을 제외한 가장 가까운 거리를 저장한다.
            if (distance > 0 && (distances[degree] == 0 || distance < distances[degree])) {
                distances[degree] = distance;
            }
        }
    }
}


// 지정한 각도를 중심으로 가장 가까운 유효 거리를 구한다
uint16_t nearestDistance(int centerAngle) {
    uint16_t nearest = 0;
    for (int angle = centerAngle - FRONT_WIDTH; angle <= centerAngle + FRONT_WIDTH; angle++) {
        uint16_t distance = distances[angle];
        if (distance > 0 && (nearest == 0 || distance < nearest)) {
            nearest = distance;
        }
    }
    return nearest;
}


float readGyroZ() {
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x47);

    if (Wire.endTransmission(false) != 0) {
        return gyroBias;
    }

    if (Wire.requestFrom((uint8_t)MPU_ADDR, (size_t)2) != 2) {
        return gyroBias;
    }

    // Z축 자이로 값은 상위 8bit와 하위 8bit 두 바이트로 저장되어 있다
    uint8_t high = Wire.read();
    uint8_t low = Wire.read();
    int16_t gz_raw = (high << 8) | low;

    // deg/s로 변환
    float gz = gz_raw / 131.0f;
    return gz;
}


void setVelocity(int vL, int vR) {
    for (int i = 0; i < 8; i += 2) {
        int speed = vR;
        // FL, RL은 motorPins의 두 번째와 네 번째 모터다
        if (i == 2 || i == 6) {
            speed = vL;
        }
        speed *= motorDirection[i / 2];

        if (speed > 0) {
            ledcWrite(motorPins[i + 1], 0);
            ledcWrite(motorPins[i], speed);
        } else {
            ledcWrite(motorPins[i], 0);
            ledcWrite(motorPins[i + 1], -speed);
        }
    }
}


bool batteryOK() {
    return BATTERY_PIN < 0 || BATTERY_THRESHOLD_MV <= 0 ||
           analogReadMilliVolts(BATTERY_PIN) > BATTERY_THRESHOLD_MV;
}


// 목표 각도는 장애물을 만났을 때의 방향을 0도로 두고 계산한다
void rotateTo(float target) {
    float heading = 0.0f;
    unsigned long startedAt = millis();
    unsigned long lastReadAt = startedAt;
    while (fabsf(target - heading) > ANGLE_TOLERANCE &&
           millis() - startedAt < TURN_TIMEOUT && batteryOK()) {
        int speed = TURN_SPEED;
        if (target <= heading) {
            speed = -TURN_SPEED;
        }
        setVelocity(speed, -speed);
        delay(10);

        float rate = (readGyroZ() - gyroBias) * GYRO_DIRECTION;
        unsigned long now = millis();
        heading += rate * (now - lastReadAt) / 1000.0f;
        lastReadAt = now;
    }
    setVelocity(0, 0);
}


void setup() {
    Serial.begin(115200);
    Serial2.begin(230400, SERIAL_8N1, LIDAR_RX, -1);

    // I2C 시작
    Wire.begin(SDA_PIN, SCL_PIN);
    Wire.setTimeOut(10);

    // MPU6050은 전원이 들어오면 sleep 상태이므로 먼저 깨워준다
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x6B);     // 전원 관리 레지스터(PWR_MGMT_1) 선택
    Wire.write(0x00);     // sleep 비트 해제
    Wire.endTransmission();

    myServo.attach(SERVO_PIN);
    myServo.write(90);

    for (int i = 0; i < 8; i++) {
        pinMode(motorPins[i], OUTPUT);
        digitalWrite(motorPins[i], LOW);
        ledcAttachChannel(motorPins[i], MOTOR_FREQ, RESOLUTION, 2 + i);
    }
    ledcAttachChannel(BUZZER_PIN, BUZZER_FREQ, RESOLUTION, 10);
    setVelocity(0, 0);
    ledcWrite(BUZZER_PIN, 0);

    // 시작할 때 차체를 멈춘 상태에서 자이로 영점을 잡기
    float sum = 0.0f;
    for (int i = 0; i < 40; i++) {
        sum += readGyroZ();
        delay(5);
    }
    gyroBias = sum / 40;
}


void loop() {
    readDistances();
    uint16_t dF = nearestDistance(FRONT_ANGLE);
    if (!batteryOK() || dF == 0) {
        setVelocity(0, 0);
        return;
    }
    if (dF > DISTANCE_THRESHOLD) {
        setVelocity(BASE_SPEED, BASE_SPEED);
        return;
    }

    setVelocity(0, 0);
    readDistances();
    dF = nearestDistance(FRONT_ANGLE);
    if (dF == 0 || !batteryOK()) {
        return;
    }
    if (dF > DISTANCE_THRESHOLD) {
        setVelocity(BASE_SPEED, BASE_SPEED);
        return;
    }

    for (int i = 0; i < 6; i++) {
        int angle = scanAngles[i];
        uint16_t distance = nearestDistance(FRONT_ANGLE + angle);
        if (distance > DISTANCE_THRESHOLD) {
            rotateTo(angle);
            // 다음 loop에서 새 정면 거리를 읽은 뒤 전진을 판단한다
            return;
        }
    }

    // threshold를 모두 통과하지 못한 경우 최종적으로 원래 방향(0도)에서 후진
    ledcWrite(BUZZER_PIN, 32);
    setVelocity(-BASE_SPEED, -BASE_SPEED);
    unsigned long startedAt = millis();
    while (millis() - startedAt < REVERSE_TIME && batteryOK()) {
        delay(10);
    }
    setVelocity(0, 0);
    ledcWrite(BUZZER_PIN, 0);
}
