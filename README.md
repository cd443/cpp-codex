# cpp-codex
Dummy C++ repo for Codex environment

## Saving the RC car controller sketch

If you want to compile or upload the provided `rc_car_controller.ino` to your ESP32-S3 CAM using the Arduino IDE, follow these steps:

1. Open Arduino IDE 1.8.19 (or newer) on your computer.
2. Choose **File → Open...** and select the `rc_car_controller.ino` file from this repository.
3. The IDE automatically creates the correct sketch folder when you open the file; just confirm the prompt to place the file in a folder of the same name if asked.
4. Select the **ESP32S3 CAM LCD** board (or the matching ESP32-S3 CAM option), set the upload speed to **921600**, and confirm the other board settings you use for your module.
5. Click **Save** to keep the sketch in the new folder location before compiling or uploading.
6. Connect the board over USB-C and click **Upload** to flash the sketch.
