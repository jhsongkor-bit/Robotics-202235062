# 261129 실습

## 실습에 대한 설명

- 4_transform/4_transform/tf_dynamic.py : odometry를 기준으로 자식 좌표계의 위치를 동적으로 변화시키고 좌표계 변환 정보를 전달하는 broadcaster 입니다.

TransformBroadcaster를 이용하여 /tf 토픽을 통해서 TransformStamped 메시지를 보냅니다. TransformStamped는 시간과 부모 좌표계 정보가 담긴 header, 자식 좌표계 정보가 담긴 child_frame_id, 위치 변환과 회전 변환 정보가 담긴 transform으로 구성되어 있습니다.

부모 좌표계를 hello_odom, 자식 좌표계를 hello_base_link로 설정합니다. Timer를 이용하여 0.1초마다 각도를 0.05rad씩 증가시키고, cos와 sin 함수를 이용하여 각각 x축과 y축의 위치를 계산합니다. 이로써 자식 좌표계는 부모 좌표계를 중심으로 반지름 1의 원운동을 수행하게 됩니다.

회전 정보는 Quaternion을 사용하며 (x, y, z, w)를 (0, 0, 0, 1)로 고정하여 자식 좌표계의 위치는 변화하지만 바라보는 방향은 유지되도록 합니다.

<br>

- 4_transform/4_transform/tf_static.py : odometry를 기준으로 자식 좌표계의 위치와 방향을 고정하고 좌표계 변환 정보를 전달하는 broadcaster 입니다.

위 tf_dynamic.py과의 차이점은 로봇의 base_link를 부모 좌표계로 설정하고 로봇에 딸린 센서들을 자식 좌표계로 설정하여 처음부터 서로 위치관계가 고정되는 점을 이용한 것입니다.

자식 좌표계로 hello_laser와 hello_imu를 설정합니다. hello_laser의 상대 위치는 (0.2, 0.3, 1.0), hello_imu의 상대 위치는 (0.0, 0.0, -1.0)으로 설정합니다.

이를 통해 로봇이 이동하더라도 로봇에 장착된 LiDAR와 IMU의 상대적인 위치와 방향은 일정하게 유지됩니다.

### 실행 방식


### 실행 결과


## 기본 개념 정리

**SLAM (Simultaneous Localization and Mapping)** : 자신의 위치 추정과 지도작성을 동시에 수행하는 기술

- Online SLAM : 로봇이 이동하면서 센서 데이터를 실시간으로 처리하여 자신의 현재 위치를 추정하고 지도를 생성하는 방식
- Offline SLAM : 수집해 놓은 센서 데이터를 나중에 처리하여 로봇의 이동 경로를 추정하고 지도를 생성하는 방식

<br>

- async SLAM : 비동기 방식, 실시간성에 적합
- sync SLAM : 동기 방식, 내부적으로 최적화 일어날때 적합

<br>

- SLAM Localization : 지도 위에서 자신의 x, y, θ를 추적하는 문제


**Quaternion**
- 3차원 공간에서 물체의 회전을 네 개의 성분으로 표현하는 방식.

회전 각도를 나타내는 w 변수와 사원수를 이용한다.

$$
q=w+xi+yj+zk
$$

회전을 표현하는 단위 Quaternion은 다음 조건을 만족한다.

$$
w^2 + x^2 + y^2 + z^2 = 1
$$

<br>

**TF(Transform)**
- 여러 좌표계 사이의 위치와 회전 관계를 관리하는 시스템
- 각 센서들의 위치와 관계성 파악

| 좌표계 | 설명 |
| --- | --- |
| odom | 로봇의 시작 지점(0,0) |
| base_footprint | 로봇 본체의 기준 위치를 바닥 평면에 투영한 좌표계 |
| base_link | 로봇 본체에 고정된 기준 좌표계 |
| laser_link | LiDAR 센서 기준 좌표계 |

<br>

- Static TF : 좌표계 사이의 관계가 처음부터 고정됨
- Dynamic TF : 좌표계 사이의 관계가 시간에 따라 변함, 높은 주기성

<br>

- TF Broadcaster : 좌표계 사이의 위치 및 회전 관계를 발행
- TF Listener : Broadcaster가 발행한 좌표계 변환 정보를 수신