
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

#include "global_control.h"
#include "motor_system.h"
#include "led_task.h"
#include "lcd_task.h"
#include "lcd_mid.h"
#include "key_task.h"
#include "usart_task.h"
#include "cmsis_os.h"
#include "encoder_drv.h"

extern volatile u16 LedTaskTim;
extern volatile u16 LcdTaskTim;
extern volatile u16 KeyTaskTim;
extern volatile u16 UsartTaskTim;
extern u16 SPI_ReadTLE5012B(void);
extern osSemaphoreId_t LedSemaphore;
extern osSemaphoreId_t KeySemaphore;
extern osSemaphoreId_t UsartSemaphore;
HRTIM_CompareCfgTypeDef pCompareCfg;

/**
  * 函数功能: 全局初始化
  * 输入参数:
  * 返回参数:
  * 说    明: 
  */
void Global_Init(void)
{
	HAL_Delay(100); 
	//延时等待电源稳定                                   
  LCD_Display_Logo();	//LCD显示浩盛LOGO
	Motor_System_Init();                                       //电机系统初始化

	
	HAL_ADCEx_Calibration_Start(&hadc1,ADC_SINGLE_ENDED);      //ADC校准
  HAL_Delay(10);                                             //等待ADC校准完成
	HAL_ADC_Start_DMA(&hadc1,(uint32_t *)MC.Sample.AdcBuff,3); //启动ADC开启DMA搬运

	
// 设置HRTIM1初始占空比为0 (替代TIM1)
	HAL_HRTIM_WaveformCounterStart(&hhrtim1, HRTIM_TIMERID_MASTER);
	pCompareCfg.CompareValue = 1000;  // 初始占空比
	pCompareCfg.AutoDelayedMode = HRTIM_AUTODELAYEDMODE_REGULAR;
	pCompareCfg.AutoDelayedTimeout = 0x0000;

	HAL_HRTIM_WaveformCompareConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_A, HRTIM_COMPAREUNIT_1, &pCompareCfg);
	HAL_HRTIM_WaveformCompareConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_C, HRTIM_COMPAREUNIT_1, &pCompareCfg);
	HAL_HRTIM_WaveformCompareConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_D, HRTIM_COMPAREUNIT_1, &pCompareCfg);

// 然后启动HRTIM1

	HAL_HRTIM_WaveformCounterStart_IT(&hhrtim1, HRTIM_TIMERID_TIMER_A);
	HAL_HRTIM_WaveformCounterStart_IT(&hhrtim1, HRTIM_TIMERID_TIMER_C);
	HAL_HRTIM_WaveformCounterStart_IT(&hhrtim1, HRTIM_TIMERID_TIMER_D);
	HAL_HRTIM_WaveformCounterStart_IT(&hhrtim1, HRTIM_TIMERID_TIMER_E);

	HAL_HRTIM_WaveformOutputStart(&hhrtim1, HRTIM_OUTPUT_TA1|HRTIM_OUTPUT_TA2);
	HAL_HRTIM_WaveformOutputStart(&hhrtim1, HRTIM_OUTPUT_TC1|HRTIM_OUTPUT_TC2);
	HAL_HRTIM_WaveformOutputStart(&hhrtim1, HRTIM_OUTPUT_TD1|HRTIM_OUTPUT_TD2);

	
  // 10KHz
	
 // HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET); //使能SD1
	//HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_SET); //使能SD2
	//HAL_GPIO_WritePin(GPIOA, GPIO_PIN_2, GPIO_PIN_SET); //使能SD3
	//HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_SET); //使能SD4
	

}

/**
  * 函数功能: 主循环
  * 输入参数:
  * 返回参数:
  * 说    明: 
  */
void Global_Loop(void)
{
		Lcd_Task();
}

/**
  * 函数功能: 定时器中断回调函数
  * 输入参数:
  * 返回参数:
  * 说    明: 
  */


void HAL_HRTIM_RepetitionEventCallback(HRTIM_HandleTypeDef *hhrtim, uint32_t TimerIdx)
{
	if(TimerIdx == HRTIM_TIMERINDEX_TIMER_A)                      //20KHZ
	{	
	  HAL_ADCEx_InjectedStart_IT(&hadc1);
	}
	
	if(TimerIdx == HRTIM_TIMERINDEX_TIMER_E)                      //10KHZ
	{	
		LedTaskTim++;
		LcdTaskTim++;
		KeyTaskTim++;
		UsartTaskTim++;		
		osSemaphoreRelease(LedSemaphore);
		osSemaphoreRelease(KeySemaphore);
		osSemaphoreRelease(UsartSemaphore);
	}	
}

/**
  * 函数功能: ADC注入中断回调函数
  * 输入参数:
  * 返回参数:
  * 说    明: 20KHZ频率即50US执行一次
  */
void HAL_ADCEx_InjectedConvCpltCallback(ADC_HandleTypeDef *hadc)
{		
	MC.Sample.IuRaw = ADC1->JDR1;          	   //获取相电流
	MC.Sample.IwRaw = ADC1->JDR2;              //获取相电流
	MC.Sample.BusRaw = MC.Sample.AdcBuff[0];   //获取母线电压	
//	MC.IqPid.Ref = MC.Sample.AdcBuff[1] * 0.002f;        //使用波轮电位器给电机目标电流（电流闭环模式下）
// 	MC.Speed.MechanicalSpeedSet  =  MC.Sample.AdcBuff[1];//使用波轮电位器给电机目标转速（速度闭环模式下）
//	MC.Position.MechanicalPosSet = -MC.Sample.AdcBuff[1];//使用波轮电位器给电机目标位置（位置闭环模式下）
	MC.Encoder.EncoderVal = SPI_ReadTLE5012B();         //获取编码器值		
	
 	Motor_System_Run();                        //电机系统运行
            
	pCompareCfg.CompareValue = MC.Foc.DutyCycleA;
	HAL_HRTIM_WaveformCompareConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_A, HRTIM_COMPAREUNIT_1, &pCompareCfg);

	pCompareCfg.CompareValue = MC.Foc.DutyCycleB;
	HAL_HRTIM_WaveformCompareConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_C, HRTIM_COMPAREUNIT_1, &pCompareCfg);

	pCompareCfg.CompareValue = MC.Foc.DutyCycleC;
	HAL_HRTIM_WaveformCompareConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_D, HRTIM_COMPAREUNIT_1, &pCompareCfg);
}





