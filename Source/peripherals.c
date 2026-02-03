#include "peripherals.h"

#define RESOLUTION 32*4		// TODO: Determine the number of pulses per revolution

int16_t encoder;			// Global variable, can be used for debugging purposes

/* Enable both half-bridges to drive the motor */
void Peripheral_GPIO_EnableMotor(void)
{
	GPIOA->BSRR = (1U << 5) | (1U << 6);	//Enable PA5
	//GPIOA->BSRR = (1U << 6); //Enable PA6
	return;
}

/* Disable both half-bridges to stop the motor */
void Peripheral_GPIO_DisableMotor(void)
{
	GPIOA->BSRR = (1U << (5+16)) |(1U << (6+16));	//Disable PA5
	//GPIOA->BSRR = (1U << (6+16)); //Disable PA6
	return;
}

/* Drive the motor in both directions */
void Peripheral_PWM_ActuateMotor(int32_t vel)
{
	static uint16_t duty_cycle = 0;
	static uint32_t vel_abs = 0;
	
	if(vel == 0){
		Peripheral_GPIO_DisableMotor();
		TIM3->CCR1 = 0;
		TIM3->CCR2 = 0;
	}else{
		Peripheral_GPIO_EnableMotor();
		
		if(vel < 0){
			vel_abs = (uint32_t)(-vel);//get absolute speed
			//duty cycle = vel_abs * max_duty / max_vel --> vel_abs * 2^16 / 2^32 --> vel_abs / 2^14
			duty_cycle = (uint16_t)(vel_abs >> 14); //shifting by 14 is same as dividing by 2^14
			if (duty_cycle > TIM3->ARR) duty_cycle = (uint16_t) TIM3->ARR; 
			
			TIM3->CCR1 = 0;
			TIM3->CCR2 = duty_cycle;
		}else{
			vel_abs = (uint32_t)vel;
			//duty cycle = vel_abs * max_duty / max_vel --> vel_abs * 2^16 / 2^32 --> vel_abs / 2^14
			duty_cycle = (uint16_t)(vel_abs >> 14); //shifting by 14 is same as dividing by 2^14
			if (duty_cycle > TIM3->ARR) duty_cycle = (uint16_t)TIM3->ARR; 
			
			TIM3->CCR1 = duty_cycle;
			TIM3->CCR2 = 0;
		}
	}	
	return;
}

/* Read the encoder value and calculate the current velocity in RPM */
int32_t Peripheral_Encoder_CalculateVelocity(uint32_t ms)
{
	static int32_t motorspeed_Dir = 0;//motorspeed in rpm with direction (signed)
	
	static uint32_t time_now = 0;
	static uint32_t time_previous = 0;
	static uint32_t time_delta = 0; //time elapsed between measurements
	
	static uint16_t counter_now = 0;
	static uint16_t counter_previous = 0;
	static int16_t counter_delta = 0; //counter difference between measurements

	counter_now = (uint16_t)TIM1->CNT; //register base 0x4001 2C00 register offset 0x24
	counter_delta = (int16_t)(counter_now - counter_previous);
	counter_previous = counter_now;
	
	time_now = ms;
	time_delta = time_now-time_previous;
	time_previous = time_now;
	
	motorspeed_Dir = ((int32_t)counter_delta*60000)/((int32_t)time_delta*RESOLUTION); //time divided by 60000 to get minutes and counts divided by 128 is revolutions
	
	if(time_delta == 0){
		return 0;
	}else{
		return motorspeed_Dir;
	}
}
