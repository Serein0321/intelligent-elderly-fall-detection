cmake_minimum_required(VERSION 3.22.1)

project(nativefall)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(EI_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../../../project1-cpp-android-v4-impulse-#2")
set(EI_SDK "${EI_ROOT}/edge-impulse-sdk")

file(GLOB_RECURSE EI_SOURCES CONFIGURE_DEPENDS
    "${EI_ROOT}/tflite-model/*.cpp"
    "${EI_SDK}/classifier/*.cpp"
    "${EI_SDK}/dsp/*.cpp"
    "${EI_SDK}/porting/android/*.cpp"
    "${EI_SDK}/tensorflow/lite/core/*.cc"
    "${EI_SDK}/tensorflow/lite/kernels/*.cc"
    "${EI_SDK}/tensorflow/lite/micro/*.cc"
    "${EI_SDK}/tensorflow/lite/micro/kernels/*.cc"
    "${EI_SDK}/tensorflow/lite/micro/memory_planner/*.cc"
)

file(GLOB_RECURSE CMSIS_SOURCES CONFIGURE_DEPENDS
    "${EI_SDK}/CMSIS/DSP/Source/*.c"
)

list(FILTER EI_SOURCES EXCLUDE REGEX ".*/examples/.*")
list(FILTER EI_SOURCES EXCLUDE REGEX ".*/test_.*")
list(FILTER EI_SOURCES EXCLUDE REGEX ".*/mock_.*")
list(FILTER EI_SOURCES EXCLUDE REGEX ".*/recording_.*")
list(FILTER EI_SOURCES EXCLUDE REGEX ".*/kernel_runner\\.cc$")

add_library(nativefall SHARED
    native-lib.cpp
    ${EI_SOURCES}
    ${CMSIS_SOURCES}
)

target_include_directories(nativefall PRIVATE
    "${EI_ROOT}"
    "${EI_SDK}"
    "${EI_SDK}/CMSIS/Core/Include"
    "${EI_SDK}/CMSIS/DSP/Include"
    "${EI_SDK}/third_party/flatbuffers/include"
    "${EI_SDK}/third_party/gemmlowp"
    "${EI_SDK}/third_party/ruy"
    "${EI_SDK}/tensorflow"
)

target_compile_definitions(nativefall PRIVATE
    EI_PORTING_ANDROID=1
    EI_CLASSIFIER_USE_FULL_TFLITE=0
    TF_LITE_STATIC_MEMORY
)

target_compile_options(nativefall PRIVATE
    -Wno-unused-parameter
    -Wno-sign-compare
    -Wno-missing-field-initializers
    -Wno-unused-function
)

target_link_libraries(nativefall
    android
    jnigraphics
    log
)