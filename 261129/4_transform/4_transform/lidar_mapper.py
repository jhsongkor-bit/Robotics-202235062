from collections import deque

import rclpy
from rclpy.node import Node
from rclpy.qos import qos_profile_sensor_data
from sensor_msgs.msg import LaserScan
from tf2_geometry_msgs import PointStamped, do_transform_point
from visualization_msgs.msg import Marker, MarkerArray
import tf2_ros
from rclpy.time import Time
import math


class LidarMapper(Node):
    def __init__(self):
        super().__init__('lidar_mapper')

        self.sub = self.create_subscription(
            LaserScan, '/scan', self.scan_callback, qos_profile_sensor_data
        )
        self.marker_pub = self.create_publisher(MarkerArray, '/lidar_points', 10)

        self.tf_buffer = tf2_ros.Buffer()
        self.tf_listener = tf2_ros.TransformListener(self.tf_buffer, self)

        self.points = deque(maxlen=2000)

    def scan_callback(self, msg: LaserScan):
        i = 0
        theta = msg.angle_min
        ranges = msg.ranges

        point = PointStamped()
        point.header = msg.header
        transform = None

        transform = self.tf_buffer.lookup_transform('odom', msg.header.frame_id, Time.from_msg(msg.header.stamp))

        for distance in ranges:
            if math.isfinite(distance) and msg.range_min <= distance <= msg.range_max:
                x = distance * math.cos(theta)
                y = distance * math.sin(theta)
                self.get_logger().info(f'LiDAR[{i}] frame={msg.header.frame_id} x={x:.3f}, y={y:.3f}')

                if transform is not None:
                    point.point.x = x
                    point.point.y = y
                    self.points.append(do_transform_point(point, transform).point)

            i += 1
            theta = msg.angle_min + i * msg.angle_increment

        self.publish_markers()

    def publish_markers(self):
        marker_array = MarkerArray()

        for i, p in enumerate(self.points):

            marker = Marker()
            marker.header.frame_id = "odom"
            marker.header.stamp = self.get_clock().now().to_msg()
            marker.ns = "lidar_points"
            marker.id = i
            marker.type = Marker.SPHERE
            marker.action = Marker.ADD

            marker.pose.position.x = p.x
            marker.pose.position.y = p.y
            marker.pose.position.z = 0.0
            marker.pose.orientation.w = 1.0

            marker.scale.x = 0.05
            marker.scale.y = 0.05
            marker.scale.z = 0.05

            marker.color.a = 1.0
            marker.color.r = 1.0
            marker.color.g = 0.2
            marker.color.b = 0.2

            marker_array.markers.append(marker)

        self.marker_pub.publish(marker_array)


def main():
    rclpy.init()
    node = LidarMapper()
    rclpy.spin(node)
    node.destroy_node()
    rclpy.shutdown()


if __name__ == '__main__':
    main()
