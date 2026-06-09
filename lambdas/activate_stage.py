import json, os, boto3

HEADERS = {
    "Content-Type": "application/json",
    "Access-Control-Allow-Origin": "*",
    "Access-Control-Allow-Headers": "Content-Type",
    "Access-Control-Allow-Methods": "GET,POST,DELETE,OPTIONS"
}

def handler(event, context):
    if event.get("httpMethod") == "OPTIONS":
        return {"statusCode": 200, "headers": HEADERS, "body": ""}
    try:
        pp = event.get("pathParameters") or {}
        crop_type = pp.get("cropType")
        stage = pp.get("stage")
        body = json.loads(event.get("body") or "{}")
        thing_name = body.get("thingName", "cultivo-esp32")

        db = boto3.resource("dynamodb", region_name=os.environ["AWS_REGION_NAME"])
        table = db.Table(os.environ["DYNAMO_TABLE_CROPS"])
        resp = table.get_item(Key={"cropType": crop_type, "stage": stage})
        item = resp.get("Item")
        if not item:
            return {"statusCode": 404, "headers": HEADERS, "body": json.dumps({"error": "stage not found"})}

        desired = {
            "temp_target":     item.get("temp_target"),
            "hum_air_target":  item.get("hum_air_target"),
            "hum_soil_target": item.get("hum_soil_target"),
            "led_on":          item.get("led_on", True),
            "luz_desde":       item.get("luz_desde", "00:00"),
            "luz_hasta":       item.get("luz_hasta", "23:59"),
            "system_enabled":  True
        }

        iot = boto3.client("iot-data",
            region_name=os.environ["AWS_REGION_NAME"],
            endpoint_url=f"https://{os.environ['IOT_ENDPOINT']}"
        )
        iot.update_thing_shadow(
            thingName=thing_name,
            payload=json.dumps({"state": {"desired": desired}})
        )
        return {"statusCode": 200, "headers": HEADERS, "body": json.dumps({"status": "ok"})}
    except Exception as e:
        return {"statusCode": 500, "headers": HEADERS, "body": json.dumps({"error": str(e)})}
