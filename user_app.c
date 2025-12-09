#include <p24FJ128GA010.h>

#include "FreeRTOS.h"
#include "user_app.h"
#include "user_drivers.h"
#include "task.h"
#include <xc.h>
#include "semphr.h"
#include "queue.h"
#include <stdio.h>

#if TRABALHO == 1

// Definições do sistema
// Constantes de Limite para o ADC (0-1023)
#define LEVEL_LOW 300
#define LEVEL_HIGH 900
#define PUMP_SPEED_MAX 1000 // Valor máximo do Duty Cycle do PWM
#define PUMP_SPEED_OFF 0

// Período do Report
#define REPORT_TASK_DELAY_MS 3000 

// Handlers e Variáveis Globais
// Fila: (ADC Task) -> (Control Task)
extern QueueHandle_t xLevelQueue;

// Mutex que protege o acesso concorrente à UART
extern SemaphoreHandle_t xUARTMutex;

// Semáforo disparado pela interrupção de emergência
extern SemaphoreHandle_t xEmergencySemaphore;

// Variável de estado
static volatile uint16_t g_uiLastKnownLevel = 0;

/**
 * Tarefa vTask_ControlLogic
 * - Prioridade média
 * - Espera por dados de nível na xLevelQueue.
 * - Controla o PWM da bomba e os LEDs de status.
 * - Envia alertas via UART (usando o Mutex) se os níveis forem críticos.
 */
void vTask_ControlLogic(void *pvParameters) {
    uint16_t uiReceivedLevel;
    const TickType_t xMutexWaitTicks = pdMS_TO_TICKS(100); // Tenta pegar o mutex por 100ms

    for (;;) {
        // 1. Bloqueia indefinidamente até que um novo dado de nível chegue
        if (xQueueReceive(xLevelQueue, &uiReceivedLevel, portMAX_DELAY) == pdPASS) {
            
            // Atualiza a variável global de status para a tarefa de report
            g_uiLastKnownLevel = uiReceivedLevel;

            // 2. Lógica de Controle Principal
            if (uiReceivedLevel < LEVEL_LOW) {
                // Nível BAIXO
                Set_PWM_DutyCycle(PUMP_SPEED_MAX); 
                LED_Status_Baixo(ON);
                LED_Status_OK(OFF);
                LED_Status_Alto(OFF);

                // 3. Envia Alerta (Protegido por Mutex)
                if (xSemaphoreTake(xUARTMutex, xMutexWaitTicks) == pdTRUE) {
                    UART_SendString("\nALERTA: Nivel Baixo! Bomba ligada.\r\n");
                    xSemaphoreGive(xUARTMutex); // Libera o Mutex
                }
                
            } else if (uiReceivedLevel > LEVEL_HIGH) {
                // Nível ALTO
                Set_PWM_DutyCycle(PUMP_SPEED_OFF);
                LED_Status_Baixo(OFF);
                LED_Status_OK(OFF);
                LED_Status_Alto(ON);

                // 3. Envia Alerta (Protegido por Mutex)
                if (xSemaphoreTake(xUARTMutex, xMutexWaitTicks) == pdTRUE) {
                    UART_SendString("\nALERTA: Nivel Alto! Bomba desligada.\r\n");
                    xSemaphoreGive(xUARTMutex); // Libera o Mutex
                }
                
            } else {
                // Nível OK (Normal)
                Set_PWM_DutyCycle(PUMP_SPEED_OFF); 
                LED_Status_Baixo(OFF);
                LED_Status_OK(ON);
                LED_Status_Alto(OFF);
            }
        }
        // O loop repete, bloqueando na xQueueReceive novamente
    }
}

/**
 * Tarefa vTask_ReportStatus
 * - Prioridade baixa
 * - Executa periodicamente
 * - Pega o Mutex da UART.
 * - Envia um relatório de status (lendo g_uiLastKnownLevel).
 * - Libera o Mutex e volta a dormir.
 */
void vTask_ReportStatus(void *pvParameters) {
    TickType_t xLastWakeTime;
    const TickType_t xFrequency = pdMS_TO_TICKS(REPORT_TASK_DELAY_MS); // 3 segundos
    const TickType_t xMutexWaitTicks = pdMS_TO_TICKS(1000); // Tenta pegar o mutex por 1s
    
    // Buffer para formatar a string de status
    char cReportBuffer[80]; 

    // Inicializa xLastWakeTime com o tempo atual
    xLastWakeTime = xTaskGetTickCount();

    for (;;) {
        // 1. Espera pelo próximo ciclo (execução periódica)
        vTaskDelayUntil(&xLastWakeTime, xFrequency);

        // 2. Tenta obter o Mutex da UART (espera até 1 segundo)
        // A Tarefa A ou B podem estar a usar a UART
        if (xSemaphoreTake(xUARTMutex, xMutexWaitTicks) == pdTRUE) {
            
            // 3. Enviar o relatório
            // Formata a string de status
            sprintf(cReportBuffer, 
                    "[STATUS] Nivel Atual: %u / 1023\r\n", 
                    g_uiLastKnownLevel);

            UART_SendString("\n--- NIVEL DO RESERVATORIO ---\r\n");
            UART_SendString(cReportBuffer);
            UART_SendString("--------------\r\n");

            // 4. Libera o Mutex para outras tarefas
            xSemaphoreGive(xUARTMutex);
        }
        // Se falhar a obtenção do Mutex (timeout), a tarefa tentará novamente após os próximos 10 segundos.
    }
}

/**
 * Tarefa vTask_ReadLevel
 * - Prioridade baixa/média
 * - Faz a aquisição periódica do nível via ADC.
 * - Envia a leitura para a fila monitorada pela lógica de controle.
 */
void vTask_ReadLevel(void *pvParameters) {
    const TickType_t xSampleDelay = pdMS_TO_TICKS(500); // Atualiza o nível a cada 500 ms
    uint16_t uiLevelReading = 0;

    (void) pvParameters; // Evita aviso de parâmetro não utilizado

    for (;;) {
        uiLevelReading = ADC1_ReadLevel();

        // Bloqueia até conseguir colocar o valor na fila, garantindo que o controle veja cada leitura.
        xQueueSend(xLevelQueue, &uiLevelReading, portMAX_DELAY);

        vTaskDelay(xSampleDelay);
    }
}

/**
 * Tarefa vTask_EmergencyHandler
 * - Prioridade alta
 * - Bloqueia no semáforo acionado pela ISR de parada de emergência.
 * - Quando acionada, desliga a bomba, atualiza os LEDs e avisa via UART.
 */
void vTask_EmergencyHandler(void *pvParameters) {
    const TickType_t xMutexWaitTicks = pdMS_TO_TICKS(200);

    (void) pvParameters;

    for (;;) {
        if (xSemaphoreTake(xEmergencySemaphore, portMAX_DELAY) == pdTRUE) {
            // Desliga imediatamente a bomba e sinaliza condição crítica.
            Set_PWM_DutyCycle(PUMP_SPEED_OFF);

            /* Pisca todos os LEDs 3 vezes após emergência */
            for (int i = 0; i < 3; i++) {
                LED_Status_Baixo(ON);
                LED_Status_OK(ON);
                LED_Status_Alto(ON);
                vTaskDelay(pdMS_TO_TICKS(100));

                LED_Status_Baixo(OFF);
                LED_Status_OK(OFF);
                LED_Status_Alto(OFF);
                vTaskDelay(pdMS_TO_TICKS(100));  
            }

            // Descarta leituras antigas para evitar decisões obsoletas quando o sistema retomar.
            if (xLevelQueue != NULL) {
                xQueueReset(xLevelQueue);
            }

            if (xSemaphoreTake(xUARTMutex, xMutexWaitTicks) == pdTRUE) {
                UART_SendString("\nEMERGENCIA: Parada forcada acionada!\r\n");
                xSemaphoreGive(xUARTMutex);
            }
        }
    }
}

/**
 * ISR da interrupção externa INT0.
 * Sinaliza a tarefa de emergência via semáforo do FreeRTOS.
 */
void __attribute__((interrupt, no_auto_psv)) _INT0Interrupt(void) {
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if (xEmergencySemaphore != NULL) {
        xSemaphoreGiveFromISR(xEmergencySemaphore, &xHigherPriorityTaskWoken);
    }

    IFS0bits.INT0IF = 0; // Limpa a flag da interrupção

}

#elif EXAMPLE_1 == 1

SemaphoreHandle_t s;


void config_user_app()
{
    TRISDbits.TRISD0 = 0;
    TRISDbits.TRISD1 = 0;
    s = xSemaphoreCreateBinary();
}

void task_1()
{
    while (1) {
        LATDbits.LATD0 = ~PORTDbits.RD0;
        xSemaphoreTake(s, portMAX_DELAY);    
    }
}

void task_2()
{
    while (1) {
        LATDbits.LATD1 = ~PORTDbits.RD1;
        //vTaskDelay(10);
        xSemaphoreGive(s);
    }
}

#elif FILOSOFOS == 1

#define QTD 5

// vetor de garfos
SemaphoreHandle_t garfos[QTD];

void config_user_app()
{
    for (int i = 0; i < QTD; i++) {
        garfos[i] = xSemaphoreCreateBinary();   // Cria sem�foro
        xSemaphoreGive(garfos[i]);              // Seta em 1
    }
    
    // Configura��o de portas dos leds que ir�o representar os fil�sofos
    
}

void f_0()
{
    while (1) {
        pensar();
        comer(0);
    }
}

void f_1()
{
    
}

void f_2()
{
    
}

void f_3()
{
    
}

void f_4()
{
    
}

void pensar()
{
    vTaskDelay(50);
}

void comer(int f_id)
{
    // Garfo da esquerda
    xSemaphoreTake(garfos[f_id], portMAX_DELAY);
    // Garfo da direita
    xSemaphoreTake(garfos[(f_id+1) % QTD], portMAX_DELAY);    
}

#elif EXAMPLE_2 == 1

SemaphoreHandle_t s_contador;

void config_user_app()
{
    TRISDbits.TRISD0 = 0;
    TRISDbits.TRISD1 = 0;
    s_contador = xSemaphoreCreateCounting(5, 0);
}

void task_1()
{
    for (;;) {
        xSemaphoreTake(s_contador, portMAX_DELAY);
        LATDbits.LATD0 = ~PORTDbits.RD0;
        vTaskDelay(10);
    }
}

void task_2()
{
    while (1) {
        LATDbits.LATD1 = ~PORTDbits.RD1;
    }
}

#elif EXAMPLE_3 == 1

SemaphoreHandle_t mutex;

void config_user_app()
{
    TRISDbits.TRISD0 = 0;
    TRISDbits.TRISD1 = 0;
    mutex = xSemaphoreCreateMutex();
}

void task_1()
{
    for (;;) {
        xSemaphoreTake(mutex, portMAX_DELAY);
        LATDbits.LATD0 = ~PORTDbits.RD0;
        vTaskDelay(5);
        xSemaphoreGive(mutex);
    }
}

void task_2()
{
    while (1) {
        LATDbits.LATD1 = ~PORTDbits.RD0;
        vTaskDelay(5);        
    }
}

#elif EXAMPLE_4 == 1

QueueHandle_t fila;


void config_user_app()
{
    TRISDbits.TRISD0 = 0;
    TRISDbits.TRISD1 = 0;
    
    // Barra de leds
    TRISGbits.TRISG0 = 0;
    TRISGbits.TRISG1 = 0;
    TRISGbits.TRISG2 = 0;
    TRISGbits.TRISG3 = 0;
    TRISGbits.TRISG6 = 0;
    
    fila = xQueueCreate(5, sizeof(int));
}

void task_1()
{
    int dados[] = {1, 2, 3, 4, 5}, index = 0;
    
    for (;;) {
        LATDbits.LATD0 = ~PORTDbits.RD0;
        xQueueSend(fila, &dados[index], portMAX_DELAY);
        vTaskDelay(5);
        index = (index + 1) % 5;
    }
}

void task_2()
{
    int dado;
    
    while (1) {
        LATDbits.LATD1 = ~PORTDbits.RD0;
        xQueueReceive(fila, &dado, portMAX_DELAY);
        
        switch (dado) {
            
            case 1: LATGbits.LATG0 = ~PORTGbits.RG0;
                    break;
                    
            case 2: LATGbits.LATG1 = ~PORTGbits.RG1;
                    break;
                    
            case 3: LATGbits.LATG2 = ~PORTGbits.RG2;
                    break;
                    
            case 4: LATGbits.LATG3 = ~PORTGbits.RG3;
                    break;
                    
            case 5: LATGbits.LATG6 = ~PORTGbits.RG6;
                    break;
        }    
        
        vTaskDelay(5);        
    }
}

#elif ALARME == 1

QueueHandle_t mensagem;
SemaphoreHandle_t s;

void config_user_app()
{
    TRISDbits.TRISD0    = 1;
    TRISFbits.TRISF3    = 0;
    TRISGbits.TRISG12   = 0;
    
    mensagem = xQueueCreate(1, sizeof(char));
    s = xSemaphoreCreateBinary();
}

void task_sensor()
{
    char dado;
    
    for (;;) {
        if (PORTDbits.RD0 == 1) {
            dado = 'L';
            xQueueSend(mensagem, &dado, portMAX_DELAY);
        }
        else {
            dado = 'D';
            xQueueSend(mensagem, &dado, portMAX_DELAY);
        }
        vTaskDelay(20);      
    }
}

void task_lampada()
{
    char comando;
    
    for (;;) {
        xQueueReceive(mensagem, &comando, portMAX_DELAY);
        if (comando == 'L') {
            PORTFbits.RF3 = 1;
            xSemaphoreGive(s);
        }
        else if (comando == 'D') {
            PORTFbits.RF3 = 0;
        }
        vTaskDelay(20);
    }
    
}

void task_speaker()
{
    for (;;) {
        xSemaphoreTake(s, portMAX_DELAY);
        PORTGbits.RG12 = 1;
        vTaskDelay(50);
        PORTGbits.RG12 = 0;
    }    
}

#elif DIP == 1

QueueHandle_t mensagem;
SemaphoreData_t s_contador;

void config_user_app()
{
    // Incializar a fila de mensagens
    mensagem = xQueueCreate(1, sizeof(msg_t))
    
    // Inicializar o sem�foro contador
    s_contador = xSemaphoreCreateCounting(4, 0);
    
    // Portas do hardware
}

void task_dip()
{
    for (;;) {
        
    }
}

void task_geral()
{
    for (;;) {
        
    }
}

void task_leds()
{
    for (;;) {
        
    }
}


#endif