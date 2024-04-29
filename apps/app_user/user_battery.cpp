#include <stdint.h>
#include "user_battery.h"
#include "app_battery.h"
#include "charger_best1306.h"
#include "hal_trace.h"
#include "user_flash.h"
#include "tgt_hardware.h"

battery_info_s charging_info = {0};
charge_control_s charge_control;

#define USER_BATTERY_LEVEL_10 (4190)
#define USER_BATTERY_LEVEL_9 (4085)
#define USER_BATTERY_LEVEL_8 (3993)
#define USER_BATTERY_LEVEL_7 (3925)
#define USER_BATTERY_LEVEL_6 (3852)
#define USER_BATTERY_LEVEL_5 (3804)
#define USER_BATTERY_LEVEL_4 (3773)
#define USER_BATTERY_LEVEL_3 (3764)
#define USER_BATTERY_LEVEL_2 (3730)
#define USER_BATTERY_LEVEL_1 (3669)
#define USER_BATTERY_LEVEL_0 (3200)

#define BATTERY_LEVEL(x) (USER_BATTERY_LEVEL_ ## x)

#define CHARGE_TIMER_CHECK_S 10
#define CHARGE_CONSTANT_FACTOR_0P6C 320
#define CHARGE_CONSTANT_FACTOR_0P2C 620

#define BATTERY_CHARGE_LEVEL_9 (9) // 100%
#define BATTERY_CHARGE_LEVEL_8 (8) // 90%
#define BATTERY_CHARGE_LEVEL_7 (7) // 80%
#define BATTERY_CHARGE_LEVEL_6 (6) // 70%
#define BATTERY_CHARGE_LEVEL_5 (5) // 60%
#define BATTERY_CHARGE_LEVEL_4 (4) // 50%
#define BATTERY_CHARGE_LEVEL_3 (3) // 40%
#define BATTERY_CHARGE_LEVEL_2 (2) // 30%
#define BATTERY_CHARGE_LEVEL_1 (1) // 20%
#define BATTERY_CHARGE_LEVEL_0 (0) // 10%

/*传电压值，获得电量百分比*/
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

/*传电压值，获得电量等级*/
uint8_t user_battery_get_volt_level(uint16_t voltage)
{
	uint8_t level;
	
	if(voltage >= BATTERY_LEVEL(9)) {
		level = 9;
	}
	else if(voltage >= BATTERY_LEVEL(8)) {
		level = 8;
	}
	else if(voltage >= BATTERY_LEVEL(7)) {
		level = 7;
	}
	else if(voltage >= BATTERY_LEVEL(6)) {
		level = 6;
	}
	else if(voltage >= BATTERY_LEVEL(5)) {
		level = 5;
	}
	else if(voltage >= BATTERY_LEVEL(4)) {
		level = 4;
	}
	else if(voltage >= BATTERY_LEVEL(3)) {
		level = 3;
	}
	else if(voltage >= BATTERY_LEVEL(2)) {
		level = 2;
	}
	else if(voltage >= BATTERY_LEVEL(1)) {
		level = 1;
	}
	else {
		level = 0;
	}
	charging_info.discharging_level = level;

	return level;
}

uint8_t user_get_battery_report_level(void)
{
	uint8_t charge_level = charging_info.charging_level;
	uint8_t discharge_level = charging_info.discharging_level;
	uint8_t battery_level = 0;

	TRACE(0,"[BATTERY]%s ---->chg/dis[%d/%d]", __func__, charging_info.charging_level, discharge_level);

	/*取小的等级*/
	if(charge_level >= discharge_level)
	{
		battery_level = discharge_level;
		charging_info.charging_level = discharge_level;
		charging_info.charge_table = 0;
	}
	else
	{
		battery_level = charge_level;
	}

	charging_info.battery_report_level = battery_level;
	user_ibrt_struct.app_local_battery_percent = (battery_level + 1)*10;

	TRACE(0,"[BATTERY]%s ---->tab[%d/1000]",__func__,uint16_t(charging_info.charge_table*1000));
	TRACE(0,"[BATTERY]%s ---->bat[%d]", __func__, battery_level);
	return battery_level;
}

void user_battery_charge_duration_open(uint16_t voltage)
{
	user_battery_get_volt_level(voltage);
	if(charging_info.charge_level_run != 0x5A)
	{
		charging_info.charging_level = charging_info.discharging_level;
		charging_info.charge_table = 0.0;
	}
	user_get_battery_report_level();
	charging_info.charge_level_run = 0x5A;
}

/*计算充电时电量等级*/
uint8_t user_battery_get_charge_level(void)
{
	if(app_battery_is_charging() == 1)
    {
		if(charger_charge_get_type() == 1)
        {
			charging_info.charge_table +=  (CHARGE_TIMER_CHECK_S*1.0) / (CHARGE_CONSTANT_FACTOR_0P6C*1.0);
			TRACE(0,"[BATTERY]%s ---->table/charging_level[%d/%d]", __func__, uint16_t(charging_info.charge_table*1000), charging_info.charging_level);
		}
		else
		{
			charging_info.charge_table +=  (CHARGE_TIMER_CHECK_S*1.0) / (CHARGE_CONSTANT_FACTOR_0P2C*1.0);
		}

		switch(charging_info.charging_level)
		{
			case BATTERY_CHARGE_LEVEL_9:
				charging_info.charge_table = 0;
				break;
			case BATTERY_CHARGE_LEVEL_8:
				if(charging_info.charge_table >= 1.8)
				{
					charging_info.charging_level++;
					charging_info.charge_table = 0;
				}
				break;
			case BATTERY_CHARGE_LEVEL_7:
				if(charging_info.charge_table >= 1.2)
				{
					charging_info.charging_level++;
					charging_info.charge_table = 0;
				}
				break;
			case BATTERY_CHARGE_LEVEL_6:
			case BATTERY_CHARGE_LEVEL_5:
			case BATTERY_CHARGE_LEVEL_4:
			case BATTERY_CHARGE_LEVEL_3:
			case BATTERY_CHARGE_LEVEL_2:
			case BATTERY_CHARGE_LEVEL_1:
			case BATTERY_CHARGE_LEVEL_0:
				if(charging_info.charge_table >= 1.0)
                {
					charging_info.charging_level++;
					charging_info.charge_table = 0;
				}
				break;
			default:
				break;
		}
	}
	return 0;
}

void user_charge_level_verify(void)
{
	uint16_t currvolt;
	uint8_t currlevel;
	static uint8_t old_chg_level = 0;
	enum APP_BATTERY_STATUS_T status;
	app_battery_get_info(&currvolt, &currlevel, &status);
	TRACE(0,"[BATTERY]%s ---->currvolt/currlevel/status [%d/%d/%d]",__func__,currvolt,currlevel,status);

	if(status == APP_BATTERY_STATUS_CHARGING)
	{
		charge_control.discharge_time_cnt = 0;
		charge_control.charge_time_cnt++; 
		if(charge_control.charge_time_cnt >= 6){ //6*10 s = 1min
			TRACE(0,"[BATTERY]%s ---->charge_time_cnt[%d]", __func__, charge_control.charge_time_cnt);
			TRACE(0,"[BATTERY]%s ---->old_chg_level[%d]", __func__, old_chg_level);
			if(charging_info.charging_level != old_chg_level)
			{
				user_flash_data_update(true);
			}
			charge_control.charge_time_cnt = 6;
			old_chg_level = charging_info.charging_level;
		}
		else{
			old_chg_level = 0xff;
		}
	}
	else
	{
		charge_control.charge_time_cnt = 0;
		TRACE(0,"[BATTERY] ---->discharge_time_cnt:%d", charge_control.discharge_time_cnt);
		if(++charge_control.discharge_time_cnt >= 60)
		{
			TRACE(0,"[BATTERY]%s ---->clear charge_table",__func__);
			charging_info.charge_table = 0;
			charge_control.discharge_time_cnt = 0;
		}
	}
}
