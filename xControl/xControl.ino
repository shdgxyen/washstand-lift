/**********************************************************
*** 丝杆滑台步进闭环控制 (绝对位置)
*** 丝杆直径16mm，螺距5mm/圈，有效行程200mm
*** 电机细分3200脉冲/圈 -> 640脉冲/mm -> 总行程128000脉冲
**********************************************************/

#define   En_Pin     5   // 使能
#define   Stp_Pin    6   // 脉冲
#define   Dir_Pin    7   // 方向

// 丝杆与电机参数
const float PULSES_PER_MM = 640;        // 每毫米所需脉冲
const float TRAVEL_MM = 200;            // 总行程 200mm
const long TOTAL_STEPS = TRAVEL_MM * PULSES_PER_MM;  // 128000 脉冲

// 四个位置点（绝对位置，单位：脉冲）
long positions[4] = {
  0, 
  TOTAL_STEPS/3,       // 42666 脉冲
  TOTAL_STEPS*2/3,     // 85333 脉冲
  TOTAL_STEPS          // 128000 脉冲
};

// 当前步数位置
long currentPos = 0;

void setup() {
  pinMode(En_Pin , OUTPUT);   digitalWrite(En_Pin , LOW);
  pinMode(Stp_Pin, OUTPUT);   digitalWrite(Stp_Pin, LOW);
  pinMode(Dir_Pin, OUTPUT);   digitalWrite(Dir_Pin, LOW);
  pinMode(LED_BUILTIN, OUTPUT); digitalWrite(LED_BUILTIN, LOW);

  Serial.begin(115200);
  delay(2000);   // 等待闭环初始化
  Serial.println("丝杆滑台控制系统启动");
  Serial.println("输入数字 1~4，电机将移动到对应的绝对位置：");
  Serial.println("1=0mm, 2≈66.7mm, 3≈133.3mm, 4=200mm");
}

void moveTo(long targetPos) {
  long steps = targetPos - currentPos;
  if (steps == 0) return;

  if (steps > 0) {
    digitalWrite(Dir_Pin, HIGH);  // 正转
  } else {
    digitalWrite(Dir_Pin, LOW);   // 反转
    steps = -steps;
  }

  for (long i = 0; i < steps; i++) {
    digitalWrite(Stp_Pin, HIGH);
    delayMicroseconds(200);  // 调整速度
    digitalWrite(Stp_Pin, LOW);
    delayMicroseconds(200);
  }

  currentPos = targetPos; // 更新当前位置
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c >= '1' && c <= '4') {
      int index = c - '1';   // 转换成数组下标 0~3
      long target = positions[index];

      Serial.print("移动到位置 ");
      Serial.print(c);
      Serial.print(" : ");
      Serial.print(target);
      Serial.println(" 脉冲");

      moveTo(target);
      Serial.println("到位完成。");
    }
  }
}
