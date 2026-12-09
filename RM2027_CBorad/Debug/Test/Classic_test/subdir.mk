################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Test/Classic_test/classic_test.c 

OBJS += \
./Test/Classic_test/classic_test.o 

C_DEPS += \
./Test/Classic_test/classic_test.d 


# Each subdirectory must supply rules for building sources it contributes
Test/Classic_test/%.o Test/Classic_test/%.su Test/Classic_test/%.cyclo: ../Test/Classic_test/%.c Test/Classic_test/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F407xx -c -I../Core/Inc -I../Motor_Drivers -I../Test/Classic_test -I../Wheel_kinematics -I../RC_Control_Computation -I../Chassis_Control -I../PID -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Test-2f-Classic_test

clean-Test-2f-Classic_test:
	-$(RM) ./Test/Classic_test/classic_test.cyclo ./Test/Classic_test/classic_test.d ./Test/Classic_test/classic_test.o ./Test/Classic_test/classic_test.su

.PHONY: clean-Test-2f-Classic_test

