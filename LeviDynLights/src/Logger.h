#pragma once
#include <android/log.h>

#define LDL_TAG "LeviDynLights"

#define LDL_LOGI(...) __android_log_print(ANDROID_LOG_INFO,  LDL_TAG, __VA_ARGS__)
#define LDL_LOGD(...) __android_log_print(ANDROID_LOG_DEBUG, LDL_TAG, __VA_ARGS__)
#define LDL_LOGW(...) __android_log_print(ANDROID_LOG_WARN,  LDL_TAG, __VA_ARGS__)
#define LDL_LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LDL_TAG, __VA_ARGS__)
