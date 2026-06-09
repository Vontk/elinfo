# Estado del Proyecto — Cultivo Controlado

## AWS (todo creado, cuenta 048333962193, us-east-1)
- API: https://ns1pav67l5.execute-api.us-east-1.amazonaws.com/prod
- IoT endpoint: a1eihkpfudq7d-ats.iot.us-east-1.amazonaws.com
- Thing: cultivo-esp32
- S3 fotos: cultivo-fotos-493006
- Frontend: http://cultivo-frontend-430717.s3-website-us-east-1.amazonaws.com
- Certificados: ~/Projects/university/elinfo/AmazonRootCA1.pem + device-certificate.pem.crt + private.pem.key
- Credenciales AWS: ~/.aws/credentials (ya configuradas)

## Código (~/Projects/university/elinfo/)
- index.html — frontend, deployado en S3, conectado a API real
- cultivo_esp32/ — firmware ESP32 Dev Board, COMPILA OK
- cultivo_esp32cam/ — firmware ESP32-CAM, COMPILA OK
- lambdas/ — 8 funciones Lambda deployadas
- .venv/ — Python venv con boto3 y PlatformIO

## Para flashear ESP32 Dev Board
cd cultivo_esp32
/home/overseer/Projects/university/elinfo/.venv/bin/pio run --target upload
# Monitor serial:
/home/overseer/Projects/university/elinfo/.venv/bin/pio device monitor

## Para flashear ESP32-CAM
# Requiere adaptador FTDI. Conectar GPIO0 a GND, luego:
cd cultivo_esp32cam
/home/overseer/Projects/university/elinfo/.venv/bin/pio run --target upload
# Cuando aparezca "Connecting..." presionar RESET en la placa
# Después quitar GPIO0-GND y presionar RESET de nuevo

## WiFi configurado en el firmware
- Red 1: Fliaperezmenendez 2.4GHz (casa)
- Red 2: UA-Alumnos (universidad)
- Red 3: Hotspot-Demo (cambiar nombre/pass antes de la demo)

## Mapa de pines ESP32 Dev Board
- DHT22: GPIO4 | Suelo: GPIO34 | MQ135: GPIO35
- Peltier RPWM/LPWM/EN: GPIO25/26/27
- Relay bomba: GPIO16 | Humidificador: GPIO17
- Relay fan1: GPIO18 | Fan2: GPIO19 | LED: GPIO22

## Pendiente
- [ ] Conseguir fuente 12V y step-down 12V→5V
- [ ] Conseguir tira LED full spectrum 12V + MOSFET IRLZ44N (o usar relay libre)
- [ ] Conseguir adaptador FTDI para flashear ESP32-CAM
- [ ] Armar caja física con Peltier + 2 disipadores de CPU
- [ ] Flashear ESP32 Dev Board y verificar conexión MQTT en Serial Monitor
- [ ] Configurar hotspot del celu para la demo (cambiar WIFI_SSID_3/WIFI_PASS_3)
- [ ] Probar integración completa: ESP32 → AWS → Frontend

## Próxima sesión
1. Armado físico: cómo montar los 2 disipadores de CPU contra la Peltier
2. Cableado completo de la caja
3. Primera prueba con hardware real

Expandí el archivo ESTADO_PROYECTO.md con estas secciones adicionales:

## Decisiones de diseño importantes
- LED: on/off via relay (GPIO22, active-low), NO usa MOSFET ni PWM
- Bomba de agua: para riego automático del suelo (NO para el humidificador)
- Humidificador ultrasónico: tiene su propio tanque, se llena a mano
- Peltier TEC1-12708 controlada por BTS7960 (puente H)
- Relays son active-low: HIGH=apagado, LOW=encendido
- WiFiMulti con 3 redes: casa, universidad, hotspot demo

## Hardware físico pendiente de armar
- Tenemos 2 disipadores de CPU sueltos para la Peltier
- Falta: fuente 12V, step-down 12V→5V, tira LED full spectrum 12V
- Adaptador FTDI para flashear ESP32-CAM
- La caja física todavía no está armada

## Contexto del proyecto
- Proyecto universitario: Electrónica Informática, Universidad Austral
- Una sola persona haciendo todo (hardware + firmware + AWS + frontend)
- Plazo: 3 semanas desde el inicio
- Todo el código compila OK, AWS está operativo, frontend online
- Falta: flashear hardware, armar caja física, prueba integrada

## Lo que NO funciona todavía
- ESP32 nunca fue flasheado ni conectado al hardware real
- ESP32-CAM nunca fue flasheada
- La caja física no existe todavía
- /readings en la API devuelve array vacío (normal, sin ESP32)

## Lista de componentes físicos
### Tenemos
- ESP32 Dev Board (WiFi/Bluetooth, 30 pines, micro-USB)
- ESP32-CAM (AI-Thinker, cámara OV2640 integrada)
- Cables dupont macho-macho y macho-hembra (combo 120)
- Puente H Driver BTS7960 43A (para la Peltier)
- 2x Módulo Relay 4 canales 5V 10A
- Celda Peltier TEC1-12708
- 2x Disipadores de CPU sueltos (para la Peltier)
- Sensor DHT22 (temperatura + humedad del aire)
- Mini Bomba Sumergible 5V 80-100L/h (riego de suelo)
- Sensor capacitivo humedad de suelo (analógico)
- Sensor gas MQ135 (calidad del aire)
- Humidificador ultrasónico (tanque propio, se llena a mano)
- 3 ventiladores
- Tira LED espectro completo 12V (A COMPRAR)
### Falta conseguir
- Fuente de alimentación 12V
- Convertidor buck/step-down 12V→5V
- Adaptador FTDI/USB-Serial (para flashear ESP32-CAM)
- Pasta térmica (para pegar disipadores a la Peltier)
- Tira LED full spectrum 12V (buscar en MercadoLibre)
- Resistencia 4.7kΩ (pull-up para DHT22)
- Caja/contenedor tipo tupper grande (la caja de cultivo)
- Tubo para la bomba de riego

## Cómo seguir en la próxima sesión
El código está 100% completo y compila. AWS está operativo. Frontend online.
Lo que queda es todo físico y de integración, en este orden:
1. ARMADO PELTIER — montar los 2 disipadores de CPU contra la TEC1-12708
   con pasta térmica. Un disipador adentro de la caja (lado frío),
   uno afuera (lado caliente) con ventilador encima.
2. CONSEGUIR LOS FALTANTES — fuente 12V, step-down, FTDI, pasta térmica,
   tira LED, resistencia 4.7kΩ, tubo, caja.
3. ARMAR LA CAJA — montar todos los componentes, pasar el cableado,
   conectar sensores y actuadores según el mapa de pines.
4. FLASHEAR ESP32 DEV BOARD — cambiar WIFI_SSID_3/WIFI_PASS_3 al hotspot
   del celu en config.h, luego:
   cd ~/Projects/university/elinfo/cultivo_esp32
   ~/.../pio run --target upload
   Verificar conexión MQTT en Serial Monitor.
5. FLASHEAR ESP32-CAM — requiere adaptador FTDI.
   Conectar GPIO0 a GND → flashear → quitar GPIO0-GND → RESET.
6. PRUEBA INTEGRADA — ESP32 mandando datos → verificar en:
   http://cultivo-frontend-430717.s3-website-us-east-1.amazonaws.com
   que aparecen lecturas reales en los gráficos.
