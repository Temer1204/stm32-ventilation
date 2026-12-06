#include "stm32f4xx.h"




void RCC_Init(void) {
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOAEN);
    SET_BIT(RCC->CR, RCC_CR_HSION);
    while (!(RCC->CR & RCC_CR_HSIRDY));

    SET_BIT(FLASH->ACR, FLASH_ACR_LATENCY_5WS);

    CLEAR_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLM | RCC_PLLCFGR_PLLN | RCC_PLLCFGR_PLLP | RCC_PLLCFGR_PLLQ | RCC_PLLCFGR_PLLSRC);

    SET_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLM_4);                                           
    SET_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLN_3 | RCC_PLLCFGR_PLLN_5 | RCC_PLLCFGR_PLLN_6 | RCC_PLLCFGR_PLLN_8); // N = 360
    // P = 2 (00)
    SET_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLQ_0 | RCC_PLLCFGR_PLLQ_1 | RCC_PLLCFGR_PLLQ_2); // Q = 7

    SET_BIT(RCC->CR, RCC_CR_PLLON);
    while (!(RCC->CR & RCC_CR_PLLRDY));

    MODIFY_REG(RCC->CFGR, RCC_CFGR_HPRE, RCC_CFGR_HPRE_DIV1);   // AHB = 180 МГц
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE1, RCC_CFGR_PPRE1_DIV4); // APB1 = 45 МГц 
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE2, RCC_CFGR_PPRE2_DIV2); // APB2 = 90 МГц 

    MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_PLL);
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
}

void SysTick_Init(void) {
    CLEAR_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk); 
    SET_BIT(SysTick->CTRL, SysTick_CTRL_TICKINT_Msk);     
    SET_BIT(SysTick->CTRL, SysTick_CTRL_CLKSOURCE_Msk);  
    
    
    SysTick->LOAD = 179999UL; 
    SysTick->VAL = 0UL; // очищаем счетчик
    
    SET_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk);   
}


void LED_Init(void) {
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOBEN); 

    
    MODIFY_REG(GPIOB->MODER, 
               GPIO_MODER_MODE1_Msk | GPIO_MODER_MODE2_Msk | GPIO_MODER_MODE3_Msk,
               GPIO_MODER_MODE1_0   | GPIO_MODER_MODE2_0   | GPIO_MODER_MODE3_0);
}





void EXTI_Button(void){
    SET_BIT(RCC->APB2ENR, RCC_APB2ENR_SYSCFGEN);
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOCEN);

    MODIFY_REG(GPIOC->PUPDR, GPIO_PUPDR_PUPD0_Msk, GPIO_PUPDR_PUPD0_0);
   
    MODIFY_REG(GPIOC->PUPDR, GPIO_PUPDR_PUPD2_Msk, GPIO_PUPDR_PUPD2_0);
  
    

    MODIFY_REG(SYSCFG->EXTICR[0], SYSCFG_EXTICR1_EXTI0_Msk, SYSCFG_EXTICR1_EXTI0_PC);
   
    MODIFY_REG(SYSCFG->EXTICR[0], SYSCFG_EXTICR1_EXTI2_Msk, SYSCFG_EXTICR1_EXTI2_PC);
  
    

    SET_BIT(EXTI->FTSR, EXTI_FTSR_TR0);
SET_BIT(EXTI->RTSR, EXTI_RTSR_TR0);   
SET_BIT(EXTI->IMR,  EXTI_IMR_MR0); 


    SET_BIT(EXTI->FTSR, EXTI_FTSR_TR2);
    SET_BIT(EXTI->IMR, EXTI_IMR_MR2);


    

    NVIC_SetPriority(EXTI0_IRQn, 2);
    NVIC_EnableIRQ(EXTI0_IRQn);


    NVIC_SetPriority(EXTI2_IRQn, 2);
    NVIC_EnableIRQ(EXTI2_IRQn);

 

  


}
// .................................................................................

// Все мои глобальные переменные 

volatile uint8_t current_mode = 1;     // Текущий режим (1..5)
volatile uint32_t last_btn_tick = 0;   // Время последнего нажатия для антидребезга
volatile uint32_t Global_Tick_Count = 0;

volatile uint16_t temperature = 0;
volatile uint32_t time_ticks = 0;
volatile uint16_t adc_values[2]; // Массив для хранения значений АЦП



typedef struct
{
    volatile uint32_t Zaderzha_pered_zamdleniyem;
    volatile uint16_t temperature_min; // Минимальная температура для включения вентилятора 
    volatile uint16_t temperature_mid; // средняя температура для регулировки скорости вентилятора
    volatile uint16_t temperature_max; // Переменная для хранения времени задержки перед замедлением вентилятора
    volatile uint32_t PWM_mode; // Переменная для хранения текущего значения ШИМ
    volatile uint32_t fixed_PWM; // Переменная для хранения фиксированного значения ШИМ
    volatile uint32_t Min_skorost_mode_3;
    
} Peremen_dly_nastroiky;


Peremen_dly_nastroiky LAB1 = {25, 22, 26, 32,0, 750, 670};


volatile uint32_t last_hot_time = 0; // Переменная для хранения времени последнего нагрева

volatile uint8_t current_peremen = 0; // Текущая переменная для настройки (1..5)

volatile uint32_t last_btn_tick_1 = 0; // Время последнего нажатия для антидребезга кнопки 2

volatile uint32_t last_btn_tick_2 = 0; // Время последнего нажатия для антидребезга кнопки 3



uint32_t vremy_nazhatiya = 0; // Переменная для хранения времени нажатия кнопки



volatile uint8_t knopka_nazhata = 0; // Флаг: кнопка PC0 сейчас нажата

volatile uint32_t nachalo_nazhatiya = 0; // Момент нажатия кнопки PC0 (Global_Tick_Count)

uint32_t speed_min = 670; // Минимальная скорость вращения вентилятора 

uint32_t speed_max = 1000; // Максимальная скорость вращения вентилятора 

volatile uint8_t switch_state = 1; // Переменная для хранения состояния переключателя (1 - включен, 0 - выключен)

uint32_t Proverka_zaderzhki; // Переменная для хранения времени задержки перед замедлением вентилятора

uint8_t podhvat = 0; // Флаг: ручка достигла сохранённого значения


volatile uint32_t delta_min_skorost; // 30% от минимальной скорости 

volatile uint32_t verhniy_predel;
volatile uint32_t nizhniy_predel;

volatile uint32_t eco_pwm;




//...........................................................




void Vybor_rezhimov(void)
{
    vremy_nazhatiya = Global_Tick_Count - nachalo_nazhatiya; // Время нажатия в мс

    if(vremy_nazhatiya > 1000) { 
        switch_state = !switch_state; // Переключаем состояние переключателя
        
    }
    else {
        current_mode++;
        if (current_mode > 3) {
            current_mode = 1; // Переключаемся на первый режим после пятого
        }
        current_peremen = 0; // При смене режима выбор настройки сбрасываем
    }
}







void SysTick_Handler(void){
    Global_Tick_Count++;
}


void EXTI0_IRQHandler(void) { // Выбор режима / ВКЛ ВЫКЛ
    if (!(EXTI->PR & EXTI_PR_PR0)) return;  // Нет события на EXTI0 — выходим
    EXTI->PR = EXTI_PR_PR0;     


    if (Global_Tick_Count - last_btn_tick > 50) { 
        last_btn_tick = Global_Tick_Count;

        if (!READ_BIT(GPIOC->IDR, GPIO_IDR_ID0)) { // Кнопка нажата (замыкает на землю)
            nachalo_nazhatiya = Global_Tick_Count;
            knopka_nazhata = 1;
        }
        else if (knopka_nazhata) { 
            knopka_nazhata = 0;
            Vybor_rezhimov();
        }
    }
}

void EXTI2_IRQHandler(void) {
    if (!(EXTI->PR & EXTI_PR_PR2)) return;
    EXTI->PR = EXTI_PR_PR2;

    if (Global_Tick_Count - last_btn_tick_2 > 150) { // Антидребезг
        last_btn_tick_2 = Global_Tick_Count;
        
     if (current_mode == 1) {
    current_peremen = (current_peremen + 1U) % 5U;
    podhvat = 0;
}
else if (current_mode == 2) {
    current_peremen = 5;
    podhvat = 0;
}
else if (current_mode == 3){
    current_peremen = 6;
    podhvat = 0;
}
}

}





void TIM3_PWM_Init(void) {
    SET_BIT(RCC->APB1ENR, RCC_APB1ENR_TIM3EN);
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOAEN);

    // Настраиваем PA6 в режим альтернативной функции 
    MODIFY_REG(GPIOA->MODER, GPIO_MODER_MODE6_Msk, GPIO_MODER_MODE6_1);
    MODIFY_REG(GPIOA->AFR[0], GPIO_AFRL_AFSEL6_Msk, (2U << GPIO_AFRL_AFSEL6_Pos));

    // Частота ШИМ 10 кГц 
    TIM3->PSC = 9 - 1;
    TIM3->ARR = 1000 - 1;
    TIM3->CCR1 = 0;

    // Режим PWM Mode 1 (110) + предзагрузка регистра сравнения
    TIM3->CCMR1 = (6U << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE;
    SET_BIT(TIM3->CCER, TIM_CCER_CC1E); // Включаем выход 1-го канала
    SET_BIT(TIM3->CR1, TIM_CR1_CEN);   // Запускаем таймер ШИМ
}



void TIM2_Init(void){
    
    SET_BIT(RCC->APB1ENR, RCC_APB1ENR_TIM2EN); // Включаем тактирование TIM2


    TIM2->PSC = 18000 - 1;  // 90 000 000 / 18 000 = 5000 Гц 

    TIM2->ARR = 1000 - 1; // 5000 / 1000 = 5 Гц (200 мс)


     //  генерация триггерного события TRGO при обновлении счетчика (MMS = 010)
    MODIFY_REG(TIM2->CR2, TIM_CR2_MMS_Msk, TIM_CR2_MMS_1);
    SET_BIT(TIM2->DIER, TIM_DIER_UIE); // разрешение прерывания по обновлению
    
    
    SET_BIT(TIM2->CR1, TIM_CR1_CEN); // включение таймера
    
    NVIC_SetPriority(TIM2_IRQn, 3);
    NVIC_EnableIRQ(TIM2_IRQn);
}

void TIM2_IRQHandler(void){
    if(TIM2->SR & TIM_SR_UIF){
        TIM2->SR &= ~TIM_SR_UIF; // сброс флага прерывания
        time_ticks++;
    
    }
   
}

void ADC_1_Init(void){
    SET_BIT(RCC->APB2ENR, RCC_APB2ENR_ADC1EN);

    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOAEN);

    MODIFY_REG(GPIOA->MODER, GPIO_MODER_MODE0_Msk, GPIO_MODER_MODE0_Msk); // PA0 в аналоговый режим
    MODIFY_REG(GPIOA->MODER, GPIO_MODER_MODE4_Msk, GPIO_MODER_MODE4_Msk); // PA4 в аналоговый режим

    MODIFY_REG(ADC->CCR, ADC_CCR_ADCPRE, ADC_CCR_ADCPRE_0);

    ADC1->SQR3 = (0U << ADC_SQR3_SQ1_Pos) |(4U << ADC_SQR3_SQ2_Pos); // первый канал в последовательности - канал 1 (PA0), второй канал - канал 4 (PA4)

    ADC1->SQR1 = (1U << ADC_SQR1_L_Pos); // Длина последовательности = 2 (L = 1, так как L+1 = 2)

    ADC1->CR1 |= ADC_CR1_SCAN; // Включаем режим сканирования

    ADC1->CR2 |=  ADC_CR2_DMA  | ADC_CR2_DDS | ADC_CR2_EXTEN_0;    // Включаем DMA, непрерывный режим, DMA в режиме непрерывной передачи, триггер по фронту

    
    ADC1->CR2 |= (6 << ADC_CR2_EXTSEL_Pos); // Выбираем TIM2 TRGO как источник внешнего триггера (EXTSEL = 0110)

    ADC1->SMPR2 |= (6 << ADC_SMPR2_SMP0_Pos); // Выбираем максимальное время выборки для канала 1 (PA0)
    ADC1->SMPR2 |= (6 << ADC_SMPR2_SMP4_Pos); // Выбираем максимальное время выборки для канала 4 (PA4)

    SET_BIT(ADC1->CR2, ADC_CR2_ADON); // Включаем АЦП


    
    
}



void DMA_2_Init(void){

    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_DMA2EN);

    DMA2_Stream0->CR &= ~DMA_SxCR_EN; // Отключаем поток перед настройкой

    DMA2_Stream0->PAR = (uint32_t)(&ADC1->DR); // Адрес периферии (ADC1 Data Register)

    DMA2_Stream0->M0AR = (uint32_t)(&adc_values); // Адрес памяти (массив adc_values)

    DMA2_Stream0->CR |= DMA_SxCR_MINC; // Включаем инкрементирование адреса памяти

    DMA2_Stream0->NDTR = 2; // Количество данных для передачи

    DMA2_Stream0->CR |= (0 << DMA_SxCR_CHSEL_Pos); // Выбираем канал 0
    DMA2_Stream0->CR |= DMA_SxCR_MSIZE_0; // Размер данных в памяти - 16 бит
    DMA2_Stream0->CR |= DMA_SxCR_PSIZE_0; // Размер данных в периферии - 16 бит
    
    DMA2_Stream0->CR |= DMA_SxCR_CIRC; // Включаем режим кольцевого буфера

    DMA2->LIFCR = 0x3D; // Сбрасываем флаги прерываний потока 0

    DMA2_Stream0->CR |= DMA_SxCR_EN; // Включаем поток

   

}






// Разрешает изменение, когда ручка дошла до сохранённого значения.
// После подхвата разрешение остаётся до следующего выбора кнопкой.
static uint8_t RuchkaGotova(int32_t ruchka, int32_t sohraneno, int32_t dopusk)
{
    int32_t raznica = ruchka - sohraneno;

    if (raznica >= -dopusk && raznica <= dopusk) {
        podhvat = 1;
    }

    return podhvat;
}

void Nastoryka(void)
{
    uint32_t raw = adc_values[1];  

    // Одна ручка, две шкалы в зависимости от выбранного параметра
    int32_t polozhenie = (int32_t)((raw * 50U   + 2047U) / 4095U); // 0…50
    int32_t pwm        = (int32_t)((raw * 1000U + 2047U) / 4095U); // 0…1000

    if (current_mode == 1) {

        if (current_peremen == 1) {
            // Задержка: 0…50 тиков TIM2, то есть 0…10 секунд
            if (RuchkaGotova(polozhenie, LAB1.Zaderzha_pered_zamdleniyem, 1)) {
                LAB1.Zaderzha_pered_zamdleniyem = polozhenie;
            }
        }
        else if (current_peremen == 2) {
            // Нижний порог должен оставаться ниже среднего
            if (polozhenie < LAB1.temperature_mid &&
                RuchkaGotova(polozhenie, LAB1.temperature_min, 1)) {
                LAB1.temperature_min = polozhenie;
            }
        }
        else if (current_peremen == 3) {
            // Средний порог должен оставаться между нижним и верхним
            if (polozhenie > LAB1.temperature_min &&
                polozhenie < LAB1.temperature_max &&
                RuchkaGotova(polozhenie, LAB1.temperature_mid, 1)) {
                LAB1.temperature_mid = polozhenie;
            }
        }
        else if (current_peremen == 4) {
            // Верхний порог должен оставаться выше среднего
            if (polozhenie > LAB1.temperature_mid &&
                RuchkaGotova(polozhenie, LAB1.temperature_max, 1)) {
                LAB1.temperature_max = polozhenie;
            }
        }
    }
    else if (current_mode == 2 && current_peremen == 5) {
        // Постоянный ШИМ: допуск 10 из 1000 = 1 процентный пункт
        if (RuchkaGotova(pwm, LAB1.fixed_PWM, 40)) {
            LAB1.fixed_PWM = pwm;
        }
    }
    else if (current_mode == 3 && current_peremen == 6) {
    delta_min_skorost = (speed_min * 7U) / 100U;  // 134 при speed_min = 670

    nizhniy_predel = speed_min - delta_min_skorost; // 536
    verhniy_predel = speed_min + delta_min_skorost; // 804

    eco_pwm = nizhniy_predel
            + (raw * (verhniy_predel - nizhniy_predel) + 2047U) / 4095U;

    if (RuchkaGotova(eco_pwm, LAB1.Min_skorost_mode_3, 10)) {
        LAB1.Min_skorost_mode_3 = eco_pwm;
    }
}
}




void Update_Temperature(void)
{
    // PA0: датчик LM35, 10 мВ/°C; опорное напряжение АЦП — 3,3 В
    temperature = ((uint32_t)adc_values[0] * 50U) / 4095U;
}


// Реализация режима 1
  void Mode_1(void) {
    // Сначала гасим все три светодиода (старшие 16 бит BSRR сбрасывают пины в 0)
    GPIOB->BSRR = GPIO_BSRR_BR1 | GPIO_BSRR_BR2 | GPIO_BSRR_BR3;

    if (temperature < LAB1.temperature_min) {
        LAB1.PWM_mode = 0; // Выключаем вентилятор (все светодиоды не горят)
    } 
    else if (temperature >= LAB1.temperature_min && temperature < LAB1.temperature_mid) {
        LAB1.PWM_mode = speed_min;    // Минимальная скорость
        GPIOB->BSRR = GPIO_BSRR_BS1;  // Зажигаем PB1
    } 
    else if (temperature >= LAB1.temperature_mid && temperature < LAB1.temperature_max) {
        LAB1.PWM_mode = 750;          // Средняя скорость
        GPIOB->BSRR = GPIO_BSRR_BS2;  // Зажигаем PB2
    } 
    else {
        LAB1.PWM_mode = speed_max;    // Максимальная скорость
        GPIOB->BSRR = GPIO_BSRR_BS3;  // Зажигаем красный PB3
    }

    if (LAB1.PWM_mode >= TIM3->CCR1) {
        // Нагрев: разгоняемся сразу и запоминаем время
        TIM3->CCR1 = LAB1.PWM_mode;
        last_hot_time = time_ticks;
    } 
    else {
        // Остывание: ждем заданное время и сбрасываем скорость на новую ступень
        if ((time_ticks - last_hot_time) >= LAB1.Zaderzha_pered_zamdleniyem) {
            TIM3->CCR1 = LAB1.PWM_mode;
            last_hot_time = time_ticks;
        }
    }
}


// Режим 2 - настройка параметров
void Mode_2(void){
    
   TIM3->CCR1 = LAB1.fixed_PWM; // Устанавливаем текущий ШИМ

}

// Режим 3 
void Mode_3(void)
{
    
    GPIOB->BSRR = GPIO_BSRR_BR1 | GPIO_BSRR_BR2 | GPIO_BSRR_BR3;

    if (temperature >= LAB1.temperature_max) {
        TIM3->CCR1 = speed_max;      // Достигли аварийного порога — максимум
        GPIOB->BSRR = GPIO_BSRR_BS3; // Зажигаем красный светодиод (PB3)
    } 
    else {
        TIM3->CCR1 = LAB1.Min_skorost_mode_3;      // В остальное время — минимальная скорость
        GPIOB->BSRR = GPIO_BSRR_BS1; // Зажигаем светодиод мин. скорости (PB1)
        
    }
}



int main(void) {
    RCC_Init();
    SysTick_Init();
    EXTI_Button();
    DMA_2_Init();
    ADC_1_Init();
    TIM3_PWM_Init();
    TIM2_Init(); 
    LED_Init();
   while (1) {
    Update_Temperature();
    Nastoryka();

    if (!switch_state) {
        TIM3->CCR1 = 0;
        GPIOB->BSRR = GPIO_BSRR_BR1 | GPIO_BSRR_BR2 | GPIO_BSRR_BR3;
        
                 // режимы не вызываем вообще
    }
   else{
    if (current_mode == 1)      Mode_1();
    else if (current_mode == 2) Mode_2();
    else if (current_mode == 3) Mode_3();
    Proverka_zaderzhki = TIM3->CCR1;
}
  }
}
