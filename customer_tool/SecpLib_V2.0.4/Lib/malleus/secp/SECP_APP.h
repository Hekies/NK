#ifndef	__SECP_APP_H__
#define __SECP_APP_H__

//**************************************************************************************
//* Definition
//**************************************************************************************
#define SECP_APP_COM_NUM_INT		(32)
#define MALLEUS_SECP_TUNE_MAX_SIZE	(4096)

//**************************************************************************************
//* Enumeration
//**************************************************************************************
enum
{
	ENUM_SECP_APP_Get_Version   = 0x1000,					
	ENUM_SECP_APP_Get_LicStatus = 0x1001,	
	ENUM_SECP_APP_Set_SysVolChangeSpeed = 0x2000,
	ENUM_SECP_APP_Set_AppVolChangeSpeed = 0x2001,
	ENUM_SECP_APP_Set_AppVol = 0x2002,
};

#ifdef MALLEUS_SECP_C_PLUSPLUS
extern "C" {
#endif
//**************************************************************************************
//* Function: SECP_APP_Init
//* Desc.: SECP initialization function
//* Param:
//*		int SampleRate (input)
//*			Input data sampling rate, range: 44100/48000 Hz
//*		int EffectIndex (input)
//*			SECP sound effect index
//*		int Effect_Ptr (input)
//*			Address of beginning where effect data are stored
//*		int License_Ptr (input)
//*			Address of beginning where license data are stored
//*			1.	License_Ptr = 0: Demo mode
//*			2.	License_Ptr != 0: License mode
//* Return:
//*		int	License status
//*			0x00000010: Success by license mode
//*			0x00000001: Success by demo mode
//*			0: Unknown
//*			(short) <0: Failure
//**************************************************************************************
int SECP_APP_Init(int SampleRate, int EffectIndex, int Effect_Ptr, int License_Ptr);

//**************************************************************************************
//* Function: SECP_APP_Proc
//* Desc.: SECP processing 1 frame
//* Param:
//* 	int *Buf	(input/output)
//* 		Input/Output of interleaved data
//* 	int SampleRate (input)
//* 		Input data sampling rate, range: 44100/48000 Hz
//* 	int Frame_size_per_ch (input)
//* 		Frame_size per channel for SECP, multiple of 64 needed
//* 	int Aud_bits (input)
//* 		Input data bit-number , range: 16/24
//* 	int FadeInDuration (input)
//* 		Time needed for fade-in when effect-change occurs
//* 		Range: 1       2      3      ...  35      ...  512
//* 		Time: 1.45ms  2.9ms  4.35ms ...  50.75ms ...  742.2ms
//* 	int FadeOutDuration (input)
//* 		Time needed for fade-out when effect-change occurs
//* 		Range: 1       2      3      ...  35      ...  512
//* 		Time: 1.45ms  2.9ms  4.35ms ...  50.75ms ...  742.2ms
//* Return: NA
//**************************************************************************************
void SECP_APP_Proc(int *Buf, int SampleRate, int Frame_size_per_ch, int Aud_bits, int FadeInDuration, int FadeOutDuration);

//**************************************************************************************
//* Function: SECP_APP_End
//* Desc.: SECP clear function in the end of A2DP
//* Param: NA
//* Return: NA
//**************************************************************************************
void SECP_APP_End(void);

//**************************************************************************************
//* Function: SECP_APP_ChangeEffectByRoR
//* Desc.: SECP effect-change function by rotating the index of effect
//* Param: NA
//* Return: NA
//**************************************************************************************
void SECP_APP_ChangeEffectByRoR(void);

//**************************************************************************************
//* Function: SECP_APP_ChangeEffectByIndex
//* Desc.: SECP effect-change function by assigning the index of effect
//* Param:
//* 	int EffectIndex (input)
//* 		Index of sound effect assigned 
//* Return: NA
//**************************************************************************************
void SECP_APP_ChangeEffectByIndex(int EffectIndex);

//**************************************************************************************
//* Function: SECP_APP_GetParam
//* Desc.: SECP get-parameter function by assigning the type
//* Param:
//*		int Type (input)
//*			Type of parameter to get
//*			1.	Type = ENUM_SECP_APP_Get_Version:
//*				version of library
//*			2.	Type = ENUM_SECP_APP_Get_LicStatus:
//*				license status, refer to the return of SECP_APP_Init
//*		int *OutBuf (output)
//*			Parameters returned
//*		int *OutIntLen (output)
//*			The number(in int) of valid data returned in OutBuf
//*			1.	Type = ENUM_SECP_APP_Get_Version:
//*				*OutIntLen = 1
//*			2.	Type = ENUM_SECP_APP_Get_LicStatus:
//*				*OutIntLen = 1
//* Return:
//*		int ret
//*			0: Success
//*			-1: Type not matched
//*			-2: SECP not initiated, failure of getting
//**************************************************************************************
int SECP_APP_GetParam(int Type, int OutBuf[SECP_APP_COM_NUM_INT], int *OutIntLen);

//**************************************************************************************
//* Function: SECP_APP_SetParam
//* Desc.: SECP set-parameter function by assigning the type
//* Param:
//*		int Type (input)
//*			Type of parameter to set
//*			1.	Type = ENUM_SECP_APP_Set_SysVolChangeSpeed:
//*				speed of system volume-changing, range = 0x0~0x00007FFF
//*			2.	Type = ENUM_SECP_APP_Set_AppVolChangeSpeed:
//*				speed of app volume-changing, range = 0x0~0x00007FFF
//*			3.	Type = ENUM_SECP_APP_Set_AppVol:
//*				array of 16 app unsigned short volumes, each range = 0x0~0xFFFF
//*		int *InBuf (input)
//*			Parameters used
//*		int *InIntLen (output)
//*			The number(in int) of valid data used in InBuf
//*			1.	Type = ENUM_SECP_APP_Set_SysVolChangeSpeed:
//*				*InIntLen = 1
//*			2.	Type = ENUM_SECP_APP_Set_AppVolChangeSpeed:
//*				*InIntLen = 1
//*			3.	Type = ENUM_SECP_APP_Set_AppVol:
//*				*InIntLen = 8
//* Return:
//*		int ret
//*			0: Success
//*			-1: Type not matched
//*			-2: SECP not initiated, failure of setting
//**************************************************************************************
int SECP_APP_SetParam(int Type, int InBuf[SECP_APP_COM_NUM_INT], int *InIntLen);

//**************************************************************************************
//* Function: SECP_APP_TuneCallback
//* Desc.:
//*		SECP callback function for tuning
//* Param:
//*		unsigned char  *Buf		(input)
//*		unsigned int    Len 	(input)
//*		int    			Mode 	(input)
//*		unsigned char  *SECP_Tuning_EffectBuff(input)
//*		int            *Outlenbuf(output)
//* Return:
//*		int
//**************************************************************************************
int SECP_APP_TuneCallback(unsigned char *Buf, unsigned int Len, int Mode, unsigned char SECP_Tuning_EffectBuff[MALLEUS_SECP_TUNE_MAX_SIZE], int *Outlenbuf);

//**************************************************************************************
//* Function: SECP_APP_Check_License
//* Desc.: SECP check-license function
//* Param:
//*		int Effect_Ptr (input)
//*			Address of beginning where effect data are stored
//*		int License_Ptr (input)
//*			Address of beginning where license data are stored
//* Return:
//*		int	License status
//*			0x00000010 : Success
//*         <0         : Failure
//**************************************************************************************
int SECP_APP_Check_License(int Effect_Ptr, int License_Ptr);
#ifdef MALLEUS_SECP_C_PLUSPLUS
}
#endif

#endif	//End of #ifndef __SECP_APP_H__