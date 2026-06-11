# Monitor Ambiental Inteligente para Habitación Interior

## 1. Objetivo del equipo
El objetivo del proyecto es desarrollar un equipo de bajo coste capaz de monitorizar las condiciones ambientales de una habitación interior utilizada como zona de trabajo. El sistema debe ayudar al usuario a conocer de forma rápida si la habitación se encuentra en condiciones adecuadas de confort o si es necesario abrir la ventana o incluso usar un ventilador para mejorar la calidad del aire mediante indicadores visuales y permitirle consultar los parámetros ambientales a través de una pequeña pantalla.

## 2. Comportamiento esperado del dispositivo
-	Medir cada 60 segundos la temperatura ambiental, la humedad relativa y la concentración de CO2 de una habitación, así como obtener la marca temporal de cada medida (hora local en Barcelona).
-	Incluir tres indicadores visuales principales en forma de LEDs para que el usuario pueda conocer rápidamente el estado ambiental de la habitación sin necesidad de consultar una aplicación o un ordenador. Los estados serán:
    -	Verde: Estado correcto
Las condiciones ambientales son adecuadas y no se requiere ninguna acción. 
    -	Amarillo: Estado de advertencia
Algún parámetro ambiental se encuentra cerca de un límite no deseado. El usuario debería abrir la ventana o mejorar la ventilación.
    -	Rojo: Estado crítico
La habitación presenta condiciones poco adecuadas, por ejemplo, temperatura elevada, CO₂ alto o humedad fuera de rango. El usuario debería ventilar la habitación y, si es necesario, utilizar un ventilador para acelerar la renovación del aire. 
-	Encender sólo un LED a la vez, indicando siempre el estado más crítico (si la temperatura y la humedad relativa están en un estado correcto, pero el CO2 es crítico, el equipo debe encender el indicador rojo).
-	Permitir la visualización de los datos a tiempo real a través de una pequeña pantalla OLED.
-	Conectarse a la red WiFi de la vivienda para enviar los datos ambientales cada 60 segundos a un broker MQTT. El broker está conectado a una plataforma web que permite la visualización de los datos y la configuración remota del equipo.
-	Seguir operando con normalidad ante fallos de conexión a internet (debe seguir leyendo parámetros ambientales e indicar el estado con los LEDs).
-	Reintentar de forma periódica la conexión con el broker MQTT en caso de desconexión.
-	Funcionar de forma continua durante 24 horas al día sin bloqueos, reinicios inesperados ni intervención humana.
-	Modificar los umbrales que definen los 3 estados de cada parámetro ambiental mediante comandos MQTT recibidos de la plataforma.
-	Almacenar de forma persistente los umbrales que definen los 3 estados en la memoria no volátil.
-	Los umbrales recibidos por MQTT se aplicarán en tiempo real y solo se guardarán en memoria no volátil cuando hayan transcurrido al menos 12 horas respecto la escritura anterior, de este modo se evitan escrituras innecesarias en memoria no volátil.
-	En caso de desconectar el equipo de la alimentación, este deberá volver a funcionar con normalidad utilizando los umbrales leídos de la memoria no volátil tan pronto como se vuelva a conectar el equipo a la fuente de alimentación.

 
## 3. MQTT
### Plataforma -> Dispositivo (configuración de los umbrales)
```json
{
  "co2_warning": 1000,
  "co2_critical": 1500,
  "temp_warning": 27.5,
  "temp_critical": 30.0,
  "humidity_warning": 65.0,
  "humidity_critical": 80.0
}
```

### Dispositivo -> Plataforma (informar del estado ambiental)
La plataforma
```json
{
  "temperature": 24.50,
  "humidity": 48.20,
  "co2": 820,
  "timestamp": "2026-06-07T12:30:00+0200",
  "air_quality": "OK",
  "rssi": -62
}
```
