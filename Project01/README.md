# Project 01

## 프로젝트 소개

본 프로젝트는 진로 방향의 장애물을 회피하는 간단한 Greedy 방식의 자율주행 알고리즘을 구현합니다.

ESP32를 기반으로 360° 2D LiDAR와 IMU 센서를 활용하였으며 LiDAR의 각도별 거리 데이터를 수집하고 이를 배열에 저장하여 주변 장애물을 탐지하였습니다. 또한 IMU의 각속도 데이터를 수집하고, PWM을 이용하여 4개의 모터를 제어하였습니다.

<br>

## 실행 방식 (Linux)

1. Arduino IDE 설치

```bash
sudo apt update
sudo apt install -y curl libfuse2t64

sudo mkdir -p /opt/arduino-ide
sudo curl -fL \
  'https://github.com/arduino/arduino-ide/releases/download/2.3.10/arduino-ide_2.3.10_Linux_64bit.AppImage' \
  -o /opt/arduino-ide/arduino-ide.AppImage

sudo chmod +x /opt/arduino-ide/arduino-ide.AppImage
```

2. 시리얼 포트 권한 설정

```bash
sudo usermod -aG dialout "$USER"
sudo reboot
```

3. Arduino CLI 설치

재부팅 후 터미널에서 실행합니다.

```bash
mkdir -p "$HOME/.local/bin"
curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh \
  | BINDIR="$HOME/.local/bin" sh
export PATH="$HOME/.local/bin:$PATH"

arduino-cli version
```

4. ESP32 보드 패키지 및 라이브러리 설치

```bash
esp32_index='https://espressif.github.io/arduino-esp32/package_esp32_index.json'

arduino-cli core update-index --additional-urls "$esp32_index"
arduino-cli core install esp32:esp32@3.3.12 --additional-urls "$esp32_index"
arduino-cli lib update-index
arduino-cli lib install ESP32Servo
```

5. ESP32 연결 및 업로드

ESP32를 USB로 연결하고, 터미널에서 `Project01` 폴더로 이동한 뒤 연결 포트를 확인합니다.

```bash
arduino-cli board list
```

표시된 포트(예: `/dev/ttyUSB0`)를 입력합니다.

```bash
read -rp 'ESP32 포트 입력 (예 /dev/ttyUSB0): ' esp32_port

arduino-cli compile --fqbn esp32:esp32:esp32 \
  --upload --port "$esp32_port" ./obstacle_avoidance
```

<br>

## 구현 알고리즘

먼저 작동을 시작하게 되면 차량은 움직이기 전 LiDAR 센서로 차량 앞의 정면에서 양옆 25도 범위에서 벽 또는 장애물과의 거리가 320mm 가 넘는 경우 왼쪽과 오른쪽 바퀴의 속도를 모두 정해진 베이스 속도로 전진시킵니다. 만약 정면의 거리가 320mm 이하인 경우 전진을 멈추고 장애물 회피 알고리즘이 작동됩니다.

회피 알고리즘은 먼저 정면 기준으로 -30, +30, -60, +60, -90, +90도 순서로 해서 이동 방향 후보를 검사합니다. 정면의 방향을 그 각도만큼 임의로 바꿨다고 가정하고 만약 그 각도에서 측정된 정면과 양옆의 거리가 모두 320mm가 넘는 경우 장애물이 없다고 판단, 그 방향으로 전진을 하게 됩니다. 예를 들어, 정면에 장애물이 인식된 경우 먼저 정면으로부터 -30도에서 그 각도의 양옆 25도 범위에서 장애물과 충돌 여부를 파악하여 거리가 충분하면 그 쪽으로 방향을 틀어서 전진하고 만약 충분하지 못하다면 +30도 기준으로 계산을 하여 순서대로 진행이 되게 됩니다. 만약 90도까지 진행했음에도 거리 임계값을 충족하지 못했다면 일정 시간만큼 후진을 진행합니다.

회피 알고리즘이 끝났다면 LiDAR 데이터를 다시 수집하여 주행 여부를 판단하며 바꾼 방향으로 전진을 하게 됩니다.

<br>

### 알고리즘 LaTeX

![알고리즘 이미지](./image/algorithm.jpg)

<br>


## 코드 구현 (Implementation)

### 1. LiDAR 데이터 수집 및 처리

- `readDistances()` : UART 통신을 통해 150ms 동안 LiDAR 패킷을 수신하고 각도별 거리 데이터를 저장
- `readUInt16()` : 2바이트 데이터를 16비트 정수로 변환
- `packet[47]` : LiDAR의 47바이트 원시 패킷을 저장하는 버퍼(Buffer)
- `distances[360]` : 0~359°의 각도별 거리 데이터를 저장하는 배열(Array)
- 동일 각도에서 중복 측정된 거리 데이터 중 최솟값 저장

### 2. 장애물 감지 (Obstacle Detection)

- `nearestDistance()` : 지정된 중심 각도를 기준으로 ±25° 범위 내 유효한 거리의 최솟값 반환
- `FRONT_ANGLE` : LiDAR의 정면 각도인 180° 설정
- `DISTANCE_THRESHOLD` : 장애물 감지 기준 거리인 320mm 설정
- `loop()` : 전방 최소 거리와 임계값을 비교하여 직진 또는 장애물 회피 수행
```bash
uint16_t dF = nearestDistance(FRONT_ANGLE);

if (dF > DISTANCE_THRESHOLD) {
    setVelocity(BASE_SPEED, BASE_SPEED);
    return;
}
```
이 부분에서 정면 기준 양옆 25도 범위의 최소 거리를 계산하고, 거리 임계값(320mm)을 초과하면 기존 진행 방향을 유지

### 3. 장애물 회피 알고리즘 (Greedy Algorithm)

- `scanAngles[6]` : 이동 후보 각도를 우선순위에 따라 배열로 관리
  - `{-30, 30, -60, 60, -90, 90}`
- `nearestDistance(FRONT_ANGLE + angle)` : 각 후보 방향의 주변 최소 거리 계산
- 순차 탐색을 통해 거리 임계값을 최초로 만족하는 방향 선택
- `rotateTo(angle)` : 선택된 방향으로 로봇 회전
- `return`을 통한 탐색 조기 종료(Early Termination)
- 회전량이 작은 방향을 우선적으로 선택하여 불필요한 회전 최소화
- 알고리즘 구현
```bash
for (int i = 0; i < 6; i++) {
    int angle = scanAngles[i];

    uint16_t distance =
        nearestDistance(FRONT_ANGLE + angle);

    if (distance > DISTANCE_THRESHOLD) {
        rotateTo(angle);
        return;
    }
}
```
배열에 저장된 후보 각도를 순차적으로 탐색하여 상대 회전 각도를 실제 LiDAR 각도로 변환하고,
후보 방향으로 주변의 최소 거리를 계산하여 만약 거리 임계값 조건 충족 시 선택된 방향으로 회전시키고 탐색을 종료합니다.

### 4. IMU 기반 회전 제어 (Rotation Control)

- `readGyroZ()` : I2C 통신을 통해 MPU6050의 Z축 각속도 데이터 수집
- `gyroBias` : 초기 정지 상태에서 40회 측정한 각속도의 평균값을 이용한 Calibration
- `rotateTo()` : 각속도의 시간 적분을 통한 누적 회전 각도 추정 및 목표 각도 제어
- `heading` : 현재까지 누적된 회전 각도
- `fabsf(target - heading)` : 목표 각도와 현재 각도 간 오차 계산
- `ANGLE_TOLERANCE`, `TURN_TIMEOUT` : 회전 허용 오차 3° 및 최대 회전 시간 3초 설정

### 5. 모터 제어 (Motor Control)

- `motorPins[8]` : 4개 DC 모터의 GPIO 핀을 배열로 관리
- `motorDirection[4]` : 개별 모터의 회전 방향 보정
- `ledcAttachChannel()` : 1kHz, 8-bit PWM 채널 설정
- `ledcWrite()` : PWM 듀티 사이클(Duty Cycle) 제어
- `setVelocity(vL, vR)` : 좌우 모터의 독립적인 속도 및 회전 방향 제어
  - 직진 : `setVelocity(BASE_SPEED, BASE_SPEED)`
  - 후진 : `setVelocity(-BASE_SPEED, -BASE_SPEED)`
  - 좌회전 : `setVelocity(-TURN_SPEED, TURN_SPEED)`
  - 우회전 : `setVelocity(TURN_SPEED, -TURN_SPEED)`
  - 정지 : `setVelocity(0, 0)`

### 6. 주행 복구 (Recovery)

- 모든 이동 후보 방향이 거리 조건을 만족하지 못할 경우 후진 수행
- `millis()` : 경과 시간을 계산하여 후진 지속 시간 제어
- `REVERSE_TIME` : 후진 지속 시간 350ms 설정
- `ledcWrite(BUZZER_PIN, 32)` : 후진 중 부저를 통한 경고음 출력
- 후진 완료 후 모터 정지 및 LiDAR 데이터 재수집

### 7. 프로그램 구조

- `setup()` : UART, I2C, PWM 초기화 및 자이로 센서 영점 보정
- `loop()` : 센서 데이터 수집, 장애물 판단, 회전 방향 선택 및 주행 제어 반복
- 함수 단위의 모듈화(Modularization)를 통해 센서 데이터 처리, 장애물 회피 알고리즘, 모터 제어 로직 분리

<br>



