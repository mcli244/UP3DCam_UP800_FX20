#include "user_led.h"
#include "cybsp.h"
#include <string.h>

#define CYBSP_USER_LED_PORT P13_1_PORT
#define CYBSP_USER_LED_PIN  P13_1_PIN   

void UserLed_Init(void){
    cy_stc_gpio_pin_config_t pinCfg;

    memset((void *)&pinCfg, 0, sizeof(pinCfg));
    cy_en_gpio_status_t gpio_status = CY_GPIO_SUCCESS;

    /* Configure VBus detect GPIO. */
    pinCfg.driveMode = CY_GPIO_DM_STRONG;
    pinCfg.hsiom     = HSIOM_SEL_GPIO;
    pinCfg.intEdge   = CY_GPIO_INTR_DISABLE;
    pinCfg.intMask   = 0;
    gpio_status = Cy_GPIO_Pin_Init(CYBSP_USER_LED_PORT, CYBSP_USER_LED_PIN, &pinCfg);
}

void UserLed_Set(int state){
    Cy_GPIO_Write(CYBSP_USER_LED_PORT, CYBSP_USER_LED_PIN, state);
}


void UserLed_Toggle(void){
    static bool state = false;
    Cy_GPIO_Write(CYBSP_USER_LED_PORT, CYBSP_USER_LED_PIN, state);
}
