import numpy as np
import rclpy
from rclpy.node import Node
from std_msgs.msg import String

class Processor(Node):
    def __init__(self):
        super().__init__('processor')
        self.subscription_ = self.create_subscription(String, '/input_topic', self.callback, 10)
        self.publisher_ = self.create_publisher(String, '/result_topic', 10)

        self.loc = np.array([0,0])
        self.dir_map = np.array([[-1,0],[0,-1],[1,0],[0,1]])


    def callback(self, msg):
        self.get_logger().info(f'Received: "{msg}"')

        if (msg.data == 'w'):
            self.loc += self.dir_map[0]
        elif (msg.data == 'a'):
            self.loc += self.dir_map[1]
        elif (msg.data == 's'):
            self.loc += self.dir_map[2]
        elif (msg.data == 'd'):
            self.loc += self.dir_map[3]
        else:
            pass

        msg = String()
        msg.data = str(self.loc)
        self.publisher_.publish(msg)
        self.get_logger().info(f'Publishing: "{msg.data}"')

def main():
    rclpy.init()
    node = Processor()
    rclpy.spin(node)
    node.destroy_node()
    rclpy.shutdown()

if __name__ == '__main__':
    main()
