#include <napi.h>
#include "opcua_client.h"

Napi::Object InitAll(Napi::Env env, Napi::Object exports) {
    OPCUAClient::Init(env, exports);
    return exports;
}

NODE_API_MODULE(addon_opcua, InitAll)