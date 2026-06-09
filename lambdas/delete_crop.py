import json, os, boto3

HEADERS = {
    "Content-Type": "application/json",
    "Access-Control-Allow-Origin": "*",
    "Access-Control-Allow-Headers": "Content-Type",
    "Access-Control-Allow-Methods": "GET,POST,DELETE,OPTIONS"
}

PROTECTED = ["tomate", "lechuga", "albahaca"]

def handler(event, context):
    if event.get("httpMethod") == "OPTIONS":
        return {"statusCode": 200, "headers": HEADERS, "body": ""}
    try:
        pp = event.get("pathParameters") or {}
        crop_type = pp.get("cropType")
        stage = pp.get("stage")
        if crop_type in PROTECTED:
            return {"statusCode": 403, "headers": HEADERS, "body": json.dumps({"error": "cannot delete built-in crops"})}
        db = boto3.resource("dynamodb", region_name=os.environ["AWS_REGION_NAME"])
        table = db.Table(os.environ["DYNAMO_TABLE_CROPS"])
        table.delete_item(Key={"cropType": crop_type, "stage": stage})
        return {"statusCode": 200, "headers": HEADERS, "body": json.dumps({"status": "deleted"})}
    except Exception as e:
        return {"statusCode": 500, "headers": HEADERS, "body": json.dumps({"error": str(e)})}
