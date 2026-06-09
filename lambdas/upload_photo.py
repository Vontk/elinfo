import json, os, boto3, base64, time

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
        body = json.loads(event.get("body") or "{}")
        thing_name = body.get("thingName", "cultivo-esp32")
        timestamp = body.get("timestamp", int(time.time()))
        image_b64 = body.get("image", "")
        image_bytes = base64.b64decode(image_b64)

        bucket = os.environ["S3_BUCKET"]
        key = f"{thing_name}/latest.jpg"
        s3 = boto3.client("s3", region_name=os.environ["AWS_REGION_NAME"])
        s3.put_object(Bucket=bucket, Key=key, Body=image_bytes,
                      ContentType="image/jpeg")

        url = f"https://{bucket}.s3.{os.environ['AWS_REGION_NAME']}.amazonaws.com/{key}"

        db = boto3.resource("dynamodb", region_name=os.environ["AWS_REGION_NAME"])
        table = db.Table(os.environ["DYNAMO_TABLE_PHOTO"])
        table.put_item(Item={"thingName": thing_name, "timestamp": timestamp, "url": url})

        return {"statusCode": 201, "headers": HEADERS, "body": json.dumps({"url": url, "timestamp": timestamp})}
    except Exception as e:
        return {"statusCode": 500, "headers": HEADERS, "body": json.dumps({"error": str(e)})}
