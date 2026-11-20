#include "app_callback.h"
#include "FengFOC.h"
#include "MT6701.h"

extern volatile uint16_t adc1_raw_value[3];

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM1)
    {
        MT6701_TriggerRead();
    }
    else if (htim->Instance == TIM2)
    {
        FengFOC_LowPriority_Loop();
    }
}

void HAL_ADCEx_InjectedConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
    {
        adc1_raw_value[0] = ADC1->JDR1; // C 相 (IN1)
        adc1_raw_value[1] = ADC1->JDR2; // B 相 (IN2)
        adc1_raw_value[2] = ADC1->JDR3; // A 相 (IN3)

        // FengFOC电机控制实现函数
        FengFOC_HighPriority_Loop();
    }
}

void HAL_SPI_RxCpltCallback(SPI_HandleTypeDef *hspi)
{
    if (hspi->Instance == SPI1)
    {
        MT6701_ProcessDMA(); /* 拉高CS + 解析数据 + CRC校验 + 更新角度 */
    }
}