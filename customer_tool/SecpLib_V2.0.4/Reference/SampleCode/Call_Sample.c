int Buf[SECP_APP_COM_NUM_INT];
int Len;

// Get version
SECP_APP_GetParam(ENUM_SECP_APP_Get_Version, Buf, &Len);
TRACE(0,"Version = 0x%08X", Buf[0]); //should be the version of library
TRACE(0,"Length of version in format-int = %d", Len); // should be 1

// Get license status
SECP_APP_GetParam(ENUM_SECP_APP_Get_LicStatus, Buf, &Len);
TRACE(0,"Version = 0x%08X", Buf[0]); //should be the license status
TRACE(0,"Length of license-status in format-int = %d", Len); // should be 1

// Set speed of system volume-changing
Buf[0] = 0x00005678;
SECP_APP_SetParam(ENUM_SECP_APP_Set_SysVolChangeSpeed, Buf, &Len);
TRACE(0,"Length of speed of system volume-changing in format-int = %d", Len); // should be 1

// Set speed of app volume-changing
Buf[0] = 0x00005678;
SECP_APP_SetParam(ENUM_SECP_APP_Set_AppVolChangeSpeed, Buf, &Len);
TRACE(0,"Length of speed of app volume-changing in format-int = %d", Len); // should be 1

// Set 16 unsigned short app volumes
Buf[0] = 0x45670123; //AppVol[0]  = 0x0123, AppVol[1]  = 0x4567
Buf[1] = 0xCDEF89AB; //AppVol[2]  = 0x89AB, AppVol[3]  = 0xCDEF
Buf[2] = 0x2FFF1FFF; //AppVol[4]  = 0x1FFF, AppVol[5]  = 0x2FFF
Buf[3] = 0x4FFF3FFF; //AppVol[6]  = 0x3FFF, AppVol[7]  = 0x4FFF
Buf[4] = 0x6FFF5FFF; //AppVol[8]  = 0x5FFF, AppVol[9]  = 0x6FFF
Buf[5] = 0x8FFF7FFF; //AppVol[10] = 0x7FFF, AppVol[11] = 0x8FFF
Buf[6] = 0xAFFF9FFF; //AppVol[12] = 0x9FFF, AppVol[13] = 0xAFFF
Buf[7] = 0xFFFFBFFF; //AppVol[14] = 0xBFFF, AppVol[15] = 0xFFFF
SECP_APP_SetParam(ENUM_SECP_APP_Set_AppVol, Buf, &Len);
TRACE(0,"16 unsigned short app volumes in format-int = %d", Len); // should be 8










