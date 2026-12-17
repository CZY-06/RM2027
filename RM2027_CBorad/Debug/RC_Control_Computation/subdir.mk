################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../RC_Control_Computation/DT7.c \
../RC_Control_Computation/ET08.c \
../RC_Control_Computation/RC_Control.c \
../RC_Control_Computation/Remote_Control_test.c 

OBJS += \
./RC_Control_Computation/DT7.o \
./RC_Control_Computation/ET08.o \
./RC_Control_Computation/RC_Control.o \
./RC_Control_Computation/Remote_Control_test.o 

C_DEPS += \
./RC_Control_Computation/DT7.d \
./RC_Control_Computation/ET08.d \
./RC_Control_Computation/RC_Control.d \
./RC_Control_Computation/Remote_Control_test.d 


# Each subdirectory must supply rules for building sources it contributes
RC_Control_Computation/%.o RC_Control_Computation/%.su RC_Control_Computation/%.cyclo: ../RC_Control_Computation/%.c RC_Control_Computation/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F407xx -c -I../Core/Inc -I../Motor_Drivers -I../Applacation -I../TWO_Borad_Connect -I../Extern -I../Wheel_kinematics -I../RC_Control_Computation -I../PID -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-RC_Control_Computation

clean-RC_Control_Computation:
	-$(RM) ./RC_Control_Computation/DT7.cyclo ./RC_Control_Computation/DT7.d ./RC_Control_Computation/DT7.o ./RC_Control_Computation/DT7.su ./RC_Control_Computation/ET08.cyclo ./RC_Control_Computation/ET08.d ./RC_Control_Computation/ET08.o ./RC_Control_Computation/ET08.su ./RC_Control_Computation/RC_Control.cyclo ./RC_Control_Computation/RC_Control.d ./RC_Control_Computation/RC_Control.o ./RC_Control_Computation/RC_Control.su ./RC_Control_Computation/Remote_Control_test.cyclo ./RC_Control_Computation/Remote_Control_test.d ./RC_Control_Computation/Remote_Control_test.o ./RC_Control_Computation/Remote_Control_test.su

.PHONY: clean-RC_Control_Computation

