################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Applacation/Remote_Control/OperatingMode.c 

OBJS += \
./Applacation/Remote_Control/OperatingMode.o 

C_DEPS += \
./Applacation/Remote_Control/OperatingMode.d 


# Each subdirectory must supply rules for building sources it contributes
Applacation/Remote_Control/%.o Applacation/Remote_Control/%.su Applacation/Remote_Control/%.cyclo: ../Applacation/Remote_Control/%.c Applacation/Remote_Control/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F407xx -c -I../Core/Inc -I../Motor_Drivers -I../Applacation -I../TWO_Borad_Connect -I../Extern -I../Wheel_kinematics -I../RC_Control_Computation -I../PID -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Applacation-2f-Remote_Control

clean-Applacation-2f-Remote_Control:
	-$(RM) ./Applacation/Remote_Control/OperatingMode.cyclo ./Applacation/Remote_Control/OperatingMode.d ./Applacation/Remote_Control/OperatingMode.o ./Applacation/Remote_Control/OperatingMode.su

.PHONY: clean-Applacation-2f-Remote_Control

