################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/croutine.c \
../Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/event_groups.c \
../Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/list.c \
../Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/queue.c \
../Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/stream_buffer.c \
../Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/tasks.c \
../Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/timers.c 

OBJS += \
./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/croutine.o \
./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/event_groups.o \
./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/list.o \
./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/queue.o \
./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/stream_buffer.o \
./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/tasks.o \
./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/timers.o 

C_DEPS += \
./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/croutine.d \
./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/event_groups.d \
./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/list.d \
./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/queue.d \
./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/stream_buffer.d \
./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/tasks.d \
./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/timers.d 


# Each subdirectory must supply rules for building sources it contributes
Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/%.o Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/%.su Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/%.cyclo: ../Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/%.c Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F407xx -c -I../Core/Inc -I../Motor_Drivers -I../Applacation -I../TWO_Borad_Connect -I../Extern -I../Wheel_kinematics -I../RC_Control_Computation -I../PID -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/include -I../Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/portable/GCC/ARM_CM4F -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Extern-2f-FreeRTOS_Task_Manager-2f-FreeRTOS-2f-Source

clean-Extern-2f-FreeRTOS_Task_Manager-2f-FreeRTOS-2f-Source:
	-$(RM) ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/croutine.cyclo ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/croutine.d ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/croutine.o ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/croutine.su ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/event_groups.cyclo ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/event_groups.d ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/event_groups.o ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/event_groups.su ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/list.cyclo ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/list.d ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/list.o ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/list.su ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/queue.cyclo ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/queue.d ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/queue.o ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/queue.su ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/stream_buffer.cyclo ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/stream_buffer.d ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/stream_buffer.o ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/stream_buffer.su ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/tasks.cyclo ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/tasks.d ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/tasks.o ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/tasks.su ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/timers.cyclo ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/timers.d ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/timers.o ./Extern/FreeRTOS_Task_Manager/FreeRTOS/Source/timers.su

.PHONY: clean-Extern-2f-FreeRTOS_Task_Manager-2f-FreeRTOS-2f-Source

