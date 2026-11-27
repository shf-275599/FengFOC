#include "Feng_Shell.h"

#include "FengFOC.h"

static void Handle_Motor(float value)
{
    if (value <= 0.0f)
    {
        Feng.Func_MotorStop();
    }
    else
    {
        Feng.Func_MotorStart();
    }
}

static void Handle_Speed(float value)
{
    Feng.Func_Set_Target_MSpeed(value);
}

static void Handle_Position(float value)
{
    Feng.Func_Set_Target_MAngle(value);
}

static void Handle_Id(float value)
{
    Feng.Func_Set_Target_Id(value);
}

static void Handle_Iq(float value)
{
    Feng.Func_Set_Target_Iq(value);
}

static void Handle_Ud(float value)
{
    Feng.Func_Set_Ud_In(value);
}

static void Handle_Uq(float value)
{
    Feng.Func_Set_Uq_In(value);
}

// 动态可修改的指令字典（预留 hash_val 位置为 0）
SHELL_Typedef_t Cmd_Dict[] = {
    {"Motor", 0, Handle_Motor},
    {"Speed", 0, Handle_Speed},
    {"Position", 0, Handle_Position},
    {"Id", 0, Handle_Id},
    {"Iq", 0, Handle_Iq},
    {"Ud", 0, Handle_Ud},
    {"Uq", 0, Handle_Uq},
};

void Shell_Loop(void)
{
}