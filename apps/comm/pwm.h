#ifndef __PWM_H__
#define __PWM_H__

void PWM_Init(void);
void PWM_Set_Duty(int channel, float duty);
void PWM_Deinit(void);
void PWM_Test(void);

#endif /*__PWM_H__*/