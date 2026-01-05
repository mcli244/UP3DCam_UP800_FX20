#include "pwm.h"
#include "cy_pdl.h"
#include "app_version.h"
#include "cy_debug.h"
#include "cy_fx_common.h"
#include "cybsp.h"


// 设置 PWM 占空比，duty 范围 0.0 ~ 1.0
void PWM_Set_Duty(int channel, float duty)
{
    if(channel == 3) return;

    uint32_t period = Cy_TCPWM_PWM_GetPeriod0(TCPWM0, channel);
    uint32_t compare = (uint32_t)((period + 1) * duty);
    Cy_TCPWM_PWM_SetCompare0Val(TCPWM0, channel, compare);
}


/* PWM 初始化 */
void PWM_Init(void)
{
    cy_en_tcpwm_status_t ret;

    // 时钟和分频器由ModusToolbox的device configurator配置

    cy_stc_tcpwm_pwm_config_t pwmConfig;
    memset(&pwmConfig, 0, sizeof(pwmConfig));
    pwmConfig.period0 = 1000 - 1; // PWM 周期
    pwmConfig.compare0 = 0;    // 初始比较值0
    pwmConfig.enableCompareSwap = false;
    pwmConfig.runMode = CY_TCPWM_PWM_CONTINUOUS;
    pwmConfig.pwmMode = CY_TCPWM_PWM_MODE_PWM;
    pwmConfig.reloadInputMode = CY_TCPWM_INPUT_LEVEL;
    pwmConfig.reloadInput = CY_TCPWM_INPUT_0;
    pwmConfig.startInputMode = CY_TCPWM_INPUT_LEVEL;
    pwmConfig.startInput = CY_TCPWM_INPUT_0;
    pwmConfig.countInputMode = CY_TCPWM_INPUT_LEVEL;
    pwmConfig.countInput = CY_TCPWM_INPUT_1;

    for(int i=1; i<=7; i++)
    {
		if(i == 3) continue;
        ret = Cy_TCPWM_PWM_Init(TCPWM0, i, &pwmConfig);
        if( ret != CY_TCPWM_SUCCESS)
        {
            DBG_APP_INFO("PWM Init Failed ret:%d\r\n", ret);
            return;
        }

        Cy_TCPWM_PWM_Enable(TCPWM0, i);
        PWM_Set_Duty(i, 0);    
        Cy_TCPWM_TriggerStart(TCPWM0, 1 << i);
    }
}

void PWM_Deinit(void)
{

}

void PWM_Test(void)
{
 for(int i=1; i<=7; i++)
    PWM_Set_Duty(i, (i+1)*0.1f);    // O:10% , 1:20%, 2:30%, 4:50%, 5:60%, 6:70%, 7:80%
}