import boto3, json

db = boto3.resource("dynamodb", region_name="us-east-1")
table = db.Table("CropLibrary")

crops = [
  {"cropType":"tomate","stage":"germinacion","temp_target":22,"hum_air_target":80,"hum_soil_target":70,"led_on":True,"luz_desde":"08:00","luz_hasta":"20:00","description":"Sustrato húmedo, temperatura estable, luz suave"},
  {"cropType":"tomate","stage":"vegetativo","temp_target":24,"hum_air_target":65,"hum_soil_target":60,"led_on":True,"luz_desde":"06:00","luz_hasta":"22:00","description":"Crecimiento activo, luz intensa 16hs/día"},
  {"cropType":"tomate","stage":"floracion","temp_target":22,"hum_air_target":55,"hum_soil_target":50,"led_on":True,"luz_desde":"06:00","luz_hasta":"22:00","description":"Reducir humedad para favorecer polinización"},
  {"cropType":"lechuga","stage":"germinacion","temp_target":18,"hum_air_target":85,"hum_soil_target":75,"led_on":True,"luz_desde":"08:00","luz_hasta":"20:00","description":"Temperatura fresca, mucha humedad inicial"},
  {"cropType":"lechuga","stage":"crecimiento","temp_target":20,"hum_air_target":70,"hum_soil_target":65,"led_on":True,"luz_desde":"07:00","luz_hasta":"21:00","description":"Luz moderada 14hs/día, riego frecuente"},
  {"cropType":"lechuga","stage":"cosecha","temp_target":18,"hum_air_target":65,"hum_soil_target":55,"led_on":True,"luz_desde":"07:00","luz_hasta":"21:00","description":"Reducir temperatura y riego 2-3 días antes de cosechar"},
  {"cropType":"albahaca","stage":"germinacion","temp_target":24,"hum_air_target":75,"hum_soil_target":70,"led_on":True,"luz_desde":"08:00","luz_hasta":"20:00","description":"Temperatura cálida para germinación rápida"},
  {"cropType":"albahaca","stage":"crecimiento","temp_target":25,"hum_air_target":60,"hum_soil_target":55,"led_on":True,"luz_desde":"06:00","luz_hasta":"22:00","description":"Mucha luz, riego moderado"},
]

with table.batch_writer() as batch:
    for item in crops:
        batch.put_item(Item=item)
        print(f"  OK {item['cropType']} / {item['stage']}")

print("Todos los cultivos cargados.")
