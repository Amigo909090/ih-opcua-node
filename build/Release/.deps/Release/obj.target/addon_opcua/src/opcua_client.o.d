cmd_Release/obj.target/addon_opcua/src/opcua_client.o := c++ -o Release/obj.target/addon_opcua/src/opcua_client.o ../src/opcua_client.cc '-DNODE_GYP_MODULE_NAME=addon_opcua' '-DUSING_UV_SHARED=1' '-DUSING_V8_SHARED=1' '-DV8_DEPRECATION_WARNINGS=1' '-DV8_DEPRECATION_WARNINGS' '-DV8_IMMINENT_DEPRECATION_WARNINGS' '-D_GLIBCXX_USE_CXX11_ABI=1' '-D_DARWIN_USE_64_BIT_INODE=1' '-D_LARGEFILE_SOURCE' '-D_FILE_OFFSET_BITS=64' '-DOPENSSL_NO_PINSHARED' '-DOPENSSL_THREADS' '-DNAPI_CPP_EXCEPTIONS' '-DUA_LOGLEVEL=200' '-DBUILDING_NODE_EXTENSION' -I/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node -I/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/src -I/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/deps/openssl/config -I/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/deps/openssl/openssl/include -I/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/deps/uv/include -I/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/deps/zlib -I/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/deps/v8/include -I/Users/andreypetrov/Downloads/ih-libopcua-node/node_modules/node-addon-api -I../lib/src -I../src -I/usr/local/openssl-x64/include  -O3 -gdwarf-2 -mmacosx-version-min=11.0 -arch arm64 -Wall -Wendif-labels -W -Wno-unused-parameter -std=gnu++17 -stdlib=libc++ -fno-rtti -Wall -Wno-unused-parameter -std=c++17 -fexceptions -MMD -MF ./Release/.deps/Release/obj.target/addon_opcua/src/opcua_client.o.d.raw   -c
Release/obj.target/addon_opcua/src/opcua_client.o: ../src/opcua_client.cc \
  ../src/opcua_client.h \
  /Users/andreypetrov/Downloads/ih-libopcua-node/node_modules/node-addon-api/napi.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/node_api.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/js_native_api.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/js_native_api_types.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/node_api_types.h \
  /Users/andreypetrov/Downloads/ih-libopcua-node/node_modules/node-addon-api/napi-inl.h \
  /Users/andreypetrov/Downloads/ih-libopcua-node/node_modules/node-addon-api/napi-inl.deprecated.h \
  ../lib/src/open62541/client.h ../lib/src/open62541/types.h \
  ../lib/src/open62541/config.h ../lib/src/open62541/common.h \
  ../lib/src/open62541/nodeids.h ../lib/src/open62541/statuscodes.h \
  ../lib/src/open62541/types_generated.h ../lib/src/open62541/util.h \
  ../lib/src/open62541/plugin/log.h \
  ../lib/src/open62541/plugin/eventloop.h \
  ../lib/src/open62541/plugin/certificategroup.h \
  ../lib/src/open62541/plugin/securitypolicy.h \
  ../lib/src/open62541/client_highlevel.h \
  ../lib/src/open62541/client_subscriptions.h \
  ../lib/src/open62541/client_highlevel_async.h \
  ../lib/src/open62541/plugin/log_stdout.h \
  ../lib/src/open62541/client_config_default.h \
  ../lib/src/open62541/plugin/certificategroup_default.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/err.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./err_asm.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./archs/darwin64-arm64-cc/asm/include/openssl/err.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/macros.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/opensslconf.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/configuration.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./configuration_asm.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./archs/darwin64-arm64-cc/asm/include/openssl/configuration.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/opensslv.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./opensslv_asm.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./archs/darwin64-arm64-cc/asm/include/openssl/opensslv.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/e_os2.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/types.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/safestack.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./safestack_asm.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./archs/darwin64-arm64-cc/asm/include/openssl/safestack.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/stack.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/bio.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./bio_asm.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./archs/darwin64-arm64-cc/asm/include/openssl/bio.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/crypto.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./crypto_asm.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./archs/darwin64-arm64-cc/asm/include/openssl/crypto.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/cryptoerr.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/symhacks.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/cryptoerr_legacy.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/core.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/bioerr.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/lhash.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./lhash_asm.h \
  /Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./archs/darwin64-arm64-cc/asm/include/openssl/lhash.h
../src/opcua_client.cc:
../src/opcua_client.h:
/Users/andreypetrov/Downloads/ih-libopcua-node/node_modules/node-addon-api/napi.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/node_api.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/js_native_api.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/js_native_api_types.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/node_api_types.h:
/Users/andreypetrov/Downloads/ih-libopcua-node/node_modules/node-addon-api/napi-inl.h:
/Users/andreypetrov/Downloads/ih-libopcua-node/node_modules/node-addon-api/napi-inl.deprecated.h:
../lib/src/open62541/client.h:
../lib/src/open62541/types.h:
../lib/src/open62541/config.h:
../lib/src/open62541/common.h:
../lib/src/open62541/nodeids.h:
../lib/src/open62541/statuscodes.h:
../lib/src/open62541/types_generated.h:
../lib/src/open62541/util.h:
../lib/src/open62541/plugin/log.h:
../lib/src/open62541/plugin/eventloop.h:
../lib/src/open62541/plugin/certificategroup.h:
../lib/src/open62541/plugin/securitypolicy.h:
../lib/src/open62541/client_highlevel.h:
../lib/src/open62541/client_subscriptions.h:
../lib/src/open62541/client_highlevel_async.h:
../lib/src/open62541/plugin/log_stdout.h:
../lib/src/open62541/client_config_default.h:
../lib/src/open62541/plugin/certificategroup_default.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/err.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./err_asm.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./archs/darwin64-arm64-cc/asm/include/openssl/err.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/macros.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/opensslconf.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/configuration.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./configuration_asm.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./archs/darwin64-arm64-cc/asm/include/openssl/configuration.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/opensslv.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./opensslv_asm.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./archs/darwin64-arm64-cc/asm/include/openssl/opensslv.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/e_os2.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/types.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/safestack.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./safestack_asm.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./archs/darwin64-arm64-cc/asm/include/openssl/safestack.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/stack.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/bio.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./bio_asm.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./archs/darwin64-arm64-cc/asm/include/openssl/bio.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/crypto.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./crypto_asm.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./archs/darwin64-arm64-cc/asm/include/openssl/crypto.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/cryptoerr.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/symhacks.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/cryptoerr_legacy.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/core.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/bioerr.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/lhash.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./lhash_asm.h:
/Users/andreypetrov/Library/Caches/node-gyp/18.20.8/include/node/openssl/./archs/darwin64-arm64-cc/asm/include/openssl/lhash.h:
