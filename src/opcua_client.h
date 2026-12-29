#ifndef OPCUA_CLIENT_H
#define OPCUA_CLIENT_H

#include <napi.h>
#include <open62541/client.h>
#include <open62541/client_highlevel.h>
#include <open62541/client_subscriptions.h>
#include <open62541/plugin/log_stdout.h>
#include <open62541/client_config_default.h>
#include <open62541/plugin/certificategroup_default.h>

#include <stdio.h>
#include <stdlib.h>

#include <thread>
#include <atomic>
#include <mutex>
#include <string>
#include <vector>
#include <map>
#include <chrono>

class OPCUAClient : public Napi::ObjectWrap<OPCUAClient> {
public:
    static Napi::Object Init(Napi::Env env, Napi::Object exports);
    OPCUAClient(const Napi::CallbackInfo& info);
    ~OPCUAClient();

    Napi::ThreadSafeFunction GetTSFN() { return tsfn; }

private:
    static Napi::FunctionReference constructor;

    Napi::Value Connect(const Napi::CallbackInfo& info);
    Napi::Value Disconnect(const Napi::CallbackInfo& info);
    Napi::Value Read(const Napi::CallbackInfo& info);
    Napi::Value Write(const Napi::CallbackInfo& info);
    Napi::Value CallMethod(const Napi::CallbackInfo& info);
    Napi::Value Browse(const Napi::CallbackInfo& info);
    Napi::Value BrowseRecursive(const Napi::CallbackInfo& info);
    Napi::Value Subscribe(const Napi::CallbackInfo& info);
    Napi::Value ReadHistory(const Napi::CallbackInfo& info);
    Napi::Value GetStatus(const Napi::CallbackInfo& info);
    Napi::Value CreateSubscription(const Napi::CallbackInfo& info);
    Napi::Value AddMonitoredItems(const Napi::CallbackInfo& info);
    Napi::Value DeleteSubscription(const Napi::CallbackInfo& info);
    Napi::Value DeleteMonitoredItems(const Napi::CallbackInfo& info);

    UA_Client* client;
    std::thread iterateThread;
    std::atomic<bool> running;
    std::recursive_mutex clientMutex;
    bool connected;

    std::map<std::string, std::string> baseTypeCache_;

    Napi::ThreadSafeFunction tsfn;

    void StartIterate();
    void StopIterate();

    UA_NodeId StringToNodeId(const std::string& nodeIdStr);
    Napi::Value VariantToJS(Napi::Env env, const UA_Variant& value);
    void JSToVariant(Napi::Env env, Napi::Value val, UA_Variant& outVariant);
    void JSDataTypeToUAType(const std::string& typeStr, UA_Variant& outVariant);
    void BrowseNodeRecursive(Napi::Env env, UA_NodeId nodeId, Napi::Array& resultArray, int depth, int maxDepth);

    std::string connectionUrl;
    std::string connectionUsername;
    std::string connectionPassword;
    bool connectionUseUsername = false;
    std::atomic<bool> shouldReconnect{false};
    std::atomic<bool> isReconnecting{false};
    std::atomic<bool> autoReconnectEnabled{true};
    std::atomic<int> reconnectAttempts{0};
    std::atomic<int64_t> lastReconnectAttempt{0};
    std::atomic<bool> disconnectEventSent{false};
    int reconnectDelayMs = 5000;

    static void OnClientStateChange(UA_Client* client,
                                    UA_SecureChannelState channelState,
                                    UA_SessionState sessionState,
                                    UA_StatusCode connectStatus);
    void TryReconnect();
};

#endif // OPCUA_CLIENT_H