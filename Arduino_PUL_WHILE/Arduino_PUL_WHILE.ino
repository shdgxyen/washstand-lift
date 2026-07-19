/**********************************************************
*** Emm_V5.0步进闭环控制例程
*** 编写作者：ZHANGDATOU
*** 技术支持：张大头闭环伺服
*** 淘宝店铺：https://zhangdatou.taobao.com
*** CSDN博客：http s://blog.csdn.net/zhangdatou666
*** qq交流群：262438510
**********************************************************/

#define   En_Pin     5   // the number of the En_pin
#define   Stp_Pin    6   // the number of the Stp_pin
#define   Dir_Pin    7   // the number of the Dir_pin

void setup() {
  // put your setup code here, to run once:

  // 初始化引脚
  pinMode(En_Pin , OUTPUT);       digitalWrite(En_Pin , LOW);       // initialize the En_Pin  as an output
  pinMode(Stp_Pin, OUTPUT);       digitalWrite(Stp_Pin, LOW);       // initialize the Stp_Pin as an output
  pinMode(Dir_Pin, OUTPUT);       digitalWrite(Dir_Pin, LOW);       // initialize the Dir_Pin as an output
  pinMode(LED_BUILTIN, OUTPUT);   digitalWrite(LED_BUILTIN  , LOW); // initialize the Led_Pin as an output
  
  // 上电延时2秒等待Emm_V5.0闭环初始化完毕
  delay(2000);
}

void loop() {
  // put your main code here, to run repeatedly:

  int i = 0;

  // 发送3200个脉冲，控制电机正转一圈
  // 脉冲频率（电机转速）通过延时函数delayMicroseconds()改变
  // 改小delayMicroseconds()的值转速变快，改大转速变慢
  // digitalWrite(Dir_Pin, LOW);         //方向信号输出低电平，电机正转
  // digitalWrite(LED_BUILTIN, HIGH);    //点亮LED灯 
  // for(i=0; i < 51200; i++)             //输出3200个脉冲信号
  // {
  //   digitalWrite(Stp_Pin, HIGH);      //脉冲信号输出高电平 
  //   delayMicroseconds(100);           //延时100微秒
  //   digitalWrite(Stp_Pin, LOW);       //脉冲信号输出低电平 
  //   delayMicroseconds(100);           //延时100微秒
  // }

  // 延时1秒
  delay(1000);

  // 发送3200个脉冲，控制电机正转一圈
  // 脉冲频率（电机转速）通过延时函数delayMicroseconds()改变
  // 改小delayMicroseconds()的值转速变快，改大转速变慢
  digitalWrite(Dir_Pin, HIGH);        //方向信号输出高电平，电机反转
  digitalWrite(LED_BUILTIN, LOW);     //熄灭LED灯 
  for(i=0; i < 12800; i++)             //输出3200个脉冲信号
  {
    digitalWrite(Stp_Pin, HIGH);      //脉冲信号输出高电平 
    delayMicroseconds(100);           //延时100微秒
    digitalWrite(Stp_Pin, LOW);       //脉冲信号输出低电平 
    delayMicroseconds(100);           //延时100微秒
  }

  // 延时1秒
  delay(1000);
}
