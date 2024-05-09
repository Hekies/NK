#ifndef CREATIVE_APP_H
#define CREATIVE_APP_H

#include "user_ble_communicate.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#define GESTURE_CONTROL_ACTION_MAX (13*8)
#define ALL_BANDS_LEVEL_QUERY_MAX (50)

typedef struct {
    unsigned int serviceIndex;
    unsigned int propertyIndex;
    int (*setPropFunc)(uint32_t value);
    int (*getPropFunc)(uint32_t *valuePtr);
} DevCtrlNumberType;

typedef enum {
    WEARSDK_SUCCESS                     = 0,    /* 成功 */
    // 通用错误
    WEARSDK_ERR_BAD_PARAMETER,                  /* 输入参数错误 */
    WEARSDK_ERR_MEMORY,                         /* 申请内存失败 */
    WEARSDK_ERR_TIMEOUT,                        /* 超时 */
    WEARSDK_ERR_EXECPTION,                      /* 程序错误 */
    WEARSDK_ERR_NOT_INIT,                       /* 未完成初始化 */
    WEARSDK_ERR_REPEATED_INIT,                  /* 重复初始化 */
    WEARSDK_ERR_WEARSDK_EXIT,                   /* 关闭/退出 WearSDK线程 */
    WEARSDK_ERR_ROOT_KEY,                       /* 根秘钥生成失败 */
    WEARSDK_ERR_ENCRYPT_OR_DECRYPT,             /* 数据加解密异常 */
    // OTA相关
    WEARSDK_ERR_DATA_CHECK              = 20,   /* 数据校验错误 */
    WEARSDK_ERR_FILE_LEN_FAIL,                  /* 文件长度错误 */
    WEARSDK_ERR_LOW_BATTERY,                    /* 电量低 */
    WEARSDK_ERR_DEV_STATUS,                     /* 耳机不在充电盒，不允许升级 */
    WEARSDK_ERR_SLAVE_DEV_CONNECT,              /* 主设备与从设备未建立连接 */
    WEARSDK_ERR_IN_OTA,                         /* 设备已处于OTA状态中 */
    WEARSDK_ERR_NOT_ALLOW_UPGRADE,              /* 设备不允许升级 */
    WEARSDK_ERR_OTA_DATA,                       /* OTA数据错误 */
    WEARSDK_ERR_OTA_TIMEOUT,                    /* 等待回包超时 */
    WEARSDK_ERR_PARSE_HEADER,                   /* 解析头部失败 */
    WEARSDK_ERR_HEADER_CHECK,                   /* 头部校验错误 */
    WEARSDK_ERR_BOX_CLOSED,                     /* 充电盒子关闭 */
    WEARSDK_ERR_CANCEL,                         /* 用户取消 */
    // 调用者原因
    WEARSDK_ERR_BUFFER_NOT_ENOUGH       = 50,   /* 分配的内存大小不够用 */
    // 消息队列
    WEARSDK_ERR_MSG_QUEUE_CREATE        = 60,   /* 消息队列创建失败 */
    WEARSDK_ERR_MSG_QUEUE_FULL,                  /* 消息队列满了 */
    WEARSDK_ERR_MSG_LEN,                        /* 消息长度错误 */
    // 文件操作
    WEARSDK_ERR_FILE_OPEN               = 70,   /* 文件打开失败 */
    WEARSDK_ERR_FILE_WRITE,                     /* 文件写入失败 */
    WEARSDK_ERR_FILE_READ,                      /* 文件读取失败 */
    WEARSDK_ERR_FILE_CLOSE,                     /* 文件关闭失败 */
    WEARSDK_ERR_FILE_NO_SPACE,                  /* 文件存储空间不足 */
    // 支持情况
    WEARSDK_ERR_ENV_NOT_SUPPORT         = 90,   /* 固件端不支持 */
    WEARSDK_ERR_SDK_NOT_SUPPORT,                /* sdk不支持 */
    // 信号量
    WEARSDK_ERR_SEM_ACQUIRE             = 100,  /* 信号量获取失败 */
    WEARSDK_ERR_SEM_RELEASE,                    /* 信号量释放失败 */
    WEARSDK_ERR_SEM_TIMEOUT,                    /* 信号量获取超时 */
    // 连接管理
    WEARSDK_ERR_NO_CON                  = 110,  /* 连接不存在 */
    WEARSDK_ERR_NO_DEV,                         /* 设备不存在 */
    WEARSDK_ERR_DISC,                           /* 连接断开 */

    WEARSDK_ERR_COMMON_END              = 4999, /* 通用错误码结束值 */
    // 具体业务错误码
    // Synergy相关
    WEARSDK_ERR_SYNERGY_CHANNEL         = 5000, /* Synergy数据传输通道状态异常 */
    WEARSDK_ERR_CREATE_CHANNEL,                 /* 通道创建异常 */
    WEARSDK_ERR_NEGOTIATION,                    /* 通信协商异常 */
    // 音乐控制相关
    WEARSDK_ERR_MUSIC_PERMIT_LIMIT      = 5010, /* APP当前音乐控制开关为关 */
    WEARSDK_ERR_MUSIC_NOT_RUN,                  /* 手机当前未播放音乐 */
    WEARSDK_ERR_MUSIC_CONTROL_FAIL,             /* 控制音乐失败 */
    // 天气相关
    WEARSDK_ERR_WEATHER_REQ_FAIL        = 5020, /* 请求天气数据失败 */
    // GPS相关
    WEARSDK_ERR_GPS_REQ_FAIL            = 5030, /* 请求GPS数据失败 */

    WEARSDK_ERR_PUBLIC_END              = 9999, /* 错误码结束值 */
} WearSdkPublicErrcode;

typedef enum {
    WEARSDK_DOUBLE_NONE = 0x00000001,       // 按键无功能
    WEARSDK_DOUBLE_PLAY_PAUSE = 0x00000002, // 音乐/播放暂停
    WEARSDK_DOUBLE_BACK_SONG = 0x00000004,  // 上一曲
	WEARSDK_DOUBLE_NEXT_SONG = 0x00000008,  // 下一曲
	WEARSDK_DOUBLE_VOICE = 0x00000020,		// 唤醒语音助手
    WEARSDK_DOUBLE_GAME_NOMAL = 0x00004000, // 游戏/普通模式
} WearSdkKeyDouble;

typedef enum {
    WEARSDK_TRIPLE_NONE = 0x00000001,           // 按键无功能
    WEARSDK_TRIPLE_PLAY_PAUSE = 0x00000002,     // 音乐/播放暂停
    WEARSDK_TRIPLE_BACK_SONG = 0x00000004,      // 上一曲
	WEARSDK_TRIPLE_NEXT_SONG = 0x00000008,      // 下一曲
    WEARSDK_TRIPLE_VOICE = 0x00000020,          // 唤醒语音助手
    WEARSDK_TRIPLE_GAME_NOMAL = 0x00004000,     // 游戏/普通模式
} WearSdkKeyTriple;

typedef enum {
    WEARSDK_LONGPRESS_REPEAT_NONE = 0x00000001,				// 按键无功能
    WEARSDK_LONGPRESS_REPEAT_VOLUME_DOWN = 0x00000040,	 	// 调低音量
	WEARSDK_LONGPRESS_REPEAT_VOLUME_UP = 0x00000080,		// 调高音量
} WearSdkKeyLONGPRESS_REPEAT;

typedef enum{
    NOT_DEFINE = 0x00000000, //无定义
	NOT_SUPPORTED = 0x00000001, //不设置
	SINGLE_TAP_LEFT = 0x00000002, //单击左侧
	SINGLE_TAP_RIGHT = 0x00000004, //单击右侧
	DOUBLE_TAP_LEFT = 0x00000008, //双击左侧
	DOUBLE_TAP_RIGHT = 0x00000010, //双击右侧
	TIRPLE_TAP_LEFT = 0x00000020, //三击左侧
	TRIPLE_TAP_RIGHT = 0x00000040, //三击右侧
	LONG_TAP_LEFT = 0x00000080, //长按左侧
	LONG_TAP_RIGHT = 0x00000100, //长按右侧
	LONG_LONG_TAP_LEFT = 0x00000200, //长长按左侧
	LONG_LONG_TAP_RIGHT = 0x00000400, //长长按右侧
	PRESS_CONTINUOUSLY_LEFT = 0x00000800, //连续长按左侧
	PRESS_CONTINUOUSLY_RIGHT = 0x00001000, //连续长按右侧
} Gesture_Control;

typedef enum{
    CONTROL_ACTION_NOT_DEFINE = 0x00000000, //无定义
	ACTION_NONE = 0x00000001, //无
	PLAY_PAUSE = 0x00000002, //播放暂停
	PREVIOUS_TRACK = 0x00000004, //上一曲
	NEXT_TRACK = 0x00000008, //下一曲
	NOISE_CONTROL = 0x00000010, //噪音控制
	VOICE_ASSISTANT = 0x00000020, //语音助手
	VOLUME_DOWN = 0x00000040, //音量减少
	VOLUME_UP = 0x00000080, //音量增加
	ENTER_EXIT_LE_BROADCAST = 0x00000100, //进入退出LE广播
	GAMING_MODE_ON_OFF = 0x00000200, //游戏模式
	NOISE_CONTROL_GAIA = 0x00000400, //降噪控制
	ANC_ON_OFF = 0x00000800, //模式开关
	AMBIENT_ON_OFF = 0x00001000, //通透模式开关
	SXFI_ON_OFF = 0x00002000,//SXFI开关
	LOW_LATENCY = 0x00004000,
}Gesture_Control_Action;

enum {
    DEVICE_INFO_SERVICE = 1, // 设备基础信息
    OTA_SERVICE = 3, // 升级服务
    GAME_MODE_SERVICE = 4,
    KEY_SET_SERVICE = 5,	//按键设置
    ANC_SWITCH_ENABLE = 5,	//降噪切换使能
    KEY_LONG_PRESS_2S = 6,  //长按两秒设置
    EARPHONE_TEMP_SERVICE = 1001, // 耳温服务
    EARPHONE_SERVICE = 1002, // 功能特性
    CLICK_SERVICE = 1003, // 轻捏
    PRESS_SERVICE = 1004, // 长按
    SETTINGS_SERVICE = 1005, // 设置
};

int WearSdkPropertyGetUint32(uint32_t propertyIndex, uint32_t *valueUint32);
void WearSdkPropertyGetAllUint32(uint32_t propertyIndex, uint32_t *valueUint32_buff, uint8_t *number_gesture);
uint8_t WearSdkPropertySetUint32(unsigned int serviceIndex, uint32_t propertyIndex, uint32_t valueUint32);
float Creative_App_Get_Single_Freq_Gain(uint8_t freq_point);
user_ble_status Creative_App_Set_Single_Freq_Gain(uint8_t freq_point, float gain);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif