# Tactic-toe PCB Firmware

Tactic-toe firmware for the PCB business card based on STM32F042G6U6.

![gameplay](/docs/tactictoe_pcb-gameplay-compressed.gif)

## Project Details

* **Overview:** [amierulhakeem.dev/projects/tactictoe-overview/](https://amierulhakeem.dev/projects/tactictoe-overview/)
* **Firmware:** [amierulhakeem.dev/projects/tactictoe-firmware/](https://amierulhakeem.dev/projects/tactictoe-firmware/)

## Features

* Perfectly playing tactic-toe AI
* Developed using STM32CubeIDE
* Touch Sensing Controller (TSC) + TouchSensing library
* PWM + DMA for RGB LED addressing

## Files

* `/Core/Src/main.c`: Main program file
* `/Core/Src/tactictoe.c`: tactic-toe game logic + AI
* `/Core/Src/SK6805.c`: RGB LED Control
* `/Core/Inc/tactictoe_states.h`: Precalculated states with scores
