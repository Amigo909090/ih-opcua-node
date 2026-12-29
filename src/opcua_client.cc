#include "opcua_client.h"
#include <openssl/err.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif
#include <iostream>
#include <sstream>
#include <fstream>
#include <filesystem>

static std::string getLocalHostname() {
#ifdef _WIN32
    char buf[256];
    DWORD size = sizeof(buf);
    if (GetComputerNameA(buf, &size)) {
        return std::string(buf, size);
    }
    return "localhost";
#else
    char buf[256];
    if (gethostname(buf, sizeof(buf)) == 0) {
        buf[sizeof(buf) - 1] = '\0';
        return std::string(buf);
    }
    return "localhost";
#endif
}

Napi::FunctionReference OPCUAClient::constructor;

// ==================== ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ====================

// Вспомогательная функция для чтения файла в UA_ByteString
static UA_ByteString loadFileToByteString(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) return UA_BYTESTRING_NULL;
    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);
    UA_ByteString bs = UA_BYTESTRING_NULL;
    if (UA_ByteString_allocBuffer(&bs, static_cast<size_t>(size)) != UA_STATUSCODE_GOOD) return UA_BYTESTRING_NULL;
    if (!file.read(reinterpret_cast<char*>(bs.data), size)) {
        UA_ByteString_clear(&bs);
        return UA_BYTESTRING_NULL;
    }
    return bs;
}

static int64_t steady_clock_ms() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

// Callback для подписок
static void DataChangeCallback(UA_Client *client, UA_UInt32 subId, void *subContext,
                               UA_UInt32 monId, void *monContext, UA_DataValue *value) {
    OPCUAClient* opcClient = static_cast<OPCUAClient*>(subContext);
    if (!opcClient) return;

    Napi::ThreadSafeFunction tsfn = opcClient->GetTSFN();

    int64_t tsMs = 0;
    if (value) {
        if (value->hasSourceTimestamp) {
            tsMs = UA_DateTime_toUnixTime(value->sourceTimestamp) * 1000;
        } else if (value->hasServerTimestamp) {
            tsMs = UA_DateTime_toUnixTime(value->serverTimestamp) * 1000;
        }
    }

    uint32_t statusCode = (value && value->hasStatus)
        ? static_cast<uint32_t>(value->status)
        : 0;
    uint32_t quality  = statusCode;
    uint32_t chstatus = statusCode;

    if (!value || !value->hasValue || UA_Variant_isEmpty(&value->value)) {
        tsfn.NonBlockingCall([monId, tsMs, quality, chstatus](Napi::Env env, Napi::Function jsCallback) {
            Napi::Object obj = Napi::Object::New(env);
            obj.Set("monitoredItemId", Napi::Number::New(env, monId));
            obj.Set("value",   env.Null());
            obj.Set("ts",      Napi::Number::New(env, static_cast<double>(tsMs)));
            obj.Set("quality", Napi::Number::New(env, quality));
            obj.Set("chstatus",Napi::Number::New(env, chstatus));
            jsCallback.Call({Napi::String::New(env, "data"), obj});
        });
        return;
    }

    if (UA_Variant_hasScalarType(&value->value, &UA_TYPES[UA_TYPES_BOOLEAN])) {
        bool val = *(UA_Boolean*)value->value.data;
        tsfn.NonBlockingCall([monId, val, tsMs, quality, chstatus](Napi::Env env, Napi::Function jsCallback) {
            Napi::Object obj = Napi::Object::New(env);
            obj.Set("monitoredItemId", Napi::Number::New(env, monId));
            obj.Set("value",    Napi::Boolean::New(env, val));
            obj.Set("ts",       Napi::Number::New(env, static_cast<double>(tsMs)));
            obj.Set("quality",  Napi::Number::New(env, quality));
            obj.Set("chstatus", Napi::Number::New(env, chstatus));
            jsCallback.Call({Napi::String::New(env, "data"), obj});
        });
    } else if (UA_Variant_hasScalarType(&value->value, &UA_TYPES[UA_TYPES_DOUBLE])) {
        double val = *(UA_Double*)value->value.data;
        tsfn.NonBlockingCall([monId, val, tsMs, quality, chstatus](Napi::Env env, Napi::Function jsCallback) {
            Napi::Object obj = Napi::Object::New(env);
            obj.Set("monitoredItemId", Napi::Number::New(env, monId));
            obj.Set("value",    Napi::Number::New(env, val));
            obj.Set("ts",       Napi::Number::New(env, static_cast<double>(tsMs)));
            obj.Set("quality",  Napi::Number::New(env, quality));
            obj.Set("chstatus", Napi::Number::New(env, chstatus));
            jsCallback.Call({Napi::String::New(env, "data"), obj});
        });
    } else if (UA_Variant_hasScalarType(&value->value, &UA_TYPES[UA_TYPES_FLOAT])) {
        double val = (double)*(UA_Float*)value->value.data;
        tsfn.NonBlockingCall([monId, val, tsMs, quality, chstatus](Napi::Env env, Napi::Function jsCallback) {
            Napi::Object obj = Napi::Object::New(env);
            obj.Set("monitoredItemId", Napi::Number::New(env, monId));
            obj.Set("value",    Napi::Number::New(env, val));
            obj.Set("ts",       Napi::Number::New(env, static_cast<double>(tsMs)));
            obj.Set("quality",  Napi::Number::New(env, quality));
            obj.Set("chstatus", Napi::Number::New(env, chstatus));
            jsCallback.Call({Napi::String::New(env, "data"), obj});
        });
    } else if (UA_Variant_hasScalarType(&value->value, &UA_TYPES[UA_TYPES_INT32])) {
        int32_t val = *(UA_Int32*)value->value.data;
        tsfn.NonBlockingCall([monId, val, tsMs, quality, chstatus](Napi::Env env, Napi::Function jsCallback) {
            Napi::Object obj = Napi::Object::New(env);
            obj.Set("monitoredItemId", Napi::Number::New(env, monId));
            obj.Set("value",    Napi::Number::New(env, val));
            obj.Set("ts",       Napi::Number::New(env, static_cast<double>(tsMs)));
            obj.Set("quality",  Napi::Number::New(env, quality));
            obj.Set("chstatus", Napi::Number::New(env, chstatus));
            jsCallback.Call({Napi::String::New(env, "data"), obj});
        });
    } else if (UA_Variant_hasScalarType(&value->value, &UA_TYPES[UA_TYPES_INT64])) {
        int64_t val = *(UA_Int64*)value->value.data;
        tsfn.NonBlockingCall([monId, val, tsMs, quality, chstatus](Napi::Env env, Napi::Function jsCallback) {
            Napi::Object obj = Napi::Object::New(env);
            obj.Set("monitoredItemId", Napi::Number::New(env, monId));
            obj.Set("value",    Napi::Number::New(env, (double)val));
            obj.Set("ts",       Napi::Number::New(env, static_cast<double>(tsMs)));
            obj.Set("quality",  Napi::Number::New(env, quality));
            obj.Set("chstatus", Napi::Number::New(env, chstatus));
            jsCallback.Call({Napi::String::New(env, "data"), obj});
        });
    } else if (UA_Variant_hasScalarType(&value->value, &UA_TYPES[UA_TYPES_STRING])) {
        UA_String* s = (UA_String*)value->value.data;
        std::string str((char*)s->data, s->length);
        tsfn.NonBlockingCall([monId, str, tsMs, quality, chstatus](Napi::Env env, Napi::Function jsCallback) {
            Napi::Object obj = Napi::Object::New(env);
            obj.Set("monitoredItemId", Napi::Number::New(env, monId));
            obj.Set("value",    Napi::String::New(env, str));
            obj.Set("ts",       Napi::Number::New(env, static_cast<double>(tsMs)));
            obj.Set("quality",  Napi::Number::New(env, quality));
            obj.Set("chstatus", Napi::Number::New(env, chstatus));
            jsCallback.Call({Napi::String::New(env, "data"), obj});
        });
    } else {
        // Неподдерживаемый тип — шлём null, чтобы качество/ts всё равно дошли
        tsfn.NonBlockingCall([monId, tsMs, quality, chstatus](Napi::Env env, Napi::Function jsCallback) {
            Napi::Object obj = Napi::Object::New(env);
            obj.Set("monitoredItemId", Napi::Number::New(env, monId));
            obj.Set("value",    env.Null());
            obj.Set("ts",       Napi::Number::New(env, static_cast<double>(tsMs)));
            obj.Set("quality",  Napi::Number::New(env, quality));
            obj.Set("chstatus", Napi::Number::New(env, chstatus));
            jsCallback.Call({Napi::String::New(env, "data"), obj});
        });
    }
}

// Callback для истории
struct HistoryReadContext {
    std::vector<double> values;
    std::vector<int64_t> timestamps;
    UA_StatusCode statusCode = UA_STATUSCODE_GOOD;
};

static UA_Boolean HistoryReadCallback(UA_Client *client, const UA_NodeId *nodeId,
                                       UA_Boolean moreDataAvailable,
                                       const UA_ExtensionObject *data, void *context) {
    HistoryReadContext *ctx = static_cast<HistoryReadContext*>(context);
    if (!data || !ctx) return true;

    if (data->encoding != UA_EXTENSIONOBJECT_DECODED) {
        printf("[HistoryRead] Object is not decoded\n");
        ctx->statusCode = UA_STATUSCODE_BADINTERNALERROR;
        return true;
    }

    // ПРАВИЛЬНОЕ сравнение: по указателю на тип, а не по numeric identifier
    if (data->content.decoded.type != &UA_TYPES[UA_TYPES_HISTORYDATA]) {
        printf("[HistoryRead] Unexpected type (not HistoryData)\n");
        ctx->statusCode = UA_STATUSCODE_BADINTERNALERROR;
        return true;
    }

    UA_HistoryData *historyData = static_cast<UA_HistoryData*>(data->content.decoded.data);
    if (!historyData) {
        ctx->statusCode = UA_STATUSCODE_BADINTERNALERROR;
        return true;
    }

    for (size_t i = 0; i < historyData->dataValuesSize; ++i) {
        UA_DataValue *dv = &historyData->dataValues[i];
        if (!dv->hasValue || UA_Variant_isEmpty(&dv->value)) continue;

        int64_t ts = 0;
        if (dv->hasSourceTimestamp) {
            ts = UA_DateTime_toUnixTime(dv->sourceTimestamp);
        } else if (dv->hasServerTimestamp) {
            ts = UA_DateTime_toUnixTime(dv->serverTimestamp);
        }
        ctx->timestamps.push_back(ts);

        if (UA_Variant_hasScalarType(&dv->value, &UA_TYPES[UA_TYPES_DOUBLE])) {
            ctx->values.push_back(*(UA_Double*)dv->value.data);
        } else if (UA_Variant_hasScalarType(&dv->value, &UA_TYPES[UA_TYPES_FLOAT])) {
            ctx->values.push_back(*(UA_Float*)dv->value.data);
        } else if (UA_Variant_hasScalarType(&dv->value, &UA_TYPES[UA_TYPES_INT32])) {
            ctx->values.push_back(static_cast<double>(*(UA_Int32*)dv->value.data));
        } else if (UA_Variant_hasScalarType(&dv->value, &UA_TYPES[UA_TYPES_BOOLEAN])) {
            ctx->values.push_back(*(UA_Boolean*)dv->value.data ? 1.0 : 0.0);
        } else {
            ctx->values.push_back(0.0);
        }
    }
    return true;
}

Napi::Object OPCUAClient::Init(Napi::Env env, Napi::Object exports) {
    Napi::Function func = DefineClass(env, "OPCUAClient", {
        InstanceMethod("connect", &OPCUAClient::Connect),
        InstanceMethod("disconnect", &OPCUAClient::Disconnect),
        InstanceMethod("read", &OPCUAClient::Read),
        InstanceMethod("write", &OPCUAClient::Write),
        InstanceMethod("callMethod", &OPCUAClient::CallMethod),
        InstanceMethod("browse", &OPCUAClient::Browse),
        InstanceMethod("browseRecursive", &OPCUAClient::BrowseRecursive),
        InstanceMethod("subscribe", &OPCUAClient::Subscribe),
        InstanceMethod("readHistory", &OPCUAClient::ReadHistory),
        InstanceMethod("getStatus", &OPCUAClient::GetStatus),
        InstanceMethod("createSubscription", &OPCUAClient::CreateSubscription),
        InstanceMethod("addMonitoredItems", &OPCUAClient::AddMonitoredItems),
        InstanceMethod("deleteSubscription",  &OPCUAClient::DeleteSubscription),
        InstanceMethod("unsubscribe", &OPCUAClient::DeleteMonitoredItems),
    });
    constructor = Napi::Persistent(func);
    constructor.SuppressDestruct();
    exports.Set("OPCUAClient", func);
    return exports;
}

OPCUAClient::OPCUAClient(const Napi::CallbackInfo& info) : Napi::ObjectWrap<OPCUAClient>(info) {
    client = nullptr;
    running = false;
    connected = false;

    if (info.Length() < 1 || !info[0].IsFunction()) {
        Napi::TypeError::New(info.Env(), "Expected a callback function").ThrowAsJavaScriptException();
        return;
    }

    Napi::Function emit = info[0].As<Napi::Function>();
    tsfn = Napi::ThreadSafeFunction::New(
        info.Env(), emit, "OPCUAClientTSFN", 0, 1, [](Napi::Env) {}
    );
}

OPCUAClient::~OPCUAClient() {
    StopIterate();
    if (client) { UA_Client_delete(client); client = nullptr; }
    tsfn.Release();
}

Napi::Value OPCUAClient::Connect(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (info.Length() < 1 || !info[0].IsObject()) {
        Napi::TypeError::New(env, "Expected an object").ThrowAsJavaScriptException();
        return env.Undefined();
    }

    Napi::Object params = info[0].As<Napi::Object>();
    std::string url = params.Get("url").As<Napi::String>().Utf8Value();

    // --- Логин / пароль ---
    std::string username = "";
    if (params.Has("username") && params.Get("username").IsString())
        username = params.Get("username").As<Napi::String>().Utf8Value();
    std::string password = "";
    if (params.Has("password") && params.Get("password").IsString())
        password = params.Get("password").As<Napi::String>().Utf8Value();

    // --- Сертификаты клиента ---
    std::string certPath = "";
    std::string keyPath = "";
    if (params.Has("certPath") && params.Get("certPath").IsString() &&
        params.Has("keyPath") && params.Get("keyPath").IsString()) {
        certPath = params.Get("certPath").As<Napi::String>().Utf8Value();
        keyPath = params.Get("keyPath").As<Napi::String>().Utf8Value();
    }

    // --- Сертификат сервера (для trustList) ---
    std::string serverCertPath = "";
    if (params.Has("serverCertPath") && params.Get("serverCertPath").IsString())
        serverCertPath = params.Get("serverCertPath").As<Napi::String>().Utf8Value();

    // --- Доверять сертификату сервера ---
    bool trustServerCert = true;
    if (params.Has("trustServerCert") && params.Get("trustServerCert").IsBoolean()) {
        trustServerCert = params.Get("trustServerCert").As<Napi::Boolean>().Value();
    }
    printf("[DEBUG] trustServerCert = %s\n", trustServerCert ? "true" : "false");

    // --- ApplicationURI ---
    std::string applicationUri = "";
    if (params.Has("applicationUri") && params.Get("applicationUri").IsString()) {
        applicationUri = params.Get("applicationUri").As<Napi::String>().Utf8Value();
        printf("[DEBUG] ApplicationURI from JS: %s\n", applicationUri.c_str());
    }

    // --- Режим и политика безопасности из JS ---
    std::string securityModeStr = "None";
    if (params.Has("securityMode") && params.Get("securityMode").IsString()) {
        securityModeStr = params.Get("securityMode").As<Napi::String>().Utf8Value();
    }
    std::string securityPolicyStr = "None";
    if (params.Has("securityPolicy") && params.Get("securityPolicy").IsString()) {
        securityPolicyStr = params.Get("securityPolicy").As<Napi::String>().Utf8Value();
    }

    UA_MessageSecurityMode targetSecurityMode = UA_MESSAGESECURITYMODE_NONE;
    if (securityModeStr == "Sign") targetSecurityMode = UA_MESSAGESECURITYMODE_SIGN;
    else if (securityModeStr == "SignAndEncrypt") targetSecurityMode = UA_MESSAGESECURITYMODE_SIGNANDENCRYPT;

    std::string targetPolicyFull = "http://opcfoundation.org/UA/SecurityPolicy#None";
    if (securityPolicyStr != "None" && !securityPolicyStr.empty()) {
        if (securityPolicyStr.rfind("http", 0) == 0) {
            targetPolicyFull = securityPolicyStr;
        } else {
            targetPolicyFull = "http://opcfoundation.org/UA/SecurityPolicy#" + securityPolicyStr;
        }
    }
    printf("[DEBUG] Requested security: mode=%s, policy=%s\n",
           securityModeStr.c_str(), targetPolicyFull.c_str());

    std::lock_guard<std::recursive_mutex> lock(clientMutex);
    if (client) {
        UA_Client_delete(client);
        client = nullptr;
    }

    // =====================================================================
    // 1. ПОЛУЧАЕМ POLICYID И СЕРТИФИКАТ СЕРВЕРА ЧЕРЕЗ GETENDPOINTS
    // =====================================================================
    UA_UserTokenPolicy* serverUsernamePolicy = nullptr;
    UA_UserTokenPolicy* serverCertificatePolicy = nullptr;
    UA_ByteString extractedServerCertificate = UA_BYTESTRING_NULL;
    UA_Byte serverSecurityLevel = 0;
    UA_EndpointDescription* endpoints = nullptr;
    size_t endpointsSize = 0;

    UA_Client* tempClient = UA_Client_new();
    UA_ClientConfig* tempConfig = UA_Client_getConfig(tempClient);
    UA_ClientConfig_setDefault(tempConfig);
    UA_CertificateGroup_AcceptAll(&tempConfig->certificateVerification);

    UA_EndpointDescription_clear(&tempConfig->endpoint);
    UA_EndpointDescription_init(&tempConfig->endpoint);
    tempConfig->endpoint.endpointUrl = UA_STRING_ALLOC(url.c_str());
    tempConfig->endpoint.securityMode = UA_MESSAGESECURITYMODE_NONE;
    tempConfig->endpoint.securityPolicyUri = UA_STRING_ALLOC("http://opcfoundation.org/UA/SecurityPolicy#None");

    UA_StatusCode getRes = UA_Client_getEndpoints(tempClient, url.c_str(), &endpointsSize, &endpoints);
    UA_Client_delete(tempClient);

    if (getRes == UA_STATUSCODE_GOOD) {
        UA_String targetPolicy = UA_STRING((char*)targetPolicyFull.c_str());

        for (size_t i = 0; i < endpointsSize; i++) {
            if (endpoints[i].securityMode == targetSecurityMode &&
                UA_String_equal(&endpoints[i].securityPolicyUri, &targetPolicy)) {

                if (endpoints[i].serverCertificate.length > 0 && extractedServerCertificate.length == 0) {
                    UA_ByteString_copy(&endpoints[i].serverCertificate, &extractedServerCertificate);
                }
                serverSecurityLevel = endpoints[i].securityLevel;

                for (size_t j = 0; j < endpoints[i].userIdentityTokensSize; j++) {
                    auto &pol = endpoints[i].userIdentityTokens[j];
                    if (pol.tokenType == UA_USERTOKENTYPE_USERNAME && !serverUsernamePolicy) {
                        serverUsernamePolicy = &pol;
                        printf("[DEBUG] Dynamic USERNAME policyId: %.*s\n",
                               (int)pol.policyId.length, pol.policyId.data);
                    } else if (pol.tokenType == UA_USERTOKENTYPE_CERTIFICATE && !serverCertificatePolicy) {
                        serverCertificatePolicy = &pol;
                        printf("[DEBUG] Dynamic CERTIFICATE policyId: %.*s\n",
                               (int)pol.policyId.length, pol.policyId.data);
                    }
                }
                break; // нашли нужный эндпоинт
            }
        }
        UA_Array_delete(endpoints, endpointsSize, &UA_TYPES[UA_TYPES_ENDPOINTDESCRIPTION]);
    } else {
        printf("[DEBUG] GetEndpoints failed: 0x%08X. Using fallbacks.\n", getRes);
    }

    // =====================================================================
    // 2. ИНИЦИАЛИЗАЦИЯ ОСНОВНОГО КЛИЕНТА
    // =====================================================================
    client = UA_Client_new();
    UA_ClientConfig* config = UA_Client_getConfig(client);
    UA_ClientConfig_setDefault(config);

    connectionUrl = url;
    connectionUsername = username;
    connectionPassword = password;
    connectionUseUsername = !username.empty() && !password.empty();
    shouldReconnect = false;
    isReconnecting = false;
    reconnectAttempts = 0;
    lastReconnectAttempt = 0;
    disconnectEventSent = false;
    autoReconnectEnabled = true;

    // Короче timeout — быстрее reconnect при мёртвом сервере
    config->timeout = 2000;

    config->stateCallback = &OPCUAClient::OnClientStateChange;
    config->clientContext = this;

    UA_ByteString finalServerCert = UA_BYTESTRING_NULL;
    if (!serverCertPath.empty()) {
        finalServerCert = loadFileToByteString(serverCertPath);
    } else if (extractedServerCertificate.length > 0) {
        UA_ByteString_copy(&extractedServerCertificate, &finalServerCert);
    }

    // --- Настройка шифрования (сертификат/ключ клиента) ---
    if (!certPath.empty() && !keyPath.empty()) {
        UA_ByteString certificate = loadFileToByteString(certPath);
        UA_ByteString privateKey = loadFileToByteString(keyPath);

        UA_ByteString trustList[1];
        size_t trustListSize = 0;
        if (finalServerCert.length > 0) {
            trustList[0] = finalServerCert;
            trustListSize = 1;
        }

        UA_ClientConfig_setDefaultEncryption(
            config, certificate, privateKey, trustList, trustListSize, nullptr, 0);
        UA_ByteString_clear(&certificate);
        UA_ByteString_clear(&privateKey);

        if (trustServerCert) {
            UA_CertificateGroup_AcceptAll(&config->certificateVerification);
            printf("[DEBUG] Trust server cert: YES (AcceptAll)\n");
        } else {
            printf("[DEBUG] Trust server cert: NO (strict verification, trustListSize=%zu)\n",
                   trustListSize);
        }
    } else {
        if (trustServerCert) {
            UA_CertificateGroup_AcceptAll(&config->certificateVerification);
        }
        printf("[DEBUG] No client cert, trustServerCert=%s\n",
               trustServerCert ? "true" : "false");
    }

    // --- ApplicationURI ---
    UA_String_clear(&config->clientDescription.applicationUri);
    if (!applicationUri.empty()) {
        config->clientDescription.applicationUri = UA_STRING_ALLOC(applicationUri.c_str());
    } else {
        std::string hostname = getLocalHostname();
        std::string uri = std::string("urn:") + hostname + ":NodeOPCUA-Client";
        config->clientDescription.applicationUri = UA_STRING_ALLOC(uri.c_str());
        printf("[DEBUG] ApplicationURI auto from hostname: %s\n", uri.c_str());
    }

    // =====================================================================
    // 3. НАСТРОЙКА ENDPOINT
    // =====================================================================
    bool needForceEndpoint = (targetSecurityMode != UA_MESSAGESECURITYMODE_NONE)
                          || (!username.empty() && !password.empty())
                          || (!certPath.empty() && !keyPath.empty());

    if (needForceEndpoint) {
        UA_EndpointDescription_clear(&config->endpoint);
        UA_EndpointDescription_init(&config->endpoint);
        config->endpoint.endpointUrl = UA_STRING_ALLOC(url.c_str());
        config->endpoint.securityLevel = serverSecurityLevel > 0 ? serverSecurityLevel : 3;

        config->endpoint.securityMode = targetSecurityMode;
        UA_String_clear(&config->endpoint.securityPolicyUri);
        config->endpoint.securityPolicyUri = UA_STRING_ALLOC(targetPolicyFull.c_str());

        if (finalServerCert.length > 0) {
            UA_ByteString_copy(&finalServerCert, &config->endpoint.serverCertificate);
        }

        config->endpoint.userIdentityTokensSize = 1;
        config->endpoint.userIdentityTokens =
            (UA_UserTokenPolicy*)UA_malloc(sizeof(UA_UserTokenPolicy));
        UA_UserTokenPolicy_init(&config->endpoint.userIdentityTokens[0]);
        UA_UserTokenPolicy* token = &config->endpoint.userIdentityTokens[0];

        if (!username.empty() && !password.empty()) {
            // === UserNameToken ===
            token->tokenType = UA_USERTOKENTYPE_USERNAME;
            if (serverUsernamePolicy) {
                UA_String_copy(&serverUsernamePolicy->policyId, &token->policyId);
                UA_String_copy(&serverUsernamePolicy->securityPolicyUri, &token->securityPolicyUri);
                printf("[DEBUG] UserTokenPolicy: USERNAME policyId=%.*s\n",
                       (int)token->policyId.length, token->policyId.data);
            } else {
                token->policyId = UA_STRING_ALLOC("usernamePassword_0");
                UA_String_clear(&token->securityPolicyUri);
                printf("[DEBUG] UserTokenPolicy: USERNAME fallback policyId=usernamePassword_0\n");
            }
        } else if (!certPath.empty() && !keyPath.empty()) {
            // === X509 ===
            token->tokenType = UA_USERTOKENTYPE_CERTIFICATE;
            if (serverCertificatePolicy) {
                UA_String_copy(&serverCertificatePolicy->policyId, &token->policyId);
                UA_String_copy(&serverCertificatePolicy->securityPolicyUri, &token->securityPolicyUri);
                printf("[DEBUG] UserTokenPolicy: CERTIFICATE policyId=%.*s\n",
                       (int)token->policyId.length, token->policyId.data);
            } else {
                token->policyId = UA_STRING_ALLOC("certificateX509_0");
                UA_String_clear(&token->securityPolicyUri);
                printf("[DEBUG] UserTokenPolicy: CERTIFICATE fallback policyId=certificateX509_0\n");
            }
        } else {
            // === Anonymous на защищённом канале ===
            token->tokenType = UA_USERTOKENTYPE_ANONYMOUS;
            token->policyId = UA_STRING_ALLOC("anonymous");
            UA_String_clear(&token->securityPolicyUri);
            printf("[DEBUG] UserTokenPolicy: ANONYMOUS policyId=anonymous\n");
        }

        UA_UserTokenPolicy_clear(&config->userTokenPolicy);
        UA_UserTokenPolicy_copy(token, &config->userTokenPolicy);

        if (!username.empty() && !password.empty()) {
            if (serverUsernamePolicy && serverUsernamePolicy->securityPolicyUri.length > 0) {
                UA_String_copy(&serverUsernamePolicy->securityPolicyUri, &config->authSecurityPolicyUri);
            } else {
                UA_String_clear(&config->authSecurityPolicyUri);
            }
        } else if (!certPath.empty() && !keyPath.empty() && serverCertificatePolicy &&
                   serverCertificatePolicy->securityPolicyUri.length > 0) {
            UA_String_copy(&serverCertificatePolicy->securityPolicyUri, &config->authSecurityPolicyUri);
        } else {
            UA_String_clear(&config->authSecurityPolicyUri);
        }

    } else {
        // === ЧИСТЫЙ АНОНИМНЫЙ РЕЖИМ (None) ===
        config->securityMode = UA_MESSAGESECURITYMODE_NONE;
        UA_String_clear(&config->securityPolicyUri);
        config->securityPolicyUri = UA_STRING_ALLOC("http://opcfoundation.org/UA/SecurityPolicy#None");
        UA_String_clear(&config->authSecurityPolicyUri);
        printf("[DEBUG] Anonymous mode: letting open62541 auto-discover endpoint\n");
    }

    if (finalServerCert.length > 0) UA_ByteString_clear(&finalServerCert);
    if (extractedServerCertificate.length > 0) UA_ByteString_clear(&extractedServerCertificate);

    // =====================================================================
    // 4. ПОДКЛЮЧЕНИЕ
    // =====================================================================
    UA_StatusCode retval;
    if (!username.empty() && !password.empty()) {
        retval = UA_Client_connectUsername(client, url.c_str(), username.c_str(), password.c_str());
    } else {
        retval = UA_Client_connect(client, url.c_str());
    }

    if (retval != UA_STATUSCODE_GOOD) {
        // Вывод OpenSSL-ошибок, если есть
        unsigned long err;
        char errBuf[256];
        while ((err = ERR_get_error()) != 0) {
            ERR_error_string_n(err, errBuf, sizeof(errBuf));
            printf("[OPENSSL ERROR] %s\n", errBuf);
        }

        UA_Client_delete(client);
        client = nullptr;
        connected = false;

        char msgBuf[128];
        snprintf(msgBuf, sizeof(msgBuf), "Connect failed: 0x%08X", retval);
        Napi::Error::New(env, msgBuf).ThrowAsJavaScriptException();
        return env.Undefined();
    }

    printf("[DEBUG] Connect succeeded\n");

    connected = true;
    StartIterate();

    tsfn.NonBlockingCall([](Napi::Env env, Napi::Function jsCallback) {
        Napi::Object eventObj = Napi::Object::New(env);
        eventObj.Set("event", Napi::String::New(env, "opened"));
        jsCallback.Call({Napi::String::New(env, "conn"), eventObj});
    });

    return Napi::Boolean::New(env, true);
}

// =====================================================================
// Автоматическое переподключение
// =====================================================================
void OPCUAClient::OnClientStateChange(UA_Client* client,
                                      UA_SecureChannelState channelState,
                                      UA_SessionState sessionState,
                                      UA_StatusCode connectStatus) {
    UA_ClientConfig* config = UA_Client_getConfig(client);
    if (!config || !config->clientContext) return;
    OPCUAClient* self = static_cast<OPCUAClient*>(config->clientContext);

    bool isConnected = (channelState == UA_SECURECHANNELSTATE_OPEN &&
                        sessionState == UA_SESSIONSTATE_ACTIVATED);

    printf("[DEBUG] StateChange: ch=%d, se=%d, status=0x%08X, was_connected=%d\n",
           (int)channelState, (int)sessionState, connectStatus, (int)self->connected);

    if (self->connected && !isConnected) {
        // Были подключены, теперь нет → разрыв
        self->connected = false;
        if (self->autoReconnectEnabled && !self->isReconnecting) {
            self->shouldReconnect = true;
            printf("[DEBUG] StateChange: disconnect detected — reconnect scheduled\n");
        }
        // Отправить 'closed' в JS один раз
        if (!self->disconnectEventSent.exchange(true)) {
            self->tsfn.NonBlockingCall([](Napi::Env env, Napi::Function jsCallback) {
                Napi::Object eventObj = Napi::Object::New(env);
                eventObj.Set("event", Napi::String::New(env, "closed"));
                jsCallback.Call({Napi::String::New(env, "conn"), eventObj});
            });
        }
    }
}

void OPCUAClient::TryReconnect() {
    if (isReconnecting) return;

    int64_t now = steady_clock_ms();
    int64_t elapsed = now - lastReconnectAttempt.load();
    if (elapsed < reconnectDelayMs) {
        // Ещё рано — вернёмся позже
        shouldReconnect = true;
        return;
    }

    isReconnecting = true;
    shouldReconnect = false;
    lastReconnectAttempt = now;
    int attempt = ++reconnectAttempts;

    printf("[DEBUG] TryReconnect: attempt #%d (elapsed since last: %lld ms)\n",
           attempt, (long long)elapsed);

    if (!client) {
        printf("[DEBUG] TryReconnect: client == nullptr, abort\n");
        isReconnecting = false;
        return;
    }

    // 1. Диагностика состояния ДО
    UA_SecureChannelState chBefore;
    UA_SessionState seBefore;
    UA_StatusCode stBefore;
    UA_Client_getState(client, &chBefore, &seBefore, &stBefore);
    printf("[DEBUG] TryReconnect: state before disconnect: ch=%d, se=%d, status=0x%08X\n",
           (int)chBefore, (int)seBefore, stBefore);

    // 2. Аккуратно закрыть старое соединение
    //    UA_Client_disconnect на мёртвом сервере может блокироваться до config->timeout.
    //    Мы уже поставили timeout=2000, так что блок ограничен ~2 сек.
    UA_StatusCode discStatus = UA_Client_disconnect(client);
    printf("[DEBUG] TryReconnect: UA_Client_disconnect returned 0x%08X\n", discStatus);

    // 3. Диагностика ПОСЛЕ disconnect
    UA_Client_getState(client, &chBefore, &seBefore, &stBefore);
    printf("[DEBUG] TryReconnect: state after disconnect: ch=%d, se=%d, status=0x%08X\n",
           (int)chBefore, (int)seBefore, stBefore);

    // 4. Переподключение
    UA_StatusCode status;
    if (connectionUseUsername) {
        status = UA_Client_connectUsername(client, connectionUrl.c_str(),
                                          connectionUsername.c_str(),
                                          connectionPassword.c_str());
    } else {
        status = UA_Client_connect(client, connectionUrl.c_str());
    }

    printf("[DEBUG] TryReconnect: UA_Client_connect returned 0x%08X\n", status);

    if (status == UA_STATUSCODE_GOOD) {
        printf("[DEBUG] TryReconnect: SUCCESS after %d attempt(s)\n", attempt);
        reconnectAttempts = 0;
        connected = true;
        shouldReconnect = false;
        disconnectEventSent = false;

        tsfn.NonBlockingCall([](Napi::Env env, Napi::Function jsCallback) {
            Napi::Object eventObj = Napi::Object::New(env);
            eventObj.Set("event", Napi::String::New(env, "reconnected"));
            jsCallback.Call({Napi::String::New(env, "conn"), eventObj});
        });
    } else {
        printf("[DEBUG] TryReconnect: FAILED (0x%08X), will retry in ~%d ms\n",
               status, reconnectDelayMs);
        connected = false;
        shouldReconnect = true;
    }

    isReconnecting = false;
}

Napi::Value OPCUAClient::Disconnect(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    autoReconnectEnabled = false;
    StopIterate();
    std::lock_guard<std::recursive_mutex> lock(clientMutex);
    if (client) {
        UA_Client_disconnect(client);
        UA_Client_delete(client);
        client = nullptr;
        connected = false;
    }
    return env.Undefined();
}

void OPCUAClient::StartIterate() {
    if (running) return;
    running = true;
    iterateThread = std::thread([this]() {
        while (running) {
            {
                std::lock_guard<std::recursive_mutex> lock(clientMutex);

                if (!client) {
                    // клиент удалён через Disconnect() — выходим
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                    continue;
                }

                // Если запланирован реконнект — пробуем
                if (autoReconnectEnabled && shouldReconnect && !isReconnecting) {
                    TryReconnect();
                } else if (connected) {
                    // Нормальная итерация
                    UA_Client_run_iterate(client, 100);

                    // Polling: не полагаемся только на stateCallback
                    UA_SecureChannelState chState;
                    UA_SessionState seState;
                    UA_StatusCode connectStatus;
                    UA_Client_getState(client, &chState, &seState, &connectStatus);

                    bool isConnected = (chState == UA_SECURECHANNELSTATE_OPEN &&
                                        seState == UA_SESSIONSTATE_ACTIVATED);

                    if (!isConnected) {
                        printf("[DEBUG] Poll: disconnected detected (ch=%d, se=%d, status=0x%08X)\n",
                               (int)chState, (int)seState, connectStatus);
                        connected = false;
                        if (autoReconnectEnabled && !isReconnecting) {
                            shouldReconnect = true;
                        }
                        if (!disconnectEventSent.exchange(true)) {
                            tsfn.NonBlockingCall([](Napi::Env env, Napi::Function jsCallback) {
                                Napi::Object eventObj = Napi::Object::New(env);
                                eventObj.Set("event", Napi::String::New(env, "closed"));
                                jsCallback.Call({Napi::String::New(env, "conn"), eventObj});
                            });
                        }
                    }
                }
            }
            // Не держим mutex во время sleep — JS-вызовы не должны блокироваться
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    });
}

void OPCUAClient::StopIterate() {
    running = false;
    if (iterateThread.joinable()) {
        iterateThread.join();
    }
}

// Преобразование строки "ns=2;s=MyVariable" в UA_NodeId
UA_NodeId OPCUAClient::StringToNodeId(const std::string& nodeIdStr) {
    UA_NodeId nodeId = UA_NODEID_NULL;
    
    // Убираем возможные пробелы по краям
    std::string trimmed = nodeIdStr;
    trimmed.erase(0, trimmed.find_first_not_of(" \t\n\r"));
    trimmed.erase(trimmed.find_last_not_of(" \t\n\r") + 1);

    UA_String uaStr = UA_STRING_ALLOC(trimmed.c_str());
    UA_StatusCode status = UA_NodeId_parse(&nodeId, uaStr);
    UA_String_clear(&uaStr);

    if (status != UA_STATUSCODE_GOOD) {
        // Если парсинг не удался, возвращаем пустой NodeId
        return UA_NODEID_NULL;
    }
    return nodeId;
}

Napi::Value OPCUAClient::Read(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (info.Length() < 1 || !info[0].IsString()) {
        Napi::TypeError::New(env, "Expected nodeId string").ThrowAsJavaScriptException();
        return env.Undefined();
    }
    
    std::string nodeIdStr = info[0].As<Napi::String>().Utf8Value();
    UA_NodeId nodeId = StringToNodeId(nodeIdStr);

    UA_Variant value;
    UA_Variant_init(&value);

    std::lock_guard<std::recursive_mutex> lock(clientMutex);
    if (!client || !connected) {
        UA_NodeId_clear(&nodeId);
        Napi::Error::New(env, "Not connected").ThrowAsJavaScriptException();
        return env.Undefined();
    }

    UA_StatusCode retval = UA_Client_readValueAttribute(client, nodeId, &value);
    UA_NodeId_clear(&nodeId);

    if (retval != UA_STATUSCODE_GOOD) {
        UA_Variant_clear(&value);
        char errBuf[128];
        snprintf(errBuf, sizeof(errBuf), "Read failed: 0x%08X", retval);
        
        // Вывод ошибок OpenSSL
        unsigned long err;
        char sslErrBuf[256];
        while ((err = ERR_get_error()) != 0) {
            ERR_error_string_n(err, sslErrBuf, sizeof(sslErrBuf));
            printf("[OPENSSL ERROR in Read] %s\n", sslErrBuf);
        }

        Napi::Error::New(env, errBuf).ThrowAsJavaScriptException();
        return env.Undefined();
    }

    Napi::Value result = VariantToJS(env, value);
    UA_Variant_clear(&value);
    return result;
}

Napi::Value OPCUAClient::Write(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (info.Length() < 2 || !info[0].IsString()) {
        Napi::TypeError::New(env, "Expected nodeId string and value").ThrowAsJavaScriptException();
        return env.Undefined();
    }
    std::string nodeIdStr = info[0].As<Napi::String>().Utf8Value();
    Napi::Value jsValue = info[1];

    UA_NodeId nodeId = StringToNodeId(nodeIdStr);
    UA_Variant value; UA_Variant_init(&value);
    JSToVariant(env, jsValue, value);

    std::lock_guard<std::recursive_mutex> lock(clientMutex);
    if (!client || !connected) {
        UA_Variant_clear(&value); UA_NodeId_clear(&nodeId);
        Napi::Error::New(env, "Not connected").ThrowAsJavaScriptException();
        return env.Undefined();
    }

    UA_StatusCode retval = UA_Client_writeValueAttribute(client, nodeId, &value);
    UA_Variant_clear(&value); UA_NodeId_clear(&nodeId);

    if (retval != UA_STATUSCODE_GOOD) {
        char errBuf[128]; snprintf(errBuf, sizeof(errBuf), "Write failed: 0x%08X", retval);
        Napi::Error::New(env, errBuf).ThrowAsJavaScriptException();
        return Napi::Boolean::New(env, false);
    }
    return Napi::Boolean::New(env, true);
}

Napi::Value OPCUAClient::CallMethod(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();

    // Ожидаем: objectId (строка), methodId (строка) и опциональный массив аргументов
    if (info.Length() < 2 || !info[0].IsString() || !info[1].IsString()) {
        Napi::TypeError::New(env, "Expected objectId string and methodId string").ThrowAsJavaScriptException();
        return env.Undefined();
    }

    std::string objectIdStr = info[0].As<Napi::String>().Utf8Value();
    std::string methodIdStr = info[1].As<Napi::String>().Utf8Value();

    UA_NodeId objectId = StringToNodeId(objectIdStr);
    UA_NodeId methodId = StringToNodeId(methodIdStr);

    // Подготовка входных аргументов
    size_t inputArgsSize = 0;
    UA_Variant* inputArgs = nullptr;

    if (info.Length() > 2 && info[2].IsArray()) {
        Napi::Array jsArgs = info[2].As<Napi::Array>();
        inputArgsSize = jsArgs.Length();
        if (inputArgsSize > 0) {
            inputArgs = (UA_Variant*)UA_Array_new(inputArgsSize, &UA_TYPES[UA_TYPES_VARIANT]);
            for (size_t i = 0; i < inputArgsSize; ++i) {
                JSToVariant(env, jsArgs.Get(i), inputArgs[i]);
            }
        }
    }

    // Формируем запрос на вызов
    UA_CallMethodRequest callReq;
    UA_CallMethodRequest_init(&callReq);
    UA_NodeId_copy(&objectId, &callReq.objectId);
    UA_NodeId_copy(&methodId, &callReq.methodId);
    callReq.inputArgumentsSize = inputArgsSize;
    callReq.inputArguments = inputArgs;

    UA_CallRequest request;
    UA_CallRequest_init(&request);
    request.methodsToCallSize = 1;
    request.methodsToCall = &callReq;

    UA_CallResponse response;
    
    // Вызываем с блокировкой
    {
        std::lock_guard<std::recursive_mutex> lock(clientMutex);
        if (!client || !connected) {
            if (inputArgs) UA_Array_delete(inputArgs, inputArgsSize, &UA_TYPES[UA_TYPES_VARIANT]);
            UA_NodeId_clear(&objectId);
            UA_NodeId_clear(&methodId);
            Napi::Error::New(env, "Not connected").ThrowAsJavaScriptException();
            return env.Undefined();
        }
        response = UA_Client_Service_call(client, request);
    }

    // Очистка запроса
    if (inputArgs) UA_Array_delete(inputArgs, inputArgsSize, &UA_TYPES[UA_TYPES_VARIANT]);
    UA_NodeId_clear(&objectId);
    UA_NodeId_clear(&methodId);

    Napi::Array resultArray = Napi::Array::New(env);

    if (response.responseHeader.serviceResult != UA_STATUSCODE_GOOD) {
        char errBuf[128];
        snprintf(errBuf, sizeof(errBuf), "Call service failed: 0x%08X", response.responseHeader.serviceResult);
        UA_CallResponse_clear(&response);
        Napi::Error::New(env, errBuf).ThrowAsJavaScriptException();
        return env.Undefined();
    }

    // Обрабатываем результат
    if (response.resultsSize > 0) {
        UA_CallMethodResult* res = &response.results[0];
        if (res->statusCode != UA_STATUSCODE_GOOD) {
            char errBuf[128];
            snprintf(errBuf, sizeof(errBuf), "Method execution failed: 0x%08X", res->statusCode);
            UA_CallResponse_clear(&response);
            Napi::Error::New(env, errBuf).ThrowAsJavaScriptException();
            return env.Undefined();
        }

        // Возвращаем выходные данные (если метод что-то возвращает)
        for (size_t i = 0; i < res->outputArgumentsSize; ++i) {
            resultArray.Set(resultArray.Length(), VariantToJS(env, res->outputArguments[i]));
        }
    }

    UA_CallResponse_clear(&response);
    return resultArray;
}

// ==================== НОВЫЙ МЕТОД: BROWSE RECURSIVE ====================

void OPCUAClient::BrowseNodeRecursive(Napi::Env env, UA_NodeId nodeId, Napi::Array& resultArray, int depth, int maxDepth) {
    if (depth > maxDepth) return;

    UA_BrowseResponse bResp;
    UA_BrowseRequest bReq;

    // 1. Блокируем мьютекс ТОЛЬКО на время одного сетевого запроса
    {
        std::lock_guard<std::recursive_mutex> lock(clientMutex);
        if (!client || !connected) return;

        UA_BrowseRequest_init(&bReq);
        bReq.requestedMaxReferencesPerNode = 0;
        bReq.nodesToBrowse = UA_BrowseDescription_new();
        bReq.nodesToBrowseSize = 1;
        UA_NodeId_copy(&nodeId, &bReq.nodesToBrowse[0].nodeId);
        bReq.nodesToBrowse[0].resultMask = UA_BROWSERESULTMASK_ALL;
        bReq.nodesToBrowse[0].browseDirection = UA_BROWSEDIRECTION_FORWARD;

        bResp = UA_Client_Service_browse(client, bReq);
    }

    if (bResp.responseHeader.serviceResult != UA_STATUSCODE_GOOD) {
        UA_BrowseRequest_clear(&bReq);
        UA_BrowseResponse_clear(&bResp);
        return;
    }

    // 2. Обрабатываем результат и рекурсию БЕЗ удержания мьютекса
    for (size_t i = 0; i < bResp.resultsSize; ++i) {
        for (size_t j = 0; j < bResp.results[i].referencesSize; ++j) {
            UA_ReferenceDescription *ref = &(bResp.results[i].references[j]);

            // Пропускаем служебные ссылки, которые ведут в стандартную модель типов
            if (ref->referenceTypeId.identifierType == UA_NODEIDTYPE_NUMERIC) {
                UA_UInt32 refId = ref->referenceTypeId.identifier.numeric;
                // i=40 = HasTypeDefinition, i=45 = HasSubtype, i=69 = HasModellingRule
                if (refId == 40 || refId == 45 || refId == 69) continue;
            }

            Napi::Object childObj = Napi::Object::New(env);
            UA_String nodeIdStrUA = UA_STRING_NULL;
            UA_NodeId_print(&ref->nodeId.nodeId, &nodeIdStrUA);
            std::string idStr((char*)nodeIdStrUA.data, nodeIdStrUA.length);
            UA_String_clear(&nodeIdStrUA);

            std::string displayName(
                reinterpret_cast<char*>(ref->displayName.text.data),
                ref->displayName.text.length);
            std::string browseName(
                reinterpret_cast<char*>(ref->browseName.name.data),
                ref->browseName.name.length);

            childObj.Set("nodeId", Napi::String::New(env, idStr));
            childObj.Set("displayName", Napi::String::New(env, displayName));
            childObj.Set("browseName", Napi::String::New(env, browseName));
            childObj.Set("nodeClass", Napi::Number::New(env, ref->nodeClass));

            if (ref->nodeClass == UA_NODECLASS_VARIABLE) {
                UA_NodeId dtId;
                UA_NodeId_init(&dtId);
                {
                    std::lock_guard<std::recursive_mutex> lock(clientMutex);
                    if (client && connected) {
                        // В open62541 эта функция пишет результат сразу в UA_NodeId!
                        UA_StatusCode res = UA_Client_readDataTypeAttribute(client, ref->nodeId.nodeId, &dtId);
                        if (res == UA_STATUSCODE_GOOD) {
                            std::string typeStr = "Unknown";
                            
                            // Сопоставляем стандартные NodeId типов данных с именами
                            if (dtId.identifierType == UA_NODEIDTYPE_NUMERIC) {
                                switch(dtId.identifier.numeric) {
                                    case 1: typeStr = "Boolean"; break;
                                    case 2: typeStr = "SByte"; break;
                                    case 3: typeStr = "Byte"; break;
                                    case 4: typeStr = "Int16"; break;
                                    case 5: typeStr = "UInt16"; break;
                                    case 6: typeStr = "Int32"; break;
                                    case 7: typeStr = "UInt32"; break;
                                    case 8: typeStr = "Int64"; break;
                                    case 9: typeStr = "UInt64"; break;
                                    case 10: typeStr = "Float"; break;
                                    case 11: typeStr = "Double"; break;
                                    case 12: typeStr = "String"; break;
                                    case 13: typeStr = "DateTime"; break;
                                    default: typeStr = "i=" + std::to_string(dtId.identifier.numeric); break;
                                }
                            }
                            childObj.Set("dataType", Napi::String::New(env, typeStr));
                        }
                    }
                }
                UA_NodeId_clear(&dtId);
            } else if (ref->nodeClass == UA_NODECLASS_METHOD) {
                childObj.Set("dataType", Napi::String::New(env, "Method"));
            }

            // Рекурсия (мьютекс уже отпущен, фоновый поток может работать)
            if (ref->nodeClass == UA_NODECLASS_OBJECT || ref->nodeClass == UA_NODECLASS_VIEW) {
                Napi::Array children = Napi::Array::New(env);
                BrowseNodeRecursive(env, ref->nodeId.nodeId, children, depth + 1, maxDepth);
                if (children.Length() > 0) {
                    childObj.Set("children", children);
                }
            }

            resultArray.Set(resultArray.Length(), childObj);
        }
    }

    UA_BrowseRequest_clear(&bReq);
    UA_BrowseResponse_clear(&bResp);
}

Napi::Value OPCUAClient::BrowseRecursive(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    std::string nodeIdStr = info.Length() > 0 && info[0].IsString()
        ? info[0].As<Napi::String>().Utf8Value()
        : "ns=0;i=85";

    // Второй аргумент (опциональный) — максимальная глубина
    int maxDepth = 3;
    if (info.Length() > 1 && info[1].IsNumber()) {
        maxDepth = info[1].As<Napi::Number>().Int32Value();
    }

    UA_NodeId nodeId = StringToNodeId(nodeIdStr);

    Napi::Array resultArray = Napi::Array::New(env);
    BrowseNodeRecursive(env, nodeId, resultArray, 0, maxDepth);
    UA_NodeId_clear(&nodeId);
    return resultArray;
}

// ==================== НОВЫЙ МЕТОД: SUBSCRIBE ====================

Napi::Value OPCUAClient::Subscribe(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (info.Length() < 1 || !info[0].IsString()) {
        Napi::TypeError::New(env, "Expected nodeId string").ThrowAsJavaScriptException();
        return env.Undefined();
    }
    
    std::string nodeIdStr = info[0].As<Napi::String>().Utf8Value();
    UA_NodeId nodeId = StringToNodeId(nodeIdStr);

    // --- Парсинг необязательных параметров из JS ---
    Napi::Object options = Napi::Object::New(env);
    if (info.Length() > 1 && info[1].IsObject()) {
        options = info[1].As<Napi::Object>();
    }

    double publishingInterval = options.Has("publishingInterval") ? options.Get("publishingInterval").As<Napi::Number>().DoubleValue() : 1000.0;
    uint32_t lifetimeCount = options.Has("lifetimeCount") ? options.Get("lifetimeCount").As<Napi::Number>().Uint32Value() : 10000;
    uint32_t maxKeepAliveCount = options.Has("maxKeepAliveCount") ? options.Get("maxKeepAliveCount").As<Napi::Number>().Uint32Value() : 10;
    uint32_t maxNotificationsPerPublish = options.Has("maxNotificationsPerPublish") ? options.Get("maxNotificationsPerPublish").As<Napi::Number>().Uint32Value() : 0;
    uint8_t priority = options.Has("priority") ? options.Get("priority").As<Napi::Number>().Uint32Value() : 0;

    double samplingInterval = options.Has("samplingInterval") ? options.Get("samplingInterval").As<Napi::Number>().DoubleValue() : 100.0;
    uint32_t queueSize = options.Has("queueSize") ? options.Get("queueSize").As<Napi::Number>().Uint32Value() : 1;
    bool discardOldest = options.Has("discardOldest") ? options.Get("discardOldest").As<Napi::Boolean>().Value() : true;

    // Параметры IntraSCADA (для логов/будущей логики батчинга)
    uint32_t maxVarsPerSub = options.Has("maxVariablesPerSubscription") ? options.Get("maxVariablesPerSubscription").As<Napi::Number>().Uint32Value() : 4000;
    uint32_t maxVarsPerGroup = options.Has("maxVariablesPerMonitorGroup") ? options.Get("maxVariablesPerMonitorGroup").As<Napi::Number>().Uint32Value() : 100;

    std::lock_guard<std::recursive_mutex> lock(clientMutex);
    if (!client || !connected) {
        UA_NodeId_clear(&nodeId);
        Napi::Error::New(env, "Not connected").ThrowAsJavaScriptException();
        return env.Undefined();
    }

    // =====================================================================
    // 1. СОЗДАНИЕ ПОДПИСКИ С ПАРАМЕТРАМИ
    // =====================================================================
    UA_CreateSubscriptionRequest request = UA_CreateSubscriptionRequest_default();
    request.requestedPublishingInterval = publishingInterval;
    request.requestedLifetimeCount = lifetimeCount;
    request.requestedMaxKeepAliveCount = maxKeepAliveCount;
    request.maxNotificationsPerPublish = maxNotificationsPerPublish;
    request.priority = priority;

    UA_CreateSubscriptionResponse response = UA_Client_Subscriptions_create(client, request, this, nullptr, nullptr);

    if (response.responseHeader.serviceResult != UA_STATUSCODE_GOOD) {
        UA_NodeId_clear(&nodeId);
        char errBuf[128]; 
        snprintf(errBuf, sizeof(errBuf), "Failed to create subscription: 0x%08X", response.responseHeader.serviceResult);
        Napi::Error::New(env, errBuf).ThrowAsJavaScriptException();
        return env.Undefined();
    }

    // =====================================================================
    // 2. СОЗДАНИЕ МОНИТОРИНГОВОГО ЭЛЕМЕНТА С ПАРАМЕТРАМИ
    // =====================================================================
    UA_MonitoredItemCreateRequest monRequest = UA_MonitoredItemCreateRequest_default(nodeId);
    
    // Применяем параметры мониторинга
    monRequest.requestedParameters.samplingInterval = samplingInterval;
    monRequest.requestedParameters.queueSize = queueSize;
    monRequest.requestedParameters.discardOldest = discardOldest;

    UA_MonitoredItemCreateResult monResponse = UA_Client_MonitoredItems_createDataChange(
        client, response.subscriptionId, UA_TIMESTAMPSTORETURN_BOTH,
        monRequest, this, DataChangeCallback, nullptr);

    UA_NodeId_clear(&nodeId);

    if (monResponse.statusCode != UA_STATUSCODE_GOOD) {
        char errBuf[128]; 
        snprintf(errBuf, sizeof(errBuf), "Failed to create monitored item: 0x%08X", monResponse.statusCode);
        // Удаляем подписку, если элемент не создался, чтобы не оставлять "мусор"
        UA_Client_Subscriptions_deleteSingle(client, response.subscriptionId);
        Napi::Error::New(env, errBuf).ThrowAsJavaScriptException();
        return env.Undefined();
    }

    printf("[DEBUG] Subscribed. PubInterval: %.1f, SamplingInterval: %.1f, QueueSize: %u, DiscardOldest: %s\n",
           publishingInterval, samplingInterval, queueSize, discardOldest ? "true" : "false");
    printf("[DEBUG] Server limits: MaxVarsPerSub=%u, MaxVarsPerGroup=%u\n", maxVarsPerSub, maxVarsPerGroup);

    return Napi::Number::New(env, monResponse.monitoredItemId);
}

Napi::Value OPCUAClient::CreateSubscription(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (info.Length() < 1 || !info[0].IsObject()) {
        Napi::TypeError::New(env, "Expected options object").ThrowAsJavaScriptException();
        return env.Undefined();
    }
    Napi::Object opts = info[0].As<Napi::Object>();

    UA_CreateSubscriptionRequest request = UA_CreateSubscriptionRequest_default();
    if (opts.Has("publishingInterval") && opts.Get("publishingInterval").IsNumber())
        request.requestedPublishingInterval = opts.Get("publishingInterval").As<Napi::Number>().DoubleValue();
    if (opts.Has("lifetimeCount") && opts.Get("lifetimeCount").IsNumber())
        request.requestedLifetimeCount = opts.Get("lifetimeCount").As<Napi::Number>().Uint32Value();
    if (opts.Has("maxKeepAliveCount") && opts.Get("maxKeepAliveCount").IsNumber())
        request.requestedMaxKeepAliveCount = opts.Get("maxKeepAliveCount").As<Napi::Number>().Uint32Value();
    if (opts.Has("maxNotificationsPerPublish") && opts.Get("maxNotificationsPerPublish").IsNumber())
        request.maxNotificationsPerPublish = opts.Get("maxNotificationsPerPublish").As<Napi::Number>().Uint32Value();
    if (opts.Has("priority") && opts.Get("priority").IsNumber())
        request.priority = (UA_Byte)opts.Get("priority").As<Napi::Number>().Uint32Value();

    std::lock_guard<std::recursive_mutex> lock(clientMutex);
    if (!client || !connected) {
        Napi::Error::New(env, "Not connected").ThrowAsJavaScriptException();
        return env.Undefined();
    }

    UA_CreateSubscriptionResponse response = UA_Client_Subscriptions_create(
        client, request, this, nullptr, nullptr);

    if (response.responseHeader.serviceResult != UA_STATUSCODE_GOOD) {
        char errBuf[128];
        snprintf(errBuf, sizeof(errBuf), "Failed to create subscription: 0x%08X",
                 response.responseHeader.serviceResult);
        Napi::Error::New(env, errBuf).ThrowAsJavaScriptException();
        return env.Undefined();
    }

    return Napi::Number::New(env, response.subscriptionId);
}

Napi::Value OPCUAClient::AddMonitoredItems(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (info.Length() < 2 || !info[0].IsNumber() || !info[1].IsArray()) {
        Napi::TypeError::New(env, "Expected (subscriptionId, items[])").ThrowAsJavaScriptException();
        return env.Undefined();
    }

    UA_UInt32 subscriptionId = info[0].As<Napi::Number>().Uint32Value();
    Napi::Array items = info[1].As<Napi::Array>();
    size_t itemCount = items.Length();

    std::lock_guard<std::recursive_mutex> lock(clientMutex);
    if (!client || !connected) {
        Napi::Error::New(env, "Not connected").ThrowAsJavaScriptException();
        return env.Undefined();
    }

    Napi::Array resultArray = Napi::Array::New(env, itemCount);

    for (size_t i = 0; i < itemCount; ++i) {
        Napi::Object it = items.Get(i).As<Napi::Object>();
        std::string nodeIdStr = it.Get("nodeId").As<Napi::String>().Utf8Value();
        UA_NodeId nodeId = StringToNodeId(nodeIdStr);

        UA_MonitoredItemCreateRequest monReq = UA_MonitoredItemCreateRequest_default(nodeId);

        if (it.Has("samplingInterval") && it.Get("samplingInterval").IsNumber())
            monReq.requestedParameters.samplingInterval =
                it.Get("samplingInterval").As<Napi::Number>().DoubleValue();
        if (it.Has("queueSize") && it.Get("queueSize").IsNumber())
            monReq.requestedParameters.queueSize =
                it.Get("queueSize").As<Napi::Number>().Uint32Value();
        if (it.Has("discardOldest") && it.Get("discardOldest").IsBoolean())
            monReq.requestedParameters.discardOldest =
                it.Get("discardOldest").As<Napi::Boolean>().Value();

        UA_MonitoredItemCreateResult monResp = UA_Client_MonitoredItems_createDataChange(
            client, subscriptionId, UA_TIMESTAMPSTORETURN_BOTH,
            monReq, this, DataChangeCallback, nullptr);

        Napi::Object resObj = Napi::Object::New(env);
        resObj.Set("nodeId",          Napi::String::New(env, nodeIdStr));
        resObj.Set("monitoredItemId", Napi::Number::New(env, monResp.monitoredItemId));
        resObj.Set("statusCode",      Napi::Number::New(env, monResp.statusCode));
        resultArray.Set(i, resObj);

        UA_MonitoredItemCreateRequest_clear(&monReq);
    }

    return resultArray;
}

Napi::Value OPCUAClient::DeleteSubscription(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (info.Length() < 1 || !info[0].IsNumber()) {
        Napi::TypeError::New(env, "Expected subscriptionId").ThrowAsJavaScriptException();
        return env.Undefined();
    }
    UA_UInt32 subscriptionId = info[0].As<Napi::Number>().Uint32Value();

    std::lock_guard<std::recursive_mutex> lock(clientMutex);
    if (!client || !connected) {
        return Napi::Boolean::New(env, false);
    }

    UA_StatusCode status = UA_Client_Subscriptions_deleteSingle(client, subscriptionId);
    return Napi::Boolean::New(env, status == UA_STATUSCODE_GOOD);
}

Napi::Value OPCUAClient::DeleteMonitoredItems(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (info.Length() < 2 || !info[0].IsNumber() || !info[1].IsArray()) {
        Napi::TypeError::New(env, "Expected (subscriptionId, monitoredItemIds[])").ThrowAsJavaScriptException();
        return env.Undefined();
    }

    UA_UInt32 subscriptionId = info[0].As<Napi::Number>().Uint32Value();
    Napi::Array ids = info[1].As<Napi::Array>();
    size_t count = ids.Length();

    if (count == 0) {
        return Napi::Array::New(env, 0);
    }

    std::lock_guard<std::recursive_mutex> lock(clientMutex);
    if (!client || !connected) {
        Napi::Error::New(env, "Not connected").ThrowAsJavaScriptException();
        return env.Undefined();
    }

    // Готовим batch-запрос
    UA_DeleteMonitoredItemsRequest req;
    UA_DeleteMonitoredItemsRequest_init(&req);
    req.subscriptionId      = subscriptionId;
    req.monitoredItemIdsSize = count;
    req.monitoredItemIds     = (UA_UInt32*)UA_Array_new(count, &UA_TYPES[UA_TYPES_UINT32]);

    for (size_t i = 0; i < count; ++i) {
        req.monitoredItemIds[i] = ids.Get(i).As<Napi::Number>().Uint32Value();
    }

    UA_DeleteMonitoredItemsResponse resp = UA_Client_MonitoredItems_delete(client, req);

    if (resp.responseHeader.serviceResult != UA_STATUSCODE_GOOD) {
        UA_StatusCode errCode = resp.responseHeader.serviceResult;
        UA_DeleteMonitoredItemsRequest_clear(&req);
        UA_DeleteMonitoredItemsResponse_clear(&resp);
        char errBuf[128];
        snprintf(errBuf, sizeof(errBuf), "unsubscribe failed: 0x%08X", errCode);
        Napi::Error::New(env, errBuf).ThrowAsJavaScriptException();
        return env.Undefined();
    }

    // Формируем ответ [ { monitoredItemId, statusCode }, ... ]
    Napi::Array resultArray = Napi::Array::New(env, count);
    for (size_t i = 0; i < count; ++i) {
        Napi::Object obj = Napi::Object::New(env);
        obj.Set("monitoredItemId", Napi::Number::New(env, req.monitoredItemIds[i]));
        if (i < resp.resultsSize) {
            obj.Set("statusCode", Napi::Number::New(env, resp.results[i]));
        } else {
            obj.Set("statusCode", Napi::Number::New(env, UA_STATUSCODE_BADUNEXPECTEDERROR));
        }
        resultArray.Set(i, obj);
    }

    // Чистим до выхода — req.monitoredItemIds и resp.results освобождаются здесь
    UA_DeleteMonitoredItemsRequest_clear(&req);
    UA_DeleteMonitoredItemsResponse_clear(&resp);

    return resultArray;
}

// ==================== НОВЫЙ МЕТОД: READ HISTORY (УПРОЩЁННЫЙ) ====================

/*Napi::Value OPCUAClient::ReadHistory(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (info.Length() < 1 || !info[0].IsString()) {
        Napi::TypeError::New(env, "Expected nodeId string").ThrowAsJavaScriptException();
        return env.Undefined();
    }
    std::string nodeIdStr = info[0].As<Napi::String>().Utf8Value();
    UA_NodeId nodeId = StringToNodeId(nodeIdStr);

    // По умолчанию берем последний час
    UA_DateTime endTime = UA_DateTime_now();
    UA_DateTime startTime = endTime - (3600 * UA_DATETIME_SEC); 

    // Если переданы startTime и endTime (в миллисекундах), используем их
    if (info.Length() >= 3 && info[1].IsNumber() && info[2].IsNumber()) {
        int64_t startMs = info[1].As<Napi::Number>().Int64Value();
        int64_t endMs = info[2].As<Napi::Number>().Int64Value();
        startTime = UA_DateTime_fromUnixTime(startMs / 1000);
        endTime = UA_DateTime_fromUnixTime(endMs / 1000);
    }

    std::lock_guard<std::recursive_mutex> lock(clientMutex);
    if (!client || !connected) {
        UA_NodeId_clear(&nodeId);
        Napi::Error::New(env, "Not connected").ThrowAsJavaScriptException();
        return env.Undefined();
    }

    HistoryReadContext ctx;

    // Вызываем сырое чтение истории
    UA_StatusCode retval = UA_Client_HistoryRead_raw(
        client, &nodeId, HistoryReadCallback,
        startTime,
        endTime,
        UA_STRING_NULL,                       // indexRange
        false,                                // useSimpleBounds
        100,                                  // maxValuesPerResponse
        UA_TIMESTAMPSTORETURN_BOTH,           // timestampsToReturn
        (void*)&ctx                           // context для callback
    );
    
    UA_NodeId_clear(&nodeId);

    if (retval != UA_STATUSCODE_GOOD) {
        char errBuf[128];
        snprintf(errBuf, sizeof(errBuf), "History read failed: 0x%08X", retval);
        Napi::Error::New(env, errBuf).ThrowAsJavaScriptException();
        return env.Undefined();
    }

    if (ctx.statusCode != UA_STATUSCODE_GOOD) {
        char errBuf[128];
        snprintf(errBuf, sizeof(errBuf), "History read callback error: 0x%08X", ctx.statusCode);
        Napi::Error::New(env, errBuf).ThrowAsJavaScriptException();
        return env.Undefined();
    }

    // Формируем массив объектов {timestamp, value}
    Napi::Array resultArray = Napi::Array::New(env, ctx.values.size());
    for (size_t i = 0; i < ctx.values.size(); ++i) {
        Napi::Object item = Napi::Object::New(env);
        item.Set("timestamp", Napi::Number::New(env, static_cast<double>(ctx.timestamps[i])));
        item.Set("value", Napi::Number::New(env, ctx.values[i]));
        resultArray.Set(i, item);
    }

    return resultArray;
}*/



Napi::Value OPCUAClient::ReadHistory(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    
    if (info.Length() < 1 || !info[0].IsString()) {
        Napi::TypeError::New(env, "Expected nodeId string").ThrowAsJavaScriptException();
        return env.Undefined();
    }
    std::string nodeIdStr = info[0].As<Napi::String>().Utf8Value();
    UA_NodeId nodeId = StringToNodeId(nodeIdStr);
    
    if (UA_NodeId_isNull(&nodeId)) {
        Napi::TypeError::New(env, "Invalid NodeId format").ThrowAsJavaScriptException();
        return env.Undefined();
    }

    // По умолчанию — последние 15 минут
    UA_DateTime endTime = UA_DateTime_now();
    UA_DateTime startTime = endTime - (15 * 60 * UA_DATETIME_SEC); 

    if (info.Length() >= 3 && info[1].IsNumber() && info[2].IsNumber()) {
        int64_t startMs = info[1].As<Napi::Number>().Int64Value();
        int64_t endMs = info[2].As<Napi::Number>().Int64Value();
        startTime = UA_DateTime_fromUnixTime(startMs / 1000);
        endTime = UA_DateTime_fromUnixTime(endMs / 1000);
    }

    std::lock_guard<std::recursive_mutex> lock(clientMutex);
    if (!client || !connected) {
        UA_NodeId_clear(&nodeId);
        Napi::Error::New(env, "Not connected").ThrowAsJavaScriptException();
        return env.Undefined();
    }

    // Детали запроса
    UA_ReadRawModifiedDetails *rawDetails = UA_ReadRawModifiedDetails_new();
    rawDetails->startTime = startTime;
    rawDetails->endTime = endTime;
    rawDetails->numValuesPerNode = 100;
    rawDetails->returnBounds = false;

    UA_HistoryReadRequest request;
    UA_HistoryReadRequest_init(&request);
    request.historyReadDetails.encoding = UA_EXTENSIONOBJECT_DECODED;
    request.historyReadDetails.content.decoded.type = &UA_TYPES[UA_TYPES_READRAWMODIFIEDDETAILS];
    request.historyReadDetails.content.decoded.data = rawDetails;
    request.timestampsToReturn = UA_TIMESTAMPSTORETURN_BOTH;

    // Массив узлов (выделен на куче)
    request.nodesToReadSize = 1;
    request.nodesToRead = (UA_HistoryReadValueId*)UA_Array_new(1, &UA_TYPES[UA_TYPES_HISTORYREADVALUEID]);
    UA_NodeId_copy(&nodeId, &request.nodesToRead[0].nodeId);
    // НЕ трогаем dataEncoding — оставляем по умолчанию (нулевая QualifiedName)

    UA_HistoryReadResponse response = UA_Client_Service_historyRead(client, request);

    Napi::Array resultArray = Napi::Array::New(env);
    UA_StatusCode serviceStatus = response.responseHeader.serviceResult;

    if (serviceStatus == UA_STATUSCODE_GOOD && response.resultsSize > 0) {
        UA_HistoryReadResult *result = &response.results[0];
        
        if (result->statusCode != UA_STATUSCODE_GOOD) {
            serviceStatus = result->statusCode;
        } else if (result->historyData.encoding == UA_EXTENSIONOBJECT_DECODED) {
            UA_HistoryData *historyData = static_cast<UA_HistoryData*>(result->historyData.content.decoded.data);
            
            if (historyData) {
                for (size_t i = 0; i < historyData->dataValuesSize; ++i) {
                    UA_DataValue *dv = &historyData->dataValues[i];
                    if (!dv->hasValue || UA_Variant_isEmpty(&dv->value)) continue;

                    Napi::Object item = Napi::Object::New(env);
                    
                    int64_t ts = 0;
                    if (dv->hasSourceTimestamp) {
                        ts = UA_DateTime_toUnixTime(dv->sourceTimestamp);
                    } else if (dv->hasServerTimestamp) {
                        ts = UA_DateTime_toUnixTime(dv->serverTimestamp);
                    }
                    item.Set("timestamp", Napi::Number::New(env, static_cast<double>(ts * 1000)));

                    if (UA_Variant_hasScalarType(&dv->value, &UA_TYPES[UA_TYPES_BOOLEAN])) {
                        item.Set("value", Napi::Boolean::New(env, *(UA_Boolean*)dv->value.data));
                    } else if (UA_Variant_hasScalarType(&dv->value, &UA_TYPES[UA_TYPES_DOUBLE])) {
                        item.Set("value", Napi::Number::New(env, *(UA_Double*)dv->value.data));
                    } else if (UA_Variant_hasScalarType(&dv->value, &UA_TYPES[UA_TYPES_FLOAT])) {
                        item.Set("value", Napi::Number::New(env, *(UA_Float*)dv->value.data));
                    } else if (UA_Variant_hasScalarType(&dv->value, &UA_TYPES[UA_TYPES_INT32])) {
                        item.Set("value", Napi::Number::New(env, *(UA_Int32*)dv->value.data));
                    } else {
                        item.Set("value", env.Null());
                    }
                    resultArray.Set(resultArray.Length(), item);
                }
            }
        }
    }

    UA_HistoryReadRequest_clear(&request);
    UA_HistoryReadResponse_clear(&response);
    UA_NodeId_clear(&nodeId);

    if (serviceStatus != UA_STATUSCODE_GOOD) {
        char errBuf[128];
        snprintf(errBuf, sizeof(errBuf), "History read failed: 0x%08X", serviceStatus);
        Napi::Error::New(env, errBuf).ThrowAsJavaScriptException();
        return env.Undefined();
    }

    return resultArray;
}


// ==================== ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ КОНВЕРТАЦИИ ====================

Napi::Value OPCUAClient::VariantToJS(Napi::Env env, const UA_Variant& value) {
    if (UA_Variant_isEmpty(&value)) return env.Null();
    if (UA_Variant_hasScalarType(&value, &UA_TYPES[UA_TYPES_BOOLEAN])) return Napi::Boolean::New(env, *(UA_Boolean*)value.data);
    if (UA_Variant_hasScalarType(&value, &UA_TYPES[UA_TYPES_SBYTE])) return Napi::Number::New(env, *(UA_SByte*)value.data);
    if (UA_Variant_hasScalarType(&value, &UA_TYPES[UA_TYPES_BYTE])) return Napi::Number::New(env, *(UA_Byte*)value.data);
    if (UA_Variant_hasScalarType(&value, &UA_TYPES[UA_TYPES_INT16])) return Napi::Number::New(env, *(UA_Int16*)value.data);
    if (UA_Variant_hasScalarType(&value, &UA_TYPES[UA_TYPES_UINT16])) return Napi::Number::New(env, *(UA_UInt16*)value.data);
    if (UA_Variant_hasScalarType(&value, &UA_TYPES[UA_TYPES_INT32])) return Napi::Number::New(env, *(UA_Int32*)value.data);
    if (UA_Variant_hasScalarType(&value, &UA_TYPES[UA_TYPES_UINT32])) return Napi::Number::New(env, *(UA_UInt32*)value.data);
    if (UA_Variant_hasScalarType(&value, &UA_TYPES[UA_TYPES_INT64])) return Napi::Number::New(env, (double)*(UA_Int64*)value.data);
    if (UA_Variant_hasScalarType(&value, &UA_TYPES[UA_TYPES_UINT64])) return Napi::Number::New(env, (double)*(UA_UInt64*)value.data);
    if (UA_Variant_hasScalarType(&value, &UA_TYPES[UA_TYPES_FLOAT])) return Napi::Number::New(env, *(UA_Float*)value.data);
    if (UA_Variant_hasScalarType(&value, &UA_TYPES[UA_TYPES_DOUBLE])) return Napi::Number::New(env, *(UA_Double*)value.data);
    if (UA_Variant_hasScalarType(&value, &UA_TYPES[UA_TYPES_STRING])) {
        UA_String* str = (UA_String*)value.data;
        return Napi::String::New(env, std::string((char*)str->data, str->length));
    }
    return env.Null();
}

void OPCUAClient::JSToVariant(Napi::Env env, Napi::Value val, UA_Variant& outVariant) {
    if (val.IsBoolean()) {
        UA_Boolean* b = UA_Boolean_new(); *b = val.As<Napi::Boolean>().Value();
        UA_Variant_setScalar(&outVariant, b, &UA_TYPES[UA_TYPES_BOOLEAN]);
    } else if (val.IsNumber()) {
        double d = val.As<Napi::Number>().DoubleValue();
        UA_Double* ua_d = UA_Double_new(); *ua_d = d;
        UA_Variant_setScalar(&outVariant, ua_d, &UA_TYPES[UA_TYPES_DOUBLE]);
    } else if (val.IsString()) {
        std::string s = val.As<Napi::String>().Utf8Value();
        UA_String* ua_s = UA_String_new(); *ua_s = UA_STRING_ALLOC(s.c_str());
        UA_Variant_setScalar(&outVariant, ua_s, &UA_TYPES[UA_TYPES_STRING]);
    }
}

Napi::Value OPCUAClient::GetStatus(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    Napi::Object status = Napi::Object::New(env);
    std::lock_guard<std::recursive_mutex> lock(clientMutex);
    status.Set("connected", Napi::Boolean::New(env, connected));
    return status;
}

// Хелпер: преобразует NodeId типа данных в стандартное имя базового типа.
// Для стандартных (ns=0;i=1..15) возвращает сразу. Для нестандартных — 
// делает инверсный browse по HasSubtype и рекурсивно.
static std::string resolveBaseType(OPCUAClient* self, UA_Client* client, UA_NodeId* typeId, std::map<std::string, std::string>& cache) {
    // Стандартный тип?
    if (typeId->namespaceIndex == 0 && typeId->identifierType == UA_NODEIDTYPE_NUMERIC) {
        UA_UInt32 id = typeId->identifier.numeric;
        switch (id) {
            case 1: return "Boolean";
            case 2: return "SByte";
            case 3: return "Byte";
            case 4: return "Int16";
            case 5: return "UInt16";
            case 6: return "Int32";
            case 7: return "UInt32";
            case 8: return "Int64";
            case 9: return "UInt64";
            case 10: return "Float";
            case 11: return "Double";
            case 12: return "String";
            case 13: return "DateTime";
            case 14: return "Guid";
            case 15: return "ByteString";
            case 16: return "XmlElement";
            case 17: return "NodeId";
            case 18: return "ExpandedNodeId";
            case 19: return "StatusCode";
            case 20: return "QualifiedName";
            case 21: return "LocalizedText";
            case 22: return "Structure";        
            case 23: return "DataValue";
            case 24: return "BaseDataType";
            case 25: return "DiagnosticInfo";
            default: break;  // не стандартный
        }
    }

    // Строим ключ кэша
    UA_String keyStr = UA_STRING_NULL;
    UA_NodeId_print(typeId, &keyStr);
    std::string cacheKey((char*)keyStr.data, keyStr.length);
    UA_String_clear(&keyStr);

    auto it = cache.find(cacheKey);
    if (it != cache.end()) return it->second;

    // Инверсный browse по HasSubtype (i=45)
    UA_BrowseRequest bReq;
    UA_BrowseRequest_init(&bReq);
    bReq.requestedMaxReferencesPerNode = 1;
    bReq.nodesToBrowse = UA_BrowseDescription_new();
    bReq.nodesToBrowseSize = 1;
    UA_NodeId_copy(typeId, &bReq.nodesToBrowse[0].nodeId);
    bReq.nodesToBrowse[0].browseDirection = UA_BROWSEDIRECTION_INVERSE;
    bReq.nodesToBrowse[0].referenceTypeId = UA_NODEID_NUMERIC(0, 45);
    bReq.nodesToBrowse[0].includeSubtypes = false;
    bReq.nodesToBrowse[0].resultMask = UA_BROWSERESULTMASK_NONE;

    UA_BrowseResponse bResp = UA_Client_Service_browse(client, bReq);

    std::string baseType = "Unknown";
    if (bResp.responseHeader.serviceResult == UA_STATUSCODE_GOOD &&
        bResp.resultsSize > 0 &&
        bResp.results[0].referencesSize > 0) {
        UA_NodeId parentId;
        UA_NodeId_copy(&bResp.results[0].references[0].nodeId.nodeId, &parentId);
        baseType = resolveBaseType(self, client, &parentId, cache);
        UA_NodeId_clear(&parentId);
    }

    UA_BrowseRequest_clear(&bReq);
    UA_BrowseResponse_clear(&bResp);

    cache[cacheKey] = baseType;
    return baseType;
}

/*Napi::Value OPCUAClient::Browse(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    std::string nodeIdStr = info.Length() > 0 && info[0].IsString() ? info[0].As<Napi::String>().Utf8Value() : "ns=0;i=85"; 
    UA_NodeId nodeId = StringToNodeId(nodeIdStr);

    std::lock_guard<std::recursive_mutex> lock(clientMutex);
    if (!client || !connected) {
        UA_NodeId_clear(&nodeId);
        Napi::Error::New(env, "Not connected").ThrowAsJavaScriptException();
        return env.Undefined();
    }

    UA_BrowseRequest bReq;
    UA_BrowseRequest_init(&bReq);
    bReq.requestedMaxReferencesPerNode = 0;
    bReq.nodesToBrowse = UA_BrowseDescription_new();
    bReq.nodesToBrowseSize = 1;
    UA_NodeId_copy(&nodeId, &bReq.nodesToBrowse[0].nodeId);
    bReq.nodesToBrowse[0].resultMask = UA_BROWSERESULTMASK_ALL;
    bReq.nodesToBrowse[0].browseDirection = UA_BROWSEDIRECTION_FORWARD;

    UA_BrowseResponse bResp = UA_Client_Service_browse(client, bReq);

    Napi::Array resultArray = Napi::Array::New(env);

    if (bResp.responseHeader.serviceResult == UA_STATUSCODE_GOOD) {
        for (size_t i = 0; i < bResp.resultsSize; ++i) {
            for (size_t j = 0; j < bResp.results[i].referencesSize; ++j) {
                UA_ReferenceDescription *ref = &(bResp.results[i].references[j]);
                
                // Пропускаем служебные ссылки (HasTypeDefinition, HasSubtype и т.д.)
                if (ref->referenceTypeId.identifierType == UA_NODEIDTYPE_NUMERIC) {
                    UA_UInt32 refId = ref->referenceTypeId.identifier.numeric;
                    if (refId == 40 || refId == 45 || refId == 69) continue;
                }

                Napi::Object childObj = Napi::Object::New(env);
                
                UA_String nodeIdStrUA = UA_STRING_NULL;
                UA_NodeId_print(&ref->nodeId.nodeId, &nodeIdStrUA);
                std::string idStr((char*)nodeIdStrUA.data, nodeIdStrUA.length);
                UA_String_clear(&nodeIdStrUA);

                std::string displayName(
                    reinterpret_cast<char*>(ref->displayName.text.data),
                    ref->displayName.text.length);
                std::string browseName(
                    reinterpret_cast<char*>(ref->browseName.name.data),
                    ref->browseName.name.length);

                childObj.Set("nodeId", Napi::String::New(env, idStr));
                childObj.Set("displayName", Napi::String::New(env, displayName));
                childObj.Set("browseName", Napi::String::New(env, browseName));
                childObj.Set("nodeClass", Napi::Number::New(env, ref->nodeClass));

                // ⚠️ ЧТЕНИЕ ТИПА ДАННЫХ ДЛЯ ПЕРЕМЕННЫХ И МЕТОДОВ
                if (ref->nodeClass == UA_NODECLASS_VARIABLE) {
                    UA_NodeId dtId;
                    UA_NodeId_init(&dtId);
                    UA_StatusCode res = UA_Client_readDataTypeAttribute(client, ref->nodeId.nodeId, &dtId);
                    if (res == UA_STATUSCODE_GOOD) {
                        std::string typeStr = "Unknown";
                        if (dtId.identifierType == UA_NODEIDTYPE_NUMERIC) {
                            switch(dtId.identifier.numeric) {
                                case 1: typeStr = "Boolean"; break;
                                case 2: typeStr = "SByte"; break;
                                case 3: typeStr = "Byte"; break;
                                case 4: typeStr = "Int16"; break;
                                case 5: typeStr = "UInt16"; break;
                                case 6: typeStr = "Int32"; break;
                                case 7: typeStr = "UInt32"; break;
                                case 8: typeStr = "Int64"; break;
                                case 9: typeStr = "UInt64"; break;
                                case 10: typeStr = "Float"; break;
                                case 11: typeStr = "Double"; break;
                                case 12: typeStr = "String"; break;
                                case 13: typeStr = "DateTime"; break;
                                default: typeStr = "i=" + std::to_string(dtId.identifier.numeric); break;
                            }
                        }
                        childObj.Set("dataType", Napi::String::New(env, typeStr));
                    }
                    UA_NodeId_clear(&dtId);
                } else if (ref->nodeClass == UA_NODECLASS_METHOD) {
                    childObj.Set("dataType", Napi::String::New(env, "Method"));
                }
                
                resultArray.Set(resultArray.Length(), childObj);
            }
        }
    } else {
        Napi::Error::New(env, std::string("Browse failed: ") + UA_StatusCode_name(bResp.responseHeader.serviceResult)).ThrowAsJavaScriptException();
    }

    UA_BrowseRequest_clear(&bReq);
    UA_BrowseResponse_clear(&bResp);

    return resultArray;
}*/

Napi::Value OPCUAClient::Browse(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    std::string nodeIdStr = info.Length() > 0 && info[0].IsString()
        ? info[0].As<Napi::String>().Utf8Value() : "ns=0;i=85";
    UA_NodeId nodeId = StringToNodeId(nodeIdStr);

    std::lock_guard<std::recursive_mutex> lock(clientMutex);
    if (!client || !connected) {
        UA_NodeId_clear(&nodeId);
        Napi::Error::New(env, "Not connected").ThrowAsJavaScriptException();
        return env.Undefined();
    }

    Napi::Array resultArray = Napi::Array::New(env);

    // Лямбда для обработки одной reference
    auto processRef = [&](UA_ReferenceDescription* ref) {
        // Пропускаем системные ссылки
        if (ref->referenceTypeId.identifierType == UA_NODEIDTYPE_NUMERIC) {
            UA_UInt32 refId = ref->referenceTypeId.identifier.numeric;
            if (refId == 40 || refId == 45 || refId == 69) return;
        }

        Napi::Object childObj = Napi::Object::New(env);
        UA_String nodeIdStrUA = UA_STRING_NULL;
        UA_NodeId_print(&ref->nodeId.nodeId, &nodeIdStrUA);
        std::string idStr((char*)nodeIdStrUA.data, nodeIdStrUA.length);
        UA_String_clear(&nodeIdStrUA);

        std::string displayName(reinterpret_cast<char*>(ref->displayName.text.data), ref->displayName.text.length);
        std::string browseName(reinterpret_cast<char*>(ref->browseName.name.data), ref->browseName.name.length);

        childObj.Set("nodeId", Napi::String::New(env, idStr));
        childObj.Set("displayName", Napi::String::New(env, displayName));
        childObj.Set("browseName", Napi::String::New(env, browseName));
        childObj.Set("nodeClass", Napi::Number::New(env, ref->nodeClass));

        if (ref->nodeClass == UA_NODECLASS_VARIABLE) {
            UA_NodeId dtId;
            UA_NodeId_init(&dtId);
            UA_StatusCode res = UA_Client_readDataTypeAttribute(client, ref->nodeId.nodeId, &dtId);
            if (res == UA_STATUSCODE_GOOD) {
                std::string rawType = "Unknown";
                if (dtId.identifierType == UA_NODEIDTYPE_NUMERIC) {
                    if (dtId.namespaceIndex == 0) {
                        switch(dtId.identifier.numeric) {
                            case 1: rawType = "Boolean"; break;
                            case 2: rawType = "SByte"; break;
                            case 3: rawType = "Byte"; break;
                            case 4: rawType = "Int16"; break;
                            case 5: rawType = "UInt16"; break;
                            case 6: rawType = "Int32"; break;
                            case 7: rawType = "UInt32"; break;
                            case 8: rawType = "Int64"; break;
                            case 9: rawType = "UInt64"; break;
                            case 10: rawType = "Float"; break;
                            case 11: rawType = "Double"; break;
                            case 12: rawType = "String"; break;
                            case 13: rawType = "DateTime"; break;
                            default: rawType = "ns=0;i=" + std::to_string(dtId.identifier.numeric); break;
                        }
                    } else {
                        rawType = "ns=" + std::to_string(dtId.namespaceIndex) + ";i=" + std::to_string(dtId.identifier.numeric);
                    }
                }
                childObj.Set("dataType", Napi::String::New(env, rawType));

                // ⚠️ Резолвим БАЗОВЫЙ тип (String, Integer, Boolean и т.д.)
                std::string baseType = resolveBaseType(this, client, &dtId, this->baseTypeCache_);
                childObj.Set("baseDataType", Napi::String::New(env, baseType));
            } else {
                childObj.Set("dataType", Napi::String::New(env, "Unknown"));
                childObj.Set("baseDataType", Napi::String::New(env, "Unknown"));
            }
            UA_NodeId_clear(&dtId);
        } else if (ref->nodeClass == UA_NODECLASS_METHOD) {
            childObj.Set("dataType", Napi::String::New(env, "Method"));
            childObj.Set("baseDataType", Napi::String::New(env, "Method"));
        } else {
            childObj.Set("dataType", Napi::String::New(env, "Unknown"));
            childObj.Set("baseDataType", Napi::String::New(env, "Unknown"));
        }

        resultArray.Set(resultArray.Length(), childObj);
    };

    // Первый browse
    UA_BrowseRequest bReq;
    UA_BrowseRequest_init(&bReq);
    bReq.requestedMaxReferencesPerNode = 0;
    bReq.nodesToBrowse = UA_BrowseDescription_new();
    bReq.nodesToBrowseSize = 1;
    UA_NodeId_copy(&nodeId, &bReq.nodesToBrowse[0].nodeId);
    bReq.nodesToBrowse[0].resultMask = UA_BROWSERESULTMASK_ALL;
    bReq.nodesToBrowse[0].browseDirection = UA_BROWSEDIRECTION_FORWARD;

    UA_BrowseResponse bResp = UA_Client_Service_browse(client, bReq);

    // Собираем continuation point (если есть)
    UA_ByteString contPoint = UA_BYTESTRING_NULL;

    if (bResp.responseHeader.serviceResult == UA_STATUSCODE_GOOD) {
        for (size_t i = 0; i < bResp.resultsSize; ++i) {
            for (size_t j = 0; j < bResp.results[i].referencesSize; ++j) {
                processRef(&bResp.results[i].references[j]);
            }
            if (bResp.results[i].continuationPoint.length > 0) {
                UA_ByteString_copy(&bResp.results[i].continuationPoint, &contPoint);
            }
        }
    }

    UA_BrowseRequest_clear(&bReq);
    UA_BrowseResponse_clear(&bResp);

    // 🔄 Цикл по continuation points
    while (contPoint.length > 0) {
        UA_BrowseNextRequest nextReq;
        UA_BrowseNextRequest_init(&nextReq);
        nextReq.releaseContinuationPoints = false;
        nextReq.continuationPointsSize = 1;
        nextReq.continuationPoints = (UA_ByteString*)UA_Array_new(1, &UA_TYPES[UA_TYPES_BYTESTRING]);
        UA_ByteString_copy(&contPoint, &nextReq.continuationPoints[0]);
        UA_ByteString_clear(&contPoint);

        UA_BrowseNextResponse nextResp = UA_Client_Service_browseNext(client, nextReq);

        bool hasMore = false;
        if (nextResp.responseHeader.serviceResult == UA_STATUSCODE_GOOD) {
            for (size_t k = 0; k < nextResp.resultsSize; ++k) {
                for (size_t m = 0; m < nextResp.results[k].referencesSize; ++m) {
                    processRef(&nextResp.results[k].references[m]);
                }
                if (nextResp.results[k].continuationPoint.length > 0) {
                    UA_ByteString_copy(&nextResp.results[k].continuationPoint, &contPoint);
                    hasMore = true;
                }
            }
        }

        UA_BrowseNextRequest_clear(&nextReq);
        UA_BrowseNextResponse_clear(&nextResp);

        if (!hasMore) break;
    }

    UA_NodeId_clear(&nodeId);
    return resultArray;
}
