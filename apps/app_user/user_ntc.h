#ifndef USER_NTC_H
#define USER_NTC_H

#ifdef JX_29506_NTC
#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef enum
{
    USER_BATTERY_GET_NTC_VALTAGE = 0,
    USER_BATTERY_MAX_NUM
}USER_BATTERY_CHARGER_EVENT;

typedef enum
{   
    REG_N25 = 1567,
    REG_N20 = 1150,
    REG_N15 = 849,
    REG_N10 = 635,
    REG_N5 = 475,
    REG_0 = 360,
    REG_5 = 275,
    REG_10 = 211,
    REG_15 = 164,
    REG_20 = 129,
    REG_25 = 99,
    REG_30 = 79,
    REG_35 = 63,
    REG_40 = 51,
    REG_45 = 41,
    REG_50 = 33,
    REG_55 = 27,
    REG_60 = 22,
    REG_65 = 18,
    REG_70 = 15,
    REG_75 = 13,
    REG_80 = 11,
    REG_85 = 9,
}USER_NTC_REG_TEMP_TABLE;

int16_t user_ntc_get_battery_temperature(uint32_t ntc_r_1000);
void usr_ntc_capture_ctrl_normal(int16_t current_temp);
#ifdef __cplusplus
}
#endif
#endif //JX_29506_NTC
#endif
