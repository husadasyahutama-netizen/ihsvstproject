# Validasi artefak plugin lalu kompilasi skrip NSIS menjadi installer Windows.
# Dipanggil oleh target CMake B3CoreInstaller:
#   cmake -DMAKENSIS=... -DARTIFACTS_DIR=... -DCONFIG=... -DVERSION=... \
#         -DOUT_FILE=... -DSCRIPT=... -P build_installer.cmake

foreach(var MAKENSIS ARTIFACTS_DIR CONFIG VERSION OUT_FILE SCRIPT)
  if(NOT DEFINED ${var} OR "${${var}}" STREQUAL "")
    message(FATAL_ERROR "build_installer.cmake memerlukan -D${var}=...")
  endif()
endforeach()

set(vst3_bundle "${ARTIFACTS_DIR}/${CONFIG}/VST3/B3-Core.vst3")
set(standalone  "${ARTIFACTS_DIR}/${CONFIG}/Standalone/B3-Core.exe")

if(NOT IS_DIRECTORY "${vst3_bundle}")
  message(FATAL_ERROR
    "Bundle VST3 tidak ditemukan: ${vst3_bundle}\n"
    "Build target B3CorePlugin_VST3 terlebih dahulu (cmake --build build --config ${CONFIG} --target B3CorePlugin_VST3).")
endif()

if(NOT EXISTS "${standalone}")
  message(FATAL_ERROR
    "Executable Standalone tidak ditemukan: ${standalone}\n"
    "Build target B3CorePlugin_Standalone terlebih dahulu.")
endif()

file(TO_NATIVE_PATH "${ARTIFACTS_DIR}" artifacts_native)
file(TO_NATIVE_PATH "${OUT_FILE}" out_native)

message(STATUS "Membuat installer Windows: ${OUT_FILE}")
execute_process(
  COMMAND "${MAKENSIS}"
          /NOCD
          "/DAPP_VERSION=${VERSION}"
          "/DARTIFACTS_DIR=${artifacts_native}"
          "/DCONFIG=${CONFIG}"
          "/DOUT_FILE=${out_native}"
          "${SCRIPT}"
  RESULT_VARIABLE makensis_result
)

if(NOT makensis_result EQUAL 0)
  message(FATAL_ERROR "makensis gagal (kode ${makensis_result}).")
endif()

message(STATUS "Installer selesai: ${OUT_FILE}")
