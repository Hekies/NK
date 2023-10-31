#include <stdint.h>
#include "user_battery.h"

uint8_t user_battery_get_volt_level_percent(uint16_t voltage)
{
    uint8_t percent = 0;
    if(voltage >= DISCHARGE_VOLT_100)
    {
        percent = 100;
    }
    else if(voltage >= DISCHARGE_VOLT_95)
    {
        percent = 95;
    }
    else if(voltage >= DISCHARGE_VOLT_90)
    {
        percent = 90;
    }
    else if(voltage >= DISCHARGE_VOLT_85)
    {
        percent = 85;
    }
    else if(voltage >= DISCHARGE_VOLT_80)
    {
        percent = 80;
    }
    else if(voltage >= DISCHARGE_VOLT_75)
    {
        percent = 75;
    }
    else if(voltage >= DISCHARGE_VOLT_70)
    {
        percent = 70;
    }
    else if(voltage >= DISCHARGE_VOLT_65)
    {
        percent = 65;
    }
    else if(voltage >= DISCHARGE_VOLT_60)
    {
        percent = 60;
    }
    else if(voltage >= DISCHARGE_VOLT_55)
    {
        percent = 55;
    }
    else if(voltage >= DISCHARGE_VOLT_50)
    {
        percent = 50;
    }
    else if(voltage >= DISCHARGE_VOLT_45)
    {
        percent = 45;
    }
    else if(voltage >= DISCHARGE_VOLT_40)
    {
        percent = 40;
    }
    else if(voltage >= DISCHARGE_VOLT_35)
    {
        percent = 35;
    }
    else if(voltage >= DISCHARGE_VOLT_30)
    {
        percent = 30;
    }
    else if(voltage >= DISCHARGE_VOLT_25)
    {
        percent = 25;
    }
    else if(voltage >= DISCHARGE_VOLT_20)
    {
        percent = 20;
    }
    else if(voltage >= DISCHARGE_VOLT_10)
    {
        percent = 10;
    }
    else
    {
        percent = 1;
    }
    return percent;
}

