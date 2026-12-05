# 261129 실습

## 실습에 대한 설명

### 4_transform/4_transform/tf_dynamic.py

odometry를 기준으로 자식 좌표계의 위치를 동적으로 변화시키고 좌표계 변환 정보를 전달하는 broadcaster 입니다.

TransformBroadcaster를 이용하여 /tf 토픽을 통해서 TransformStamped 메시지를 보냅니다. TransformStamped는 시간과 부모 좌표계 정보가 담긴 header, 자식 좌표계 정보가 담긴 child_frame_id, 위치 변환과 회전 변환 정보가 담긴 transform으로 구성되어 있습니다.

부모 좌표계를 hello_odom, 자식 좌표계를 hello_base_link로 설정합니다. Timer를 이용하여 0.1초마다 각도를 0.05rad씩 증가시키고, cos와 sin 함수를 이용하여 각각 x축과 y축의 위치를 계산합니다. 이로써 자식 좌표계는 부모 좌표계를 중심으로 반지름 1의 원운동을 수행하게 됩니다.

회전 정보는 Quaternion을 사용하며 (x, y, z, w)를 (0, 0, 0, 1)로 고정하여 자식 좌표계의 위치는 변화하지만 바라보는 방향은 유지되도록 합니다.

<br>

### 4_transform/4_transform/tf_static.py
 
odometry를 기준으로 자식 좌표계의 위치와 방향을 고정하고 좌표계 변환 정보를 전달하는 broadcaster 입니다.

위 tf_dynamic.py과의 차이점은 로봇의 base_link를 부모 좌표계로 설정하고 로봇에 딸린 센서들을 자식 좌표계로 설정하여 처음부터 서로 위치관계가 고정되는 점을 이용한 것입니다.

자식 좌표계로 hello_laser와 hello_imu를 설정합니다. hello_laser의 상대 위치는 (0.2, 0.3, 1.0), hello_imu의 상대 위치는 (0.0, 0.0, -1.0)으로 설정합니다.

이를 통해 로봇이 이동하더라도 로봇에 장착된 LiDAR와 IMU의 상대적인 위치와 방향은 일정하게 유지됩니다.

<br>

### 4_transform/4_transform/tf_listener.py

Dynamic TF와 Static TF를 통해 발행된 좌표계 변환 정보를 수신하고 특정 좌표계에 속한 점의 위치를 다른 좌표계 기준으로 변환하는 listener 입니다.

TransformListener를 이용하여 /tf와 /tf_static 토픽으로부터 좌표계 변환 정보를 수신하고 Buffer에 저장합니다. Timer를 이용하여 0.5초마다 좌표 변환을 수행합니다.

PointStamped를 이용하여 변환할 점의 기준 좌표계와 x, y, z 위치를 설정합니다. hello_base_link 좌표계의 원점인 (0, 0, 0)을 hello_laser, hello_base_link 또는 hello_odom 좌표계 기준으로 변환합니다.

Buffer에 저장된 좌표계 변환 정보를 이용하여 동일한 점의 위치를 다른 좌표계 기준으로 표현하고, 변환된 x, y, z 좌표를 출력합니다.

<br>

### 4_transform/4_transform/tf_listener_copy.py
기존 tf_listener에 LiDAR로부터 수신한 거리와 각도 정보를 이용하여 각 측정점의 x, y 좌표를 계산하여 좌표를 로그로 볼 수 있게하는 기능을 추가한 listener 입니다.

LaserScan에 담긴 angle_min, angle_increment, ranges를 이용하여 각 측정점의 거리와 각도를 구합니다. 반복문을 통해 거리 데이터를 하나씩 가져오며 센서의 range_min과 range_max 사이에 있는 유효한 데이터만 사용합니다.

각 측정점의 거리와 각도를 이용하여 다음과 같이 x, y 좌표를 계산합니다.

```
x = distance * cos(theta)
y = distance * sin(theta)
```

각 반복마다 인덱스 i를 1씩 증가시키고, theta = angle_min + i * angle_increment를 통해 바로 다음 측정점의 각도를 계산합니다. 이를 통해 LiDAR에서 측정한 거리 데이터를 좌표계상의 점으로 표현하고, 각 측정점의 인덱스, 기준 좌표계 및 x, y 좌표를 로그로 출력합니다.

<br>

### 4_transform/4_transform/lidar_mapper.py
LiDAR 센서로부터 수신한 거리 데이터를 odom 좌표계 기준으로 변환하고 측정값을 누적하여 시각화하는 mapper 입니다.

/scan 토픽을 통해 LaserScan 메시지를 수신하고, /lidar_points 토픽을 통해 MarkerArray 메시지를 보냅니다. TransformListener를 이용하여 좌표계 변환 정보를 수신하고 Buffer에 저장합니다.

tf_listener_copy.py와 마찬가지로 LiDAR의 거리와 측정 각도에 cos과 sin 함수를 적용하여 각 측정점의 x, y 좌표를 계산합니다. 이후 lookup_transform()을 이용하여 LiDAR 측정 시각에 해당하는 좌표계 변환 정보를 가져오고, do_transform_point()를 통해 LiDAR 기준의 측정점을 odom 좌표계 기준으로 변환합니다.

변환된 좌표는 deque에 저장하며 최대 2000개의 측정점을 유지합니다. 저장된 측정점 Marker를 MarkerArray에 담아 publish합니다.

<br>

### 실행 방식

```bash
colcon build
```

각 터미널에서 `source install/setup.bash`를 실행한 뒤, 아래 명령을 하나씩 실행합니다. 

```bash
ros2 run 4_transform tf_static
ros2 run 4_transform tf_dynamic
ros2 run 4_transform tf_listener
ros2 run 4_transform tf_listener_copy
ros2 run 4_transform lidar_mapper
```

lidar_mapper.py의 Rviz 실행 방법

1. 새 터미널에서 Rviz2 실행 
2. Global Options → Fixed Frame에 odom 입력
3. Add → MarkerArray를 추가하고 토픽을 /lidar_points로 선택
4. 원본 스캔도 같이 보려면 LaserScan을 추가하고 토픽을 /scan, Reliability를 Best Effort로 설정

### 실행 결과

- tf_listener_copy.py
좌표 로그에 0.5초마다 hello_base_link의 원점을 hello_laser 기준으로 변환해 ```TF point: x=..., y=..., z=...```를 출력합니다

- lidar_mapper
RViz2에서 /lidar_points 토픽을 시각화하면 로봇이 이동하면서 측정한 주변 장애물의 위치가 odom 좌표계에 누적되는 것을 확인할 수 있습니다.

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

<br>

**Measurement only estimation** : 센서에서 얻은 측정값만을 이용하여 로봇의 위치나 상태를 추정하는 방식
**Bayesian Estimation** : 이전 상태와 이동 모델을 이용한 예측과 센서에서 얻은 측정을 결합하여 현재 상태를 추정하는 방법
**Kalman Filter** : 예측값과 측정값의 불확실성을 고려하여 최적의 상태를 추정하는 베이즈 추정 기법
**Monte Carlo Estimation** : 랜덤 샘플을 많이 뽑아서 그 확률을 근사
