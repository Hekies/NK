#ifndef USER_KEY_H
#define USER_KEY_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#ifdef JX_29506_KEY_FUNC
typedef enum {
    KEY_CLICK_EVENT = 0, 
    KEY_DOUBLECLICK_EVENT,
    KEY_TRIPLECLICK_EVENT,
    KEY_ULTRACLICK_EVENT,
    KEY_FIVECLICK_EVENT,
    KEY_LONGPRESS_EVENT,
    KEY_LONGLONGPRESS_EVNET,
    KEY_EVENT_REPEAT_EVNET,
    KEY_MAX_NUM_EVENT,
} key_event;

typedef enum {
    KEY_PLAY_PAUSE    = 0x00000002,     // 音乐暂停播放
    KEY_LAST_MUSIC    = 0x00000004,     // 音乐上一首
    KEY_NEXT_MUSIC    = 0x00000008,     // 音乐下一首
    KEY_VOICE_ASSIST  = 0x00000020,     // 语音助手
    KEY_VOLUME_DOWN   = 0x00000040,     // 减小音量
    KEY_VOLUME_UP     = 0x00000080,     // 增大音量
    
    KEY_EQ_SWITCH     = 0x00000040,     // EQ切换
    KEY_ANC           = 0x00000010,     // trans
    KEY_ANSWER        = 0x00000100,     // 电话接听
    KEY_ENTER_LEA     = 0x00000100,     // 进入LEA广播
    KEY_RESIST_ANSWER = 0x00000200,     // 电话拒接
    KEY_HUNG_UP       = 0x00000400,     // 电话挂断
    KEY_GAIA_NOISE    = 0x00000400,     // GAIA 降噪控制
    KEY_DIAL_HUNG_UP  = 0x00000800,     // 去电挂断
    KEY_SWITCH_ANC    = 0x00000800,     // ANC 模式开关
    KEY_3WAY_INCALLING_RESERVE_ANSWER    = 0x00001000,   // 第三方来电:保留A通话，接听B来电
    KEY_SWITCH_AMBIENT                   = 0x00001000,   // AMBIENT 模式开关
    KEY_3WAY_INCALLING_HUNGUP_ANSWER     = 0x00002000,   // 第三方来电:挂断A通话，接听B来电
    KEY_SWITCH_SIFI                      = 0x00002000,   // SIFI 开关
    KEY_3WAY_CALLING_SWITCH_OVER         = 0x00004000,   // 第三方通话:在A与B中相互切换通话
    KEY_3WAY_CALLING_HUNG_UP_SWITCH_OVER = 0x00008000,   // 第三方通话:挂断当前通话,切换另1方通话
    KEY_3WAY_INCALLING_RESERVE_HUNG_UP   = 0x00010000,   // 第三方来电:保留A通话，拒接第3方来电
    KEY_MUSIC_GAME    = 0x00004000,   // 音乐-游戏 模式切换
    KEY_FUNC_INVALID  = 0x00000001,
} key_fun_value;

typedef enum {
    EAR_MODE_SINGLE = 0,    // 单耳模式
    EAR_MODE_TWS,           // tws模式
    EAR_MODE_NUM,
} user_key_ear_mode;

typedef struct {
    uint32_t key_val;       //功能数值
    uint16_t key_rsp;       //按键是否响应,0x00：不响应；0x01：响应。不响应时，用户触发按键无功能；响应时，用户触发按键执行对应功能。
} user_key_attr_t;

typedef struct {
    user_key_attr_t key_attr[KEY_MAX_NUM_EVENT];
} user_key_funtion;

typedef struct {
    user_key_funtion ear_role[2]; //耳机事件      数组    0:左耳按键事件        1:右耳按键事件
} user_key_use_mode;

typedef struct {
    user_key_use_mode ear_mode[EAR_MODE_NUM]; //使用模式      数组    0:单耳模式        1:双耳模式
} user_key_cfg;

extern uint16_t keyval_first_outbox_giveup;
void usr_key_func_init(void);

void user_key_honor_set_left_double(uint32_t val);
void user_key_honor_set_right_double(uint32_t val);

void user_key_honor_set_left_triple(uint32_t val);
void user_key_honor_set_right_triple(uint32_t val);

void user_key_honor_set_left_longpress_repeat(uint32_t val);
void user_key_honor_set_right_longpress_repeat(uint32_t val);

key_event user_key_convert_event(uint8_t event);
uint32_t user_key_get_register_info(bool is_right_ear, bool is_tws_mode, key_event key_reg_event);
void user_key_func_proc(bool is_right_ear, key_event key_reg_event, uint32_t key_func_info);

void user_switch_game_mode(void);
void user_switch_normal_mode(void);

#endif

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif
