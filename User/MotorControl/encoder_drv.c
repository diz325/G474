/**
  ******************************************************************************
  * 文件名程: 
  * 作    者: 浩然
  * 版    本: V1.0
  * 编写日期: 
  * 功    能: 
  ******************************************************************************
  */
/* 包含头文件 ----------------------------------------------------------------*/

#include "encoder_drv.h"                           

/**
  * 函数功能:电角度发生器
  * 输入参数:
  * 返回参数:
  * 说    明:根据设定的电角速度速度生成电角度 
  */
void Electrical_Angle_Generator(ENCODER_STRUCT *p)
{	
  p->ElectricalValSet += (0.00005f * p->ElectricalSpdSet * 0.01666f * p->EncoderValMax);//根据设定速度 计算电角度值
	if(p->ElectricalValSet >= p->EncoderValMax)                                           //越过编码器边界点
	{
		p->ElectricalValSet = p->ElectricalValSet - p->EncoderValMax;			
	}
	
	if(p->ElectricalValSet < 0)                                                           //越过编码器边界点
	{
		p->ElectricalValSet = p->ElectricalValSet + p->EncoderValMax;			
	}	
}

/**
  * 函数功能:计算外部编码器数据
  * 输入参数:
  * 返回参数:
  * 说    明: 
  */
//u16 SPI_ReadTLE5012B(void)
//{
//    u16 data;
//    u8 rx[2] = {0};
//    u8 tx[2] = {0x80, 0x00};
//    HAL_StatusTypeDef status;

//    /* PB9??,????? */
//    HAL_GPIO_WritePin(ENCODER_CS_GPIO_Port,ENCODER_CS_Pin,GPIO_PIN_RESET);

//    status = HAL_SPI_TransmitReceive(
//        &hspi1,
//        tx,
//        rx,
//        2,
//        10
//    );

//    /* PB9??,?????? */
//    HAL_GPIO_WritePin(ENCODER_CS_GPIO_Port,ENCODER_CS_Pin,GPIO_PIN_SET);

//    if (status != HAL_OK)
//    {
//        return 0;
//    }

//    data = ((u16)rx[0] << 8) | rx[1];
//    data >>= 3;

//    return data;
//}

static HAL_StatusTypeDef TLE5012B_Transfer16(u16 tx_data, u16 *rx_data)
{
    u8 tx[2];
    u8 rx[2];
    HAL_StatusTypeDef status;

    tx[0] = (u8)(tx_data >> 8);
    tx[1] = (u8)(tx_data & 0x00FF);

    rx[0] = 0;
    rx[1] = 0;

    status = HAL_SPI_TransmitReceive(&hspi1, tx, rx, 2, 10);

    if (status == HAL_OK)
    {
        *rx_data = ((u16)rx[0] << 8) | rx[1];
    }

    return status;
}

u16 SPI_ReadTLE5012B(void)
{
    static u16 last_angle = 0;
    u16 rx_word = 0;
    u16 raw_angle = 0;
    HAL_StatusTypeDef status;

    HAL_GPIO_WritePin(ENCODER_CS_GPIO_Port, ENCODER_CS_Pin, GPIO_PIN_RESET);

    status = TLE5012B_Transfer16(0x8021, &rx_word);

    if (status == HAL_OK)
    {
        status = TLE5012B_Transfer16(0xFFFF, &rx_word);
    }

    HAL_GPIO_WritePin(ENCODER_CS_GPIO_Port, ENCODER_CS_Pin, GPIO_PIN_SET);

    if (status != HAL_OK)
    {
        return last_angle;
    }

    raw_angle = rx_word & 0x7FFF;
    last_angle = raw_angle >> 3;

    return last_angle;
}


void Calculate_Encoder_Data(ENCODER_STRUCT *p)
{
	if(p->Dir == 1)                                                         //判断编码器方向  
	{
		p->EncoderVal = p->EncoderValMax - p->EncoderVal;			                //方向取反
	}
	
/**********************************计算电角度********************************/	
	
	p->ElectricalVal = ((p->EncoderVal - p->CalibOffset) * p->PolePairs) % p->EncoderValMax; 
	
	if(p->ElectricalVal < 0)                                                //处理校准可能带来的负值
	{
		p->ElectricalVal = p->ElectricalVal + p->EncoderValMax;			          //计算电角度
	}
}



