#pragma once
#include <stdint.h>

#define HEXT_VALUE 8000000U
#define HICK_VALUE 8000000U
#define HEXT_STARTUP_TIMEOUT 0x3000U
#define CRM_MODULE_ENABLED
#define GPIO_MODULE_ENABLED
#define USART_MODULE_ENABLED
#include "at32f421_crm.h"
#include "at32f421_gpio.h"
#include "at32f421_usart.h"
