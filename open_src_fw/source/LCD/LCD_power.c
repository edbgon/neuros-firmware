/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides LCD power management function.
///
/// <B>REVISION</B>
/// @li 09/26/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "lcd.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(LCD_power, ".lcd_code")
///
/// Function serves as the LCD task handle.
/// 
/// @param power
///			LCD power state, ON or OFF.
/// @param contrast
///			LCD power up contrast value.
///
void LCD_power( LCD_ONOFF power, unsigned int contrast )
{	
	unsigned short 	temp;
	unsigned short 	counter;
	st_RECT			rect;
	
	LCD_NOTOVLPED();
		
	if ( power == LCD_POWER_ON ) {
		
		// Read to clear port.
		temp = RS_CTRL;
		asm(" nop");

		/** user application setup begin **/
		LCD_ACCESS = LCD_CMD__SETPD_DUTY_RATIO;
		
		LCD_ACCESS = 0x80;
		
		LCD_ACCESS = LCD_CMD__ADC|ADC_REVERSE_DSP;
		
		LCD_ACCESS = LCD_CMD__SHL|SHL_NORMAL;
		
		
		LCD_ACCESS = LCD_CMD__COM0;
		
		LCD_ACCESS = 0; 

		/** user LCD power setup begin **/
		LCD_ACCESS = LCD_CMD__OSCILLATOR;

		LCD_ACCESS = LCD_CMD__DC_DC|DC_DC_4;

		LCD_ACCESS = LCD_CMD__REGULATOR_RESISTOR|6;

		LCD_ACCESS = LCD_CMD__VOLUME_REGISTER;
		LCD_ACCESS = contrast + LCD_CONTRAST_OFFSET;
		
		LCD_ACCESS = LCD_CMD__BIAS|BIAS_9;
		

		LCD_ACCESS = LCD_CMD__FRC_PWM_MODE | FRC_4 | PWM_9;

		// White mode
		LCD_ACCESS = LCD_CMD__GRAYSCALE_MODE|GRAY_SCALE_MODE_0;
		LCD_ACCESS = 0x00;

		LCD_ACCESS = LCD_CMD__GRAYSCALE_MODE|GRAY_SCALE_MODE_1;
		LCD_ACCESS = 0x00;

		LCD_ACCESS = LCD_CMD__GRAYSCALE_MODE|GRAY_SCALE_MODE_2;
		LCD_ACCESS = 0x33;
		//LCD_ACCESS = 0x00;

		LCD_ACCESS = LCD_CMD__GRAYSCALE_MODE|GRAY_SCALE_MODE_3;
		LCD_ACCESS = 0x33;
		//LCD_ACCESS = 0x00;

		LCD_ACCESS = LCD_CMD__GRAYSCALE_MODE|GRAY_SCALE_MODE_4;
		LCD_ACCESS = 0x66;
		//LCD_ACCESS = 0x00;

		LCD_ACCESS = LCD_CMD__GRAYSCALE_MODE|GRAY_SCALE_MODE_5;
		LCD_ACCESS = 0x66;
		//LCD_ACCESS = 0x00;

		LCD_ACCESS = LCD_CMD__GRAYSCALE_MODE|GRAY_SCALE_MODE_6;
		LCD_ACCESS = 0x99;

		LCD_ACCESS = LCD_CMD__GRAYSCALE_MODE|GRAY_SCALE_MODE_7;
		LCD_ACCESS = 0x99;
		
			
		LCD_ACCESS = LCD_CMD__POWER_CONTROL|POWER_CONTROL_ALL_ON;
		asm( " nop");
		
		// end of LCD power on setup.		

		// wait for the initialization done
		counter = 0;
		
		do
		{		
			temp = LCD_ACCESS;			
			counter++;			
		}while( (temp & 0x80) && (counter != 0x7FFF) );
		
		/* Refresh the cleared display buffer. */
		GEN_zeroOut((UINT16*)LCD_mbuf, LCD_MIRROR_BUF_SZ);
		rect.ul.x = rect.ul.y = 0;
		rect.br.x = LCD_XMAX;
		rect.br.y = LCD_YMAX;
		LCD_refresh(&rect);
		
		LCD_ACCESS = LCD_CMD__DISPLAY | DISPLAY_ON;		
		LCD_ACCESS = LCD_CMD__ENTIRE_DISPLAY | ENTIRE_DISPLAY_OFF;
	}
	
	else if( power == LCD_POWER_OFF)
	{ 
		temp = RS_CTRL;		
		LCD_ACCESS = LCD_CMD__ENTIRE_DISPLAY | ENTIRE_DISPLAY_OFF;		
		LCD_ACCESS = LCD_CMD__DISPLAY | DISPLAY_OFF;		
		asm(" nop");
		
		LCD_ACCESS = LCD_CMD__RESET;
		asm(" nop");
		
		LCD_ACCESS = LCD_CMD__POWER_CONTROL|POWER_CONTROL_ALL_OFF;		
		asm(" nop");
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
