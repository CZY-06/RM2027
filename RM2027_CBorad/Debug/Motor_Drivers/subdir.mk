################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Motor_Drivers/2006_Driver.c \
../Motor_Drivers/3508_Driver.c \
../Motor_Drivers/DM_ControlMode.c \
../Motor_Drivers/DM_J4310_2EC_Driver.c \
../Motor_Drivers/DM_J4340_2EC_Driver.c \
../Motor_Drivers/Emm-ZDT_x42S_V2_Driver.c \
../Motor_Drivers/GM6020_Driver.c \
../Motor_Drivers/X-ZDT_x42S_V2_Driver.c 

OBJS += \
./Motor_Drivers/2006_Driver.o \
./Motor_Drivers/3508_Driver.o \
./Motor_Drivers/DM_ControlMode.o \
./Motor_Drivers/DM_J4310_2EC_Driver.o \
./Motor_Drivers/DM_J4340_2EC_Driver.o \
./Motor_Drivers/Emm-ZDT_x42S_V2_Driver.o \
./Motor_Drivers/GM6020_Driver.o \
./Motor_Drivers/X-ZDT_x42S_V2_Driver.o 

C_DEPS += \
./Motor_Drivers/2006_Driver.d \
./Motor_Drivers/3508_Driver.d \
./Motor_Drivers/DM_ControlMode.d \
./Motor_Drivers/DM_J4310_2EC_Driver.d \
./Motor_Drivers/DM_J4340_2EC_Driver.d \
./Motor_Drivers/Emm-ZDT_x42S_V2_Driver.d \
./Motor_Drivers/GM6020_Driver.d \
./Motor_Drivers/X-ZDT_x42S_V2_Driver.d 


# Each subdirectory must supply rules for building sources it contributes
Motor_Drivers/%.o Motor_Drivers/%.su Motor_Drivers/%.cyclo: ../Motor_Drivers/%.c Motor_Drivers/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F407xx -c -I../Core/Inc -I../Motor_Drivers -I../Applacation -I../TWO_Borad_Connect -I../Extern -I../Wheel_kinematics -I../RC_Control_Computation -I../PID -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Motor_Drivers

clean-Motor_Drivers:
	-$(RM) ./Motor_Drivers/2006_Driver.cyclo ./Motor_Drivers/2006_Driver.d ./Motor_Drivers/2006_Driver.o ./Motor_Drivers/2006_Driver.su ./Motor_Drivers/3508_Driver.cyclo ./Motor_Drivers/3508_Driver.d ./Motor_Drivers/3508_Driver.o ./Motor_Drivers/3508_Driver.su ./Motor_Drivers/DM_ControlMode.cyclo ./Motor_Drivers/DM_ControlMode.d ./Motor_Drivers/DM_ControlMode.o ./Motor_Drivers/DM_ControlMode.su ./Motor_Drivers/DM_J4310_2EC_Driver.cyclo ./Motor_Drivers/DM_J4310_2EC_Driver.d ./Motor_Drivers/DM_J4310_2EC_Driver.o ./Motor_Drivers/DM_J4310_2EC_Driver.su ./Motor_Drivers/DM_J4340_2EC_Driver.cyclo ./Motor_Drivers/DM_J4340_2EC_Driver.d ./Motor_Drivers/DM_J4340_2EC_Driver.o ./Motor_Drivers/DM_J4340_2EC_Driver.su ./Motor_Drivers/Emm-ZDT_x42S_V2_Driver.cyclo ./Motor_Drivers/Emm-ZDT_x42S_V2_Driver.d ./Motor_Drivers/Emm-ZDT_x42S_V2_Driver.o ./Motor_Drivers/Emm-ZDT_x42S_V2_Driver.su ./Motor_Drivers/GM6020_Driver.cyclo ./Motor_Drivers/GM6020_Driver.d ./Motor_Drivers/GM6020_Driver.o ./Motor_Drivers/GM6020_Driver.su ./Motor_Drivers/X-ZDT_x42S_V2_Driver.cyclo ./Motor_Drivers/X-ZDT_x42S_V2_Driver.d ./Motor_Drivers/X-ZDT_x42S_V2_Driver.o ./Motor_Drivers/X-ZDT_x42S_V2_Driver.su

.PHONY: clean-Motor_Drivers

