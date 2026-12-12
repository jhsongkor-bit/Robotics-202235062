# 261205

## 실습에 대한 설명



### 5번 `5_slam`

Gazebo에서 TurtleBot3 Burger가 장애물을 피하며 돌아다니는 동안 SLAM Toolbox로 지도를 만드는 패키지입니다. 생성된 지도는 /map으로 발행됩니다.

<br>

- **5_slam/random_motion.py**

`/cmd_vel`에 `TwistStamped` 메시지를 0.2초마다 발행하는 주행 예제입니다. 전진 속도를 0.3으로 유지하고, 회전 각속도를 특정 범위에서 무작위로 선택합니다.

<br>

- **launch/my_slam.launch.py**

Gazebo에서 TurtleBot3 Burger를 주행시키면서 SLAM으로 지도를 만들고, RViz2에서 확인하는 launch 파일입니다.

Burger 모델 설정, Gazebo와 RViz2 실행, 터미널에서 기존의 장애물 회피 노드(`simple_back_oa`)를 시작하는 동작을 추가했습니다.

<br>

### 6번 `6_gazebo`

Gazebo에서 새로운 커스텀 맵을 열고 Burger를 배치하는 패키지입니다.

<br>

- **launch/my_world.launch.py**

Gazebo를 열고, TurtleBot3를 `(x=-2.0, y=-0.5)`위치에 배치하는 launch 파일입니다.

`/opt/ros/jazzy/share/turtlebot3_gazebo/launch/turtlebot3_world.launch.py`를 가져와, 월드를 읽는 패키지를 `6_gazebo`로 바꾸고 여는 월드 파일 이름을 worlds폴더의 `custom_world.world`로 수정했습니다.

<br>

- **worlds/custom_world.world**: 커스텀 Gazebo 월드입니다.

### 7번 `7_sensor_fusion`

odometry와 IMU 데이터를 EKF로 융합하여 로봇의 위치와 움직임을 추정하는 패키지입니다. 추정 결과는 `/odometry/filtered`로 발행됩니다.

<br>

- **config/ekf.yaml**

EKF에 어떤 센서 값을 넣고, 어떤 좌표계에서 로봇 위치를 추정할지 정하는 설정 파일입니다. 

`/opt/ros/jazzy/share/robot_localization/params/ekf.yaml`를 가져와서 입력 두 개를 추가합니다.
`/odom`에서 X·Y 위치와 선속도를, `/imu`에서 Z축 회전 각속도와 X축 선가속도를 입력으로 받아 사용합니다.

<br>

- **launch/my_sensor_fusion.launch.py**

5번 패키지의 `my_slam.launch.py` 에서 `robot_localization`의 `ekf_node`를 추가하고, `config/ekf.yaml`을 불러오도록 추가로 설정했습니다.

<br>

### 8번 `8_custom_config`

6번에서 만든 Gazebo 월드에 Burger를 배치하고, 직접 지정한 SLAM 설정으로 지도를 만드는 패키지입니다.

<br>

#### models

`/opt/ros/jazzy/share/turtlebot3_gazebo/models/turtlebot3_burger` 폴더를 가져와 수정하였습니다.

- **models/turtlebot3_burger/model.sdf**

Gazebo에 배치할 Burger 모델을 정의하는 파일입니다. 차체, 바퀴, LiDAR, IMU의 배치와 동작에 필요한 설정이 들어 있습니다.

<br>

- **model.config**

Gazebo 시뮬레이터가 해당 폴더를 하나의 모델로 인식하도록 돕는 메타데이터 파일입니다.

<br>

- **model-1_4.sdf**

로봇 본체 정의 파일입니다. 바퀴와 차체의 크기,질량,충돌 범위,3D 외형뿐만 아니라, 차동 구동(DiffDrive), 라이다(LiDAR), IMU 같은 센서와 구동 플러그인의 세부 설정이 모두 들어 있습니다.

<br>

#### configs

- **config/mapper_params_online_async.yaml**

SLAM Toolbox의 지도 작성 설정입니다. LiDAR 입력으로 `/scan`을 사용합니다. 

`/opt/ros/jazzy/share/slam_toolbox/config/mapper_params_online_async.yaml`를 가져와 31줄의 resolution을 셀당 0.05로 임의로 설정하였습니다.

<br>

- **config/ekf.yaml**

EKF에 어떤 센서 값을 넣고, 어떤 좌표계에서 로봇 위치를 추정할지 정하는 설정 파일입니다.

7번 패키지의 `ekf.yaml`를 가져왔습니다.

<br>

- **config/turtlebot3_burger_bridge.yaml**

Gazebo 시뮬레이터 내부의 메시지와 ROS 2 메시지를 서로 통역해 주는 ros_gz_bridge 설정 파일입니다.

만약 주행 노드가 Twist 메시지로 /cmd_vel을 발행할 경우, TwistStamped를 Twist로 수정할 수 있습니다.

`/opt/ros/jazzy/share/turtlebot3_gazebo/params/turtlebot3_burger_bridge.yaml`에서 가져와 수정하였습니다.

### launch

<br>

- **launch/spawn_my_burger.launch.py**

8번 패키지의 `model.sdf`를 읽어 Gazebo에 Burger를 생성하는 launch 파일입니다. `ros_gz_bridge`도 실행하여 Gazebo의 라이다와 오도메트리 데이터를 ROS 2로 전달하고, ROS 2의 속도 명령을 Gazebo로 전달합니다.

`/opt/ros/jazzy/share/turtlebot3_gazebo/launch/spawn_turtlebot3.launch.py`를 가져와 수정하였습니다.

<br>

- **launch/my_world_edit.launch.py**

6번 패키지의 `custom_world.world`를 열고, `spawn_my_burger.launch.py`를 불러와 Burger를 기본 위치 `(x=-2.0, y=-0.5)`에 배치하는 launch 파일입니다.

6번 패키지의 `my_world.launch.py`를 가져와 수정하였습니다.

<br>

- **launch/online_async.launch.py**

SLAM Toolbox를 실행하는 launch 파일입니다. 기본 파라미터 경로를 8번 패키지의 `config/mapper_params_online_async.yaml`로 지정했습니다.

`/opt/ros/jazzy/share/slam_toolbox/launch/online_async_launch.py`를 가져와 수정하였습니다.

<br>

- **launch/my_custom_slam.launch.py**

커스텀 실습장에서 Burger를 주행시키면서 지도를 만들고, RViz2에서 확인하는 launch 파일입니다. 8번의 `my_world_edit.launch.py`와 `online_async.launch.py`를 불러오고, 기존 장애물 회피 노드(`simple_back_oa`)를 시작합니다.

5번 패키지의 `my_slam.launch.py`를 가져와 수정하였습니다.

<br>

### 실행 방법

ROS 2 Jazzy가 설치된 Ubuntu 또는 WSL 터미널에서 패키지를 빌드합니다. `simple_back_oa`를 사용하는 실습은 3번 패키지도 같은 워크스페이스에 있어야 합니다.

```bash
source /opt/ros/jazzy/setup.bash
cd ~/robot_navigation/colcon_ws
colcon build
source install/setup.bash
```

아래 명령 중 실습할 항목을 하나 골라 실행합니다. 다음 실습으로 넘어갈 때는 기존 launch와 별도 터미널에서 실행 중인 자동 주행 노드를 종료합니다. 새 터미널을 열었으면 `source ~/robot_navigation/colcon_ws/install/setup.bash`로 환경을 불러옵니다.

```bash
# 5번: 기본 월드에서 SLAM
ros2 launch 5_slam my_slam.launch.py

# 6번: 커스텀 월드와 Burger 실행
ros2 launch 6_gazebo my_world.launch.py

# 7번: 기본 월드에서 SLAM과 센서 융합
ros2 launch 7_sensor_fusion my_sensor_fusion.launch.py

# 8번: 커스텀 월드에서 SLAM
ros2 launch 8_custom_config my_custom_slam.launch.py
```

5·7·8번 launch는 `~/.rviz2/map_example.rviz`를 불러옵니다. 설정 파일이 없으면 RViz2에서 아래 항목을 추가하고 `File → Save Config As`에서 해당 경로에 저장할 수 있습니다. GNOME 터미널이 열리지 않아 자동 주행 노드가 시작되지 않았으면 별도 터미널에서 `ros2 run 3_lidar simple_back_oa`를 실행합니다.

### RViz2 설정과 실행 결과 확인

1. **5·7·8번 지도**는 `Global Options → Fixed Frame`을 `map`으로 설정하고, `Add → Map`에서 `/map`을 선택합니다. `Topic → Durability Policy`를 `Transient Local`로 설정하면 RViz2가 늦게 켜져도 마지막 지도를 받을 수 있습니다.
2. **로봇과 라이다**는 `RobotModel → Description Topic`을 `/robot_description`으로 설정합니다. 원본 스캔은 `LaserScan → Topic`에서 `/scan`을 선택하고 `Reliability Policy`를 `Best Effort`로 설정합니다.
3. **6번 커스텀 월드**는 Gazebo에서 상자, 벽, 원통의 배치와 로봇의 출발 위치를 확인합니다. RViz2에서 로봇과 라이다를 함께 확인할 때는 `Fixed Frame`을 `odom`으로 설정합니다.
4. **7번 센서 융합**은 RViz2의 `Odometry` 표시 두 개를 각각 `/odom`, `/odometry/filtered`에 연결해 비교합니다. 터미널에서는 `ros2 topic echo /odometry/filtered --once --field pose.pose.position`으로 추정 위치를 한 번 확인할 수 있습니다.
5. **8번 지도 작성**은 Gazebo에 배치된 커스텀 장애물과 RViz2 지도에 나타난 윤곽을 비교합니다. 만든 지도를 이후 Nav2 실습에서 사용하려면 SLAM 실행 중 아래 명령으로 저장합니다.

   ```bash
   cd ~/robot_navigation/colcon_ws
   mkdir -p map
   ros2 run nav2_map_server map_saver_cli -f map/custom_world_261205
   ```

   `map/custom_world_261205.yaml`과 `map/custom_world_261205.pgm`이 생성됩니다.

<br>

## 기본 개념 정리

### SLAM: mapping

**Occupancy Grid Map**
- 지도를 그리드(거리, 픽셀)로 나눠 각 칸 정의
- Free (빈공간), Occupied (장애물), Unknown (미관측 / 데이터 부족)로 나뉘어짐
- Bayesian Filter 이용하여 각 cell의 Occupancy를 계산
- 구한 Occupancy는 대체로 Trinary 표현(0/100/-1)으로 바꾸어 관리 (노이즈 제거, 고속 판별에 이점)

<br>

**Map 파일 데이터 형식**
- map.pgm: grayscale 지도 이미지
- map.yaml: 맵 설명서, 픽셀 resolution 등 조절 가능

<br>

**SLAM cycle**
- Sensor Odometry -> Pose Prediction -> Scan-to-map Optimization -> Pose Update 순으로 사이클
- 한 사이클을 돌기 직전 Localization돠 Mapping 동시 처리

<br>

**SLAM Failure**
- 대칭구조, 고속주행, 고속회전, 센서오차, 노이즈 등으로 인한 SLAM 작업 실패
- 해결법으로 랜드마크 배치, 초기값 설정을 잘해줘야함

<br>

**Robot Factor Graph**
- SLAM의 Localization 및 Optimization 문제를 그래프 형태로 해결하는 모델

<br>

**Sensor Fusion**
- 센서별 역할과 장점을 융합하여 위치추정에 사용
- 센서 데이터는 관측값만이 들어오기 때문에 현실과 오차가 발생할 수 있음

<br>

**Extended Kalman Filter**
- 기존의 Kalman Filter(KF)는 선형 및 가우시안 추정 방식을 사용했으나 Extended Kalman Filter(EKF)는 비선형 및 비가우시안 추정 방식을 이용
- EKF와 AMCL의 차이: AMCL은 EKF에 비해 업데이트 주기가 빠르고 연산량이 많음
