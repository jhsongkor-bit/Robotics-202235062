# 261121 실습

## 실습에 대한 설명

폴더 구조
| 폴더 | 실습 내용 |
| --- | --- |
| `1_pubsub/` | 토픽으로 노드 두 개가 메시지를 주고받는 ROS2 실습 |
| `arduino/` | 아두이노 센서(IMU, LIDAR) 테스트 |

### 1_pubsub 코드 구현

1_pubsub/1_pubsub/

- Talker.py
ROS2를 초기화하고 node를 통해 새로운 Talker 노드를 만듭니다. 이후 publish_message()를 통해 통신을 시작한 시간으로부터 1초마다 실행 시각으로부터 몇 초가 지났는지 demo_topic으로 메시지를 전달하고 로그를 남깁니다.

- Listener.py
ROS2를 초기화하고 node를 통해 새로운 Listener 노드를 만듭니다. 이후 callback()으로 demo_topic에 들어온 메시지를 읽고 로그를 출력하게 됩니다.


1_pubsub/

- setup.py
만든 패키지를 빌드할 때 쓰이며 실행할 시 각 Python 파일의 main()에 연결합니다.

<br>

### 1_pubsub 실행 방법

ROS2 환경을 불러온 뒤 `261121` 폴더에서 실행합니다.

```bash
# 최초 빌드
colcon build --base-paths ./1_pubsub

# 터미널 1
source install/setup.bash
ros2 run 1_pubsub talker

# 터미널 2
source install/setup.bash
ros2 run 1_pubsub listener
```
<br>

### arduino

- imu_test.ino : MPU6050과 I2C로 통신해 3축 가속도와 각속도를 출력합니다.
- lidar_test.ino : LIDAR 데이터를 UART로 받아 0~359°의 각도별 거리(mm)를 저장하고, 한 바퀴가 끝날 때 출력합니다.

<br>

## 기본 개념 정리

### 임베디드 통신

**임베디드 통신 프로토콜 (Embedded Communication Protocol)**
MCU와 센서 및 주변 장치 사이에서 데이터를 주고받기 위한 통신 규약.

통신방식
- 동기식: 송신기와 수신기가 공통 클럭에 맞춰 데이터를 주고받는다. 실시간성 중시, clock time
- 비동기식: 송신기와 수신기가 각자의 동작하며, 데이터가 전송될 때 수신 타이밍을 맞춘다. 버퍼 사용, no clock time.


**UART** 범용 비동기 송수신 방식.
- 두 장치 간 직렬 통신
- TX(송신), RX(수신) 신호선 사용
- 약속된 Baud Rate 사용
- Start Bit → Data Bits → Stop Bit
- 통신 대기 상태는 HIGH
- 대표 장치: LiDAR, GPS
- 데이터 프레임은 start bit, 8-bit data, end bit으로 총 10비트로 이루어짐

**I2C** MCU와 여러 주변 장치를 적은 신호선으로 연결하기 위한 동기식 직렬 프로토콜
- SDA(데이터 신호선), SCL(클럭 신호선) 사용
- Master가 클럭을 생성하고 주소를 통해 Slave 선택
- 양방향 통신 및 여러 장치 연결 가능
- 풀업 저항으로 기본 HIGH 상태 유지
- START: SCL이 HIGH일 때 SDA가 HIGH → LOW
- STOP: SCL이 HIGH일 때 SDA가 LOW → HIGH
- ACK, NACK을 통해 수신 여부 확인
- 대표 장치: IMU, OLED 디스플레이

<br>

### 로봇 구동 시스템

**ROS2(Robot Operating System)** : 로봇을 다루는 소프트웨어 프레임워크

ROS2의 특징
- 하드웨어 추상화, 프로세스 간 통신 가능 (메모리 분리)
- Meta-OS
- 통신 규격을 엄격하게 통일 단순 프로그램이 아닌 하나의 생태계
- 로봇개발은 패키지 단위로 이루어진다.

ROS1 대비 ROS2의 개선점
- DDS 기반 P2P 통신
- 중앙 Master 없이 노드 간 통신
- 보안 기능 도입
- 다양한 운영체제 지원 확대
- QoS 설정 지원

DDS (Data Distribution Service)
분산 시스템을 위한 표준 데이터 통신 미들웨어 규격.
- P2P 기반 노드 간 통신
- 자동 발견(Discovery)
- QoS를 통한 통신 품질 관리
- 대표 구현체: Fast DDS, Cyclone DDS


**Domain ID**
ROS2 노드들을 통신 그룹 단위로 분리하는 식별자. 같은 Domain ID에 속한 노드끼리 자동 발견 및 통신 가능


**ROS2 구성 요소**
| 구성 요소 | 설명 |
|---|---|
| Node | 독립적인 기능을 수행하는 실행 단위 |
| Message | 노드 간 주고받는 데이터 |
| Message Type | 데이터의 구조 및 자료형 |
| Topic | 메시지가 전달되는 통신 채널 |
| Publisher | 메시지를 발행하는 노드 |
| Subscriber | 메시지를 구독하는 노드 |
| Service | 요청과 응답 기반 통신 |
| Action | 피드백 및 결과 기반 통신 |

노드 = 프로세스 하나 = 터미널 하나(일반적으로)


**QoS** : 노드끼리 데이터를 주고받을때 적용하는 통신규칙

Reliability (신뢰성)
- Reliable : 확실한 전송 보장
- Best Effort : 최대한 전송을 시도하지만 수신을 보장하지 않음

Durability (지속성)
- Volatile : 이전 메시지를 보존하지 않음
- Transient Local : 늦게 연결된 subscriber에게도 메시지 전달


**Teleoperation(Teleop)**
사용자가 원격으로 로봇을 조작하는 방식

**Package**
ROS2에서 소스코드, 노드, 설정 파일, 의존성 등을 관리하는 기본 개발 단위

**Colcon**
여러 ROS2 패키지를 빌드하는 도구
<br>
