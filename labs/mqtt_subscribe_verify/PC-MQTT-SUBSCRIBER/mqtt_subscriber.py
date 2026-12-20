import paho.mqtt.client as mqtt

BROKER = "test.mosquitto.org"
PORT = 1883

TOPIC = "zhishao/node01/zzzlqy"


def on_connect(client, userdata, flags, reason_code, properties):

    print("Connected to MQTT Broker")

    client.subscribe(TOPIC)


def on_message(client, userdata, message):

    print("Message received!")

    print("Topic:", message.topic)

    payload = message.payload.decode()

    print("Payload:", payload)


client = mqtt.Client(
    mqtt.CallbackAPIVersion.VERSION2,
    client_id="NODE01_PC_SUB_TEST"
)

client.on_connect = on_connect
client.on_message = on_message


print("Connecting to broker...")

client.connect(BROKER, PORT)

print("Waiting for MQTT messages...")

client.loop_forever()