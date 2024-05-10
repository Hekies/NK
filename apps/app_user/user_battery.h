#ifndef USER_BATTERY_H
#define USER_BATTERY_H

typedef enum
{
    DISCHARGE_VOLT_100 = 4190,	//100
    DISCHARGE_VOLT_95 = 4093,	//95
    DISCHARGE_VOLT_90 = 4085,	//90
    DISCHARGE_VOLT_85 = 4000,	//85
    DISCHARGE_VOLT_80 = 3993,	//80
    DISCHARGE_VOLT_75 = 3940,	//75
    DISCHARGE_VOLT_70 = 3925,	//70
    DISCHARGE_VOLT_65 = 3900,	//65
    DISCHARGE_VOLT_60 = 3852,	//60
    DISCHARGE_VOLT_55 = 3830,	//55
    DISCHARGE_VOLT_50 = 3804,	//50
    DISCHARGE_VOLT_45 = 3780,	//45
    DISCHARGE_VOLT_40 = 3773,	//40
    DISCHARGE_VOLT_35 = 3770,	//35
    DISCHARGE_VOLT_30 = 3764,	//30
    DISCHARGE_VOLT_25 = 3740,	//25
    DISCHARGE_VOLT_20 = 3730,	//20
    DISCHARGE_VOLT_10 = 3669,	//10
    DISCHARGE_VOLT_0 = 3200,	//0
}DISCHARGE_VOLT_LEVEL;

typedef struct{
	uint16_t discharge_time_cnt;
	uint16_t charge_time_cnt;
	bool charge_en;
}charge_control_s;

typedef struct
{
	uint8_t charge_level_run;//第一次烧录
	uint8_t battery_report_level;
	uint8_t discharging_level;
	uint8_t charging_level;
	float charge_table;
}battery_info_s;
extern battery_info_s charging_info;

// const uint16_t capacity_to_time_0p6c[20] = 
// {
//     300, 616, // 5% 10%
//     924, 1232, // 15% 20%
//     1539, 1847, // 25% 30%
//     2155, 2463, // 35% 40%
//     2771, 3078, // 45% 50%
//     3386, 3695, // 55% 60%
//     4003, 4311, // 65% 70%
//     4618, 4926, // 75% 80%
//     5234, 5542, // 85% 90%
//     6142, 7342, // 95% 100%
// };

// const uint16_t capacity_to_time_0p2c[20] = 
// {
//     616, // 5% 10%
//     924, 1232, // 15% 20%
//     1539, 1847, // 25% 30%
//     2155, 2463, // 35% 40%
//     2771, 3078, // 45% 50%
//     3386, 3695, // 55% 60%
//     4003, 4311, // 65% 70%
//     4618, 4926, // 75% 80%
//     5234, 5542, // 85% 90%
//     6142, 7342, // 95% 
//     8962,//100%
// };

uint8_t user_battery_get_volt_level_percent(uint16_t voltage);
uint8_t user_battery_get_volt_level(uint16_t voltage);
uint8_t user_battery_get_charge_level(void);
uint8_t user_get_battery_report_level(void);
void user_charge_level_verify(void);
void user_battery_charge_duration_open(uint16_t voltage);

#endif //USER_BATTERY_H