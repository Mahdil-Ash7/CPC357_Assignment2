import paho.mqtt.client as mqtt
import firebase_admin
from firebase_admin import credentials, firestore
import json

# 1. Firebase setup
cred = credentials.Certificate("service-account.json")
firebase_admin.initialize_app(cred)
db = firestore.client()

# 2. Callback
    def on_message(client, userdata, msg):
        try:
            # Decode the raw message
            payload = msg.payload.decode("utf-8")
            
            # Parse the JSON string into a Python Dictionary
            data = json.loads(payload)

            # --- printing data in vm---
            print("\n--- NEW MESSAGE RECEIVED ---")
            print(f"Full Payload: {payload}")
            print("Extracted Data:")
            print(f"   [+] Bin ID:      {data.get('binId')}")
            print(f"   [+] Fill Level:  {data.get('fillLevel')}%")
            print("----------------------------")

            # Save to Firestore
            db.collection('dustbins').document(data['binId']).set({
                'binId': data['binId'],
                'fillLevel': data['fillLevel'],
                'timestamp': firestore.SERVER_TIMESTAMP
            })
            print("Status: Saved to Firestore successfully.")

        except Exception as e:
            print(f"Error parsing data: {e}")

# 3. Secure connection start here
client = mqtt.Client()
client.username_pw_set("student", "usm2026") # authentication added here
client.on_message = on_message

client.connect("localhost", 1883, 60)
client.subscribe("dustbin/data")

print("Secure Bridge Running...")
client.loop_forever()