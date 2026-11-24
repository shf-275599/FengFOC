#include "Feng_MotorStatus.h"

static void (*const status_handlers[])(void) = {
    // 初始化与运行状态
    STANDBY_Loop,
    START_Loop,
    INITIALIZING_Loop,
    CALIBRATING_Loop,

    // 运行状态
    IDLE_Loop,
    TORQUE_INCREASING_Loop,
    TORQUE_DECREASING_Loop,
    TORQUE_CONTROL_Loop,
    ACCELERATING_Loop,
    DECELERATING_Loop,
    CONST_SPEED_Loop,
    POSITION_INCREASING_Loop,
    POSITION_DECREASING_Loop,
    POSITION_HOLD_Loop,

    // 硬件错误
    OVERVOLTAGE_Loop,
    UNDERVOLTAGE_Loop,
    OVERTEMPERATURE_Loop,
    UNDERTEMPERATURE_Loop,
    OVERCURRENT_Loop,
    ENCODER_ERROR_Loop,
    SENSOR_ERROR_Loop,
    PWM_CALC_FAULT_Loop,

    // 安全状态
    EMERGENCY_STOP_Loop,
    DISABLED_Loop};

void MotorStatus_Loop(uint8_t *status)
{
    status_handlers[Value_Set(*status, MOTOR_STATUS_DISABLED, 0)]();
}
