import cv2
import requests
import numpy as np
import time

# ======================================================
# 1. ESP32-CAM SETTINGS
# ======================================================
stream_url = "http://192.168.0.10/picture"
led_url_base = "http://192.168.0.10/led?state="

# ======================================================
# 2. BLUE COLOR RANGE 
# ======================================================

lower_blue = np.array([100, 100, 70])
upper_blue = np.array([130, 255, 255])

# ======================================================
# 3. DETECTION SETTINGS
# ======================================================
min_area = 800        
led_cooldown = 1.0    
last_seen_time = 0    

prev_state = None
last_led_change = 0

print("Starting Blue Detection. Press 'q' in the video window to quit.")
print("This script will NEVER stop.")

while True:
    try:
        # Request image from ESP32 with a 5-second timeout
        response = requests.get(stream_url, stream=True, timeout=5)
        
        if response.status_code == 200:
            img_array = np.asarray(bytearray(response.content), dtype=np.uint8)
            frame = cv2.imdecode(img_array, cv2.IMREAD_COLOR)
            
            if frame is None:
                print("Warning: Received empty image. Retrying...")
                time.sleep(0.5)
                continue

            hsv = cv2.cvtColor(frame, cv2.COLOR_BGR2HSV)
            mask = cv2.inRange(hsv, lower_blue, upper_blue)
            
            
            kernel = np.ones((5, 5), np.uint8)
            mask = cv2.morphologyEx(mask, cv2.MORPH_OPEN, kernel)
            mask = cv2.morphologyEx(mask, cv2.MORPH_CLOSE, kernel)
            mask = cv2.dilate(mask, kernel, iterations=1) 
            
            contours, _ = cv2.findContours(mask.copy(), cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
            
            detected = False
            if len(contours) > 0:
                largest_contour = max(contours, key=cv2.contourArea)
                if cv2.contourArea(largest_contour) > min_area:
                    detected = True
                    x, y, w, h = cv2.boundingRect(largest_contour)
                    cv2.rectangle(frame, (x, y), (x+w, y+h), (255, 0, 0), 2)

            # LED CONTROL
            current_time = time.time()
            
            if detected:
                last_seen_time = current_time 
                if prev_state != "on" and (current_time - last_led_change) > led_cooldown:
                    try:
                        requests.get(led_url_base + "on", timeout=2)
                        prev_state = "on"
                        last_led_change = current_time
                    except: pass
            else:
                if prev_state == "on" and (current_time - last_seen_time) > 1.5:
                    try:
                        requests.get(led_url_base + "off", timeout=2)
                        prev_state = "off"
                        last_led_change = current_time
                    except: pass

            cv2.imshow('Blue Detection', frame)
            cv2.imshow('Mask', mask)
            
            if cv2.waitKey(1) == ord('q'):
                break
        else:
            print(f"Failed to fetch image. Status code: {response.status_code}")
            
    except Exception as e:
        print(f"Connection lost: {e}")
        print("Retrying in 1 second...")
        time.sleep(1)
        continue 

cv2.destroyAllWindows()
print("Program stopped by user.")
