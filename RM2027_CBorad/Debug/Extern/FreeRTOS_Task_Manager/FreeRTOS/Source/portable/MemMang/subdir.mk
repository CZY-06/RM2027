################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/MemMang/heap_4.c 

OBJS += \
./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/MemMang/heap_4.o 

C_DEPS += \
./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/MemMang/heap_4.d 


# Each subdirectory must supply rules for building sources it contributes
Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/MemMang/%.o Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/MemMang/%.su Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/MemMang/%.cyclo: ../Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/MemMang/%.c Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/MemMang/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F407xx -c -I../Core/Inc -I../Motor_Drivers -I../Applacation -I../TWO_Borad_Connect -I../Extern -I../Wheel_kinematics -I../RC_Control_Computation -I../PID -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/include -I../Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/GCC/ARM_CM4F -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Extern-2f-FreeRTOS_Task_Manager-2f-FreeRTOS-2f-Source-2f-portable-2f-MemMang

clean-Extern-2f-FreeRTOS_Task_Manager-2f-FreeRTOS-2f-Source-2f-portable-2f-MemMang:
	-$(RM) ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/MemMang/heap_4.cyclo ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/MemMang/heap_4.d ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/MemMang/heap_4.o ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/MemMang/heap_4.su

.PHONY: clean-Extern-2f-FreeRTOS_Task_Manager-2f-FreeRTOS-2f-Source-2f-portable-2f-MemMang

