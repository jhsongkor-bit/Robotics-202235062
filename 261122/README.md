# 261122 실습

## 실습에 대한 설명


폴더 구조
| 폴더 | 실습 내용 |
| --- | --- |
| `1_pubsub/` | publisher, processor, subscriber 관련 실습 |
| `2_srvmsg/` |  |
| `custom_interfaces/` | 메시지와 서비스 정의 및 빌드 설정 |

## 1_pubsub

### 구현 코드 (publisher, processor, subscriber)


실행 파이프라인 :
`publisher` → `/input_topic` → `processor` → `/result_topic` → `subscriber`


- 1_pubsub/1_pubsub/publisher.py : 키보드 입력을 기다립니다. 키보드 입력 후 Enter를 누르면 문자열을 소문자로 바꿔 input_topic에 보냅니다. 타이머 주기는 0.5초이며, 메시지를 보내려면 입력이 필요합니다.


- 1_pubsub/1_pubsub/processor.py : 처음 위치 좌표 [0, 0]을 시작으로 키에 따라 현재 위치를 바꾼 뒤, 결과를 문자열로 변환해 result_topic에 보냅니다. 다른 키가 들어오면 현재 좌표를 그대로 보냅니다.

input_topic에 들어오는 입력을 받고 그 입력이 w,a,s,d 인지 순서대로 확인하며 만약 입력이 그 중 하나라면 현재 위치에서 다음과 같은 변화를 줍니다.

| 입력 | y 좌표 변화 | x 좌표 변화 |
| --- | ---: | ---: |
| w | -1 | 0 |
| a | 0 | -1 |
| s | +1 | 0 |
| d | 0 | +1 |
| (그외) | 0 | 0 |

예를 들어 [0, 0]인 상태에서 input_topic에 a가 들어온다면 위치는 [1, 0]이 되고 이 위치 배열을 result_topic을 통해 보내게 됩니다.


- 1_pubsub/1_pubsub/subscriber.py : result_topic을 통해 받은 좌표 배열을 `Your location: "[...]"` 형식으로 출력합니다.


### Launch 파일

- 1_pubsub/launch/ex.launch.py : 261121 실습에서 구현했던 talker와 listener를 각각 새 터미널에서 한번에 launch하여 실행하도록 구성됩니다.

- 1_pubsub/launch/my_location.launch.py : publisher, processor, subscriber를 한번에 launch하여 실행합니다.


### 실행 방식

```bash
colcon build --base-paths ./1_pubsub
```

각 터미널에서 `source install/setup.bash`를 실행한 뒤, 아래 명령을 하나씩 실행합니다.

```bash
ros2 run 1_pubsub processor
ros2 run 1_pubsub subscriber
ros2 run 1_pubsub publisher
```

### 실행 결과 (Subscriber)

Publisher 터미널에서 `s`를 입력하고 Enter를 누르면 다음과 같이 출력됩니다.

```text
Your location: "[1 0]"
```

<br>

## 2_srvmsg

### 2-1. add_two_ints

클라이언트로부터 서버가 두 정수를 받아 그 합을 클라이언트로 전송합니다.

- 2_srvmsg/2_srvmsg/add_ints_client.py : 클라이언트 노드를 열고 서버가 준비된다면 터미널에서 입력받은 두 개의 정수 a,b를 각각 `request.a.my_num`, `request.b.my_num`에 넣고 /add_two_ints로 비동기적인 요청을 보냅니다. self.future는 서버로부터 전달될 응답을 관리하는 객체이며, `spin_until_future_complete()`를 통해 응답이 도착할 때까지 노드의 이벤트를 처리하며 대기합니다. 응답이 도착하면 `self.future.result()`를 통해 응답 데이터를 가져오고, `response.sum.my_num`에 저장된 두 정수의 합을 출력합니다.

- 2_srvmsg/2_srvmsg/add_ints_server.py : 서버 노드를 열고 클라이언트로부터 /add_two_ints에서 받은 두개의 NUM인 a,b를 더해 `response.sum.my_num`에 담아 돌려줍니다.


**실행 방식**

```bash
colcon build --base-paths ./2_srvmsg ./custom_interfaces --packages-up-to 2_srvmsg
ros2 run 2_srvmsg add_ints_server
ros2 run 2_srvmsg add_ints_client 3 5
```

**실행 결과(클라이언트)**
```
Sum: 8
```


### 2-2. move_robot

클라이언트가 로봇의 현재 위치, 방향, 이동 거리를 보내면 서버가 이동 후의 좌표를 계산해 돌려줍니다.


- 2_srvmsg/2_srvmsg/move_robot_client.py : 서버가 준비되면 입력받은 x, y, theta, distance를 실수로 변환합니다. 좌표와 방향은 `request.current_pose`에, 이동 거리는 `request.distance`에 넣어 /move_robot에 비동기 요청을 보냅니다. `spin_until_future_complete()`로 응답을 기다리고, `self.future.result()`에서 응답을 꺼내 `response.result_pose`의 좌표와 방향을 출력합니다.


- 2_srvmsg/2_srvmsg/move_robot_server.py : /move_robot에 들어온 요청에서 현재 위치와 이동 거리를 읽습니다. x + distance × cos(theta), y + distance × sin(theta)로 새 좌표를 계산하고, 기존 방향과 함께 `response.result_pose`에 담습니다. 통신 성공 여부를 담는 `response.success`에는 True를 넣어 반환합니다.

서버의 로봇 이동 계산의 핵심 원리로는 +x 방향 기준으로 반시계 쪽으로 회전하는 각도(theta)와 이동 거리(distance) 두 변수를 통해 최종 좌표 계산이 이뤄집니다. 삼각형의 가로,높이,빗변을 각각 x,y,r이라 할때, cos(theta)는 x/r 이고 r은 로봇이 theta방향으로 이동한 거리인 삼각형의 빗변이므로 이동한 x좌표는 distance * cos(theta)가 되고, sin(theta)는 y/r이므로 위와 마찬가지로 이동한 y좌표는 distance * sin(theta)가 됩니다. 이후 계산 전 좌표와 여기서 구한 x,y좌표 이동량을 더해서 최종 좌표가 클라이언트로 보내지게 됩니다.


**실행 방식**

`custom_interfaces/CMakeLists.txt`의 파일 경로를 `msg/RobotPose.msg`, `srv/MoveRobot.srv`로 고칩니다. `2_srvmsg/setup.py`의 중복 항목 두 줄을 `move_robot_server = 2_srvmsg.move_robot_server:main`과 `move_robot_client = 2_srvmsg.move_robot_client:main`으로 바꿉니다.

ROS 2 작업공간 환경을 불러온 터미널 두 개에서 서버와 클라이언트를 각각 실행합니다.

```bash
colcon build --base-paths ./2_srvmsg ./custom_interfaces --packages-up-to 2_srvmsg
ros2 run 2_srvmsg move_robot_server
ros2 run 2_srvmsg move_robot_client 1 2 0 3
```

**실행 결과(클라이언트)**

```text
x: 4.0, y: 2.0, theta: 0.0, success: response.success
```
참고 : 현재 출력문은 `response.success`를 문자 그대로 표시합니다. 응답 값 `True`를 출력하려면 f-string에서 `{response.success}`로 적으면 됩니다.


## 3. custom_interfaces

`.msg`는 데이터의 필드 이름과 타입을 정합니다. `.srv`에서 `---` 위에는 요청 필드, 아래에는 응답 필드를 적습니다.

| 파일 | 내용 |
| --- | --- |
| custom_interfaces/msg/Num.msg | 64비트 정수 `my_num` 한 개 |
| custom_interfaces/msg/RobotPose.msg | 64비트 실수 `x`, `y`, `theta` |
| custom_interfaces/srv/AddTwoInts.srv | `Num` 타입의 `a`, `b`를 요청으로 받고 `Num` 타입의 `sum`을 응답으로 반환 |
| custom_interfaces/srv/MoveRobot.srv | `RobotPose` 타입의 `current_pose`와 실수 `distance`를 요청으로 받고 `RobotPose` 타입의 `result_pose`와 bool타입의 `success`를 응답으로 반환 |
| custom_interfaces/CMakeLists | 빌드할 총 4개의 `.msg`, `.srv` 파일을 `rosidl_generate_interfaces()`에 등록해 인터페이스 코드를 생성 |
| custom_interfaces/package.xml | 패키지 정보, `ament_cmake` 빌드 유형, 인터페이스 생성과 사용에 필요한 의존성을 선언 |


## 기본 개념 정리

**Launch** : 여러 노드를 한 번에 실행
setup.py 내부의 data_files에 Launch 파일 경로를 추가


**service**
- 노드 간 요청과 응답 기반 통신
- 클라이언트-서버 구조로 동작
- .srv 파일을 통해 리퀘스트와 리스폰스


**action**
- 장시간 수행되는 작업을 위한 비동기 통신 방식
- client-server로 동작
- goal → feedback → result


**Custom Interface**
- ROS2 노드 간 통신에 사용되는 데이터 구조 정의
- 정의된 인터페이스는 빌드 후 여러 노드에서 재사용 가능

<br>
