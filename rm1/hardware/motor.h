#ifndef __MOTOR_H
#define __MOTOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"

// 添加 PID 控制器结构体声明
typedef struct {
    float Kp;            
    float Ki;            
    float Kd;           
    float integral;      
    float prev_error;    
    float output;        
    float max_output;    
    float min_output;    
} PID_Controller;

// 函数声明
void PID_Init(PID_Controller* pid, float Kp, float Ki, float Kd, float min_out, float max_out);
void PID_Update(PID_Controller* pid, int error);
int speed(int num);
void V(int speedA,int speedB,int speedC,int speedD);
void yk(void);
void read_and_process_encoders(void);
int process_encoder_count(int current, int previous);
extern int FL,FR,BL,BR;                      
extern int counter;                     
extern volatile int FL0, FL1;     
extern volatile int FR0, FR1;
extern volatile int BL0, BL1;  
extern volatile int BR0, BR1;   
extern volatile int NFL, NFR, NBL, NBR;      
extern volatile int flag; 
extern int VFL, VBL, VFR, VBR;
extern int EFL, EFR, EBL, EBR;
extern int TFL, TFR, TBL, TBR;    
extern int a,b,c,d;
extern int x,y,lr,vs;
extern PID_Controller pidFL, pidFR, pidBL, pidBR; 

#ifdef __cplusplus
}
#endif

#endif /* __MOTOR_H */
