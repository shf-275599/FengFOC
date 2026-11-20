#include "app_callback.h"
#include "FengFOC.h"
#include "MT6701.h"

extern volatile uint8_t theta_get_flag;

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM1)
    {
        theta_get_flag = 1;
        FengFOC_HighPriority_Loop();
        MT6701_TriggerRead();
    }
    else if (htim->Instance == TIM2)
    {
        FengFOC_LowPriority_Loop();
    }
}

void HAL_SPI_RxCpltCallback(SPI_HandleTypeDef *hspi)
{
    if (hspi->Instance == SPI1)
    {
        MT6701_ProcessDMA();    /* 拉高CS + 解析数据 + CRC校验 + 更新角度 */
    }
}