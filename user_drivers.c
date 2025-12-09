#include "user_drivers.h"
#include <xc.h>
#include <stdio.h>
#include <p24FJ128GA010.h> 

// Implementação das funções de LED
void LED_Status_Baixo(int state) {
    // Assumindo LED_Baixo no pino RB13
    LATBbits.LATB13 = (state == ON) ? 1 : 0;
}

void LED_Status_OK(int state) {
    // Assumindo LED_OK no pino RB14
    LATBbits.LATB14 = (state == ON) ? 1 : 0;
}

void LED_Status_Alto(int state) {
    // Assumindo LED_Alto no pino RB15
    LATBbits.LATB15 = (state == ON) ? 1 : 0;
}

// Implementação das funções PWM
void Set_PWM_DutyCycle(uint16_t duty_cycle) {
    // O registo OC1RS controla o duty cycle no modo PWM.
    // O valor deve estar entre 0 e o valor de PR2 (Período do Timer2)
    OC1RS = duty_cycle;
}

// Implementação das funções UART
void UART_SendChar(char c) {
    // Espera até que o buffer de transmissão não esteja cheio
    while (U1STAbits.UTXBF); 
    
    // Escreve o caractere no registo de transmissão
    U1TXREG = c;
}

void UART_SendString(const char* str) {
    // Percorre a string até ao terminador nulo
    while (*str != '\0') {
        UART_SendChar(*str); // Envia cada caractere
        str++;
    }
}


// Funções de inicialização

/**
 * Configura os pinos dos LEDs (RB13, RB14, RB15) como saídas digitais.
 */
void Init_DigitalOutputs(void) {
    // O PIC24 pode ter pinos analógicos por defeito.
    // Desligar o modo analógico para os pinos usados (se aplicável).
    // Para RB13, RB14, RB15 (pinos 24, 25, 26) eles são AN11, AN10, AN9.
    AD1PCFGbits.PCFG9 = 1;  // RB15/AN9 como digital
    AD1PCFGbits.PCFG10 = 1; // RB14/AN10 como digital
    AD1PCFGbits.PCFG11 = 1; // RB13/AN11 como digital
    
    // Configura os pinos como SAÍDA (0 = Output)
    TRISBbits.TRISB13 = 0;
    TRISBbits.TRISB14 = 0;
    TRISBbits.TRISB15 = 0;

    // Começa com todos os LEDs desligados
    LED_Status_Baixo(OFF);
    LED_Status_OK(OFF);
    LED_Status_Alto(OFF);
}

/**
 * Configura o Módulo Output Compare 1 (OC1) para modo PWM.
 * Usa o Timer2 para a base de tempo (período).
 * No PIC24FJ128GA010, OC1 está FIXO no pino RD0.
 * Período do PWM é 1000 (para PUMP_SPEED_MAX = 1000)
 */
void Init_PWM_OC1(void) {
    // 1. Configurar o PINO (RD0 é o pino fixo do OC1)
    TRISDbits.TRISD0 = 0; // Configura RD0 como saída 

    // 2. Garante OC1 desligado antes de mexer
    OC1CONbits.OCM = 0b000;  // Desliga o módulo OC
    OC1R = 0;               // Duty cycle inicial (Bomba desligada)
    OC1RS = 0;              // Registo do duty cycle (escrita)

    // 3. Configurar o TIMER 2 (Base de tempo do PWM)
    T2CONbits.TON = 0;     // Desliga o Timer
    T2CONbits.TCS = 0;     // Fonte de clock interna (FCY)
    T2CONbits.TGATE = 0;   // Modo Gated Timer desligado
    T2CONbits.TCKPS = 0b00; // Prescaler 1:1
    TMR2 = 0x00;           // Limpa o registo do timer
    
    // Define o período do PWM. Corresponde ao 'PUMP_SPEED_MAX'
    // Se PUMP_SPEED_MAX = 1000, PR2 = 1000.
    PR2 = 1000; 

    // 4. Ligar o Timer 2
    T2CONbits.TON = 1;


    // 5. Configurar o Módulo OC1 em modo PWM
    OC1CONbits.OCTSEL = 0;  // Usa o Timer 2 como fonte
    OC1CONbits.OCM = 0b110; // Modo PWM, falha desabilitada
    
}

/**
 * Configura o Módulo UART1.
 * No PIC24FJ128GA010, os pinos são FIXOS:
 * - U1TX está no pino RF3
 * - U1RX está no pino RF2
 */
void Init_UART1(long baud_rate) {
    // 1. Configurar os PINOS (fixos neste MCU)
    TRISFbits.TRISF3 = 0; // RF3 (U1TX) como Saída
    TRISFbits.TRISF2 = 1; // RF2 (U1RX) como Entrada

    // 2. Calcular e definir o Baud Rate (usando FCY)
    // Fórmula: BRG = (FCY / (16 * BaudRate)) - 1  (para BRGH=0)
    U1BRG = (FCY / (16UL * baud_rate)) - 1;

    // 3. Configurar o Módulo UART
    U1MODEbits.UARTEN = 0; // Desliga a UART
    
    U1MODEbits.BRGH = 0;   // Modo Baud Rate standard (16x)
    U1MODEbits.PDSEL = 0;  // 8-bit data, no parity
    U1MODEbits.STSEL = 0;  // 1 stop bit
    
    // 4. Configurar Registos de Status e Controlo
    U1STAbits.UTXISEL0 = 0; // Interrupção TX quando o char é transferido
    U1STAbits.UTXISEL1 = 0;
    U1STAbits.URXISEL = 0;  // Interrupção RX quando 1 char é recebido
    
    // 5. Ligar a UART e os módulos de TX/RX
    U1MODEbits.UARTEN = 1; // Liga a UART
    U1STAbits.UTXEN = 1;   // Liga a Transmissão
    // (O RX é ligado por U1MODEbits.UARTEN = 1)
}

/**
 * Configura o módulo ADC1 para ler o nível do reservatório.
 * Assumimos que o sensor está ligado ao canal AN2 (pino RB2).
 */
void Init_ADC1(void) {
    AD1CON1bits.ADON = 0;      // Garante que o ADC está desligado durante a configuração

    // Configura o pino RB2 como entrada analógica
    AD1PCFGbits.PCFG2 = 0;     // RB2 / AN2 em modo analógico
    TRISBbits.TRISB2 = 1;      // RB2 como entrada

    // Reset dos registradores principais
    AD1CON1 = 0;
    AD1CON2 = 0;
    AD1CON3 = 0;
    AD1CHS  = 0;

    AD1CON1bits.FORM = 0;      // Resultado em inteiro
    AD1CON1bits.SSRC = 0b111;  // Conversão automática ao final da amostragem
    AD1CON1bits.ASAM = 0;      // Amostragem manual via software

    AD1CON2bits.VCFG = 0;      // Referências AVdd/AVss
    AD1CON2bits.CSCNA = 0;     // Sem scan automático
    AD1CON2bits.SMPI = 0;      // Interrupção a cada amostra (não usamos interrupção)
    AD1CON2bits.BUFM = 0;      // Buffer único

    AD1CON3bits.ADRC = 0;      // Clock derivado de FCY
    AD1CON3bits.SAMC = 16;     // Tempo de amostragem (aprox. 16 * TAD)
    AD1CON3bits.ADCS = 2;      // Define TAD (>= 75 ns). Ajustado para FCY = 16 MHz

    AD1CHSbits.CH0SA = 2;      // Seleciona AN2 como entrada positiva
    AD1CHSbits.CH0NA = 0;      // Usa Vref- como entrada negativa

    AD1CON1bits.ADON = 1;      // Liga o ADC
}

/**
 * Executa uma conversão única no ADC1 e devolve o valor de 0-1023.
 */
uint16_t ADC1_ReadLevel(void) {
    AD1CON1bits.SAMP = 1;              // Inicia amostragem
    for (volatile uint16_t i = 0; i < 600; i++) {
        __builtin_nop();               // Pequena espera para estabilizar a amostragem
    }
    AD1CON1bits.SAMP = 0;              // Termina amostragem e inicia conversão

    while (AD1CON1bits.DONE == 0) {
        // Aguarda a conclusão da conversão
    }

    uint16_t uiResult = ADC1BUF0;      // Lê o resultado
    AD1CON1bits.DONE = 0;              // Limpa a flag DONE para a próxima leitura

    return uiResult;
}

/**
 * Configura a interrupção externa INT0 para atuar como botão de emergência.
 * Entrada estimada no pino RF6 (INT0 padrão).
 */
void Init_EmergencyInterrupt(void) {
    TRISFbits.TRISF6 = 1;      // RF6 como entrada

    INTCON2bits.INT0EP = 1;    // Dispara na borda de descida (botão pressionado -> nível baixo)
    IFS0bits.INT0IF = 0;       // Limpa flag pendente
    IEC0bits.INT0IE = 1;       // Habilita a interrupção
}