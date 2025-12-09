#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "user_app.h" 
#include "user_drivers.h" 

// Handlers globais
QueueHandle_t xLevelQueue;
SemaphoreHandle_t xUARTMutex;
SemaphoreHandle_t xEmergencySemaphore;

int main() {
    #if TRABALHO == 1
    // --- 1. Inicialização do Hardware ---
    // Configura os periféricos que as tarefas usarão
    Init_DigitalOutputs();
    Init_PWM_OC1();
    Init_UART1(9600); // Configura UART para 9600 baud
    Init_ADC1();
    Init_EmergencyInterrupt();
       
    // --- 2. Inicialização dos Objetos FreeRTOS ---
    // Cria a fila para 5 mensagens do tipo uint16_t
    xLevelQueue = xQueueCreate(5, sizeof(uint16_t));
    
    // Cria o Mutex para proteger a UART
    xUARTMutex = xSemaphoreCreateMutex(); 
    
    // Cria o Semáforo Binário para a ISR de emergência
    xEmergencySemaphore = xSemaphoreCreateBinary();

    // Verifique se os objetos foram criados (se xQueue... != NULL)
    if (xLevelQueue == NULL || xUARTMutex == NULL || xEmergencySemaphore == NULL) {
        // Erro na criação de objetos, travar aqui
        while(1);
    }
    
    // --- 3. Criação das Tarefas (definidas em user_app.c) ---
    xTaskCreate(vTask_EmergencyHandler, "Emergency", configMINIMAL_STACK_SIZE + 128, NULL, 3, NULL);
    xTaskCreate(vTask_ControlLogic, "Control", configMINIMAL_STACK_SIZE + 256, NULL, 2, NULL);
    xTaskCreate(vTask_ReadLevel, "ReadLvl", configMINIMAL_STACK_SIZE + 128, NULL, 2, NULL);
    xTaskCreate(vTask_ReportStatus, "Report", configMINIMAL_STACK_SIZE + 128, NULL, 1, NULL);

    #elif EXAMPLE_1 == 1
    config_user_app();
    
    xTaskCreate(task_1, "T1", configMINIMAL_STACK_SIZE, NULL, 3, NULL);
    xTaskCreate(task_2, "T2", configMINIMAL_STACK_SIZE, NULL, 3, NULL);
    
    #elif FILOSOFOS == 1
    config_user_app();
    xTaskCreate(f_0, "f0", configMINIMAL_STACK_SIZE, NULL, 3, NULL);
    // Para os demais fil�sofos

    #elif EXAMPLE_2 == 1
    config_user_app();
    
    xTaskCreate(task_1, "T1", configMINIMAL_STACK_SIZE, NULL, 3, NULL);
    xTaskCreate(task_2, "T2", configMINIMAL_STACK_SIZE, NULL, 3, NULL);

    #elif EXAMPLE_3 == 1
    config_user_app();
    
    xTaskCreate(task_1, "T1", configMINIMAL_STACK_SIZE, NULL, 3, NULL);
    xTaskCreate(task_2, "T2", configMINIMAL_STACK_SIZE, NULL, 3, NULL);

    #elif EXAMPLE_4 == 1
    config_user_app();
    
    xTaskCreate(task_1, "T1", configMINIMAL_STACK_SIZE, NULL, 3, NULL);
    xTaskCreate(task_2, "T2", configMINIMAL_STACK_SIZE, NULL, 3, NULL);

    #elif ALARME == 1
    config_user_app();
    
    xTaskCreate(task_sensor, "T1", configMINIMAL_STACK_SIZE, NULL, 3, NULL);
    xTaskCreate(task_lampada, "T2", configMINIMAL_STACK_SIZE, NULL, 3, NULL);
    xTaskCreate(task_speaker, "T3", configMINIMAL_STACK_SIZE, NULL, 3, NULL);
    
    #endif    

    // O controlo do programa é passado para o FreeRTOS
    vTaskStartScheduler();
    
    while (1) {
        
    }
    
    return 0;
}