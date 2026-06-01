/******************************************************************************
 * OLED.c - SSD1306 128x64 OLED 驱动实现 (软件I2C, 显存缓冲)
 *
 * 移植自江协科技 STM32 OLED 驱动, 适配 STC8H8K64U @ 40MHz
 *
 * 显存结构: OLED_Buffer[8][128] — 8页 × 128列, 每页对应纵向8像素
 * 坐标系:   X(0~127) 水平方向, Y(0~63) 垂直方向
 ******************************************************************************/

#include "oled.h"
#include "string.h"
#include "intrins.h"

/*===========================================================================
 * 显存 — 1024字节, 放在xdata中避免占用内部RAM
 *===========================================================================*/
unsigned char xdata OLED_Buffer[8][128];

/*===========================================================================
 *                   软件 I2C 底层 (适配 40MHz)
 *===========================================================================*/

/*
 * I2C 延时 — 约 0.5us @ 40MHz
 * 实测在 40MHz 1T 模式下, 8次递减循环约 0.4~0.6us
 */
static void I2C_Delay(void)
{
    unsigned char i = 8;
    while (--i);
}

/*
 * 写 SCL / SDA 并保持电平稳定
 */
static void OLED_W_SCL(unsigned char val) { OLED_SCL = val; I2C_Delay(); }
static void OLED_W_SDA(unsigned char val) { OLED_SDA = val; I2C_Delay(); }

/*
 * I2C 起始信号: SCL高时 SDA↓
 */
static void I2C_Start(void)
{
    OLED_W_SDA(1);
    OLED_W_SCL(1);
    OLED_W_SDA(0);
    OLED_W_SCL(0);
}

/*
 * I2C 停止信号: SCL高时 SDA↑
 */
static void I2C_Stop(void)
{
    OLED_W_SDA(0);
    OLED_W_SCL(1);
    OLED_W_SDA(1);
}

/*
 * I2C 发送一个字节 (MSB first)
 * SSD1306 不产生 ACK, 因此跳过第9个时钟的应答检测
 */
static void I2C_SendByte(unsigned char dat)
{
    unsigned char i;
    for (i = 0; i < 8; i++)
    {
        OLED_W_SDA((dat & 0x80) >> 7);   /* 取最高位输出到 SDA */
        dat <<= 1;
        OLED_W_SCL(1);
        OLED_W_SCL(0);
    }
    /* 第9个时钟: 释放总线但不检测 ACK (SSD1306 部分批次无 ACK) */
    OLED_W_SDA(1);
    OLED_W_SCL(1);
    OLED_W_SCL(0);
}

/*===========================================================================
 *                   OLED 通信层
 *===========================================================================*/

/*
 * 发送命令字节: 控制字节 = 0x00
 */
void OLED_WriteCommand(unsigned char cmd)
{
    I2C_Start();
    I2C_SendByte(OLED_ADDR);
    I2C_SendByte(0x00);      /* Co=0, D/C#=0 → 后续为命令 */
    I2C_SendByte(cmd);
    I2C_Stop();
}

/*
 * 批量发送数据字节: 控制字节 = 0x40
 */
static void OLED_WriteData(unsigned char *dat, unsigned char len)
{
    unsigned char i;
    I2C_Start();
    I2C_SendByte(OLED_ADDR);
    I2C_SendByte(0x40);      /* Co=0, D/C#=1 → 后续为数据 */
    for (i = 0; i < len; i++)
    {
        I2C_SendByte(dat[i]);
    }
    I2C_Stop();
}

/*
 * 设置光标位置 (页地址 + 列地址)
 */
void OLED_SetCursor(unsigned char page, unsigned char col)
{
    OLED_WriteCommand(0xB0 | (page & 0x07));        /* 页地址 0~7       */
    OLED_WriteCommand(0x10 | ((col & 0xF0) >> 4));   /* 列地址高4位       */
    OLED_WriteCommand(0x00 | (col & 0x0F));          /* 列地址低4位       */
}

/*===========================================================================
 *                   OLED 初始化
 *===========================================================================*/

void OLED_Init(void)
{
    unsigned int i, j;

    /* 等待电源稳定 */
    for (i = 0; i < 2000; i++)
        for (j = 0; j < 100; j++);

    /* 配置 SCL(P2.5) / SDA(P2.4) 为推挽输出 (仅一个从机, 无总线冲突) */
    P2M1 &= ~0x30;
    P2M0 |=  0x30;

    /* 释放 I2C 总线 */
    OLED_W_SCL(1);
    OLED_W_SDA(1);

    /* ---- SSD1306 初始化命令序列 (江协科技推荐配置) ---- */
    OLED_WriteCommand(0xAE); /* Display Off                             */

    OLED_WriteCommand(0xD5); /* Set Display Clock Divide Ratio/Osc Freq */
    OLED_WriteCommand(0x80); /* Default: DCLK = fosc, divider = 1       */

    OLED_WriteCommand(0xA8); /* Set Multiplex Ratio                     */
    OLED_WriteCommand(0x3F); /* 64 lines (0~63)                         */

    OLED_WriteCommand(0xD3); /* Set Display Offset                      */
    OLED_WriteCommand(0x00); /* Offset = 0                              */

    OLED_WriteCommand(0x40); /* Set Display Start Line = 0              */

    OLED_WriteCommand(0xA1); /* Segment Re-map: column 127 = SEG0       */

    OLED_WriteCommand(0xC8); /* COM Output Scan: remapped, C63 → C0     */

    OLED_WriteCommand(0xDA); /* Set COM Pins Hardware Configuration     */
    OLED_WriteCommand(0x12); /* Alternative pin config, disable LR remap*/

    OLED_WriteCommand(0x81); /* Set Contrast Control                    */
    OLED_WriteCommand(0xCF); /* External VCC contrast                   */

    OLED_WriteCommand(0xD9); /* Set Pre-charge Period                   */
    OLED_WriteCommand(0xF1); /* Phase1=1 DCLK, Phase2=15 DCLKs         */

    OLED_WriteCommand(0xDB); /* Set VCOMH Deselect Level                */
    OLED_WriteCommand(0x30); /* ~0.83 x VCC                             */

    OLED_WriteCommand(0xA4); /* Entire Display ON → follow GDDRAM       */

    OLED_WriteCommand(0xA6); /* Normal Display (non-inverted)           */

    OLED_WriteCommand(0x8D); /* Charge Pump Setting                     */
    OLED_WriteCommand(0x14); /* Enable charge pump (internal DC/DC)     */

    OLED_WriteCommand(0xAF); /* Display ON                              */

    OLED_Clear();
    OLED_Update();
}

/*===========================================================================
 *                   显存管理
 *===========================================================================*/

void OLED_Clear(void)
{
    unsigned char i, j;
    for (i = 0; i < 8; i++)
        for (j = 0; j < 128; j++)
            OLED_Buffer[i][j] = 0x00;
}

void OLED_Update(void)
{
    unsigned char page;
    for (page = 0; page < 8; page++)
    {
        OLED_SetCursor(page, 0);
        OLED_WriteData(OLED_Buffer[page], 128);
    }
}

//void OLED_DisplayOn(void)  { OLED_WriteCommand(0xAF); }
//void OLED_DisplayOff(void) { OLED_WriteCommand(0xAE); }

/*===========================================================================
 *                   6x8 ASCII 字库 (95 字符, ' ' ~ '~')
 *                   每字符 6 字节, 纵向 8 像素取模
 *                   共 570 字节, 存放在 CODE 区
 *===========================================================================*/
const unsigned char code F6x8[][6] = {
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }, /* sp */
    { 0x00, 0x00, 0x00, 0x2f, 0x00, 0x00 }, /* !   */
    { 0x00, 0x00, 0x07, 0x00, 0x07, 0x00 }, /* "   */
    { 0x00, 0x14, 0x7f, 0x14, 0x7f, 0x14 }, /* #   */
    { 0x00, 0x24, 0x2a, 0x7f, 0x2a, 0x12 }, /* $   */
    { 0x00, 0x23, 0x13, 0x08, 0x64, 0x62 }, /* %   */
    { 0x00, 0x36, 0x49, 0x55, 0x22, 0x50 }, /* &   */
    { 0x00, 0x00, 0x05, 0x03, 0x00, 0x00 }, /* '   */
    { 0x00, 0x00, 0x1c, 0x22, 0x41, 0x00 }, /* (   */
    { 0x00, 0x00, 0x41, 0x22, 0x1c, 0x00 }, /* )   */
    { 0x00, 0x14, 0x08, 0x3E, 0x08, 0x14 }, /* *   */
    { 0x00, 0x08, 0x08, 0x3E, 0x08, 0x08 }, /* +   */
    { 0x00, 0x00, 0x50, 0x30, 0x00, 0x00 }, /* ,   */
    { 0x00, 0x08, 0x08, 0x08, 0x08, 0x08 }, /* -   */
    { 0x00, 0x00, 0x60, 0x60, 0x00, 0x00 }, /* .   */
    { 0x00, 0x20, 0x10, 0x08, 0x04, 0x02 }, /* /   */
    { 0x00, 0x3E, 0x51, 0x49, 0x45, 0x3E }, /* 0   */
    { 0x00, 0x00, 0x42, 0x7F, 0x40, 0x00 }, /* 1   */
    { 0x00, 0x42, 0x61, 0x51, 0x49, 0x46 }, /* 2   */
    { 0x00, 0x21, 0x41, 0x45, 0x4B, 0x31 }, /* 3   */
    { 0x00, 0x18, 0x14, 0x12, 0x7F, 0x10 }, /* 4   */
    { 0x00, 0x27, 0x45, 0x45, 0x45, 0x39 }, /* 5   */
    { 0x00, 0x3C, 0x4A, 0x49, 0x49, 0x30 }, /* 6   */
    { 0x00, 0x01, 0x71, 0x09, 0x05, 0x03 }, /* 7   */
    { 0x00, 0x36, 0x49, 0x49, 0x49, 0x36 }, /* 8   */
    { 0x00, 0x06, 0x49, 0x49, 0x29, 0x1E }, /* 9   */
    { 0x00, 0x00, 0x36, 0x36, 0x00, 0x00 }, /* :   */
    { 0x00, 0x00, 0x56, 0x36, 0x00, 0x00 }, /* ;   */
    { 0x00, 0x08, 0x14, 0x22, 0x41, 0x00 }, /* <   */
    { 0x00, 0x14, 0x14, 0x14, 0x14, 0x14 }, /* =   */
    { 0x00, 0x00, 0x41, 0x22, 0x14, 0x08 }, /* >   */
    { 0x00, 0x02, 0x01, 0x51, 0x09, 0x06 }, /* ?   */
    { 0x00, 0x32, 0x49, 0x59, 0x51, 0x3E }, /* @   */
    { 0x00, 0x7E, 0x11, 0x11, 0x11, 0x7E }, /* A   */
    { 0x00, 0x7F, 0x49, 0x49, 0x49, 0x36 }, /* B   */
    { 0x00, 0x3E, 0x41, 0x41, 0x41, 0x22 }, /* C   */
    { 0x00, 0x7F, 0x41, 0x41, 0x22, 0x1C }, /* D   */
    { 0x00, 0x7F, 0x49, 0x49, 0x49, 0x41 }, /* E   */
    { 0x00, 0x7F, 0x09, 0x09, 0x09, 0x01 }, /* F   */
    { 0x00, 0x3E, 0x41, 0x49, 0x49, 0x7A }, /* G   */
    { 0x00, 0x7F, 0x08, 0x08, 0x08, 0x7F }, /* H   */
    { 0x00, 0x00, 0x41, 0x7F, 0x41, 0x00 }, /* I   */
    { 0x00, 0x20, 0x40, 0x41, 0x3F, 0x01 }, /* J   */
    { 0x00, 0x7F, 0x08, 0x14, 0x22, 0x41 }, /* K   */
    { 0x00, 0x7F, 0x40, 0x40, 0x40, 0x40 }, /* L   */
    { 0x00, 0x7F, 0x02, 0x0C, 0x02, 0x7F }, /* M   */
    { 0x00, 0x7F, 0x04, 0x08, 0x10, 0x7F }, /* N   */
    { 0x00, 0x3E, 0x41, 0x41, 0x41, 0x3E }, /* O   */
    { 0x00, 0x7F, 0x09, 0x09, 0x09, 0x06 }, /* P   */
    { 0x00, 0x3E, 0x41, 0x51, 0x21, 0x5E }, /* Q   */
    { 0x00, 0x7F, 0x09, 0x19, 0x29, 0x46 }, /* R   */
    { 0x00, 0x46, 0x49, 0x49, 0x49, 0x31 }, /* S   */
    { 0x00, 0x01, 0x01, 0x7F, 0x01, 0x01 }, /* T   */
    { 0x00, 0x3F, 0x40, 0x40, 0x40, 0x3F }, /* U   */
    { 0x00, 0x1F, 0x20, 0x40, 0x20, 0x1F }, /* V   */
    { 0x00, 0x3F, 0x40, 0x38, 0x40, 0x3F }, /* W   */
    { 0x00, 0x63, 0x14, 0x08, 0x14, 0x63 }, /* X   */
    { 0x00, 0x07, 0x08, 0x70, 0x08, 0x07 }, /* Y   */
    { 0x00, 0x61, 0x51, 0x49, 0x45, 0x43 }, /* Z   */
    { 0x00, 0x00, 0x7F, 0x41, 0x41, 0x00 }, /* [   */
    { 0x00, 0x02, 0x04, 0x08, 0x10, 0x20 }, /* "\"  */
    { 0x00, 0x00, 0x41, 0x41, 0x7F, 0x00 }, /* ]   */
    { 0x00, 0x04, 0x02, 0x01, 0x02, 0x04 }, /* ^   */
    { 0x00, 0x40, 0x40, 0x40, 0x40, 0x40 }, /* _   */
    { 0x00, 0x00, 0x01, 0x02, 0x04, 0x00 }, /* `   */
    { 0x00, 0x20, 0x54, 0x54, 0x54, 0x78 }, /* a   */
    { 0x00, 0x7F, 0x48, 0x44, 0x44, 0x38 }, /* b   */
    { 0x00, 0x38, 0x44, 0x44, 0x44, 0x20 }, /* c   */
    { 0x00, 0x38, 0x44, 0x44, 0x48, 0x7F }, /* d   */
    { 0x00, 0x38, 0x54, 0x54, 0x54, 0x18 }, /* e   */
    { 0x00, 0x08, 0x7E, 0x09, 0x01, 0x02 }, /* f   */
    { 0x00, 0x0C, 0x52, 0x52, 0x52, 0x3E }, /* g   */
    { 0x00, 0x7F, 0x08, 0x04, 0x04, 0x78 }, /* h   */
    { 0x00, 0x00, 0x44, 0x7D, 0x40, 0x00 }, /* i   */
    { 0x00, 0x20, 0x40, 0x44, 0x3D, 0x00 }, /* j   */
    { 0x00, 0x7F, 0x10, 0x28, 0x44, 0x00 }, /* k   */
    { 0x00, 0x00, 0x41, 0x7F, 0x40, 0x00 }, /* l   */
    { 0x00, 0x7C, 0x04, 0x18, 0x04, 0x78 }, /* m   */
    { 0x00, 0x7C, 0x08, 0x04, 0x04, 0x78 }, /* n   */
    { 0x00, 0x38, 0x44, 0x44, 0x44, 0x38 }, /* o   */
    { 0x00, 0x7C, 0x14, 0x14, 0x14, 0x08 }, /* p   */
    { 0x00, 0x08, 0x14, 0x14, 0x18, 0x7C }, /* q   */
    { 0x00, 0x7C, 0x08, 0x04, 0x04, 0x08 }, /* r   */
    { 0x00, 0x48, 0x54, 0x54, 0x54, 0x20 }, /* s   */
    { 0x00, 0x04, 0x3F, 0x44, 0x40, 0x20 }, /* t   */
    { 0x00, 0x3C, 0x40, 0x40, 0x20, 0x7C }, /* u   */
    { 0x00, 0x1C, 0x20, 0x40, 0x20, 0x1C }, /* v   */
    { 0x00, 0x3C, 0x40, 0x30, 0x40, 0x3C }, /* w   */
    { 0x00, 0x44, 0x28, 0x10, 0x28, 0x44 }, /* x   */
    { 0x00, 0x0C, 0x50, 0x50, 0x50, 0x3C }, /* y   */
    { 0x00, 0x44, 0x64, 0x54, 0x4C, 0x44 }, /* z   */
    { 0x00, 0x00, 0x08, 0x36, 0x41, 0x00 }, /* {   */
    { 0x00, 0x00, 0x00, 0x7f, 0x00, 0x00 }, /* |   */
    { 0x00, 0x00, 0x41, 0x36, 0x08, 0x00 }, /* }   */
    { 0x00, 0x08, 0x04, 0x08, 0x10, 0x08 }, /* ~   */
};

/*===========================================================================
 *                   字符 / 字符串显示
 *===========================================================================*/

/*
 * 在指定页和列显示一个 6x8 ASCII 字符
 * Line:   页号 (0~7), 每页高 8 像素
 * Column: 列号 (0~127), 字符宽 6 像素
 */
void OLED_ShowChar(unsigned char Line, unsigned char Column, char Char)
{
    unsigned char i;

    if (Column > 121) return;        /* 超出边界, 不绘制 */
    if (Line > 7) return;

    for (i = 0; i < 6; i++)
    {
        OLED_Buffer[Line][Column + i] = F6x8[(unsigned char)Char - ' '][i];
    }
}

/*
 * 显示字符串 (自动换列, 不处理 '\n')
 */
void OLED_ShowString(unsigned char Line, unsigned char Column, char *String)
{
    unsigned char col = Column;
    while (*String)
    {
        OLED_ShowChar(Line, col, *String);
        col += 6;
        if (col > 121) break;        /* 超出屏幕宽度则停止 */
        String++;
    }
}

/*
// ==========================================================================
//                    数字显示 (暂未使用, 已注释)
// ==========================================================================
//
// 显示无符号整数 (高位补空格)
//
//void OLED_ShowNum(unsigned char Line, unsigned char Column,
//                  unsigned long Number, unsigned char Length)
//{
//    unsigned char i;
//    unsigned char buf[10];
//    unsigned char digits = 0;
//
//    if (Number == 0)
//    {
//        buf[0] = 0;
//        digits = 1;
//    }
//    else
//    {
//        while (Number && digits < 10)
//        {
//            buf[digits++] = Number % 10;
//            Number /= 10;
//        }
//    }
//
//    for (i = Length; i > digits; i--)
//        OLED_ShowChar(Line, Column + (Length - i) * 6, ' ');
//
//    for (i = digits; i > 0; i--)
//        OLED_ShowChar(Line, Column + (Length - i) * 6, '0' + buf[i - 1]);
//}
//
// 显示有符号整数
//
//void OLED_ShowSignedNum(unsigned char Line, unsigned char Column,
//                        long Number, unsigned char Length)
//{
//    if (Number >= 0)
//    {
//        OLED_ShowChar(Line, Column, ' ');
//        OLED_ShowNum(Line, Column + 6, (unsigned long)Number, Length - 1);
//    }
//    else
//    {
//        OLED_ShowChar(Line, Column, '-');
//        OLED_ShowNum(Line, Column + 6, (unsigned long)(-Number), Length - 1);
//    }
//}
//
// 显示十六进制数 (高位补零)
//
//void OLED_ShowHexNum(unsigned char Line, unsigned char Column,
//                     unsigned long Number, unsigned char Length)
//{
//    unsigned char i;
//    unsigned char nibble;
//
//    for (i = 0; i < Length; i++)
//    {
//        nibble = (Number >> ((Length - 1 - i) * 4)) & 0x0F;
//        if (nibble < 10)
//            OLED_ShowChar(Line, Column + i * 6, '0' + nibble);
//        else
//            OLED_ShowChar(Line, Column + i * 6, 'A' + nibble - 10);
//    }
//}
//
// 显示二进制数 (高位补零)
//
//void OLED_ShowBinNum(unsigned char Line, unsigned char Column,
//                     unsigned long Number, unsigned char Length)
//{
//    unsigned char i;
//    for (i = 0; i < Length; i++)
//    {
//        if (Number & (1UL << (Length - 1 - i)))
//            OLED_ShowChar(Line, Column + i * 6, '1');
//        else
//            OLED_ShowChar(Line, Column + i * 6, '0');
//    }
//}
*/

/*
// ==========================================================================
//                    绘图函数 (暂未使用, 已注释)
// ==========================================================================
//
// 画点: 修改显存对应位
//
//void OLED_DrawPoint(unsigned char X, unsigned char Y)
//{
//    if (X > 127 || Y > 63) return;
//    OLED_Buffer[Y / 8][X] |= (0x01 << (Y % 8));
//}
//
// 清除点
//
//void OLED_ClearPoint(unsigned char X, unsigned char Y)
//{
//    if (X > 127 || Y > 63) return;
//    OLED_Buffer[Y / 8][X] &= ~(0x01 << (Y % 8));
//}
//
// 获取点状态: 1=亮, 0=灭
//
//unsigned char OLED_GetPoint(unsigned char X, unsigned char Y)
//{
//    if (X > 127 || Y > 63) return 0;
//    return (OLED_Buffer[Y / 8][X] >> (Y % 8)) & 0x01;
//}
//
// 直线 (Bresenham 算法)
//
//void OLED_DrawLine(unsigned char X0, unsigned char Y0,
//                   unsigned char X1, unsigned char Y1)
//{
//    int dx, dy;
//    int sx, sy;
//    int err, e2;
//
//    dx = (int)X1 - X0 >= 0 ? (int)X1 - X0 : (int)X0 - X1;
//    dy = (int)Y1 - Y0 >= 0 ? (int)Y1 - Y0 : (int)Y0 - Y1;
//    sx = X0 < X1 ? 1 : -1;
//    sy = Y0 < Y1 ? 1 : -1;
//    err = dx - dy;
//
//    while (1)
//    {
//        OLED_DrawPoint(X0, Y0);
//        if (X0 == X1 && Y0 == Y1) break;
//        e2 = err * 2;
//        if (e2 > -dy) { err -= dy; X0 = (unsigned char)(X0 + sx); }
//        if (e2 <  dx) { err += dx; Y0 = (unsigned char)(Y0 + sy); }
//    }
//}
//
// 矩形 (IsFilled=1 表示实心)
//
//void OLED_DrawRectangle(unsigned char X, unsigned char Y,
//                        unsigned char Width, unsigned char Height,
//                        unsigned char IsFilled)
//{
//    unsigned char i, j;
//
//    if (IsFilled)
//    {
//        for (i = 0; i < Height; i++)
//            for (j = 0; j < Width; j++)
//                OLED_DrawPoint(X + j, Y + i);
//    }
//    else
//    {
//        OLED_DrawLine(X, Y, X + Width - 1, Y);
//        OLED_DrawLine(X, Y + Height - 1, X + Width - 1,
//                      Y + Height - 1);
//        OLED_DrawLine(X, Y, X, Y + Height - 1);
//        OLED_DrawLine(X + Width - 1, Y,
//                      X + Width - 1, Y + Height - 1);
//    }
//}
//
// 圆 (Bresenham 中点画圆, IsFilled=1 填充)
//
//void OLED_DrawCircle(unsigned char X, unsigned char Y,
//                     unsigned char Radius, unsigned char IsFilled)
//{
//    int a, b;
//    int di;
//
//    a = 0;
//    b = Radius;
//    di = 3 - (Radius << 1);
//
//    while (a <= b)
//    {
//        if (IsFilled)
//        {
//            OLED_DrawLine(X - a, Y + b, X + a, Y + b);
//            OLED_DrawLine(X - a, Y - b, X + a, Y - b);
//            OLED_DrawLine(X - b, Y + a, X + b, Y + a);
//            OLED_DrawLine(X - b, Y - a, X + b, Y - a);
//        }
//        else
//        {
//            OLED_DrawPoint(X + a, Y + b);
//            OLED_DrawPoint(X - a, Y + b);
//            OLED_DrawPoint(X + a, Y - b);
//            OLED_DrawPoint(X - a, Y - b);
//            OLED_DrawPoint(X + b, Y + a);
//            OLED_DrawPoint(X - b, Y + a);
//            OLED_DrawPoint(X + b, Y - a);
//            OLED_DrawPoint(X - b, Y - a);
//        }
//
//        a++;
//
//        if (di < 0)
//        {
//            di += 4 * a + 6;
//        }
//        else
//        {
//            di += 10 + 4 * (a - b);
//            b--;
//        }
//    }
//}
*/

/*
// ==========================================================================
//                    汉字显示 (暂未使用, 已注释)
// ==========================================================================
//
// 显示一个 16x16 汉字
// Line/Column: 页号(0~6)和列号, 汉字占 2 页 × 16 列
// Font:      指向字模数组首地址 (CODE 区)
// Index:     汉字索引 (第几个字, 非字节偏移)
// 字模格式 (PCtoLCD2002 设置: 阴码, 逐列式, 顺向, C51格式):
//   每个汉字 32 字节, 前 16 字节 = 上半, 后 16 字节 = 下半
//
//void OLED_ShowChinese(unsigned char Line, unsigned char Column,
//                      const unsigned char code *Font,
//                      unsigned char Index)
//{
//    unsigned char i;
//    unsigned char x = Column;
//    unsigned char page1 = Line;
//    unsigned char page2 = Line + 1;
//    const unsigned char code *p = Font + (unsigned int)Index * 32;
//
//    for (i = 0; i < 16; i++)
//    {
//        if ((x + i) > 127) break;
//        OLED_Buffer[page1][x + i] = p[i];
//        OLED_Buffer[page2][x + i] = p[i + 16];
//    }
//}
*/

/*
// ==========================================================================
//                    图片显示 (暂未使用, 已注释)
// ==========================================================================
//
// 在指定位置显示位图
// X, Y:     起始像素坐标
// Width:    图片宽度 (像素)
// Height:   图片高度 (像素)
// Image:    指向图片数据的指针 (CODE 区)
// 图片数据格式: 逐列式取模, C51 格式, 每列占 (Height/8) 字节, 低位在上
// 总字节数 = Width * (Height/8)
// 取模软件设置: 阴码, 逐列式, 顺向, C51 格式
//
//void OLED_ShowImage(unsigned char X, unsigned char Y,
//                    unsigned char Width, unsigned char Height,
//                    const unsigned char code *Image)
//{
//    unsigned char i, j;
//    unsigned char pages = Height >> 3;
//
//    for (j = 0; j < pages; j++)
//    {
//        for (i = 0; i < Width; i++)
//        {
//            if (X + i > 127 || Y / 8 + j > 7) return;
//            OLED_Buffer[Y / 8 + j][X + i] =
//                Image[j * Width + i];
//        }
//    }
//}
*/
