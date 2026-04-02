#!/usr/bin/env python3
import rclpy
from rclpy.node import Node
from sensor_msgs.msg import Image
from cv_bridge import CvBridge
import cv2
from ultralytics import YOLO
from yolov8_msgs.msg import Yolov8Inference
from yolov8_msgs.msg import InferenceResult

class YoloDetector(Node):
    def __init__(self):
        super().__init__('yolo_detector')

        self.subscription = self.create_subscription(
            Image,
            '/camera/image_raw',
            self.image_callback,
            10)
        
        self.yolov8_pub = self.create_publisher(Yolov8Inference, "/Yolov8_Inference", 1)
        self.yolov8_inference = Yolov8Inference()
        
        self.bridge = CvBridge()
        
        # 2. Load the 'Small' model for better accuracy than 'Nano'
        self.model = YOLO('yolov8s.pt') 
        
        self.frame_count = 0
        
        self.get_logger().info('Optimized YOLO Detector Node Started')

    def image_callback(self, msg):
        # 4. FRAME SKIPPING: Only process 1 out of every 5 frames
        self.frame_count += 1
        if self.frame_count % 5 != 0:
            return

        try:
            # 5. Convert ROS Image to OpenCV
            cv_image = self.bridge.imgmsg_to_cv2(msg, desired_encoding='bgr8')
            
            # 6. INFERENCE: Resize to 320 for speed
            # verbose=False stops the terminal from being flooded with text
            results = self.model.predict(cv_image, imgsz=320, conf=0.4, verbose=False)
            self.yolov8_inference.header.frame_id = "inference"
            self.yolov8_inference.header.stamp = self.get_clock().now().to_msg()

            # 7. VISUALIZATION
            for result in results:
                # .plot() creates the image with boxes and labels
                annotated_frame = result.plot()
                
                # Show the output in a window
                cv2.imshow("YOLOv8 Real-Time Detection", annotated_frame)
                boxes = result.boxes
                for box in boxes:
                    self.inference_result = InferenceResult()
                    b = box.xyxy[0].to('cpu').detach().numpy().copy()  # get box coordinates in (top, left, bottom, right) format
                    c = box.cls
                    self.inference_result.class_name = self.model.names[int(c)]
                    self.inference_result.conf = float(box.conf[0])
                    self.inference_result.top = int(b[0])
                    self.inference_result.left = int(b[1])
                    self.inference_result.bottom = int(b[2])
                    self.inference_result.right = int(b[3])
                    self.yolov8_inference.yolov8_inference.append(self.inference_result)
            
            # 8. Necessary for OpenCV window to refresh
            self.yolov8_pub.publish(self.yolov8_inference)
            self.yolov8_inference.yolov8_inference.clear()
            cv2.waitKey(1)
            
        except Exception as e:
            self.get_logger().error(f'Vision Error: {str(e)}')

def main(args=None):
    rclpy.init(args=args)
    node = YoloDetector()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()
        cv2.destroyAllWindows()

if __name__ == '__main__':
    main()