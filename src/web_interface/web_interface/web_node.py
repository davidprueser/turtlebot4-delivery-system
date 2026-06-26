#!/usr/bin/env python3

import os
import threading
import time
import uuid

import rclpy
from rclpy.node import Node
from std_msgs.msg import String, Bool
from geometry_msgs.msg import Point
from flask import Flask, render_template
from flask_socketio import SocketIO, emit
from werkzeug.security import generate_password_hash, check_password_hash
from ament_index_python.packages import get_package_share_directory
from datetime import datetime

package_share = get_package_share_directory('web_interface')
this_dir = os.path.dirname(os.path.realpath(__file__))
static_folder = os.path.join(package_share, 'static')
template_folder = os.path.join(package_share, 'templates')


print("Template path:", template_folder)
print("Static path:", static_folder)

room_to_point={
    #Left side of the door
    "2.51": Point(x=-0.4, y=-3.6, z=0.0),
    "2.52": Point(x=-0.4, y=1.25, z=0.0),
    "2.53": Point(x=-0.4, y=4.58, z=0.0),
    # Right side of the door
    "2.54": Point(x=0.4, y=4.54, z=0.0),
    "2.55": Point(x=0.4, y=1.2, z=0.0),
    "2.56": Point(x=0.4, y=-1.46, z=0.0),
    "2.57": Point(x=0.337, y=-3.23, z=0.0),
}
# ROS2 Node
class RosWebBridge(Node):
    def __init__(self):
        super().__init__('ros_web_bridge')
        self.sender_pub = self.create_publisher(Point, 'sender_location', 10)
        self.goal_pub = self.create_publisher(Point, 'receiver_location', 10)
        # self.priority_pub = self.create_publisher(String, 'high_priority', 10)
        self.delivery_received_pub = self.create_publisher(Bool, 'delivery_validation', 10)
        self.received_pub = self.create_publisher(Bool, 'receiver_validation', 10)
        self.get_logger().info('RosWebBridge node started')
        # For storing purposes
        self.last_recipient_pose = None
        #Password purposes
        self.current_sender_room = None
        self.current_receiver_room = None
        self.delivery_start_time = None

        # Logfile-Handling
        self.log_dir = "logs"
        os.makedirs(self.log_dir, exist_ok=True)
        self.active_tasks = {}
        self.current_log_date = None
        self.log_file = None
        self._open_new_logfile()

        self.create_subscription(Bool, 'receiver_validation', self.delivery_validated_callback, 10)
        self.create_subscription(String, 'sender_notification',
        lambda msg: socketio.emit('notify_sender', {'message': msg.data}, broadcast=True), 10)
        self.create_subscription(String, 'receiver_notification',
        lambda msg: socketio.emit('notify_receiver', {'message': msg.data}, broadcast=True), 10)

    # def publish_priority(self, priority):
    #     msg = String()
    #     msg.data = str(priority)
    #     #self.priority_pub.publish(msg)
    #     self.get_logger().info(f'Priority published:{msg} ')
    def publish_sender(self, point_msg : Point):
        self.sender_pub.publish(point_msg)
        self.get_logger().info(f"Published sender: {point_msg.x}, {point_msg.y}, {point_msg.z}")

    def publish_goal(self, point_msg : Point):
        self.goal_pub.publish(point_msg)
        self.get_logger().info(f"Published goal: {point_msg.x}, {point_msg.y}, {point_msg.z}")

    def publish_received(self):
        msg = Bool(data=True)
        self.received_pub.publish(msg)
        self.get_logger().info(f"Published received: {msg.data}")
    def publish_delivery_received(self):
        msg = Bool(data=True)
        self.delivery_received_pub.publish(msg)
        self.get_logger().info(f"Published delivery received: {msg.data}")
    def delivery_validated_callback(self, msg: Bool):
        duration = time.time() - (self.delivery_start_time or time.time())
        duration_str = self._format_duration(duration)
        if msg.data:
            summary = {
                'start': self.current_sender_room or "unknown",
                'target': self.current_receiver_room or "unknown",
                'duration': duration_str
            }
            socketio.emit('delivery_summary', summary)
            self._write_log(summary['start'], summary['target'], duration_str, "SUCCESS")
            self.get_logger().info(f"Delivery summary sent: {summary}")
        else:
            socketio.emit('delivery_summary', {
                'start': self.current_sender_room or "unknown",
                'target': self.current_receiver_room or "unknown",
                'duration': duration_str,
                'status': "FAILED"
            })
            self._write_log(self.current_sender_room or "unknown",
                        self.current_receiver_room or "unknown",
                        duration_str, "FAILED")
            self.get_logger().warn("Delivery failed, logged as FAILED")
    def _format_duration(self, seconds: float) -> str:
        minutes, secs = divmod(int(seconds), 60)
        if minutes > 0:
            return f"{minutes}m {secs}s"
        return f"{secs}s"
    def _open_new_logfile(self):
        today = datetime.now().strftime("%Y-%m-%d")
        if self.current_log_date != today:
            self.current_log_date = today
            if self.log_file:
                self.log_file.close()
            filename = os.path.join(self.log_dir, f"deliveries_{today}.log")
            self.log_file = open(filename, "a", encoding="utf-8")
            self.get_logger().info(f"New logfile opened: {filename}")

    def _write_log(self, start, target, duration, status):
        if not start or not target or start == "unknown" or target == "unknown" or duration == 0:
            return
        self._open_new_logfile()  # check for new day
        timestamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
        line = f"{timestamp} | Start: {start} | Ziel: {target} | Dauer: {duration} | Status: {status}\n"
        self.log_file.write(line)
        self.log_file.flush()
        self.get_logger().info(f"Logged delivery: {line.strip()}")

app = Flask(__name__, template_folder=template_folder, static_folder=static_folder)
#socketio = SocketIO(app
socketio = SocketIO(app, async_mode='threading')

ros_node = None
#Passwords
app.secret_key = 'your-secret-key-here'
room_passwords = {
    "2.51": {
        "load": generate_password_hash("load251"),
        "receive": generate_password_hash("receive251")
    },
    "2.52": {
        "load": generate_password_hash("load252"),
        "receive": generate_password_hash("receive252")
    },
    # Add all other rooms similarly
    "2.53": {
        "load": generate_password_hash("load253"),
        "receive": generate_password_hash("receive253")
    },
    "2.54": {
        "load": generate_password_hash("load254"),
        "receive": generate_password_hash("receive254")
    },
    "2.55": {
        "load": generate_password_hash("load255"),
        "receive": generate_password_hash("receive255")
    },
    "2.56": {
        "load": generate_password_hash("load256"),
        "receive": generate_password_hash("receive256")
    },
    "2.57": {
        "load": generate_password_hash("load257"),
        "receive": generate_password_hash("receive257")
    }
}
passwords ={
    'loaded': generate_password_hash('load123'),
    'received': generate_password_hash('received123')
}
# Flask route
@app.route('/')
def index():
    return render_template('request_delivery.html')

@socketio.on('verification')
def handle_verification(data):
    task_id = data.get('task_id')
    status = data.get('status')
    password = data.get('password')
    room = data.get('room')

    if task_id not in ros_node.active_tasks:
        emit("verification_error", {'message': 'Invalid task id'})
        return
    if not room or room not in room_passwords:
        emit('verification_error', {'message': 'Invalid room specified'})
        return

    password_type = "load" if status == "loaded" else "receive"
    if not password or not check_password_hash(room_passwords[room][password_type], password):
        emit('verification_error', {'message': f'Invalid {password_type} password for {room}'})
        return

    task = ros_node.active_tasks[task_id]
    task['status'] = status  # update task status

    if status == 'loaded' and ros_node.last_recipient_pose is not None:
        ros_node.publish_goal(ros_node.last_recipient_pose)
        emit('verification_success', {'message': f'Loading verified for {room}', 'task_id': task_id, 'status': 'loaded'}, broadcast=True)
    elif status == 'received':
        ros_node.publish_received()
        emit('verification_success', {'message': f'Receiving verified for {room}', 'task_id': task_id, 'status': 'received'}, broadcast=True)


# WebSocket Handlers
@socketio.on('delivery_request')
def handle_request(data):
    sender_room = data['sender']
    recipient_room = data['recipient']

    task_id = str(uuid.uuid4())
    task = {
        "task_id": task_id,
        "sender": sender_room,
        "recipient": recipient_room,
        "start_time": time.time(),
        "status": "waiting_load"
    }
    ros_node.active_tasks[task_id] = task


    #priority_str = data['priority']

    #priority = 1 if priority_str == 'High' else 0
    sender_point = room_to_point[sender_room]
    recipient_point = room_to_point[recipient_room]
    #Saving the recipient pose for later
    ros_node.last_recipient_pose = recipient_point
    ros_node.current_sender_room = sender_room
    ros_node.current_receiver_room = recipient_room
    ros_node.delivery_start_time = time.time()
    ros_node.publish_sender(sender_point)

    emit('delivery_created', task , broadcast=True)
    #ros_node.publish_priority(str(priority))


# @socketio.on('verification')
# def handle_verification(data):
#     status = data.get('status')
#     if status == 'loaded' and ros_node.last_recipient_pose is not None:
#         ros_node.publish_goal(ros_node.last_recipient_pose)
#     elif data['status'] == 'received':
#         ros_node.publish_received()




def ros_spin():
    global ros_node
    rclpy.init()
    ros_node = RosWebBridge()
    ros_node.create_subscription(
        String,
        '/sender_notification',
        lambda msg: socketio.emit('/sender_notification', {'message': msg.data},  broadcast=True),
        10
    )
    ros_node.create_subscription(
        String,
        '/receiver_notification',
        lambda msg: socketio.emit('/receiver_notification', {'message': msg.data}, broadcast=True),
        10
    )
    rclpy.spin(ros_node)
    ros_node.destroy_node()
    rclpy.shutdown()

def main():
    # Start ROS2 in background
    ros_thread = threading.Thread(target=ros_spin, daemon=True)
    ros_thread.start()

    # Start Flask in main thread
    socketio.run(app, host='0.0.0.0', port=5000, debug=True, allow_unsafe_werkzeug=True)

if __name__ == '__main__':
    # Start ROS2 in background
    main()
