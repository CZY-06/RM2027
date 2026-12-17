################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Extern/Shoot/Friction_Wheels.c \
../Extern/Shoot/Transport_Disc.c 

OBJS += \
./Extern/Shoot/Friction_Wheels.o \
./Extern/Shoot/Transport_Disc.o 

C_DEPS += \
./Extern/Shoot/Friction_Wheels.d \
./Extern/Shoot/Transport_Disc.d 


# Each subdirectory must supply rules for building sources it contributes
Extern/Shoot/%.o Extern/Shoot/%.su Extern/Shoot/%.cyclo: ../Extern/Shoot/%.c Extern/Shoot/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F407xx -c -I../Core/Inc -I../Motor_Drivers -I../Applacation -I../TWO_Borad_Connect -I../Extern -I../Wheel_kinematics -I../RC_Control_Computation -I../PID -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Extern-2f-Shoot

clean-Extern-2f-Shoot:
	-$(RM) ./Extern/Shoot/Friction_Wheels.cyclo ./Extern/Shoot/Friction_Wheels.d ./Extern/Shoot/Friction_Wheels.o ./Extern/Shoot/Friction_Wheels.su ./Extern/Shoot/Transport_Disc.cyclo ./Extern/Shoot/Transport_Disc.d ./Extern/Shoot/Transport_Disc.o ./Extern/Shoot/Transport_Disc.su

.PHONY: clean-Extern-2f-Shoot

