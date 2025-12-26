#include "motor.h"
#include "tim.h"
#include "fly_ibus.h"

// 定义全局变量
int FL, FR, BL, BR;
int VFL, VBL, VFR, VBR;
int TFL, TFR, TBL, TBR;                                          
volatile int FL0 = 0, FL1 = 0;     
volatile int FR0 = 0, FR1 = 0;
volatile int BL0 = 0, BL1 = 0;  
volatile int BR0 = 0, BR1 = 0;   
volatile int NFL = 0, NFR = 0, NBL = 0, NBR = 0;
volatile int A, B, C, D;      
volatile int flag = 1; 
int counter;
int EFL, EFR, EBL, EBR;    //error
int x, y, lr,vs;
int a=0, b=0, c=0, d=0;
int raw_x, raw_y, raw_lr;
int last_x=0, last_y=0, last_lr=0;
// PID控制器实例定义
PID_Controller pidFL, pidFR, pidBL, pidBR; 

/**
 * @brief 初始化PID控制器
 * @param pid PID控制器结构体指针
 * @param Kp 比例系数
 * @param Ki 积分系数
 * @param Kd 微分系数
 * @param min_out 最小输出值
 * @param max_out 最大输出值
 */
void PID_Init(PID_Controller* pid, float Kp, float Ki, float Kd, float min_out, float max_out) {
    pid->Kp = Kp;
    pid->Ki = Ki;
    pid->Kd = Kd;
    pid->integral = 0;
    pid->prev_error = 0;
    pid->output = 0;
    pid->min_output = min_out;
    pid->max_output = max_out;
}

/**
 * @brief 更新PID控制器
 * @param pid PID控制器结构体指针
 * @param error 当前误差
 */
void PID_Update(PID_Controller* pid, int error) {
    pid->integral += error;
    
    // 积分限幅防饱和
    if (pid->integral > 2000) pid->integral = 2000;
    if (pid->integral < -2000) pid->integral = -2000;
    
    int derivative = error - pid->prev_error;
    
    pid->output = pid->Kp * error + 
                 pid->Ki * pid->integral + 
                 pid->Kd * derivative;
                 
    // 输出限幅
    if(pid->output > pid->max_output) pid->output = pid->max_output;
    if(pid->output < pid->min_output) pid->output = pid->min_output;
    
    pid->prev_error = error;
}

/**
 * @brief 将编码器计数转换为速度
 * @param num 编码器计数值
 * @return 速度值
 */
int speed(int num) {
    return num * 42;
}

/**
 * @brief 设置电机速度和方向
 * @param speedA 前左轮速度
 * @param speedB 前右轮速度
 * @param speedC 后左轮速度
 * @param speedD 后右轮速度
 */
void V(int speedA, int speedB, int speedC, int speedD)
{
    // 保存当前方向状态
    static int last_A=1, last_B=1, last_C=1, last_D=1;
    
    // 设置目标速度和方向
    if(speedA < 0) {
        TFL = -speedA;
        A = 0;
    } else {
        TFL = speedA;
        A = 1;
    }
    
    if(speedB < 0) {
        TFR = -speedB;
        B = 0;
    } else {
        TFR = speedB;
        B = 1;
    }
    
    if(speedC < 0) {
        TBL = -speedC;
        C = 0;
    } else {
        TBL = speedC;
        C = 1;
    }
    
    if(speedD < 0) {
        TBR = -speedD;
        D = 0;
    } else {
        TBR = speedD;
        D = 1;
    }
    
    // 检测方向变化并重置对应PID控制器
    if((speedA < 0 ? 0 : 1) != last_A) {
        pidFL.integral = 0;
        pidFL.prev_error = 0;
    }
    last_A = (speedA < 0) ? 0 : 1;
    
    if((speedB < 0 ? 0 : 1) != last_B) {
        pidFR.integral = 0;
        pidFR.prev_error = 0;
    }
    last_B = (speedB < 0) ? 0 : 1;
    
    if((speedC < 0 ? 0 : 1) != last_C) {
        pidBL.integral = 0;
        pidBL.prev_error = 0;
    }
    last_C = (speedC < 0) ? 0 : 1;
    
    if((speedD < 0 ? 0 : 1) != last_D) {
        pidBR.integral = 0;
        pidBR.prev_error = 0;
    }
    last_D = (speedD < 0) ? 0 : 1;
       
    // 设置电机方向控制引脚
    if(speedA < 0) {
        HAL_GPIO_WritePin(AIN1_GPIO_Port, AIN1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(AIN2_GPIO_Port, AIN2_Pin, GPIO_PIN_SET);
    } else {
        HAL_GPIO_WritePin(AIN1_GPIO_Port, AIN1_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(AIN2_GPIO_Port, AIN2_Pin, GPIO_PIN_RESET);
    }
        
    if(speedB < 0) {
        HAL_GPIO_WritePin(BIN1_GPIO_Port, BIN1_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(BIN2_GPIO_Port, BIN2_Pin, GPIO_PIN_RESET);
    } else {
        HAL_GPIO_WritePin(BIN1_GPIO_Port, BIN1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(BIN2_GPIO_Port, BIN2_Pin, GPIO_PIN_SET);
    }

    if(speedC < 0) {
        HAL_GPIO_WritePin(CIN1_GPIO_Port, CIN1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(CIN2_GPIO_Port, CIN2_Pin, GPIO_PIN_SET);
    } else {
        HAL_GPIO_WritePin(CIN1_GPIO_Port, CIN1_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(CIN2_GPIO_Port, CIN2_Pin, GPIO_PIN_RESET);
    }
    
    if(speedD < 0) {
        HAL_GPIO_WritePin(DIN1_GPIO_Port, DIN1_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(DIN2_GPIO_Port, DIN2_Pin, GPIO_PIN_RESET);
    } else {
        HAL_GPIO_WritePin(DIN1_GPIO_Port, DIN1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(DIN2_GPIO_Port, DIN2_Pin, GPIO_PIN_SET);
    }
}

/**
 * @brief 遥控处理函数
 */
/**
 * @brief 遥控处理函数（带简单滤波）
 */
void yk(void)
{
  
    const int FILTER_FACTOR = 2; // 简单的移动平均滤波
    
    raw_lr = (channel[3] - 1500) / 5;
    raw_y = (channel[1] - 1500) / 5;
    raw_x = (channel[0] - 1500) / 5;
		vs = (channel[4] - 1000) / 40;
    
    // 简单滤波
    lr = (raw_lr + last_lr * FILTER_FACTOR) / (FILTER_FACTOR + 1);
    y = (raw_y + last_y * FILTER_FACTOR) / (FILTER_FACTOR + 1);
    x = (raw_x + last_x * FILTER_FACTOR) / (FILTER_FACTOR + 1);
    
    // 保存当前值供下次滤波使用
    last_lr = raw_lr;
    last_y = raw_y;
    last_x = raw_x;

    a = (y + x + lr)*vs/10;
    b = (-y + x + lr)*vs/10;
    c = (y - x + lr)*vs/10;
    d = (-y - x + lr)*vs/10;
}

/**
 * @brief 读取并处理所有编码器数据
 */
/**
 * @brief 读取并处理所有编码器数据
 */
void read_and_process_encoders(void)
{
    // 同步读取所有编码器计数
    FL1 = __HAL_TIM_GET_COUNTER(&htim1);
    FR1 = __HAL_TIM_GET_COUNTER(&htim3);
    BL1 = __HAL_TIM_GET_COUNTER(&htim4);
    BR1 = __HAL_TIM_GET_COUNTER(&htim5);
    
    // 处理计数器溢出（在考虑方向之前）
    int raw_NFL = process_encoder_count(FL1, FL0);
    int raw_NFR = process_encoder_count(FR1, FR0);
    int raw_NBL = process_encoder_count(BL1, BL0);
    int raw_NBR = process_encoder_count(BR1, BR0);
    
    // 根据方向调整符号
    NFL = (A == 0) ? -raw_NFL : raw_NFL;
    NFR = (B == 0) ? -raw_NFR : raw_NFR;
    NBL = (C == 0) ? -raw_NBL : raw_NBL;
    NBR = (D == 0) ? -raw_NBR : raw_NBR;
    
    // 更新上次计数值
    FL0 = FL1;
    FR0 = FR1;
    BL0 = BL1;
    BR0 = BR1;
    
    // 计算速度
    VFL = speed(NFL);
    VFR = speed(NFR);
    VBL = speed(NBL);
    VBR = speed(NBR);
    
    // 计算误差
    EFL = TFL - VFL;
    EFR = TFR - VFR;
    EBL = TBL - VBL;
    EBR = TBR - VBR;
    
    if (flag == 1) {
       
        PID_Update(&pidFL, EFL);
        PID_Update(&pidFR, EFR);
        PID_Update(&pidBL, EBL);
        PID_Update(&pidBR, EBR);
    }
}
int process_encoder_count(int current, int previous) 
{
    int diff = current - previous;
    
    // 使用定时器实际的自动重装载值（ARR）
    // 假设编码器计数器为16位计数器，最大值为50000
    const int COUNTER_MAX = 10000;
    const int COUNTER_HALF = 5000;
    
    // 处理计数器溢出/溢入
    if(diff > COUNTER_HALF) {
        // 从接近最大值回绕到0
        diff -= (COUNTER_MAX + 1);
    } else if(diff < -COUNTER_HALF) {
        // 从0回绕到接近最大值
        diff += (COUNTER_MAX + 1);
    }
    
    return diff;
}























