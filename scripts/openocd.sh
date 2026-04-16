#!/usr/bin/env bash
# Start OpenOCD for STM32F429I-DISC1 debugging (GDB server on localhost:3333)
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg
