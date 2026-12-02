# Smart Meter Microgrid - ESP32

Medidor inteligente para la lectura de variables eléctricas y metereológicas para elementos de generación distribuida. El medidor funciona como un esclavo Modbus RTU que adquiere la información a través de sus puertos ADC y la almacena en 6 holding registers.

## Modulo Modbus 485
### Conexiones Transductor MAX485:
```
  DI  → GPIO 17 (TX)
  RO  → GPIO 16 (RX)
  DE  → GPIO 4 (DE/RE)
  RE  → GPIO 4 (DE/RE)
  VCC → 3.3V
  GND → GND
```


### Configuración del protocolo

El maestro y el esclavo están configurados con los siguientes parámetros en el menuconfig:

- **Slave ID**: 10 (por defecto)
- **Baudate**: 9600 bps
- **Data bits**: 8
- **Parity**: None
- **Stop bits**: 1

## Modulo ADC
### Conexiones hacia el Typhoon HIL
```
  Pmeas      → GPIO 15
  Qmeas      → GPIO 13
  Vrms       → GPIO 14
  Fmeas      → GPIO 27
  Ppv        → GPIO 25
  Irradiance → GPIO 26
  Control    → GPIO 5
```
