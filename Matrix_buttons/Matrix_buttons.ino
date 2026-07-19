/*!
 * WMNologo
 * 矩阵键盘
 *
 */
#include "Matrix_buttons.h"
// 创建对象
Matrix_buttons Matrix_buttons1;


// 主程序开始
void setup() {
  Serial.begin(9600);
}
void loop() {
//S信号线接入A0
  Serial.println(Matrix_buttons1.get_follow_sensor(A1));
}