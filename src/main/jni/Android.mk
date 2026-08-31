LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE    := dobby
LOCAL_SRC_FILES := lib/$(TARGET_ARCH_ABI)/libdobby.a
include $(PREBUILT_STATIC_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := yousef

LOCAL_CFLAGS   := -w -s -Wno-error=format-security -fvisibility=hidden -fpermissive -fexceptions
LOCAL_CPPFLAGS := -w -s -Wno-error=format-security -fvisibility=hidden -Werror -std=c++17
LOCAL_CPPFLAGS += -Wno-error=c++11-narrowing -fpermissive -Wall -fexceptions

# Vulkan: نعرف VK_NO_PROTOTYPES عشان نستخدم dlopen بدل -lvulkan
LOCAL_CPPFLAGS += -DVK_NO_PROTOTYPES
LOCAL_CPPFLAGS += -DIMGUI_IMPL_VULKAN_NO_PROTOTYPES
LOCAL_CPPFLAGS += -DVK_USE_PLATFORM_ANDROID_KHR

LOCAL_LDFLAGS  += -Wl,--gc-sections,--strip-all, -llog
# لا -lvulkan هنا - بيتحمل runtime بـ dlopen
LOCAL_LDLIBS   := -llog -landroid -lEGL -lGLESv3

LOCAL_C_INCLUDES := $(LOCAL_PATH)/include
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/xdl
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/ImGui
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/ImGui/backends
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/ImGui/font
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/Hook/Dobby
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/Hook/KittyMemory
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/Utils
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/Utils/Unity
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include/Utils/Unity/ByNameModding

FILE_LIST := $(wildcard $(LOCAL_PATH)/*.cpp*)
FILE_LIST += $(wildcard $(LOCAL_PATH)/src/*.cpp*)
FILE_LIST += $(wildcard $(LOCAL_PATH)/src/xdl/*.c*)
FILE_LIST += $(wildcard $(LOCAL_PATH)/src/ImGui/*.cpp*)
FILE_LIST += $(wildcard $(LOCAL_PATH)/src/ImGui/backends/*.cpp*)
FILE_LIST += $(wildcard $(LOCAL_PATH)/src/Hook/KittyMemory/*.cpp*)
FILE_LIST += $(wildcard $(LOCAL_PATH)/src/Utils/*.cpp*)

FILE_LIST += $(LOCAL_PATH)/include/Hook/KittyMemory/SubstrateDebug.cpp
FILE_LIST += $(LOCAL_PATH)/include/Hook/KittyMemory/SubstrateHook.cpp
FILE_LIST += $(LOCAL_PATH)/include/Hook/KittyMemory/SymbolFinder.cpp

FILE_LIST += $(LOCAL_PATH)/include/Utils/Unity/ByNameModding/fake_dlfcn.cpp
FILE_LIST += $(LOCAL_PATH)/include/Utils/Unity/ByNameModding/Il2Cpp.cpp
FILE_LIST += $(LOCAL_PATH)/include/Utils/Unity/ByNameModding/Tools.cpp
FILE_LIST += $(LOCAL_PATH)/Il2Cpp/il2cpp_dump.cpp

LOCAL_SRC_FILES := $(FILE_LIST:$(LOCAL_PATH)/%=%)

LOCAL_STATIC_LIBRARIES := dobby

include $(BUILD_SHARED_LIBRARY)

