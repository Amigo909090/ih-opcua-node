{
  "variables": {
    "openssl_fips%": ""
  },
  "targets": [
    {
      "target_name": "addon_opcua",
      "sources": [
        "src/opcua.cc",
        "src/opcua_client.cc"
      ],
      "include_dirs": [
        "<!@(node -p \"require('node-addon-api').include\")",
        "lib/src",
        "src",
        "/usr/local/openssl-x64/include"
      ],
      "defines": ["NAPI_CPP_EXCEPTIONS", "UA_LOGLEVEL=200"],
      "cflags": ["-Wall", "-Wno-unused-parameter"],
      "cflags_cc": ["-Wall", "-Wno-unused-parameter", "-std=c++17", "-fexceptions"],
      "conditions": [
        ["OS=='mac' and target_arch=='arm64'", {
          "xcode_settings": {
            "GCC_ENABLE_CPP_EXCEPTIONS": "YES",
            "MACOSX_DEPLOYMENT_TARGET": "11.0",
            "ARCHS": ["arm64"],
            "OTHER_CFLAGS": ["-Wall", "-Wno-unused-parameter"],
            "OTHER_CPLUSPLUSFLAGS": ["-Wall", "-Wno-unused-parameter", "-std=c++17", "-fexceptions"]
          },
          "library_dirs": ["/opt/homebrew/lib", "<(module_root_dir)/lib/build"],
          "libraries": [
            "<(module_root_dir)/lib/build/libopcua_macos_arm64.a",
            "-lmbedtls", "-lmbedcrypto", "-lmbedx509"
          ]
        }],
        ["OS=='mac' and target_arch=='x64'", {
          "xcode_settings": {
            "GCC_ENABLE_CPP_EXCEPTIONS": "YES",
            "MACOSX_DEPLOYMENT_TARGET": "11.0",
            "ARCHS": ["x86_64"],
            "OTHER_CFLAGS": ["-Wall", "-Wno-unused-parameter"],
            "OTHER_CPLUSPLUSFLAGS": ["-Wall", "-Wno-unused-parameter", "-std=c++17", "-fexceptions"]
          },
          "library_dirs": [
            "<(module_root_dir)/lib/build",
            "/usr/local/openssl-x64/lib"
          ],
          "libraries": [
            "<(module_root_dir)/lib/build/libopcua_macos_x64.a",
            "/usr/local/openssl-x64/lib/libssl.a",
            "/usr/local/openssl-x64/lib/libcrypto.a"
          ]
        }],
        ["OS=='linux' and target_arch=='x64'", {
          "cflags": ["-fPIC", "-fno-lto"],
          "cflags_cc": ["-fPIC", "-fno-lto"],
          "ldflags": ["-fno-lto"],
          "libraries": [
            "<(module_root_dir)/lib/build/libopcua_linux_x64.a",
            "-lpthread", "-lrt", "-lm"
          ]
        }],
        ["OS=='linux' and target_arch=='arm64'", {
          "cflags": ["-fPIC", "-march=armv8-a"],
          "cflags_cc": ["-fPIC", "-march=armv8-a"],
          "include_dirs": ["<(module_root_dir)/lib/src", "<(module_root_dir)/src", "<!(node -e \"console.log(process.env.MBEDTLS_INC||'')\")"],
          "library_dirs": ["<!(node -e \"console.log(process.env.MBEDTLS_LIB||'')\")"],
          "libraries": [
            "<(module_root_dir)/lib/build/libopcua_linux_arm64.a",
            "-lmbedtls", "-lmbedcrypto", "-lmbedx509",
            "-lpthread", "-lrt", "-lm"
          ]
        }],
        ["OS=='linux' and target_arch=='arm'", {
          "cflags": ["-fPIC", "-march=armv7-a", "-mfpu=vfp", "-mfloat-abi=hard"],
          "cflags_cc": ["-fPIC", "-march=armv7-a", "-mfpu=vfp", "-mfloat-abi=hard"],
          "include_dirs": ["<(module_root_dir)/lib/src", "<(module_root_dir)/src", "<!(node -e \"console.log(process.env.MBEDTLS_INC||'')\")"],
          "library_dirs": ["<!(node -e \"console.log(process.env.MBEDTLS_LIB||'')\")"],
          "libraries": [
            "<(module_root_dir)/lib/build/libopcua_linux_arm.a",
            "-lmbedtls", "-lmbedcrypto", "-lmbedx509",
            "-lpthread", "-lrt", "-lm"
          ]
        }],
        ["OS=='win' and target_arch=='x64'", {
          "defines": [
            "UA_ARCHITECTURE_WIN32"
          ],
          "msvs_settings": {
            "VCCLCompilerTool": {
              "ExceptionHandling": 1,
              "AdditionalOptions": ["/std:c++17"]
            }
          },
          "library_dirs": [
            "<(module_root_dir)/lib/build",
            "<(module_root_dir)/lib"
          ],
          "libraries": [
            "<(module_root_dir)/lib/build/libopcua_win_x64.lib",
            "mbedtls.lib", "mbedcrypto.lib", "mbedx509.lib",
            "-lws2_32.lib", "-liphlpapi.lib", "-lbcrypt.lib", "-lmsvcrt.lib"
          ]
        }]
      ]
    }
  ]
}