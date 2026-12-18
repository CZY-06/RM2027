################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/GCC/ARM_CM4F/port.c 

OBJS += \
./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/GCC/ARM_CM4F/port.o 

C_DEPS += \
./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/GCC/ARM_CM4F/port.d 


# Each subdirectory must supply rules for building sources it contributes
Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/GCC/ARM_CM4F/%.o Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/GCC/ARM_CM4F/%.su Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/GCC/ARM_CM4F/%.cyclo: ../Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/GCC/ARM_CM4F/%.c Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/GCC/ARM_CM4F/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F407xx -c -I../Core/Inc -I../Motor_Drivers -I../Applacation -I../TWO_Borad_Connect -I../Extern -I../Wheel_kinematics -I../RC_Control_Computation -I../PID -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/include -I../Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/GCC/ARM_CM4F -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Extern-2f-FreeRTOS_Task_Manager-2f-FreeRTOS-2f-Source-2f-portable-2f-GCC-2f-ARM_CM4F

clean-Extern-2f-FreeRTOS_Task_Manager-2f-FreeRTOS-2f-Source-2f-portable-2f-GCC-2f-ARM_CM4F:
	-$(RM) ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/GCC/ARM_CM4F/port.cyclo ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/GCC/ARM_CM4F/port.d ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/GCC/ARM_CM4F/port.o ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/GCC/ARM_CM4F/port.su

.PHONY: clean-Extern-2f-FreeRTOS_Task_Manager-2f-FreeRTOS-2f-Source-2f-portable-2f-GCC-2f-ARM_CM4F

