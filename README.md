# FIUBA - Electrónica - Taller de Sistemas Embebidos

## Trabajo Final - 2026-2doC - 1A-08: Prototipo MVP de nodo wearable para espacios confinados

### Integrantes del grupo

| Padrón | Apellidos, Nombres |
| :----- | :----------------- |
| 97182  | Romero, Jazmin     |
| 98214  | Romero, Federico   |
| 104364 | Santellan, Marino  |

Docentes: Lutenberg, Ariel; Cruz, Juan Manuel.

## En qué consiste

Es un dispositivo portátil para quien trabaja en un espacio confinado, como un tanque, una cisterna o un silo. Mide la temperatura y la presencia de gases combustibles o humo, detecta la inmovilidad prolongada de la persona, avisa en el lugar con LEDs y buzzer, y envía los datos por Bluetooth.

Es un prototipo académico: no está certificado ni reemplaza a un equipo de protección.

## Funciones principales

- Alarmas de temperatura alta o baja y de gas, con histéresis.
- Prealarma y emergencia por inmovilidad, cancelables con un pulsador.
- Pantalla LCD de 16x2 y menú de configuración con cuatro perfiles de usuario, guardados en la memoria Flash.
- Modo de falla ante un sensor que no funciona.
- Telemetría y alarmas por Bluetooth Low Energy.

## Hardware

Placa NUCLEO-F103RB, sensor de temperatura LM35, sensor de gases MQ-2, acelerómetro MPU-6500, LCD con adaptador PCF8574, módulo Bluetooth HM-10, joystick, pulsadores, LEDs y buzzer.

![Diagrama en bloques del sistema](Imagenes/3.1_Hardware/Diagrama_en_bloques.png)

## Firmware

Aplicación *bare metal* en C, disparada por eventos, con un ejecutivo cíclico de 1 ms y tareas no bloqueantes.

## Contenido del repositorio

| Ubicación | Contenido |
| :-------- | :-------- |
| [Memoria del trabajo](Memoria_Video_Codigo.md) | Informe completo |
| [Código](firmware) | Proyecto de STM32CubeIDE |
| [Guía de configuración](firmware/README.md) | Cómo abrir, compilar y probar el proyecto |
| [Imagenes](Imagenes) | Figuras de la memoria |
| [Diagramas de estado](Statecharts) | Archivos `.ysc` de itemis CREATE |
