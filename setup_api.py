import boto3, json, time

region = "us-east-1"
account = "048333962193"
apigw = boto3.client("apigateway", region_name=region)
lmb   = boto3.client("lambda", region_name=region)

# Crear la API
api = apigw.create_rest_api(name="cultivo-api", description="Cultivo IoT API")
api_id = api["id"]
print(f"API ID: {api_id}")

root_id = apigw.get_resources(restApiId=api_id)["items"][0]["id"]

def make_resource(parent_id, path_part):
    r = apigw.create_resource(restApiId=api_id, parentId=parent_id, pathPart=path_part)
    return r["id"]

def add_method(resource_id, http_method, lambda_name):
    fn_arn = f"arn:aws:lambda:{region}:{account}:function:cultivo-{lambda_name}"
    apigw.put_method(restApiId=api_id, resourceId=resource_id,
                     httpMethod=http_method, authorizationType="NONE")
    apigw.put_integration(restApiId=api_id, resourceId=resource_id,
                          httpMethod=http_method, type="AWS_PROXY",
                          integrationHttpMethod="POST", uri=
                          f"arn:aws:apigateway:{region}:lambda:path/2015-03-31/functions/{fn_arn}/invocations")
    lmb.add_permission(FunctionName=f"cultivo-{lambda_name}",
                       StatementId=f"apigw-{lambda_name}-{http_method}",
                       Action="lambda:InvokeFunction", Principal="apigateway.amazonaws.com",
                       SourceArn=f"arn:aws:execute-api:{region}:{account}:{api_id}/*/*")

def add_options(resource_id):
    try:
        apigw.put_method(restApiId=api_id, resourceId=resource_id,
                         httpMethod="OPTIONS", authorizationType="NONE")
        apigw.put_integration(restApiId=api_id, resourceId=resource_id,
                              httpMethod="OPTIONS", type="MOCK",
                              requestTemplates={"application/json": '{"statusCode": 200}'})
        apigw.put_method_response(restApiId=api_id, resourceId=resource_id,
                                  httpMethod="OPTIONS", statusCode="200",
                                  responseParameters={
                                      "method.response.header.Access-Control-Allow-Headers": False,
                                      "method.response.header.Access-Control-Allow-Methods": False,
                                      "method.response.header.Access-Control-Allow-Origin": False})
        apigw.put_integration_response(restApiId=api_id, resourceId=resource_id,
                                       httpMethod="OPTIONS", statusCode="200",
                                       responseParameters={
                                           "method.response.header.Access-Control-Allow-Headers": "'Content-Type'",
                                           "method.response.header.Access-Control-Allow-Methods": "'GET,POST,DELETE,OPTIONS'",
                                           "method.response.header.Access-Control-Allow-Origin": "'*'"})
    except Exception as e:
        print(f"OPTIONS warning: {e}")

# /readings
r_readings = make_resource(root_id, "readings")
add_method(r_readings, "GET", "get_readings")
add_options(r_readings)
print("  /readings OK")

# /crops
r_crops = make_resource(root_id, "crops")
add_method(r_crops, "GET", "get_crops")
add_method(r_crops, "POST", "create_crop")
add_options(r_crops)
print("  /crops OK")

# /crops/{cropType}
r_croptype = make_resource(r_crops, "{cropType}")
add_options(r_croptype)
print("  /crops/{cropType} OK")

# /crops/{cropType}/{stage}
r_stage = make_resource(r_croptype, "{stage}")
add_method(r_stage, "GET", "get_crop_stage")
add_method(r_stage, "DELETE", "delete_crop")
add_options(r_stage)
print("  /crops/{cropType}/{stage} OK")

# /crops/{cropType}/{stage}/activate
r_activate = make_resource(r_stage, "activate")
add_method(r_activate, "POST", "activate_stage")
add_options(r_activate)
print("  /crops/{cropType}/{stage}/activate OK")

# /photo
r_photo = make_resource(root_id, "photo")
add_method(r_photo, "POST", "upload_photo")
add_options(r_photo)
print("  /photo OK")

# /photo/latest
r_latest = make_resource(r_photo, "latest")
add_method(r_latest, "GET", "get_latest_photo")
add_options(r_latest)
print("  /photo/latest OK")

# Deploy
apigw.create_deployment(restApiId=api_id, stageName="prod")
print(f"\n API URL: https://{api_id}.execute-api.{region}.amazonaws.com/prod")
print(f"   Guarda esta URL - la necesitan el frontend y el ESP32")
