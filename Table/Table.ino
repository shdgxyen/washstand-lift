// 两个电推杆控制示例
// 使用 4 个引脚分别控制两个电推杆
// 每个电推杆两根控制线：正转 = 上升，反转 = 下降，低电平 = 停止

// 电推杆1
#define IN1 5   // 推杆1方向1
#define IN2 6   // 推杆1方向2

// 电推杆2
#define IN3 7   // 推杆2方向1
#define IN4 8   // 推杆2方向2

// 电推杆参数
const int stroke = 450;        // 行程 (mm)
const int speed = 50;          // 速度 (mm/s)
const int fullTime = stroke / speed * 1000; // 全程运行时间 (毫秒)

// 当前估算位置（单位mm）
int currentPos = 0;
int targetPos = 0;
bool moving = false;
unsigned long moveStartTime = 0;

void setup() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  stopMotor();

  Serial.begin(9600);
  Serial.println("输入命令：1=上升, 2=下降, 0=停止, 数字=目标位置(mm)");
}

void loop() {
  // 串口命令解析
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim();

    if (input == "1") {
      moveUp();
      Serial.println("上升中...");
    } else if (input == "2") {
      moveDown();
      Serial.println("下降中...");
    } else if (input == "0") {
      stopMotor();
      moving = false;
      Serial.println("停止");
    } else {
      // 输入数字，表示目标位置
      int pos = input.toInt();
      if (pos >= 0 && pos <= stroke) {
        targetPos = pos;
        gotoPos(targetPos);
      } else {
        Serial.println("无效命令！");
      }
    }
  }

  // 位置模式下，根据时间判断是否到达
  if (moving) {
    unsigned long elapsed = millis() - moveStartTime;
    int delta = (elapsed / 1000.0) * speed;

    if (targetPos > currentPos) {
      if (currentPos + delta >= targetPos) {
        currentPos = targetPos;
        stopMotor();
        moving = false;
        Serial.print("到达目标位置：");
        Serial.println(currentPos);
      }
    } else {
      if (currentPos - delta <= targetPos) {
        currentPos = targetPos;
        stopMotor();
        moving = false;
        Serial.print("到达目标位置：");
        Serial.println(currentPos);
      }
    }
  }
}

// ---------------- 电机控制函数 ----------------
void moveUp() {
  analogWrite(IN1, 0);
  analogWrite(IN2, 217);//下
  analogWrite(IN3, 0);
  analogWrite(IN4, 255);//上
  
}

void moveDown() {
  analogWrite(IN1, 225);//下
  analogWrite(IN2, 0);
  analogWrite(IN3, 250);//上
  analogWrite(IN4, 0);
}

void stopMotor() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void gotoPos(int pos) {
  Serial.print("目标位置：");
  Serial.println(pos);

  if (pos > currentPos) {
    moveUp();
  } else if (pos < currentPos) {
    moveDown();
  } else {
    Serial.println("已在目标位置");
    return;
  }

  moveStartTime = millis();
  moving = true;
}
