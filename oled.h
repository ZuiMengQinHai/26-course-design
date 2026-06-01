/******************************************************************************
 * OLED.h - SSD1306 0.96寸 OLED 驱动 (软件I2C)
 *
 * 移植自: 江协科技 STM32 OLED 驱动
 * 适配:   STC8H8K64U @ 40MHz
 * 引脚:   SCL = P2.5, SDA = P2.4
 * 分辨率: 128 x 64
 ******************************************************************************/

#ifndef __OLED_H__
#define __OLED_H__

#include "STC8H.H"

/*===========================================================================
 * 软件I2C 引脚定义 (按需修改)
 *===========================================================================*/
sbit OLED_SCL = P2 ^ 5;
sbit OLED_SDA = P2 ^ 4;

/*===========================================================================
 * OLED 从机地址 (7位地址左移1位 = 写地址)
 * 常见值: 0x78 (地址0x3C), 部分模块为 0x7A (地址0x3D)
 *===========================================================================*/
#define OLED_ADDR  0x78

/*===========================================================================
 * API 函数声明
 *===========================================================================*/

/* 初始化与刷新 */
void OLED_Init(void);               /* 初始化 OLED, 上电后必须先调用    */
void OLED_Clear(void);              /* 清空显存                        */
void OLED_Update(void);             /* 将显存刷新到屏幕                */

/* 显示字符/字符串 */
void OLED_ShowChar(unsigned char Line, unsigned char Column, char Char);
void OLED_ShowString(unsigned char Line, unsigned char Column, char *String);

// 显示数字 (暂未使用, 已注释)
//void OLED_ShowNum(unsigned char Line, unsigned char Column,
//                  unsigned long Number, unsigned char Length);
//void OLED_ShowSignedNum(unsigned char Line, unsigned char Column,
//                        long Number, unsigned char Length);
//void OLED_ShowHexNum(unsigned char Line, unsigned char Column,
//                     unsigned long Number, unsigned char Length);
//void OLED_ShowBinNum(unsigned char Line, unsigned char Column,
//                     unsigned long Number, unsigned char Length);
//
// 绘图 (暂未使用, 已注释)
//void OLED_DrawPoint(unsigned char X, unsigned char Y);
//void OLED_ClearPoint(unsigned char X, unsigned char Y);
//unsigned char OLED_GetPoint(unsigned char X, unsigned char Y);
//void OLED_DrawLine(unsigned char X0, unsigned char Y0,
//                   unsigned char X1, unsigned char Y1);
//void OLED_DrawRectangle(unsigned char X, unsigned char Y,
//                        unsigned char Width, unsigned char Height,
//                        unsigned char IsFilled);
//void OLED_DrawCircle(unsigned char X, unsigned char Y,
//                     unsigned char Radius, unsigned char IsFilled);
//
// 汉字 & 图片 (暂未使用, 已注释)
//void OLED_ShowChinese(unsigned char Line, unsigned char Column,
//                      const unsigned char code *Font,
//                      unsigned char Index);
//void OLED_ShowImage(unsigned char X, unsigned char Y,
//                    unsigned char Width, unsigned char Height,
//                    const unsigned char code *Image);
//
// 其他 (暂未使用, 已注释)
//void OLED_DisplayOn(void);
//void OLED_DisplayOff(void);
void OLED_SetCursor(unsigned char Page, unsigned char X);

#endif /* __OLED_H__ */
