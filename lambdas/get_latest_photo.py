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
        params = event.get("queryStringParameters") or {}
        thing_name = params.get("thingName", "cultivo-esp32")
        db = boto3.resource("dynamodb", region_name=os.environ["AWS_REGION_NAME"])
        table = db.Table(os.environ["DYNAMO_TABLE_PHOTO"])
        resp = table.get_item(Key={"thingName": thing_name})
        item = resp.get("Item")
        if not item:
            return {"statusCode": 200, "headers": HEADERS, "body": json.dumps({"url": None})}
        return {"statusCode": 200, "headers": HEADERS, "body": json.dumps({"url": item["url"], "timestamp": item["timestamp"]}, default=str)}
    except Exception as e:
        return {"statusCode": 500, "headers": HEADERS, "body": json.dumps({"error": str(e)})}
