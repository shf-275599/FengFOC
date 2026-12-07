#include "Feng_MotorStatus.h"

static void (*const status_handlers[])(void) = {
    // 初始化与运行状态
    STANDBY_Task,
    START_Task,
    INITIALIZING_Task,
    CALIBRATING_Task,

    // 运行状态
    IDLE_Task,
    TORQUE_INCREASING_Task,
    TORQUE_DECREASING_Task,
    TORQUE_CONTROL_Task,
    ACCELERATING_Task,
    DECELERATING_Task,
    CONST_SPEED_Task,
    POSITION_INCREASING_Task,
    POSITION_DECREASING_Task,
    POSITION_HOLD_Task,

    // 硬件错误
    OVERVOLTAGE_Task,
    UNDERVOLTAGE_Task,
    OVERTEMPERATURE_Task,
    UNDERTEMPERATURE_Task,
    OVERCURRENT_Task,
    ENCODER_ERROR_Task,
    SENSOR_ERROR_Task,
    PWM_CALC_FAULT_Task,

    // 安全状态
    EMERGENCY_STOP_Task,
    DISABLED_Task};

void MotorStatus_Task(uint8_t *status)
{
    status_handlers[Value_Set(*status, MOTOR_STATUS_DISABLED, 0)]();
}
