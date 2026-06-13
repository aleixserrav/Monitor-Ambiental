import json
import os
import time
import paho.mqtt.client as mqtt

from datetime import datetime
from influxdb_client import InfluxDBClient, Point
from influxdb_client.client.write_api import SYNCHRONOUS

MQTT_HOST = "mqtt-broker"
MQTT_PORT = 1883
MQTT_TOPIC = "home/office/state"
MQTT_USERNAME = os.getenv("MQTT_USERNAME")
MQTT_PASSWORD = os.getenv("MQTT_PASSWORD")

INFLUX_URL = "http://influxdb:8086"
INFLUX_ORG = "home"
INFLUX_BUCKET = "env_monitor"
INFLUX_TOKEN = os.getenv("INFLUX_TOKEN")


db_client = InfluxDBClient(
    url = INFLUX_URL,
    token = INFLUX_TOKEN,
    org = INFLUX_ORG
)

write_api = db_client.write_api(write_options=SYNCHRONOUS)

def write_data(jsonData):
    timestamp = jsonData.get("timestamp")
    temperature = jsonData.get("temperature")
    humidity = jsonData.get("humidity")
    co2 = jsonData.get("co2")
    air_quality = jsonData.get("air_quality")
    rssi = jsonData.get("rssi")

    point = Point("environment").tag("location", "office")
    if timestamp is not None:
        point = point.time(datetime.strptime(timestamp, "%Y-%m-%dT%H:%M:%S%z"))

    if temperature is not None:
        point = point.field("temperature", float(temperature))

    if humidity is not None:
        point = point.field("humidity", float(humidity))

    if co2 is not None:
        point = point.field("co2", int(co2))

    if air_quality is not None:
        point = point.field("air_quality", str(air_quality))

    if rssi is not None:
        point = point.field("rssi", int(rssi))

    write_api.write(bucket=INFLUX_BUCKET, org=INFLUX_ORG, record=point)
    print("[INFLUXDB] Data written successfully!")


def on_connect(client, userdata, flags, reason_code, properties):
    if reason_code == 0:
        print("✅ Connected to MQTT broker!")
        client.subscribe(MQTT_TOPIC)
        print(f"Subscribed to topic {MQTT_TOPIC}!")
    else:
        print(f"⚠️ Connection error with code: {reason_code}")

def on_message(client, userdata, msg):
    try:
        payload = msg.payload.decode("utf-8")
        data = json.loads(payload)
        write_data(data)

    except json.JSONDecodeError:
        print("Invalid JSON:", payload)

    except Exception as exc:
        print(f"[ERROR] {exc}")

def main():
    print("[APP] Starting Python MQTT → InfluxDB backend")
    mqtt_client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
    mqtt_client.username_pw_set(MQTT_USERNAME, MQTT_PASSWORD)
    mqtt_client.on_connect = on_connect
    mqtt_client.on_message = on_message

    while True:
        try:
            mqtt_client.connect(MQTT_HOST, MQTT_PORT, keepalive=60)
            mqtt_client.loop_forever()

        except Exception as exc:
            print(f"[ERROR] MQTT connection failed: {exc}")
            print("[APP] Retrying in 5 seconds...")
            time.sleep(5)

if __name__ == "__main__":
    main()