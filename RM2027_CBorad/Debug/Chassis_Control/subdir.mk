################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Chassis_Control/Chassis_SpeedControl.c 

OBJS += \
./Chassis_Control/Chassis_SpeedControl.o 

C_DEPS += \
./Chassis_Control/Chassis_SpeedControl.d 


# Each subdirectory must supply rules for building sources it contributes
Chassis_Control/%.o Chassis_Control/%.su Chassis_Control/%.cyclo: ../Chassis_Control/%.c Chassis_Control/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F407xx -c -I../Core/Inc -I../Motor_Drivers -I../Test/Classic_test -I../Wheel_kinematics -I../RC_Control_Computation -I../Chassis_Control -I../PID -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Chassis_Control

clean-Chassis_Control:
	-$(RM) ./Chassis_Control/Chassis_SpeedControl.cyclo ./Chassis_Control/Chassis_SpeedControl.d ./Chassis_Control/Chassis_SpeedControl.o ./Chassis_Control/Chassis_SpeedControl.su

.PHONY: clean-Chassis_Control

