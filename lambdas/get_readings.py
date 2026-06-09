import json, os, boto3
from boto3.dynamodb.conditions import Key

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
        thing = params.get("thingName", "cultivo-esp32")
        limit = int(params.get("limit", 100))
        db = boto3.resource("dynamodb", region_name=os.environ["AWS_REGION_NAME"])
        table = db.Table(os.environ["DYNAMO_TABLE_READINGS"])
        resp = table.query(
            KeyConditionExpression=Key("thingName").eq(thing),
            ScanIndexForward=False,
            Limit=limit
        )
        return {"statusCode": 200, "headers": HEADERS, "body": json.dumps(resp["Items"], default=str)}
    except Exception as e:
        return {"statusCode": 500, "headers": HEADERS, "body": json.dumps({"error": str(e)})}
