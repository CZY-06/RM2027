################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Applacation/Gimbal/Gimbal_App.c 

OBJS += \
./Applacation/Gimbal/Gimbal_App.o 

C_DEPS += \
./Applacation/Gimbal/Gimbal_App.d 


# Each subdirectory must supply rules for building sources it contributes
Applacation/Gimbal/%.o Applacation/Gimbal/%.su Applacation/Gimbal/%.cyclo: ../Applacation/Gimbal/%.c Applacation/Gimbal/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F407xx -c -I../Core/Inc -I../Motor_Drivers -I../Applacation -I../TWO_Borad_Connect -I../Extern -I../Wheel_kinematics -I../RC_Control_Computation -I../PID -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Applacation-2f-Gimbal

clean-Applacation-2f-Gimbal:
	-$(RM) ./Applacation/Gimbal/Gimbal_App.cyclo ./Applacation/Gimbal/Gimbal_App.d ./Applacation/Gimbal/Gimbal_App.o ./Applacation/Gimbal/Gimbal_App.su

.PHONY: clean-Applacation-2f-Gimbal

