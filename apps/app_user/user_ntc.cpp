#ifdef JX_29506_NTC
#include "user_ntc.h"
#include "hal_iomux_best1306.h"
#include "hal_iomux.h"
#include "hal_trace.h"
#include "app_battery.h"
#include "cmsis_os.h"
#include "app_thread.h"
#include "stdio.h"
#include "stdlib.h"
#include "stdint.h"
#include "charger_best1306.h"
#include "apps.h"
#include "user_apps.h"
#include "user_box.h"

#define NTC_NORMAL_TEMP_UP 60
#define NTC_NORMAL_TEMP_DOWN (-20)

int16_t user_ntc_get_battery_temperature(uint32_t ntc_r_1000)
{
    int16_t temperature = 25;

    if(ntc_r_1000 > REG_N25)
    {
        temperature = -25 + 1;
    }
	else if(ntc_r_1000 > REG_N20){
		temperature = -25 + 5 * (REG_N25 - ntc_r_1000)/(REG_N25-REG_N20);
	}
	else if(ntc_r_1000 >= REG_N15 ){				
		temperature = -20 + 5*(REG_N20 - ntc_r_1000)/(REG_N20-REG_N15);
	}
	else if(ntc_r_1000 >= REG_N10 ){				
		temperature = -15 + 5*(REG_N15 - ntc_r_1000)/(REG_N15-REG_N10);
	}
    else if(ntc_r_1000 >= REG_N5 ){
        temperature = -10 + 5*(REG_N10 - ntc_r_1000)/(REG_N10-REG_5);
    }
    else if(ntc_r_1000 >= REG_0 ){
        temperature = -5 + 5*(REG_N5 - ntc_r_1000)/(REG_N5-REG_0);
    }
    else if(ntc_r_1000 >= REG_5){
        temperature = 0 + 5*(REG_0 - ntc_r_1000)/(REG_0-REG_5);
    }
    else if(ntc_r_1000 >= REG_10){
        temperature = 5 + 5*(REG_5 - ntc_r_1000)/(REG_5-REG_10);
    }
    else if(ntc_r_1000 >= REG_15){
        temperature = 10 + 5*(REG_10 - ntc_r_1000)/(REG_10-REG_15);
    }
    else if(ntc_r_1000 >= REG_20){
        temperature = 15 + 5*(REG_15 - ntc_r_1000)/(REG_15-REG_20);
    }
    else if(ntc_r_1000 >= REG_25){
        temperature = 20 + 5*(REG_20 - ntc_r_1000)/(REG_20-REG_25);
    }
    else if(ntc_r_1000 >= REG_30){
        temperature = 25 + 5*(REG_25 - ntc_r_1000)/(REG_25-REG_30);
    }
    else if(ntc_r_1000 >= REG_35){
        temperature = 30 + 5*(REG_30 - ntc_r_1000)/(REG_30-REG_35);
    }
    else if(ntc_r_1000 >= REG_40){
        temperature = 35+ 5*(REG_35 - ntc_r_1000)/(REG_35-REG_40);
    }
    else if(ntc_r_1000 >= REG_45){
        temperature = 40+ 5*(REG_40 - ntc_r_1000)/(REG_40-REG_45);
    }
    else if(ntc_r_1000 >= REG_50){
        temperature = 45+ 5*(REG_45 - ntc_r_1000)/(REG_45-REG_50);
    }
    else if(ntc_r_1000 >= REG_55) {
        temperature = 50+ 5*(REG_50 - ntc_r_1000)/(REG_50-REG_55);
    }
    else if(ntc_r_1000 >= REG_60) {
        temperature = 55+ 5*(REG_55 - ntc_r_1000)/(REG_55-REG_60);
    }
    else if(ntc_r_1000 >= REG_65) {
        temperature = 60+ 5*(REG_60 - ntc_r_1000)/(REG_60-REG_65);
    }
    else if(ntc_r_1000 >= REG_70) {
        temperature = 65+ 5*(REG_65 - ntc_r_1000)/(REG_65-REG_70);
    }
    else if(ntc_r_1000 >= REG_75) {
        temperature = 70+ 5*(REG_70 - ntc_r_1000)/(REG_70-REG_75);
    }
    else if(ntc_r_1000 >= REG_80) {
        temperature = 75+ 5*(REG_75 - ntc_r_1000)/(REG_75-REG_80);
    }
    else if(ntc_r_1000 >= REG_85) {
        temperature = 80+ 5*(REG_80 - ntc_r_1000)/(REG_80-REG_85);
    }
    else{
        temperature = 90;
    }
    return temperature;
}

static uint8_t usr_battery_temp_ctrl_poweroff(int16_t current_temp)
{   
    if(current_temp >= NTC_NORMAL_TEMP_UP || current_temp <= NTC_NORMAL_TEMP_DOWN)
        return 1;
    else 
        return 0;
}

void usr_ntc_capture_ctrl_normal(int16_t current_temp)
{
    static uint8_t ntc_error_count = 0;
    if(usr_battery_temp_ctrl_poweroff(current_temp) == 1)
    {
        if(ntc_error_count++ > 3)
        {
            TRACE(0, "NTC_TEMP_ERROR shut down");
            ntc_error_count = 0;
            user_box_close_box_event(NULL, NULL);
            app_ship_mode_timer_init();
        }
    }
}
#endif //JX_29506_NTC