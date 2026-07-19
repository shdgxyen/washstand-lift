/********************************************************** 
 *** 丝杆滑台步进闭环控制 + 电推杆控制 + 矩阵键盘 + OLED显示 
 *** 优化版:修复显示滞后和按键误触发问题 
 *** 安全版:B模式添加5秒运行限制
 **********************************************************/
#include "Matrix_buttons.h"
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_SSD1306.h>

// ---------------- OLED配置 ----------------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ---------------- 矩阵键盘 ----------------
Matrix_buttons Matrix_buttons1;

// ---------------- 丝杆步进电机 ----------------
#define En_Pin 5
#define Stp_Pin 6
#define Dir_Pin 7

const float PULSES_PER_MM = 640.0;
const float TRAVEL_MM = 200.0;
const long TOTAL_STEPS = TRAVEL_MM * PULSES_PER_MM;

long currentPos_screw = 0;
long targetPos_screw = 0;
bool screwRunning = false;
bool screwDirForward = true;
unsigned long lastStepTime = 0;
const unsigned int STEP_INTERVAL = 400;

// ---------------- 电推杆 ----------------
#define IN1 9
#define IN2 10
#define IN3 11
#define IN4 12

const int stroke = 450;
const int speed = 50;
const int fullTime = stroke / speed * 1000;
int gearTimes[4] = { fullTime / 4, fullTime / 2, fullTime * 3 / 4, 7000 };

bool moving_push = false;
unsigned long moveStartTime = 0;
int targetRunTime = 0;

// ---------------- B模式安全限制 ----------------
const unsigned long B_MODE_MAX_RUN_TIME = 5000;  // 5秒安全限制
unsigned long bModeStartTime = 0;
bool bModeTimerActive = false;

// ---------------- 模式控制 ----------------
enum Mode { MODE_A,
            MODE_B };
Mode currentMode = MODE_A;

String heightInput = "";
char lastValidKey = 0;
unsigned long lastKeyTime = 0;
const int KEY_DEBOUNCE = 300;

// 显示刷新控制
unsigned long lastDisplayUpdate = 0;
const int DISPLAY_UPDATE_INTERVAL = 100;
bool displayNeedsUpdate = true;
// ---------------- 三连击检测 ----------------
unsigned long lastStarPressTime = 0;
int starPressCount = 0;
const unsigned long TRIPLE_CLICK_TIMEOUT = 800;  // 800ms内三击有效
// ---------------- OLED显示函数 ----------------
void updateDisplay() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // 显示当前模式
  display.setCursor(0, 0);
  if (currentMode == MODE_A) {
    display.println("===== A Mode =====");
    display.println("Height Input");
    display.println("");

    // 显示输入框
    display.setTextSize(2);
    display.print(">");
    if (heightInput.length() > 0) {
      display.print(heightInput);
    } else {
      display.print("___");
    }
    display.println(" cm");

    display.setTextSize(1);
    display.println("");
    display.println("D=OK C=Clear");
  } else if (currentMode == MODE_B) {
    display.println("===== B Mode =====");
    display.println("Manual Control");
    display.println("");
    display.println("2=Up 8=Down");
    display.println("4=Fwd 6=Back");
    display.println("5=Stop");

    // 显示运行状态和剩余时间
    if (bModeTimerActive) {
      unsigned long elapsed = millis() - bModeStartTime;
      unsigned long remaining = B_MODE_MAX_RUN_TIME - elapsed;
      display.println("");
      display.print("Time: ");
      display.print(remaining / 1000);
      display.print(".");
      display.print((remaining % 1000) / 100);
      display.println("s");
    } else if (moving_push) {
      display.println("");
      display.print("Running...");
    }
  }

  display.display();
  displayNeedsUpdate = false;
}

void showMessage(String line1, String line2 = "", String line3 = "") {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 10);
  display.println(line1);

  if (line2.length() > 0) {
    display.setCursor(0, 25);
    display.println(line2);
  }

  if (line3.length() > 0) {
    display.setCursor(0, 40);
    display.println(line3);
  }

  display.display();
}

void showHeightConfirm(int height, int gear, float seconds) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 5);
  display.println("Height Confirmed!");

  display.setTextSize(2);
  display.setCursor(0, 20);
  display.print(height);
  display.println(" cm");

  display.setTextSize(1);
  display.setCursor(0, 45);
  display.print("Gear ");
  display.print(gear);
  display.print(" - ");
  display.print(seconds, 1);
  display.println("s");

  display.display();
}

// ---------------- 初始化 ----------------
void setup() {
  // 步进电机初始化
  pinMode(En_Pin, OUTPUT);
  pinMode(Stp_Pin, OUTPUT);
  pinMode(Dir_Pin, OUTPUT);
  digitalWrite(En_Pin, LOW);
  digitalWrite(Stp_Pin, LOW);
  digitalWrite(Dir_Pin, LOW);

  // 电推杆初始化
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  stopMotor();

  // 串口初始化
  Serial.begin(115200);

  // OLED初始化
  Wire.begin();
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;)
      ;
  }

  display.setRotation(2);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("System Starting...");
  display.display();
  delay(1500);

  Serial.println("========================================");
  Serial.println("系统启动完成,进入 A模式");
  Serial.println("========================================");
  updateDisplay();
}

// ---------------- 步进电机函数 ----------------
void startScrewMove(long target) {
  if (target == currentPos_screw) return;
  targetPos_screw = target;
  screwDirForward = (target > currentPos_screw);
  digitalWrite(Dir_Pin, screwDirForward ? HIGH : LOW);
  screwRunning = true;
}

void updateScrewMove() {
  if (!screwRunning) return;

  unsigned long now = micros();
  if (now - lastStepTime >= STEP_INTERVAL) {
    lastStepTime = now;
    digitalWrite(Stp_Pin, HIGH);
    delayMicroseconds(2);
    digitalWrite(Stp_Pin, LOW);

    if (screwDirForward)
      currentPos_screw++;
    else
      currentPos_screw--;

    if ((screwDirForward && currentPos_screw >= targetPos_screw) || (!screwDirForward && currentPos_screw <= targetPos_screw)) {
      screwRunning = false;
      Serial.println("Screw reached target");
    }
  }
}

void moveScrewContinuous(bool forward) {
  digitalWrite(Dir_Pin, forward ? HIGH : LOW);
  for (int i = 0; i < 5000; i++) {
    digitalWrite(Stp_Pin, HIGH);
    delayMicroseconds(200);
    digitalWrite(Stp_Pin, LOW);
    delayMicroseconds(200);
  }
  currentPos_screw += (forward ? 100 : -100);
}

// ---------------- 电推杆控制 ----------------
void moveUp() {
  analogWrite(IN1, 0);
  analogWrite(IN2, 220);
  analogWrite(IN3, 0);
  analogWrite(IN4, 220);
}

void moveDown() {
  analogWrite(IN1, 220);
  analogWrite(IN2, 0);
  analogWrite(IN3, 220);
  analogWrite(IN4, 0);
}

void stopMotor() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

// ---------------- 安全停止函数 ----------------
void safeStopBMode() {
  stopMotor();
  bModeTimerActive = false;
  Serial.println("B Mode -> SAFETY STOP (5s limit reached)");
  showMessage("SAFETY STOP!", "5s limit reached", "Press 5 to reset");
  delay(2000);
  displayNeedsUpdate = true;
}

// ---------------- 自动档位控制 ----------------
void startPushByHeight(int height) {
  int gear = -1;
  if (height >= 137 && height <= 155) gear = 0;
  else if (height >= 156 && height <= 162) gear = 1;
  else if (height >= 163 && height <= 172) gear = 2;
  else if (height >= 173 && height <= 190) gear = 3;

  if (gear < 0) {
    Serial.println("Height out of range!");
    showMessage("Error!", "Height: 137-190cm");
    delay(2000);
    displayNeedsUpdate = true;
    return;
  }

  targetRunTime = gearTimes[gear];
  Serial.print("Height: ");
  Serial.print(height);
  Serial.print("cm -> Gear ");
  Serial.print(gear + 1);
  Serial.print(" -> ");
  Serial.print(targetRunTime / 1000.0);
  Serial.println("s");

  showHeightConfirm(height, gear + 1, targetRunTime / 1000.0);
  delay(1500);

  moveUp();
  moving_push = true;
  moveStartTime = millis();
  displayNeedsUpdate = true;
}

// ---------------- 按键处理 ----------------
void handleKeyPress(char key) {
  // 检测*键三连击
  if (key == '*') {
    unsigned long now = millis();
    if (now - lastStarPressTime < TRIPLE_CLICK_TIMEOUT) {
      starPressCount++;
    } else {
      starPressCount = 1;  // 超时,重新计数
    }
    lastStarPressTime = now;

    if (starPressCount >= 3) {
      Serial.println("*** Triple * detected -> Moving DOWN to bottom ***");
      showMessage("Emergency!", "Moving to BOTTOM", "Full stroke");
      delay(1000);
      moveDown();
      moving_push = true;
      moveStartTime = millis();
      targetRunTime = fullTime;  // 使用全行程时间
      starPressCount = 0;        // 重置计数
      displayNeedsUpdate = true;
      return;
    }
    return;  // 不再处理*键的其他功能
  }

  if (key == 0 || key == ' ') return;

  // 严格防抖
  if (key == lastValidKey && (millis() - lastKeyTime) < KEY_DEBOUNCE) {
    return;
  }

  lastValidKey = key;
  lastKeyTime = millis();
  Serial.print("Key: ");
  Serial.println(key);

  // 模式切换
  if (key == 'A') {
    currentMode = MODE_A;
    heightInput = "";
    stopMotor();
    moving_push = false;
    bModeTimerActive = false;  // 重置B模式计时器
    Serial.println(">>> Mode A (Height Input)");
    displayNeedsUpdate = true;
    return;
  } else if (key == 'B') {
    currentMode = MODE_B;
    heightInput = "";
    stopMotor();
    moving_push = false;
    bModeTimerActive = false;  // 重置B模式计时器
    Serial.println(">>> Mode B (Manual Control)");
    displayNeedsUpdate = true;
    return;
  }

  // A模式
  if (currentMode == MODE_A) {
    if (key >= '0' && key <= '9') {
      heightInput += key;
      if (heightInput.length() > 3) heightInput = heightInput.substring(0, 3);
      Serial.print("Input: ");
      Serial.println(heightInput);
      displayNeedsUpdate = true;
    } else if (key == 'D') {
      if (heightInput.length() > 0) {
        int height = heightInput.toInt();
        startPushByHeight(height);
        heightInput = "";
      } else {
        Serial.println("Please input height first!");
        showMessage("Error!", "Input height first!");
        delay(1500);
        displayNeedsUpdate = true;
      }
    } else if (key == 'C') {
      heightInput = "";
      Serial.println("Input cleared");
      displayNeedsUpdate = true;
    }
  }
  // B模式
  else if (currentMode == MODE_B) {
    switch (key) {
      case '2':
        moveUp();
        bModeStartTime = millis();
        bModeTimerActive = true;
        Serial.println("B Mode -> UP (5s max)");
        showMessage("Manual Mode", "Moving UP", "Max 5s");
        delay(500);
        displayNeedsUpdate = true;
        break;

      case '8':
        moveDown();
        bModeStartTime = millis();
        bModeTimerActive = true;
        Serial.println("B Mode -> DOWN (5s max)");
        showMessage("Manual Mode", "Moving DOWN", "Max 5s");
        delay(500);
        displayNeedsUpdate = true;
        break;

      case '4':
        moveScrewContinuous(true);
        Serial.println("B Mode -> Stepper FWD");
        showMessage("Manual Mode", "Stepper FORWARD");
        delay(500);
        displayNeedsUpdate = true;
        break;

      case '6':
        moveScrewContinuous(false);
        Serial.println("B Mode -> Stepper BACK");
        showMessage("Manual Mode", "Stepper BACK");
        delay(500);
        displayNeedsUpdate = true;
        break;

      case '5':
        stopMotor();
        moving_push = false;
        bModeTimerActive = false;
        Serial.println("B Mode -> STOP");
        showMessage("Manual Mode", "STOPPED");
        delay(1000);
        displayNeedsUpdate = true;
        break;
    }
  }
}

// ---------------- 主循环 ----------------
// ---------------- 主循环 ----------------
void loop() {
  // B模式安全限制检查
  if (currentMode == MODE_B && bModeTimerActive) {
    unsigned long elapsed = millis() - bModeStartTime;
    if (elapsed >= B_MODE_MAX_RUN_TIME) {
      safeStopBMode();
    }
    // 每100ms更新一次显示，显示剩余时间
    if ((millis() - lastDisplayUpdate) > 100) {
      displayNeedsUpdate = true;
    }
  }

  // 读取按键
  String keyStr = Matrix_buttons1.get_follow_sensor(A1);
  if (keyStr.length() > 0 && keyStr != " " && keyStr != "") {
    char key = keyStr.charAt(0);
    if (key != 0 && key != '\0' && key != ' ') {
      handleKeyPress(key);
    }
  }

  // 电推杆时间控制(A模式 + 三连击下降)
  if (moving_push) {
    unsigned long elapsed = millis() - moveStartTime;
    if (elapsed >= targetRunTime) {
      stopMotor();
      moving_push = false;
      Serial.println("Actuator reached target");
      showMessage("Complete!", "Target reached!");
      delay(2000);
      displayNeedsUpdate = true;
    }
  }

  // 控制显示刷新频率
  if (displayNeedsUpdate && (millis() - lastDisplayUpdate) > DISPLAY_UPDATE_INTERVAL) {
    updateDisplay();
    lastDisplayUpdate = millis();
  }

  delay(20);
}