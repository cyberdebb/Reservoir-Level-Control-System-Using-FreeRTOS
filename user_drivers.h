#ifndef USER_DRIVERS_H
#define USER_DRIVERS_H

#include <stdint.h> // Cabeçalho para uint16_t

// Definições de estado para os LEDs
#define ON 1
#define OFF 0

// Definições do clock
#define FCY 16000000UL 

// Funções de LED (DIO)
void LED_Status_Baixo(int state);
void LED_Status_OK(int state);
void LED_Status_Alto(int state);

// Função do PWM (Output Compare)
void Set_PWM_DutyCycle(uint16_t duty_cycle);

// Funções da UART
void UART_SendString(const char* str);
void UART_SendChar(char c);

// Funções de Inicialização
void Init_DigitalOutputs(void);
void Init_PWM_OC1(void);
void Init_UART1(long baud_rate);
void Init_ADC1(void);
void Init_EmergencyInterrupt(void);

// Funções auxiliares de periféricos
uint16_t ADC1_ReadLevel(void);

#endif // USER_DRIVERS_H