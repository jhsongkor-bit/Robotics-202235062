import math
import time
from sensor_msgs.msg import LaserScan
from geometry_msgs.msg import TwistStamped
from nav_msgs.msg import Odometry
from std_msgs.msg import String
import rclpy
from rclpy.node import Node
from rclpy.qos import qos_profile_sensor_data
from tf_transformations import euler_from_quaternion


class SimpleBackObstacleAvoider(Node):
    def __init__(self):
        super().__init__('simple_back_obstacle_avoider')

        self.cmd_pub = self.create_publisher(TwistStamped, '/cmd_vel', 10)
        self.scan_sub = self.create_subscription(
            LaserScan, '/scan', self.scan_callback, qos_profile_sensor_data
        )
        self.odom_sub = self.create_subscription(Odometry, '/odom', self.odom_callback, 10)

        self.state = "MOVE"

        self.front_threshold = 0.25
        self.linear_speed = 0.2
        self.angular_speed = 0.5
        
        self.current_yaw = 0.0
        self.target_yaw = 0.0
        self.yaw_tolerance = 0.05
        self.rotation_angle = math.pi / 6

        self.reverse_speed = 0.1
        self.backup_until = 0.0
        self.backed_up = False
        self.backup_timer = self.create_timer(0.1, self.stop_backup)

    def odom_callback(self, msg: Odometry):
        orientation = msg.pose.pose.orientation
        quat = [orientation.x, orientation.y, orientation.z, orientation.w]
        _, _, self.current_yaw = euler_from_quaternion(quat)

    def scan_callback(self, scan: LaserScan):
        left_vals = [distance for distance in scan.ranges[:31] if math.isfinite(distance)]
        left_avg = sum(left_vals) / len(left_vals) if left_vals else 0.0

        right_vals = [distance for distance in scan.ranges[-30:] if math.isfinite(distance)]
        right_avg = sum(right_vals) / len(right_vals) if right_vals else 0.0

        front_vals = left_vals + right_vals
        front_min = min(front_vals) if front_vals else float('inf')

        rear_vals = [
            distance for index, distance in enumerate(scan.ranges)
            if math.cos(scan.angle_min + index * scan.angle_increment) <= -math.cos(math.pi / 6)
        ]
        rear_clear = (
            len(rear_vals) * abs(scan.angle_increment) >= math.radians(55)
            and all(distance > 0.30 for distance in rear_vals)
        )

        ts = TwistStamped()
        ts.header.stamp = self.get_clock().now().to_msg()

        if self.state == "BACKUP":
            if rear_clear and time.monotonic() < self.backup_until:
                ts.twist.linear.x = -self.reverse_speed
            else:
                self.state = "MOVE"
        elif self.state == "TURN":
            angle_diff = self.normalize_angle(self.target_yaw - self.current_yaw)

            if abs(angle_diff) > self.yaw_tolerance:
                ts.twist.linear.x = 0.0
                ts.twist.angular.z = self.angular_speed * (1 if angle_diff > 0 else -1)
            else:
                self.state = "MOVE"

        else:
            if front_min > self.front_threshold:
                self.backed_up = False
                ts.twist.linear.x = self.linear_speed
                ts.twist.angular.z = 0.0
            elif left_vals and right_vals and max(left_avg, right_avg) <= self.front_threshold:
                if rear_clear and not self.backed_up:
                    self.state = "BACKUP"
                    self.backed_up = True
                    self.backup_until = time.monotonic() + 1.0
                    ts.twist.linear.x = -self.reverse_speed
            else:
                self.state = "TURN"

                turn_dir = 1 if left_avg > right_avg else -1
                self.target_yaw = self.normalize_angle(self.current_yaw + turn_dir * self.rotation_angle)

                ts.twist.linear.x = 0.0
                ts.twist.angular.z = self.angular_speed * turn_dir

        self.cmd_pub.publish(ts)

    def stop_backup(self):
        if self.state == "BACKUP" and time.monotonic() >= self.backup_until:
            self.state = "MOVE"
            ts = TwistStamped()
            ts.header.stamp = self.get_clock().now().to_msg()
            self.cmd_pub.publish(ts)

    def normalize_angle(self, angle):
        return math.atan2(math.sin(angle), math.cos(angle))


def main():
    rclpy.init()
    node = SimpleBackObstacleAvoider()
    rclpy.spin(node)
    node.destroy_node()
    rclpy.shutdown()


if __name__ == '__main__':
    main()
