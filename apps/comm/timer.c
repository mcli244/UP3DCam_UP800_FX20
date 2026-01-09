#include "timer.h"
#include "cybsp.h"
#include "cy_pdl.h"
#include "cy_debug.h"
#include "user_led.h"


// 1ms timer interrupt handler
void timer_interrupt_handler(void)
{
    static int cnt = 0;
    static int toggle = 0;
    /* Clear the terminal count interrupt */
    Cy_TCPWM_ClearInterrupt(tcpwm_0_cnt_3_HW, tcpwm_0_cnt_3_NUM, CY_TCPWM_INT_ON_TC );

    cnt ++;
    if(cnt >= 1000){
        cnt = 0;
        //DBG_APP_INFO("timer_interrupt_handler\r\n");
        toggle = !toggle;
        UserLed_Set(toggle);
    }
    
}

void timer_test(void)
{
    cy_rslt_t result;

    UserLed_Init();

    cy_stc_sysint_t intrCfg =
    {
        /*.intrSrc =*/ tcpwm_0_cnt_3_IRQ,    /* Interrupt source is Timer interrupt */
        /*.intrPriority =*/ 3UL            /* Interrupt priority is 3 */
    };
    result = Cy_SysInt_Init(&intrCfg, timer_interrupt_handler);
    if(result != CY_SYSINT_SUCCESS)
    {
        CY_ASSERT(0);
    }
    NVIC_EnableIRQ(intrCfg.intrSrc);
    __enable_irq();

    result = Cy_TCPWM_Counter_Init(tcpwm_0_cnt_3_HW, tcpwm_0_cnt_3_NUM, &tcpwm_0_cnt_3_config);
    if(result != CY_TCPWM_SUCCESS)
    {
        CY_ASSERT(0);
    }

    Cy_TCPWM_Counter_Enable(tcpwm_0_cnt_3_HW, tcpwm_0_cnt_3_NUM);

        /* Check if the desired interrupt is enabled prior to triggering */
    if (0UL != (CY_TCPWM_INT_ON_TC & Cy_TCPWM_GetInterruptMask(tcpwm_0_cnt_3_HW, tcpwm_0_cnt_3_NUM)))
    {
       Cy_TCPWM_SetInterrupt(tcpwm_0_cnt_3_HW, tcpwm_0_cnt_3_NUM, CY_TCPWM_INT_ON_TC);
    }

    /* Set the timer period in milliseconds. To count N cycles, period should be
     * set to N-1.
     */
    Cy_TCPWM_Counter_SetPeriod(tcpwm_0_cnt_3_HW, tcpwm_0_cnt_3_NUM, tcpwm_0_cnt_3_config.period -1 );

    /* Trigger a software start on the counter instance. This is required when
     * no other hardware input signal is connected to the component to act as
     * a trigger source.
     */
    Cy_TCPWM_TriggerStart(tcpwm_0_cnt_3_HW, tcpwm_0_cnt_3_MASK);
}
