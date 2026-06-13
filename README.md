# Monitor Ambiental

Dispositivo IoT para monitorizar las condiciones ambientales de una habitación
interior usada como zona de trabajo. El sistema mide temperatura, humedad y CO2,
muestra el estado localmente mediante LEDs y una pantalla OLED, y publica los
datos a un broker MQTT remoto.

El proyecto está desarrollado para una placa Olimex ESP32-EVB-IND usando
ESP-IDF dentro de PlatformIO.

## Especificaciones Principales

El equipo debe medir temperatura, humedad relativa y CO2 cada 60 segundos, y
mostrar siempre el estado mas critico mediante tres LEDs:

- Verde: condiciones correctas.
- Amarillo: estado de advertencia; conviene ventilar.
- Rojo: estado crítico; se recomienda ventilar y tomar medidas adicionales.

Además, el sistema debe mostrar las lecturas en una pantalla OLED, publicar el
estado ambiental por MQTT y recibir por MQTT los umbrales que definen los
estados de advertencia y crítico. Estos umbrales se aplican en tiempo real y se
guardan en memoria no volátil para mantener la configuración tras reinicios.

El firmware está pensado para seguir funcionando localmente aunque falle la
conexión a internet o al broker MQTT: las lecturas, la pantalla y los LEDs deben
seguir operativos mientras el sistema reintenta la comunicación de red.

## Funcionalidad

- Lee temperatura y humedad con un sensor AHT20.
- Lee concentración de CO2 con un sensor MH-Z19.
- Actualiza las medidas cada 60 segundos.
- Muestra las lecturas en una pantalla OLED SSD1306 por I2C.
- Indica el estado ambiental con tres LEDs: OK, WARNING y CRITICAL.
- Publica el estado ambiental por MQTT.
- Recibe umbrales de configuración por MQTT.
- Guarda los umbrales en memoria no volátil para mantenerlos tras reinicios.
- Sigue actualizando sensores, pantalla y LEDs aunque la conexión MQTT falle.

## Hardware

- Placa: Olimex ESP32-EVB-IND.
- MCU: ESP32.
- Sensor de temperatura/humedad: AHT20 por I2C.
- Sensor de CO2: MH-Z19 por UART.
- Pantalla: OLED SSD1306 por I2C.
- Indicadores: LED verde, amarillo y rojo.

Los pines y direcciones de hardware se configuran en `lib/BOARD/board.h`.

## Configuración Privada

Las credenciales reales no se han publicado. El archivo privado
`lib/APP/secrets.h` está ignorado por `.gitignore`.

El repositorio incluye `lib/APP/secrets_example.h` como plantilla pública con
valores dummy:

```c
#define WIFI_SSID       "YOUR_WIFI_SSID"
#define WIFI_PASSWORD   "YOUR_WIFI_PASSWORD"

#define MQTT_CLIENT_ID  "monitor-ambiental-demo"
#define MQTT_USER       "demo_user"
#define MQTT_PASSWORD   "demo_password"

#define MQTT_HOST   "YOUR_MQTT_HOST"
#define MQTT_PORT   1883
```


La plataforma que envía los comandos garantiza los tipos esperados por el
firmware: los umbrales de temperatura y humedad llegan como valores float,
nunca como enteros; los umbrales de CO2 llegan como valores enteros en ppm.

## Memoria No Volátil

Al arrancar, el firmware intenta leer los umbrales guardados en flash. Si no
hay valores validos, usa umbrales por defecto.

Los umbrales recibidos por MQTT se aplican en tiempo real. El firmware marca
los cambios como pendientes y los guarda en NVM cuando se cumple la política de
escritura definida en la aplicación, evitando escrituras innecesarias en flash.

## Estructura

- `src/main.cpp`: inicialización general, tareas FreeRTOS y flujo principal.
- `lib/APP`: capa de aplicación: reglas de calidad ambiental, LEDs, umbrales y política NVM.
- `lib/WIFI`: conexión WiFi en modo station.
- `lib/MQTT`: cliente MQTT, publicación y recepción de comandos.
- `lib/AHT20`: driver del sensor de temperatura y humedad.
- `lib/MH-Z19`: driver del sensor de CO2.
- `lib/SCREEN`: control básico de pantalla OLED.
- `lib/I2C_BUS` y `lib/UART_BUS`: drivers de buses.
- `lib/NVM`: librería sencilla que gestiona el NVS.
- `lib/TIME_MANAGER`: librería que permite la sincronización horaria mediante SNTP.
- `lib/TINY_JSON`: parser JSON ligero.

## Docker

El directorio `docker` contiene la estructura auxiliar que recibe, almacena y
visualiza las medidas publicadas por el dispositivo. `docker-compose.yml`
levanta un broker MQTT EMQX, InfluxDB, Grafana y un backend Python.

El backend se encuentra en `docker/python`: `backend.py` se suscribe al topic
MQTT del estado ambiental y guarda las lecturas en InfluxDB; `Dockerfile` y
`requirements.txt` definen la imagen y sus dependencias. Las credenciales se
configuran mediante `.env`, tomando `.env_example` como plantilla.

## Colaboración

Este proyecto utiliza la librería ESPfuscate para ofuscar credenciales en el
firmware. La librería fue desarrollada por mi compañero AndreaDV01. Pueden visitar
su perfil aquí: https://github.com/AndreaDV01

## Notas

Este es un mini-proyecto de firmware orientado a demostrar integración de
sensores, FreeRTOS, MQTT, almacenamiento persistente y organización modular en
un proyecto que utiliza ESP32. No está planteado como un producto comercial certificado, sino como
un proyecto técnico de portfolio.
