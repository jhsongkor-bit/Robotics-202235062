# 261206

## 실습 내용

### global_planner.py

- **공통 탐색 흐름**

`GRID_MAP`에서 상하좌우로 한 칸씩 이동하며, 이동 비용은 한 칸당 `1`입니다. 지도 밖, 장애물(`1`), 탐색을 마친 칸(`closed_set`)은 건너뜁니다. 이웃 칸에 더 적은 비용으로 도달하면 `g_score`와 직전 칸(`came_from`)을 갱신합니다. 목표에 도달하면 `came_from`을 따라 거꾸로 찾은 뒤 `data[::-1]`로 뒤집어 출발점부터의 경로를 반환합니다.

- **dijkstra 알고리즘 흐름**

`g_score_tmp = g_score[current] + 1`로 출발점부터 이웃 칸까지의 누적 비용 `g(n)`을 계산합니다. `heapq.heappush(oheap, (g_score_tmp, neighbor))`로 이 비용을 우선순위로 넣고, `heapq.heappop()`으로 누적 비용이 가장 작은 칸부터 꺼냅니다.

- **A* 알고리즘 흐름**

`heuristic()`에서 `abs(a[0] - b[0]) + abs(a[1] - b[1])`로 목표까지의 맨해튼 거리 `h(n)`을 계산합니다. `f_score[neighbor] = g_score_tmp + heuristic(neighbor, goal)`을 힙의 우선순위로 사용해, 출발점부터의 실제 누적 비용과 목표까지의 예상 비용을 합한 값이 가장 작은 칸부터 탐색합니다.

<br>

- **구현한 코드**

**두 함수 공통**

1. 경로 역추적에서 현재 칸을 `data`에 넣고, `came_from[current]`로 한 칸씩 거슬러 올라갑니다. 반복문을 빠져나오면 출발점을 넣습니다.

   ```python
   while current in came_from:
       data.append(current)
       current = came_from[current]
   data.append(start)
   ```

2. 이웃 탐색 전에 `closed_set.add(current)`로 현재 칸을 기록합니다. `neighbors`의 행·열 변화량을 현재 좌표에 더해 이웃 좌표를 구하고, 한 칸을 이동하는 비용 `1`을 더합니다.

   ```python
   closed_set.add(current)
   for i, j in neighbors:
       neighbor = current[0] + i, current[1] + j
       g_score_tmp = g_score[current] + 1
   ```

3. 비용 갱신에서는 더 짧은 경로를 찾았을 때 `came_from[neighbor] = current`로 직전 칸을, `g_score[neighbor] = g_score_tmp`로 새 누적 비용을 기록합니다.

**다익스트라의 힙 삽입**

```python
heapq.heappush(oheap, (g_score_tmp, neighbor))
```

첫 번째 인수에는 후보를 저장하는 힙 `oheap`을, 두 번째에는 누적 비용과 이웃 좌표를 묶은 튜플을 넣습니다.

**A*의 점수 계산과 힙 삽입**

```python
f_score[neighbor] = g_score_tmp + heuristic(neighbor, goal)
heapq.heappush(oheap, (f_score[neighbor], neighbor))
```

`heuristic(neighbor, goal)`로 이웃 칸에서 목표까지의 맨해튼 거리를 구합니다. 누적 비용과 이 거리를 합한 `f_score[neighbor]`를 힙의 우선순위로 사용합니다.

<br>

- **실행 결과**

```
Dijkstra Path: [(0, 0), (1, 0), (2, 0), (2, 1), (3, 1), (4, 1), (5, 1), (6, 1), (7, 1), (7, 2), (7, 3), (7, 4), (6, 4), (5, 4)] 

 S  .  .  .  .  .  .  .  .  . 
 *  #  #  #  #  #  #  #  .  . 
 *  *  .  .  .  .  .  #  .  . 
 .  *  #  #  #  #  .  #  .  . 
 .  *  #  .  .  #  .  #  .  . 
 .  *  #  .  G  #  .  .  .  . 
 .  *  #  #  *  #  #  #  #  . 
 .  *  *  *  *  .  .  .  .  . 
A* Path: [(0, 0), (1, 0), (2, 0), (2, 1), (3, 1), (4, 1), (5, 1), (6, 1), (7, 1), (7, 2), (7, 3), (7, 4), (6, 4), (5, 4)] 

 S  .  .  .  .  .  .  .  .  . 
 *  #  #  #  #  #  #  #  .  . 
 *  *  .  .  .  .  .  #  .  . 
 .  *  #  #  #  #  .  #  .  . 
 .  *  #  .  .  #  .  #  .  . 
 .  *  #  .  G  #  .  .  .  . 
 .  *  #  #  *  #  #  #  #  . 
 .  *  *  *  *  .  .  .  .  . 
===== Dijkstra =====
실행 시간: 0.00016260초
탐색한 노드 수: 45개

======== A* ========
실행 시간: 0.00012310초
탐색한 노드 수: 32개
```

현재 지도에선 다익스트라 보다 A* 알고리즘이 더 효율적으로 경로를 찾았습니다.

<br>

### 9번 `9_navigation`

6번에서 만든 Gazebo 월드에 TurtleBot3 Burger를 배치하고, Nav2의 속도 명령을 Gazebo로 전달할 수 있도록 준비하는 패키지입니다.

#### config

- **config/turtlebot3_burger_bridge.yaml**

Gazebo 시뮬레이터 내부의 메시지와 ROS 2 메시지를 서로 통역해 주는 ros_gz_bridge 설정 파일입니다.

만약 주행 노드가 Twist 메시지로 /cmd_vel을 발행할 경우, TwistStamped를 Twist로 수정할 수 있습니다.

`/opt/ros/jazzy/share/turtlebot3_gazebo/params/turtlebot3_burger_bridge.yaml`에서 가져와 수정하였습니다.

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

#### launch

- **launch/my_nav_world.launch.py**

6번의 `custom_world.world`로 Gazebo를 열고, Burger를 기본 위치 `(x=-2.0, y=-0.5)`에 배치하는 launch 파일입니다. 실행 전에 `TURTLEBOT3_MODEL`을 `burger`로 설정합니다.

8번의 `my_world_edit.launch.py`를 가져와 로봇을 생성할 때 9번의 `spawn_my_burger_edit.launch.py`를 호출하도록 수정했습니다.

<br>

- **launch/spawn_my_burger_edit.launch.py**

Burger 모델을 Gazebo에 생성하고, `ros_gz_bridge`로 라이다, 오도메트리, 속도 명령을 Gazebo와 ROS 2 사이에 전달하는 launch 파일입니다.

8번의 `spawn_my_burger.launch.py`를 가져와 모델과 브리지 설정을 9번 패키지에서 읽도록 경로를 수정했습니다. 현재 브리지 설정은 Nav2가 발행하는 `/cmd_vel`을 `geometry_msgs/msg/Twist` 타입으로 받아 Gazebo에 전달합니다.

<br>

### 10번 `10_costmap`

9번에서 실행한 Gazebo와 저장된 지도를 사용해 Nav2를 실행하고, 전역·로컬 코스트맵과 주행 경로를 비교하는 패키지입니다.

<br>

#### config

- **config/nav2_params.yaml**

AMCL, 경로 계획기, 주행 컨트롤러, 코스트맵 등 Nav2 노드의 설정을 모아 둔 파일입니다. 전역 코스트맵은 `map` 좌표계에서 저장된 지도와 센서 정보를 사용합니다. 로컬 코스트맵은 `odom` 좌표계에서 로봇 주변의 3*3 영역을 따라가며 라이다로 감지한 장애물을 반영합니다.

`/opt/ros/jazzy/share/nav2_bringup/params/nav2_params.yaml`을 가져오며 현재 두 코스트맵의 `robot_radius`는 0.22이고, 장애물 주변에 비용을 부여하는 `inflation_radius`는 0.7입니다.

<br>

#### launch

- **launch/nav_bringup_costmap.launch.py**

저장된 지도와 AMCL을 불러오고, 경로 계획기·주행 컨트롤러·코스트맵을 시작하는 launch 파일입니다.

`/opt/ros/jazzy/share/nav2_bringup/launch/bringup_launch.py`를 가져와, `params_file`의 기본 경로를 10번의 `config/nav2_params.yaml`로 수정했습니다. Gazebo는 9번 launch로, RViz2는 `nav2_bringup`의 `rviz_launch.py`로 각각 실행합니다.

<br>

### 패키지 실행 방법

ROS 2 Jazzy가 설치된 Ubuntu 또는 WSL에서 6·9·10번 패키지를 같은 워크스페이스에 넣고 빌드합니다. 실행 예시의 지도 경로를 사용하려면 이 실습 폴더의 `map/custom_world.yaml`과 `map/custom_world.pgm`을 `~/robot_navigation/colcon_ws/map/`에 함께 둡니다.

```bash
source /opt/ros/jazzy/setup.bash
cd ~/robot_navigation/colcon_ws
colcon build --packages-select 6_gazebo 9_navigation 10_costmap
source install/setup.bash
```

**터미널 1에서 9번 Gazebo와 로봇을 실행합니다.**

```bash
source ~/robot_navigation/colcon_ws/install/setup.bash
export TURTLEBOT3_MODEL=burger
ros2 launch 9_navigation my_nav_world.launch.py
```

**터미널 2에서 Nav2를 실행합니다.** 9번 기본 실습은 아래 첫 번째 명령을, 10번 코스트맵 실습은 두 번째 명령을 사용합니다.

```bash
source ~/robot_navigation/colcon_ws/install/setup.bash

# 9번 기본 Nav2 설정
ros2 launch nav2_bringup bringup_launch.py \
  map:="$HOME/robot_navigation/colcon_ws/map/custom_world.yaml" \
  use_sim_time:=true autostart:=true

# 10번 패키지의 Nav2 설정
ros2 launch 10_costmap nav_bringup_costmap.launch.py \
  map:="$HOME/robot_navigation/colcon_ws/map/custom_world.yaml" \
  use_sim_time:=true autostart:=true
```

**터미널 3에서 RViz2를 실행합니다.**

```bash
source /opt/ros/jazzy/setup.bash
ros2 launch nav2_bringup rviz_launch.py use_sim_time:=true
```

### RViz2 설정과 실행 결과 확인

`Global Options → Fixed Frame`을 `map`으로 설정합니다. 지도가 뜨면 `2D Pose Estimate`로 Gazebo에 있는 로봇의 현재 위치와 방향을 지정합니다. Nav2가 활성화되면 `Nav2 Goal`로 목적지를 지정합니다. 초기 위치를 입력하기 전에 `global_costmap`이 시간 초과됐다면 Nav2를 다시 시작하고 지도가 뜨는 대로 초기 위치를 지정합니다.

10번에서는 아래 표시를 추가하여 전체 경로, 컨트롤러가 참고하는 경로, 실제로 선택한 단기 궤적을 비교합니다. 기본 RViz 설정에 이미 있는 코스트맵이나 경로 항목은 토픽과 색상을 확인하여 사용합니다.

| RViz2 표시 | 토픽 | 설정과 확인할 내용 |
| --- | --- | --- |
| `Path` | `/plan` | 초록색. 출발점에서 목적지까지 계획한 전체 경로입니다. |
| `Path` | `/transformed_global_plan` | 노란색. 컨트롤러가 가까운 구간을 가져와 로컬 좌표계로 변환한 경로입니다. |
| `Path` | `/optimal_trajectory` | 분홍색. MPPI 컨트롤러가 선택한 단기 주행 궤적입니다. |
| `Map` | `/global_costmap/costmap` | `Color Scheme`을 `costmap`으로 설정합니다. 전체 지도에서 장애물과 주변 비용을 확인합니다. |
| `Map` | `/local_costmap/costmap` | `Color Scheme`을 `costmap`으로 설정합니다. 로봇을 따라 움직이는 로컬 코스트맵을 확인합니다. |
| `Polygon` | `/local_costmap/published_footprint` | 충돌 검사에 사용하는 로봇의 바닥 윤곽을 확인합니다. |

두 코스트맵은 `Topic → Durability Policy`를 `Transient Local`로 설정합니다. 벽 모서리를 돌아가는 목표를 지정하면 전역 경로와 단기 궤적이 장애물 주위의 비용을 어떻게 반영하는지 확인할 수 있습니다.

<br>

## Navigation2 개념 내용 정리

**Navigation2(Nav2)** : 지도 위에서 장애물을 피해 목적지까지 주행하는 자율주행 소프트웨어 패키지. 서버들 간의 Action 통신 & Behavior Tree로 작동

**Nav2의 Action Server**
1. Planner Server -> 전체 경로 계획
2. Controller Server -> 속도 명령 계산
3. Behavior Server -> 위기 탈출
4. BT Navigation Server -> 전체 총괄

**Lifecycle Nodes**: Nav2의 모든 서버들을 움직이도록 통제하는 상태관리 시스템
1. unconfigured -> 노드가 막 켜진 상태
2. inactive -> 설정 파일을 읽어 필요한 메모리를 할당받음
3. active -> 네비게이션이 작동하는 상태
4. finalized -> 노드가 안전하게 종료되기 직전의 상태, 사용한 자원 반납

### Planning

인지 정보를 기반으로 환경 상황 분석, 목적지까지의 최적 경로를 생성하는 작업

**Costmap** : 안전하게 경로를 계획할 수 있도록 주변 환경 정보를 2차원 격자(grid) 형태로 수치화한 지도

<br>

- **Global Planner** : 시작점에서 목표점까지 가기 위해 경로를 계산하기 위한 시스템
- **Global Path** : Global Planner가 계산한 시작점에서 목표점까지의 전체적인 이동 경로
- **Global Costmap** : 주변 환경 정보를 2차원 grid 형태로 수치화한 지도
충돌 여부는 로봇 몸체의 크기를 고려하며 각 셀은 일반 trinary 지도와 다르게 0-255의 uint8 수치로 이루어짐

<br>

- **Costmap의 Cost value**:
| 수치 | 정보 | 설명 |
| --- | --- | --- |
| 255 | NO_INFORMATION | 미관측/미데이터 영역 |
| 254 | LETHAL_OBSTACLE | 장애물 영역 |
| 253 | INSCRIBED_INFLATED_OBSTACLE | 장애물은 아니지만 로봇의 크기를 고려할 시 충돌하는 영역 |
| 1 - 252 | Traversable | 장애물 주변으로 갈수록 점수가 높아지는 팽창구역 |
| 0 | FREE_SPACE | 장애물이 없는 자유 이동 구역 |

<br>

- **Costmap의 Layers**
Static Layer : SLAM을 통해 미리 만들어둔 고정된 맵(map.yaml) 기반 주행 중에 변하지 않는 부동의 구조물 표현
Obstacle Layer : 센서 측정 중에 실시간으로 반영되는 장애물 레이어
Inflation Layer :  장애물 주위로 위험 구역(Buffer)을 동심원 형태로 확장

<br>

- **Global Planner의 알고리즘**
Global Costmap 기반으로 전체 경로를 계획하며 연산량이 많기 때문에 최초 한 번, 이벤트 기반, 또는 느린 주기로 계산합니다. 알고리즘으로는 Dijkstra, A* 를 사용합니다.

<br>

### Action

계획된 경로에 따른 이동 명령 생성, 로봇의 속도 및 방향 제어 역할

**Frontier Exploration** : Free cell 주변의 Unknown cell를 Frontier 후보로 두며, Frontier 후보 중 목표점 선택 후 해당 목표로 Global Path 생성, 마지막으로 Local Planner로 모터 제어하여 이동

<br>

- **Local Planner** : 현재 위치와 주변 환경을 고려하여 가까운 구간에서 움직임을 계산 및 제어하는 시스템
- **Local Path** : Local Planner가 현재 움직임을 제어하기 위해 사용하는 가까운 구간의 경로
- **Local Costmap** : 로봇을 중심으로 하는 작은 사각형 형태의 Costmap. 로봇 Frame 기준으로 작동

<br>

- **Trajectory** : 시간에 따른 로봇의 움직임 경로

/plan: 글로벌 경로
/transformed_global_plan: 글로벌 경로를 로봇 TF로 변환
/optimal_trajectory: 로컬 플래너가 예상한 최상 시나리오 

<br>

- **Look-ahead 과정**
1. 로봇의 위치 파악 -> 유클리드 거리로 현재 로봇 좌표 기준 가장 가까운 waypoint 계산
2. Look-ahead Point 설정 -> 거리 기반 목표점 설정(직선 거리가 아닌 경로 거리)
3. Look-ahead Point 좌표를 로봇 Frame으로 변환 -> 로봇 좌표를 원점으로, heading을 0도로 두고 계산
4. 곡률 계산 -> $\kappa = \frac{2y_{LA}}{x_{LA}^2 + y_{LA}^2}$
5. 바퀴 속도 계산 및 전달 -> 선속도, 각속도, 좌측 및 우측 바퀴 속도 계산

<br>

- **Look-ahead Distance 조정** : Look-ahead Distance가 너무 긴 경우 경로에서 크게 벗어날 가능성이 있으며 너무 짧은 경우 커브에서 불안정한 움직임이 발생되므로 적당한 조정 필요
- **Single Look-ahead 문제점** : 단 하나의 목표점만 바라보고 주행하다 경로의 곡률이나 주행 환경이 변할 때 급커브 사전 예측 실패 등 문제 발생되므로 Look-ahead Distance를 단축하거나 Look-ahead Point 방향을 검사해야 합니다.

<br>

- **Local Planner의 알고리즘**

**DWA / DWB** : 현재 위치에서 특정 시간 동안 갈 수 있는 모든 경로 비교
• 장점: 연산 쉬움
• 단점: greedy 탐색 -> 쉽게 갇힘

**TEB** : 고무줄의 성질을 이용하여 로봇–waypoint 연결
• 장점: 매끄러운 궤적 제공
• 단점: 연산량 과다

**MPPI (Model Predictive Path Integral)** : 예측 제어 + 확률적 시뮬레이션 이용, 비선형 계산 X, 수많은 가상 시나리오들을 시뮬레이션, GPU 및 CPU 멀티스레딩에 유리, 현재 ROS2에서 이용중

<br>

- **Decision Making** : 로봇이 지금 당장 어떤 행동을 해야 할지 결정하는 역할

**Finite State Machine (FSM)** : 그래프 구조, 상태와 전이로 구성, 동작 프로세스가 단순한 경우 이용
**Behavior Tree (BT)** : 트리 구조, 노드로 구성, 다양한 조건 및 예외가 복잡하게 얽힌 경우 이용

**BT - Leaf Node** : 실제 로봇의 상태, 동작 확인
Task / Action: 로봇이 실제로 수행하는 작업
Condition: 센서 값이나 현재 상태를 검사해 참 거짓 판별

**BT - Internal Node** : child 노드들의 실행 흐름을 결정하는 관리자

**BT 노드의 특징**
• Success / Failure / Running 상태 반환
• Child의 결과에 따라 다음 실행 흐름 결정
• S/F/R 결과는 parent로 Bubble Up
• Tick 단위로 평가 및 실행

**BT 수행 단계**
Selector -> Sequence -> Parallel -> Fallback (Selector) -> Reactive Fallback -> Reactive Sequence -> Pipeline Sequence -> Recovery Node -> Round Robin